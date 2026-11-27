// Module purpose: Scans mapped PE memory for validated pointer-table runs and materializes their records, per-entry
// pointer data, references, labels, bookmarks, and reachable code. The module owns candidate rules while delegating
// decoding and program-state mutations to the shared analyzer context.

export module analyzer_create_address_tables;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns the Create Address Tables analyzer declaration and implementation.
export namespace recode::analyzer {

namespace telemetry = recode::observability::telemetry;
class CreateAddressTablesAnalyzer final : public Analyzer {
public:
    /// Returns the AddressTableAnalyzer-compatible contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Computes the original probability-based minimum candidate run for a mapped image.
    /// @param mapped_bytes Total byte size of the mapped non-overlay memory regions.
    /// @param pointer_size Address-table pointer width in bytes; expected to be four or eight.
    /// @return A minimum run length with Ghidra's two-entry lower bound.
    [[nodiscard]] static std::uint32_t minimum_entries_for(std::uint64_t mapped_bytes, std::uint32_t pointer_size);

    /// Resolves pointer values that address mapped memory, including Ghidra-style shifted 32-bit values.
    /// @param image Loaded PE image whose memory map defines valid pointer destinations.
    /// @param value Raw unsigned value read from one address-table cell.
    /// @param pointer_size Stored pointer width; the original processor shift applies only to four-byte pointers.
    /// @param pointer_shift Compiler data-organization shift to apply to the 32-bit cell value.
    /// @return The mapped address, or no value when the raw pointer is not mapped.
    [[nodiscard]] static std::optional<Address> resolve_pointer_target(const pe::LoadedPeImage& image,
                                                                       std::uint64_t value,
                                                                       std::uint32_t pointer_size = 8U,
                                                                       std::uint32_t pointer_shift = 0U);

    /// Applies Ghidra's acceptance criteria to a byte index following a small pointer table.
    /// @param values Consecutive index bytes read until the first invalid value or memory boundary.
    /// @param entry_count Number of pointer entries available to the index.
    /// @return True when the run has enough in-range values and is not a zero-filled region.
    [[nodiscard]] static bool is_valid_secondary_index(std::span<const std::uint8_t> values, std::size_t entry_count);

    /// Finds the first pointer entry whose leading or fourth byte overlaps a Ghidra-style UTF-16 string.
    /// @param memory_bytes Raw bytes beginning at the table address, including bounded read-ahead from its memory
    /// block.
    /// @param table_body_size Number of bytes covered by the primary table and recognized index bytes.
    /// @param entry_count Number of decoded primary entries represented by the table body.
    /// @param pointer_size Encoded pointer width in bytes; expected to be four or eight for PE images.
    /// @return The first entry index Ghidra's checkTable() would trim at, or no value when none overlaps.
    [[nodiscard]] static std::optional<std::size_t>
    first_possible_unicode_string_entry(std::span<const std::uint8_t> memory_bytes, std::size_t table_body_size,
                                        std::size_t entry_count, std::uint32_t pointer_size);

    /// Finds candidate pointer runs and materializes validated table records.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;

    /// Releases the cached indexes after the manager finishes this program's analysis lifecycle.
    /// @param context Program context that completed; it is unused because the cache stores its own identity.
    /// @param cancelled Whether the analysis ended after cancellation; cache lifetime is identical in either case.
    void analysis_ended(AnalysisContext& context, bool cancelled) override;

    /// Invalidates monotonic indexes when code or memory is removed from the active program.
    /// @param context Program whose removed state may invalidate cached code/reference destinations.
    /// @param events Removed event batches; data removals are refreshed on the next analyze callback.
    /// @param cancellation Token used by the manager; invalidation itself is bounded and does not poll it.
    void removed(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override;

private:
    /// Opaque storage for indexes reused across multiple event callbacks in one analysis lifecycle.
    std::shared_ptr<void> reusable_snapshot_state_;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace {

/// Indexes incoming reference classes used by AddressTable candidate validation.
/// AnalysisContext appends references, allowing this index to be extended after target disassembly.
struct IncomingReferenceIndex {
    /// Destinations of all references, used to split runs at referenced interior table cells.
    std::unordered_set<Address> destinations;
    /// Sorted distinct reference destinations present before this analyzer pass starts.
    std::vector<Address> sorted_destinations;
    /// Newly emitted destinations kept ordered so each later table sees live boundaries without re-sorting the snapshot.
    std::set<Address> incremental_sorted_destinations;
    /// Destinations reached by instruction fall-through, which Ghidra rejects as pointer targets.
    std::unordered_set<Address> fallthrough_destinations;
    /// Function-interior destinations with a data or direct-jump reference, allowed as shared routines.
    std::unordered_set<Address> shared_function_destinations;
};

/// Aggregates pointer-table rejections so byte-level decisions stay out of span and log volume.
struct TableScanCounters {
    /// Candidate cells passed to the bounded table reader.
    std::size_t cells_considered{};
    /// Candidate cells rejected because they overlap an existing listing unit.
    std::size_t listing_conflicts{};
    /// Candidate cells rejected because relocation guidance had no matching relocation.
    std::size_t relocation_rejections{};
    /// Candidate cells rejected because their contents did not resolve to an acceptable pointer target.
    std::size_t invalid_targets{};
    /// Candidate cells rejected by code, function-interior, or fall-through checks.
    std::size_t target_collisions{};
    /// Candidate cells rejected because their decoded target points inside a defined data CodeUnit.
    std::size_t target_data_offcuts{};
    /// Runs stopped because an interior pointer cell already had an incoming reference.
    std::size_t referenced_interiors{};
    /// Runs stopped because adjacent targets exceeded the configured maximum distance.
    std::size_t distance_rejections{};
    /// Entries accepted before a stable boundary or rejection ended a run.
    std::size_t accepted_targets{};
    /// Candidate runs that queried the sorted reference index for their next boundary.
    std::size_t reference_boundary_queries{};
};

/// Holds the optional byte index associated with one primary address table.
struct SecondaryIndex {
    /// Address of the byte array after the primary pointer cells, or absent when no index was recognized.
    std::optional<Address> address;
    /// Case ordinals read from the array while every byte remains within the primary entry range.
    std::vector<std::uint8_t> values;
};

/// Reports whether a native data record is only an undefined listing placeholder.
/// @param data Existing code-unit model at the address being tested.
/// @return True for Ghidra's replaceable undefined data families.
[[nodiscard]] bool is_undefined_data(const DataObject& data) noexcept {
    return data.type == "undefined" || data.type.starts_with("undefined");
}

/// Reports whether an existing native data type has Ghidra's pointer-sharing behavior.
/// @param data Existing code-unit model at the address being tested.
/// @return True for explicit pointer CodeUnits and relocation-backed pointers created by Data Reference.
[[nodiscard]] bool is_pointer_data(const DataObject& data) noexcept {
    return data.type == "pointer" || data.type == "relocated pointer";
}

/// Describes one inclusive listing range while retaining the data categories needed by table validation.
struct ListingRange {
    /// First address owned by the instruction or data unit.
    Address start{};
    /// Last address owned by the instruction or data unit.
    Address end{};
    /// Whether a data unit is an undefined placeholder that table analysis may replace.
    bool undefined_data{};
    /// Whether a data unit is a pointer that can be shared with an address-table entry.
    bool pointer_data{};
};

/// Uses sorted listing ranges and prefix maximum ends to test containment without rescanning the full listing.
struct ListingRangeIndex {
    /// Listing ranges ordered by their first address.
    std::vector<ListingRange> ranges;
    /// Greatest inclusive end among ranges up to each corresponding position.
    std::vector<Address> prefix_maximum_end;

    /// Builds the prefix bounds used to stop backwards overlap queries early.
    void finalize() {
        prefix_maximum_end.clear();
        prefix_maximum_end.reserve(ranges.size());
        Address maximum_end = 0U;
        for (std::size_t index = 0; index < ranges.size(); ++index) {
            maximum_end = index == 0U ? ranges[index].end : std::max(maximum_end, ranges[index].end);
            prefix_maximum_end.push_back(maximum_end);
        }
    }

    /// Tests whether any range containing an address satisfies a caller-provided category rule.
    /// @param address Candidate address to locate in the indexed ranges.
    /// @param predicate Category test applied only to ranges that contain the address.
    /// @return True if a containing range satisfies the predicate; false otherwise.
    template <typename Predicate>
    [[nodiscard]] bool contains_if(Address address, Predicate&& predicate) const {
        auto position = std::upper_bound(ranges.begin(), ranges.end(), address,
                                         [](Address value, const ListingRange& range) { return value < range.start; });
        while (position != ranges.begin()) {
            --position;
            const auto index = static_cast<std::size_t>(position - ranges.begin());
            // Once the prefix maximum ends before the address, no earlier interval can contain it.
            if (prefix_maximum_end[index] < address) {
                break;
            }
            if (position->start <= address && address <= position->end && predicate(*position)) {
                return true;
            }
        }
        return false;
    }
};

/// Tracks byte coverage added after the initial listing snapshot through sparse 4 KiB page bitmaps.
struct ListingByteCoverageIndex {
    /// Number of program bytes represented by one sparse bitmap page.
    static constexpr Address page_size = 0x1000U;
    /// Number of 64-bit words required to represent one 4 KiB page exactly.
    static constexpr std::size_t words_per_page = static_cast<std::size_t>(page_size / 64U);
    /// Bitmap words for one page; a set bit means the byte belongs to a dynamically added listing range.
    using PageBits = std::array<std::uint64_t, words_per_page>;

    /// Sparse map from page number to byte-coverage bits added after the initial range snapshot.
    std::unordered_map<Address, PageBits> pages;

    /// Adds an inclusive address range to the sparse byte-coverage map.
    /// @param start First covered address.
    /// @param end Last covered address; must be greater than or equal to `start`.
    /// @return True when the range was accepted; false when its bounds are reversed.
    bool add_range(Address start, Address end) {
        if (end < start) {
            return false;
        }
        const Address first_page = start / page_size;
        const Address last_page = end / page_size;
        for (Address page = first_page;; ++page) {
            const auto [page_entry, inserted] = pages.try_emplace(page, PageBits{});
            static_cast<void>(inserted);
            const std::size_t first_byte = page == first_page ? static_cast<std::size_t>(start % page_size) : 0U;
            const std::size_t last_byte = page == last_page ? static_cast<std::size_t>(end % page_size)
                                                            : static_cast<std::size_t>(page_size - 1U);
            const std::size_t first_word = first_byte / 64U;
            const std::size_t last_word = last_byte / 64U;
            for (std::size_t word = first_word; word <= last_word; ++word) {
                std::uint64_t mask = std::numeric_limits<std::uint64_t>::max();
                if (word == first_word) {
                    mask &= mask << (first_byte % 64U);
                }
                if (word == last_word && last_byte % 64U != 63U) {
                    mask &= (std::uint64_t{1} << (last_byte % 64U + 1U)) - 1U;
                }
                page_entry->second[word] |= mask;
            }
            if (page == last_page) {
                break;
            }
        }
        return true;
    }

    /// Reports whether an address belongs to any dynamically indexed range.
    /// @param address Program address to test.
    /// @return True when the corresponding byte bit is set.
    [[nodiscard]] bool contains(Address address) const {
        const auto page = pages.find(address / page_size);
        if (page == pages.end()) {
            return false;
        }
        const std::size_t byte = static_cast<std::size_t>(address % page_size);
        return (page->second[byte / 64U] & (std::uint64_t{1} << (byte % 64U))) != 0U;
    }
};

/// Holds code, data, and table ownership indexes for the analyzer's repeated listing-conflict checks.
struct ListingConflictIndex {
    /// Existing instruction code units, including synthetic overlapping units from adapters and tests.
    ListingRangeIndex instructions;
    /// Existing data units with their undefined and pointer classifications.
    ListingRangeIndex data;
    /// Existing table bodies, including optional secondary-index bytes, retained as exact inclusive ranges.
    ListingRangeIndex address_tables;
    /// Instruction bytes decoded after the initial snapshot while valid table targets are disassembled.
    ListingByteCoverageIndex added_instruction_bytes;
    /// Pointer bytes materialized after the initial snapshot by accepted address tables.
    ListingByteCoverageIndex added_pointer_data_bytes;
    /// Starts of pointer CodeUnits created during this pass, separating valid cell starts from offcuts.
    std::unordered_set<Address> added_pointer_data_starts;
    /// Address-table body bytes added during this scan, used to avoid rediscovering shifted starts within them.
    ListingByteCoverageIndex added_address_table_bytes;

    /// Rebuilds both listing snapshots once before candidate scanning begins.
    /// @param context Current analysis state whose listing maps supply the indexed ranges.
    void rebuild(const AnalysisContext& context) {
        rebuild_instructions(context);
        rebuild_data(context);
        rebuild_address_tables(context);
    }

    /// Rebuilds the initial instruction snapshot before candidate scanning begins.
    /// @param context Current analysis state whose instruction map supplies the indexed ranges.
    void rebuild_instructions(const AnalysisContext& context) {
        instructions.ranges.clear();
        instructions.ranges.reserve(context.instructions().size());
        for (const auto& [start, record] : context.instructions()) {
            const auto length = static_cast<Address>(record.instruction.length);
            // Malformed ranges cannot represent listing ownership and must not wrap around the address space.
            if (length == 0U || length - 1U > std::numeric_limits<Address>::max() - start) {
                continue;
            }
            instructions.ranges.push_back(ListingRange{start, start + length - 1U, false, false});
        }
        instructions.finalize();
    }

    /// Rebuilds the initial data snapshot before candidate scanning begins.
    /// @param context Current analysis state whose data map supplies the indexed ranges.
    void rebuild_data(const AnalysisContext& context) {
        data.ranges.clear();
        data.ranges.reserve(context.data().size() + 1U);
        for (const auto& [start, object] : context.data()) {
            const auto length = static_cast<Address>(object.size);
            // AnalysisContext normally validates data bounds; retain an overflow guard for imported snapshots.
            if (length == 0U || length - 1U > std::numeric_limits<Address>::max() - start) {
                continue;
            }
            data.ranges.push_back(
                ListingRange{start, start + length - 1U, is_undefined_data(object), is_pointer_data(object)});
        }
        const auto load_config = std::ranges::find(context.image().data_directories(), pe::DirectoryIndex::load_config,
                                                   &pe::DataDirectory::index);
        const auto& parsed_load_config = context.image().load_config();
        if (load_config != context.image().data_directories().end() && parsed_load_config &&
            parsed_load_config->available_size != 0U) {
            const auto start = context.image().rva_to_va(load_config->rva);
            // Ghidra 12.3 lays out the Load Config CodeUnit through the bounded versioned record size. Do not
            // hardcode the shorter 12.1.3 structure: a 0x140-byte PE32+ record owns bytes through +0x13f.
            const auto length = static_cast<Address>(parsed_load_config->available_size);
            if (start && length != 0U && context.image().find_memory_region(*start, length) &&
                length - 1U <= std::numeric_limits<Address>::max() - *start) {
                // Native analysis only imports selected CFG pointer fields, so represent the parent CodeUnit here.
                data.ranges.push_back(ListingRange{*start, *start + length - 1U, false, false});
            }
        }
        std::sort(data.ranges.begin(), data.ranges.end(),
                  [](const ListingRange& left, const ListingRange& right) { return left.start < right.start; });
        data.finalize();
    }

    /// Rebuilds the initial table-body snapshot before candidate scanning begins.
    /// @param context Current analysis state whose address-table records define previously owned table bytes.
    /// @return No direct value; the sorted snapshot is available to candidate ownership queries.
    void rebuild_address_tables(const AnalysisContext& context) {
        address_tables.ranges.clear();
        address_tables.ranges.reserve(context.address_tables().size());
        for (const auto& table : context.address_tables()) {
            if (table.entry_size == 0U ||
                table.targets.size() > std::numeric_limits<std::uint64_t>::max() / table.entry_size) {
                continue;
            }
            const auto primary_size = static_cast<std::uint64_t>(table.targets.size()) * table.entry_size;
            const auto secondary_size = static_cast<std::uint64_t>(table.secondary_index_values.size());
            if (primary_size == 0U || secondary_size > std::numeric_limits<std::uint64_t>::max() - primary_size) {
                continue;
            }
            const auto total_size = primary_size + secondary_size;
            if (total_size - 1U > std::numeric_limits<Address>::max() - table.address) {
                continue;
            }
            address_tables.ranges.push_back(
                ListingRange{table.address, table.address + total_size - 1U, false, false});
        }
        std::sort(address_tables.ranges.begin(), address_tables.ranges.end(),
                  [](const ListingRange& left, const ListingRange& right) { return left.start < right.start; });
        address_tables.finalize();
    }

    /// Records one instruction range inserted by a flow traversal after the initial snapshot.
    /// @param start Start address of the newly decoded instruction.
    /// @param length Instruction length in bytes; zero and overflowing ranges are rejected.
    /// @return True when its byte range was indexed; false for invalid bounds.
    [[nodiscard]] bool add_instruction(Address start, std::uint32_t length) {
        if (length == 0U || static_cast<Address>(length - 1U) > std::numeric_limits<Address>::max() - start) {
            return false;
        }
        return added_instruction_bytes.add_range(start, start + static_cast<Address>(length - 1U));
    }

    /// Records pointer-data units created by one accepted address table.
    /// @param start First pointer-cell byte in the table.
    /// @param byte_length Total pointer-cell byte count; zero, partial-cell, and overflowing ranges are rejected.
    /// @param pointer_size Width of each distinct pointer CodeUnit; it must divide the complete byte range.
    /// @return True when the complete range was indexed; false for invalid bounds.
    [[nodiscard]] bool add_pointer_data(Address start, std::uint64_t byte_length, std::uint32_t pointer_size) {
        if (pointer_size == 0U || byte_length == 0U || byte_length % pointer_size != 0U ||
            byte_length - 1U > std::numeric_limits<Address>::max() - start) {
            return false;
        }
        if (!added_pointer_data_bytes.add_range(start, start + byte_length - 1U)) {
            return false;
        }
        // Ghidra creates one pointer CodeUnit per table entry, so each cell start remains a valid destination.
        for (std::uint64_t offset = 0U; offset < byte_length; offset += pointer_size) {
            added_pointer_data_starts.insert(start + offset);
        }
        return true;
    }

    /// Records a table body accepted during the active scan so nested starts cannot claim its bytes again.
    /// @param start First byte of the primary pointer array.
    /// @param byte_length Combined primary and recognized secondary-index byte count.
    /// @return True when the complete range was indexed; false when its bounds overflow.
    [[nodiscard]] bool add_address_table(Address start, std::uint64_t byte_length) {
        if (byte_length == 0U || byte_length - 1U > std::numeric_limits<Address>::max() - start) {
            return false;
        }
        return added_address_table_bytes.add_range(start, start + byte_length - 1U);
    }

    /// Reports whether an address is owned by an existing or newly accepted table body.
    /// @param address Candidate address to check against primary and secondary table bytes.
    /// @return True when the address belongs to any retained table body.
    [[nodiscard]] bool contains_address_table(Address address) const {
        return address_tables.contains_if(address, [](const ListingRange&) { return true; }) ||
               added_address_table_bytes.contains(address);
    }

    /// Reports whether a candidate overlaps code or data that the address-table rules cannot reuse.
    /// @param address Candidate pointer-cell or table-start address.
    /// @param allow_data_pointer Whether existing pointer units are permitted as table cells.
    /// @return True when an instruction or disallowed defined data covers the address.
    [[nodiscard]] bool conflicts_with_listing(Address address, bool allow_data_pointer) const {
        if (instructions.contains_if(address, [](const ListingRange&) { return true; })) {
            return true;
        }
        if (added_instruction_bytes.contains(address)) {
            return true;
        }
        // New table bytes are all pointer data; preserve the pointer-sharing policy without rebuilding the initial
        // listing snapshot after every accepted table.
        if (added_pointer_data_bytes.contains(address)) {
            return !allow_data_pointer;
        }
        return data.contains_if(address, [&](const ListingRange& range) {
            return !range.undefined_data && (!allow_data_pointer || !range.pointer_data);
        });
    }

    /// Reports whether any existing instruction code unit contains an address.
    /// @param address Destination address to check against existing instruction bytes.
    /// @return True when an instruction range covers the address.
    [[nodiscard]] bool contains_instruction(Address address) const {
        return instructions.contains_if(address, [](const ListingRange&) { return true; }) ||
               added_instruction_bytes.contains(address);
    }

    /// Reports whether any existing data unit contains an address, including undefined placeholders.
    /// @param address Destination address to check against existing data bytes.
    /// @return True when a data range covers the address.
    [[nodiscard]] bool contains_data(Address address) const {
        return data.contains_if(address, [](const ListingRange&) { return true; }) ||
               added_pointer_data_bytes.contains(address);
    }

    /// Reports whether an address lies inside an existing data CodeUnit rather than at its first byte.
    /// @param address Destination address to check against initial and newly created data units.
    /// @return True when the address is an offcut of a data unit; false for undefined bytes or unit starts.
    [[nodiscard]] bool contains_data_offcut(Address address) const {
        return data.contains_if(address, [&](const ListingRange& range) { return range.start < address; }) ||
               (added_pointer_data_bytes.contains(address) && !added_pointer_data_starts.contains(address));
    }
};

/// Retains whole-program indexes across repeated CTA callbacks in the same analysis run.
struct CreateAddressTablesSnapshotState {
    /// Context identity prevents carrying indexes into another project that reuses this analyzer instance.
    const AnalysisContext* context_identity{};
    /// Image identity protects against a context wrapper being rebound to a different loaded executable.
    const pe::LoadedPeImage* image_identity{};
    /// Whether the image's immutable relocation facts have been loaded and sorted.
    bool relocation_index_ready{};
    /// Whether any relocation guidance exists in the loaded image.
    bool relocation_backed{};
    /// Sorted unique relocation target addresses reused by every event-scoped scan.
    std::vector<Address> relocation_addresses;
    /// Incoming-reference sets and sorted boundary indexes shared across event callbacks.
    IncomingReferenceIndex incoming_references;
    /// Number of append-only context reference records already included in the cached index.
    std::size_t indexed_reference_count{};
    /// Whether the initial reference destinations were sorted before incremental additions began.
    bool initial_reference_index_ready{};
    /// Instruction ranges and dynamic additions reused across callbacks; mutable data and table ranges are refreshed.
    ListingConflictIndex listing_conflicts;
    /// Whether the initial whole-program instruction/reference indexes are ready for reuse.
    bool snapshot_indexes_ready{};
    /// Address-table bookmarks already present or added by this analyzer during the current run.
    std::unordered_set<Address> existing_address_table_bookmarks;
};

/// Resolves a concrete absolute memory operand that Ghidra's disassembler publishes as a reference destination.
/// @param context Analysis listing and PE map used to distinguish VAs from supported RVAs.
/// @param operand Decoded address or memory operand; register-relative expressions are intentionally rejected.
/// @return Mapped target address, or no value when the operand does not name one concrete mapped location.
[[nodiscard]] std::optional<Address> disassembled_reference_target(const AnalysisContext& context,
                                                                   const sleigh_runtime::Operand& operand) {
    std::uint64_t encoded_address{};
    if (operand.value) {
        encoded_address = *operand.value;
    } else {
        const std::string_view text = operand.text;
        const auto open_bracket = text.find('[');
        const auto close_bracket = text.find(']', open_bracket == std::string_view::npos ? 0U : open_bracket + 1U);
        if (open_bracket == std::string_view::npos || close_bracket == std::string_view::npos) {
            return std::nullopt;
        }
        auto expression = text.substr(open_bracket + 1U, close_bracket - open_bracket - 1U);
        const auto first = expression.find_first_not_of(" \t");
        const auto last = expression.find_last_not_of(" \t");
        if (first == std::string_view::npos || last == std::string_view::npos) {
            return std::nullopt;
        }
        expression = expression.substr(first, last - first + 1U);
        if (!expression.starts_with("0x")) {
            // A register-relative operand such as [rip + 0x20] is not an absolute target without decoder metadata.
            return std::nullopt;
        }
        const auto parsed = std::from_chars(expression.data() + 2U, expression.data() + expression.size(),
                                            encoded_address, 16);
        if (parsed.ec != std::errc{} || parsed.ptr != expression.data() + expression.size()) {
            return std::nullopt;
        }
    }
    if (context.image().find_memory_region(encoded_address)) {
        return encoded_address;
    }
    const auto translated = context.image().rva_to_va(static_cast<pe::Rva>(encoded_address));
    if (translated && context.image().find_memory_region(*translated)) {
        return *translated;
    }
    return std::nullopt;
}

/// Reads one little-endian PE pointer from a mapped address.
[[nodiscard]] std::optional<std::uint64_t> read_pointer(const AnalysisContext& context, Address address,
                                                        std::uint32_t size) {
    const auto bytes = context.image().read_memory(address, size);
    if (!bytes || bytes->size() != size) {
        return std::nullopt;
    }
    std::uint64_t value = 0;
    for (std::size_t index = 0; index < bytes->size(); ++index) {
        value |= static_cast<std::uint64_t>((*bytes)[index]) << (index * 8U);
    }
    return value;
}

/// Applies Ghidra's executable-listing and one-instruction pseudo-disassembly checks to a table destination.
/// @param context Analysis state containing mapped executable bytes and existing code/data units.
/// @param target Absolute destination decoded from a table pointer.
/// @param listing Indexed listing ranges that preserve the current code/data overlap checks.
/// @return True when the destination is an instruction start or can be decoded as code without hitting defined data.
[[nodiscard]] bool is_valid_code_target(const AnalysisContext& context, Address target,
                                        const ListingConflictIndex& listing) {
    if (!context.image().is_executable(target)) {
        return false;
    }
    if (context.instructions().contains(target)) {
        return true;
    }
    if (listing.contains_instruction(target) || listing.contains_data(target)) {
        return false;
    }
    // Ghidra's PseudoDisassembler validates destinations before it schedules real disassembly.
    return context.decode(target).has_value();
}

/// Applies Ghidra's existing-instruction, fall-from, and function-interior collision rules.
/// @param context Analysis state containing current instruction and function bodies.
/// @param target Absolute mapped pointer target being checked.
/// @param allow_offcut Whether the native analyzer option permits instruction offcuts.
/// @param references Indexed incoming reference kinds for the current analysis state.
/// @return True when the target conflicts with existing code-flow structure.
[[nodiscard]] bool has_target_collision(const AnalysisContext& context, Address target, bool allow_offcut,
                                        const IncomingReferenceIndex& references) {
    if (!allow_offcut) {
        const auto& instructions = context.instructions();
        auto instruction = instructions.upper_bound(target);
        if (instruction != instructions.begin()) {
            --instruction;
            const auto offset = target - instruction->first;
            if (offset > 0U && offset < instruction->second.instruction.length) {
                return true;
            }
        }
    }
    // A code entry with a fall-through predecessor is not a valid table target in Ghidra.
    if (references.fallthrough_destinations.contains(target)) {
        return true;
    }
    const auto* function = context.function_containing(target);
    if (function != nullptr && function->entry != target && !references.shared_function_destinations.contains(target)) {
        return true;
    }
    return false;
}

/// Reports whether a sorted relocation index contains a pointer cell.
/// @param relocation_addresses Sorted preferred virtual addresses of parsed relocation cells.
/// @param address Pointer cell whose relocation status must match Ghidra's relocation-table guard.
/// @return True when the address has a parsed relocation entry.
[[nodiscard]] bool has_relocation_at(std::span<const Address> relocation_addresses, Address address) {
    return std::binary_search(relocation_addresses.begin(), relocation_addresses.end(), address);
}

/// Converts an address to a deterministic table-label suffix.
[[nodiscard]] std::string address_suffix(Address address) {
    std::ostringstream stream;
    stream << std::uppercase << std::hex << address;
    return stream.str();
}

/// Scans one table candidate and returns valid entries before a Ghidra-compatible stop condition.
/// @param context Analysis state containing mapped bytes, references, code, and data.
/// @param start Aligned address of the candidate's first pointer cell.
/// @param region Memory region that must contain every pointer cell consumed by the candidate.
/// @param pointer_size Width in bytes of each stored pointer.
/// @param options Candidate distance, pointer-alignment, and offcut policy.
/// @param relocation_backed Whether the image has relocation entries requiring per-cell validation.
/// @param relocation_addresses Sorted relocation cells used to validate the candidate without rescanning all blocks.
/// @param references Indexed incoming references used for candidate and target validation.
/// @param listing Indexed instruction, data, and table ranges used to reject conflicting candidate cells.
/// @param cancellation Token used to stop long candidate scans promptly.
/// @param counters Optional aggregate counters updated for each inspected pointer cell.
/// @param report_progress Emits an aggregate checkpoint only when the scan reaches its logging interval.
/// @return Absolute mapped targets accepted before the first invalid or referenced interior cell.
[[nodiscard]] std::vector<Address> read_table(const AnalysisContext& context, Address start,
                                              const pe::MemoryRegion& region, std::uint32_t pointer_size,
                                              const AnalysisOptions& options, bool relocation_backed,
                                              std::span<const Address> relocation_addresses,
                                              const IncomingReferenceIndex& references,
                                              const ListingConflictIndex& listing,
                                              CancellationToken& cancellation, TableScanCounters* counters,
                                              const std::function<void()>& report_progress) {
    std::vector<Address> targets;
    Address cursor = start;
    std::optional<Address> previous;
    while (!cancellation.is_cancelled()) {
        if (counters != nullptr) {
            ++counters->cells_considered;
            // A single long pointer run can remain inside this loop long enough to hide outer-loop progress.
            if ((counters->cells_considered & 0xFFFU) == 0U) {
                report_progress();
            }
        }
        // Reanalysis events include the pointer data just created by this pass. Treat those
        // bytes as owned table storage instead of rediscovering shifted overlapping runs.
        if (cursor != start && listing.contains_address_table(cursor)) {
            break;
        }
        const auto offset = cursor - region.start;
        if (offset > region.size || pointer_size > region.size - offset) {
            break;
        }
        if (listing.conflicts_with_listing(cursor, true)) {
            if (counters != nullptr) ++counters->listing_conflicts;
            break;
        }
        if (options.address_table_relocation_guide && relocation_backed &&
            !has_relocation_at(relocation_addresses, cursor)) {
            if (counters != nullptr) ++counters->relocation_rejections;
            break;
        }
        const auto raw = read_pointer(context, cursor, pointer_size);
        if (!raw || *raw == 0U) {
            if (counters != nullptr) ++counters->invalid_targets;
            break;
        }
        const auto target = CreateAddressTablesAnalyzer::resolve_pointer_target(context.image(), *raw, pointer_size,
                                                                                options.address_table_pointer_shift);
        const bool invalid_target = !target || *target < options.address_table_minimum_pointer_address ||
                                    *target % std::max<std::uint32_t>(1U, options.address_table_pointer_alignment) !=
                                        0U;
        const bool data_offcut = target && !options.address_table_allow_offcuts &&
                                 listing.contains_data_offcut(*target);
        const bool target_collision = target && !invalid_target &&
                                      has_target_collision(context, *target, options.address_table_allow_offcuts,
                                                          references);
        if (invalid_target || data_offcut || target_collision) {
            if (counters != nullptr) {
                if (invalid_target) {
                    ++counters->invalid_targets;
                } else if (data_offcut) {
                    ++counters->target_data_offcuts;
                } else {
                    ++counters->target_collisions;
                }
            }
            break;
        }
        const bool referenced_interior = references.destinations.contains(cursor) ||
                                         std::binary_search(references.sorted_destinations.begin(),
                                                            references.sorted_destinations.end(), cursor) ||
                                         references.incremental_sorted_destinations.contains(cursor);
        if (targets.size() > 1U && referenced_interior) {
            // Ghidra rejects an interior table cell once two entries establish a candidate run.
            if (counters != nullptr) ++counters->referenced_interiors;
            break;
        }
        if (previous) {
            const auto difference = *previous >= *target ? *previous - *target : *target - *previous;
            if (difference > options.address_table_maximum_distance) {
                if (counters != nullptr) ++counters->distance_rejections;
                break;
            }
        }
        targets.push_back(*target);
        if (counters != nullptr) ++counters->accepted_targets;
        previous = *target;
        if (cursor > std::numeric_limits<Address>::max() - pointer_size) {
            break;
        }
        cursor += pointer_size;
    }

    // AddressTable.getEntry() trims a completed run at the first reference or
    // symbol after its start. The byte-offset division also rejects a boundary
    // that lands inside a pointer cell instead of rounding it up.
    if (!targets.empty()) {
        const auto candidate_bytes = static_cast<std::uint64_t>(targets.size()) * pointer_size;
        const auto candidate_end = start <= std::numeric_limits<Address>::max() - candidate_bytes
                                       ? std::optional<Address>{start + candidate_bytes}
                                       : std::nullopt;
        std::optional<Address> first_boundary;
        const auto consider_boundary = [&](Address boundary) {
            if (boundary > start && (!candidate_end || boundary < *candidate_end) &&
                (!first_boundary || boundary < *first_boundary)) {
                first_boundary = boundary;
            }
        };
        if (candidate_end) {
            if (counters != nullptr) {
                ++counters->reference_boundary_queries;
            }
            // AddressTable.getEntry() asks for the next destination after this cell. Searching the ordered snapshot
            // avoids rescanning millions of unrelated references for every relocation candidate.
            const auto next_reference = std::upper_bound(references.sorted_destinations.begin(),
                                                         references.sorted_destinations.end(), start);
            if (next_reference != references.sorted_destinations.end()) {
                consider_boundary(*next_reference);
            }
            // AddressTable.makeTable publishes pointer references while the analyzer is running; their sorted side
            // index is maintained separately so repeated table commits do not re-sort the large initial snapshot.
            const auto next_incremental_reference = references.incremental_sorted_destinations.upper_bound(start);
            if (next_incremental_reference != references.incremental_sorted_destinations.end()) {
                consider_boundary(*next_incremental_reference);
            }
            for (const auto& symbol : context.symbols()) {
                consider_boundary(symbol.address);
            }
            for (const auto& symbol : context.external_symbols()) {
                consider_boundary(symbol.iat_address);
            }
            for (const auto& symbol : context.image().exported_symbols()) {
                consider_boundary(symbol.address_va);
            }
        }
        if (first_boundary) {
            const auto retained_count = static_cast<std::size_t>((*first_boundary - start) / pointer_size);
            targets.resize(std::min(targets.size(), retained_count));
        }
    }
    return targets;
}

/// Scans the bytes after a short address table using Ghidra's secondary switch-index rules.
/// @param context Analysis state that provides mapped bytes for the table region.
/// @param start Address of the first pointer cell in the candidate table.
/// @param region Mapped region containing the primary table and possible index bytes.
/// @param pointer_size Width of each primary table entry in bytes.
/// @param targets Validated primary targets used to bound index values and the scan extent.
/// @param cancellation Token that stops the scan when the analysis request is cancelled.
/// @return The index start and values when accepted, or an empty result when no index is present.
[[nodiscard]] SecondaryIndex read_secondary_index(const AnalysisContext& context, Address start,
                                                  const pe::MemoryRegion& region, std::uint32_t pointer_size,
                                                  std::span<const Address> targets, CancellationToken& cancellation) {
    SecondaryIndex result;
    if (pointer_size == 0U || targets.empty() || targets.size() >= 128U ||
        targets.size() > std::numeric_limits<std::uint64_t>::max() / pointer_size) {
        return result;
    }
    const auto table_size = static_cast<std::uint64_t>(targets.size()) * pointer_size;
    if (start > std::numeric_limits<Address>::max() - table_size) {
        return result;
    }
    const Address index_address = start + table_size;
    if (index_address < region.start || index_address - region.start >= region.size) {
        return result;
    }

    // Java bounds the scan by the nearest table target, or the remaining memory block when targets precede it.
    std::uint64_t maximum_index_size = 100'000U;
    const std::uint64_t remaining_region_size = region.size - (index_address - region.start);
    for (const Address target : targets) {
        const std::uint64_t distance = target >= index_address
                                           ? target - index_address
                                           : (remaining_region_size == 0U ? 0U : remaining_region_size - 1U);
        maximum_index_size = std::min(maximum_index_size, distance);
    }
    if (maximum_index_size == 0U) {
        return result;
    }

    result.values.reserve(std::min<std::uint64_t>(maximum_index_size, targets.size() * 2U));
    for (std::uint64_t offset = 0; offset < maximum_index_size; ++offset) {
        if (cancellation.is_cancelled()) {
            return {};
        }
        const auto raw = context.image().read_byte(index_address + offset);
        if (!raw || static_cast<std::size_t>(*raw) >= targets.size()) {
            break;
        }
        result.values.push_back(*raw);
    }
    if (!CreateAddressTablesAnalyzer::is_valid_secondary_index(result.values, targets.size())) {
        return {};
    }
    result.address = index_address;
    return result;
}

} // namespace

std::uint32_t CreateAddressTablesAnalyzer::minimum_entries_for(std::uint64_t mapped_bytes, std::uint32_t pointer_size) {
    if (pointer_size == 0U || pointer_size > 8U) {
        return 2U;
    }
    const double byte_count = static_cast<double>(mapped_bytes);
    const double address_space_size = std::ldexp(1.0, static_cast<int>(pointer_size * 8U));
    if (byte_count >= address_space_size) {
        return std::numeric_limits<std::uint32_t>::max();
    }
    if (byte_count <= 0.0) {
        return 2U;
    }
    const double pointer_density = byte_count / address_space_size;
    const double required_run = std::ceil(std::log(1.0e-9) / std::log(pointer_density));
    if (!std::isfinite(required_run) ||
        required_run >= static_cast<double>(std::numeric_limits<std::uint32_t>::max())) {
        return std::numeric_limits<std::uint32_t>::max();
    }
    return std::max(2U, static_cast<std::uint32_t>(required_run));
}

std::optional<Address> CreateAddressTablesAnalyzer::resolve_pointer_target(const pe::LoadedPeImage& image,
                                                                           std::uint64_t value,
                                                                           std::uint32_t pointer_size,
                                                                           std::uint32_t pointer_shift) {
    // AddressTable constructs an address in the program's default address space;
    // interpreting a small value as an RVA would accept a form Ghidra rejects.
    // Ghidra reads 32-bit pointer cells as unsigned values before applying Java's masked shift count.
    if (pointer_size == 4U) {
        value = static_cast<std::uint32_t>(value);
        value = static_cast<std::uint32_t>(value << (pointer_shift & 31U));
    }
    if (image.find_memory_region(value)) {
        return value;
    }
    return std::nullopt;
}

bool CreateAddressTablesAnalyzer::is_valid_secondary_index(std::span<const std::uint8_t> values,
                                                           std::size_t entry_count) {
    if (entry_count == 0U || entry_count >= 128U || values.size() < entry_count) {
        return false;
    }
    const auto zero_count = static_cast<std::size_t>(std::count(values.begin(), values.end(), std::uint8_t{0}));
    return zero_count < values.size() && zero_count < 100U &&
           std::all_of(values.begin(), values.end(), [&](std::uint8_t value) { return value < entry_count; });
}

std::optional<std::size_t>
CreateAddressTablesAnalyzer::first_possible_unicode_string_entry(std::span<const std::uint8_t> memory_bytes,
                                                                 std::size_t table_body_size, std::size_t entry_count,
                                                                 std::uint32_t pointer_size) {
    if (entry_count == 0U || pointer_size < 4U || table_body_size == 0U || memory_bytes.empty()) {
        return std::nullopt;
    }
    const std::size_t scan_size = std::min(table_body_size, memory_bytes.size());
    const std::size_t maximum_characters = table_body_size / 2U;
    std::vector<std::pair<std::size_t, std::size_t>> string_ranges;
    for (std::size_t start = 0U; start + 1U < scan_size;) {
        std::size_t characters = 0U;
        for (; characters < maximum_characters; ++characters) {
            const std::size_t byte_offset = start + characters * 2U;
            if (byte_offset + 1U >= memory_bytes.size()) {
                break;
            }
            const auto character = static_cast<std::uint16_t>(memory_bytes[byte_offset]) |
                                   static_cast<std::uint16_t>(memory_bytes[byte_offset + 1U] << 8U);
            if (character == 0U) {
                ++characters;
                break;
            }
            if (character != 0x09U && character != 0x0aU && character != 0x0dU &&
                (character < 0x20U || character >= 0x7fU)) {
                break;
            }
        }
        if (characters > 4U) {
            // AddressTableAnalyzer.findPossibleStrings includes one byte beyond its computed UTF-16 span.
            const std::size_t inclusive_length = std::min(memory_bytes.size() - start, characters * 2U + 1U);
            string_ranges.emplace_back(start, start + inclusive_length - 1U);
            // The Java address iterator resumes at start + numBytes, so keep that endpoint eligible.
            start += characters * 2U;
            continue;
        }
        ++start;
    }

    const auto overlaps = [&string_ranges](std::size_t offset) {
        return std::any_of(string_ranges.begin(), string_ranges.end(),
                           [offset](const auto& range) { return offset >= range.first && offset <= range.second; });
    };
    for (std::size_t index = 0U; index < entry_count; ++index) {
        if (index > std::numeric_limits<std::size_t>::max() / pointer_size) {
            return std::nullopt;
        }
        const std::size_t entry_start = index * pointer_size;
        if (entry_start >= table_body_size) {
            return std::nullopt;
        }
        // checkTable() uses the first and fourth bytes of each four-byte address cell as string sentinels.
        if (overlaps(entry_start) || (entry_start <= table_body_size - 1U && 3U <= table_body_size - 1U - entry_start &&
                                      overlaps(entry_start + 3U))) {
            return index;
        }
    }
    return std::nullopt;
}

/// Returns the Create Address Tables priority and memory/data-event contract.
AnalyzerDescriptor CreateAddressTablesAnalyzer::descriptor() const {
    return {"Create Address Tables", 899, {EventKind::memory_added, EventKind::data_added, EventKind::code_added}, {}};
}

/// Finds pointer runs, records tables, adds bookmarks/labels, and disassembles all-code tables.
/// @param context Analysis state containing mapped PE memory and listing mutations.
/// @param events Memory/code/data changes whose affected addresses bound this analyzer invocation; an empty span
/// requests a complete scan for direct analyzer callers.
/// @param cancellation Token used to stop memory traversal and table materialization promptly.
void CreateAddressTablesAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                          CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    // Relevant methods: canAnalyze(), added(), processAddressTable(), getEntry(), makeTable(), and
    // getFunctionEntries(). The 32-bit data-organization pointer shift is supplied through AnalysisOptions.
    telemetry::Span span{"analyzer.create_address_tables", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().create_address_tables);
    span.attribute("recode.analyzer.machine", pe::machine_name(context.image().coff_header().machine));
    span.attribute("recode.analyzer.event_count", static_cast<std::int64_t>(events.size()));
    if (!context.options().create_address_tables) {
        span.result("disabled");
        telemetry::log(telemetry::Severity::debug, "analyzer", "Address table discovery is disabled",
                       std::array{telemetry::Field{"recode.analyzer.result", std::string{"disabled"}}});
        return;
    }
    // Ghidra's late CTA mutations re-enter earlier analyzers such as Reference and Data Reference. Keep that
    // callback behavior explicit for table, data, reference, and instruction events emitted by this pass.
    AnalysisContext::ScopedEventPriorityFloor reanalysis_priority{context, 0};
    const std::uint32_t pointer_size = context.image().optional_header().pe32_plus ? 8U : 4U;
    auto snapshot_state = std::static_pointer_cast<CreateAddressTablesSnapshotState>(reusable_snapshot_state_);
    if (!snapshot_state || snapshot_state->context_identity != &context ||
        snapshot_state->image_identity != &context.image()) {
        // Analyzer instances may outlive an individual request, so cached indexes are tied to both context and image.
        snapshot_state = std::make_shared<CreateAddressTablesSnapshotState>();
        snapshot_state->context_identity = &context;
        snapshot_state->image_identity = &context.image();
        reusable_snapshot_state_ = snapshot_state;
    }
    if (!snapshot_state->relocation_index_ready) {
        for (const auto& block : context.image().relocations()) {
            for (const auto& relocation : block.entries) {
                snapshot_state->relocation_backed = true;
                snapshot_state->relocation_addresses.push_back(relocation.target_va);
            }
        }
        std::sort(snapshot_state->relocation_addresses.begin(), snapshot_state->relocation_addresses.end());
        snapshot_state->relocation_addresses.erase(
            std::unique(snapshot_state->relocation_addresses.begin(), snapshot_state->relocation_addresses.end()),
            snapshot_state->relocation_addresses.end());
        snapshot_state->relocation_index_ready = true;
    }
    const auto& relocation_addresses = snapshot_state->relocation_addresses;
    const bool relocation_backed = snapshot_state->relocation_backed;
    // Ghidra rejects every unrelocated pointer cell when a nonempty relocation table is present, so those cells
    // cannot begin an accepted table either. Restricting starts to this sorted index preserves the acceptance rule.
    const bool relocation_indexed_scan = context.options().address_table_relocation_guide && relocation_backed;
    const std::uint32_t table_alignment = std::max<std::uint32_t>(1U, context.options().address_table_alignment);
    span.attribute("recode.analyzer.pointer_width_bytes", static_cast<std::int64_t>(pointer_size));
    span.attribute("recode.analyzer.table_alignment", static_cast<std::int64_t>(table_alignment));
    span.attribute("recode.analyzer.pointer_alignment",
                   static_cast<std::int64_t>(context.options().address_table_pointer_alignment));
    span.attribute("recode.analyzer.maximum_target_distance",
                   static_cast<std::int64_t>(context.options().address_table_maximum_distance));
    span.attribute("recode.analyzer.relocation_evidence_present", relocation_backed);
    span.attribute("recode.analyzer.relocation_indexed_scan", relocation_indexed_scan);
    span.attribute("recode.analyzer.relocation_cell_count", static_cast<std::int64_t>(relocation_addresses.size()));
    std::uint64_t mapped_bytes = 0U;
    for (const auto& region : context.image().memory_regions()) {
        if (region.size > std::numeric_limits<std::uint64_t>::max() - mapped_bytes) {
            mapped_bytes = std::numeric_limits<std::uint64_t>::max();
            break;
        }
        mapped_bytes += region.size;
    }
    const std::uint32_t configured_minimum = context.options().address_table_minimum_entries;
    const std::uint32_t minimum_entries =
        configured_minimum == 0U ? minimum_entries_for(mapped_bytes, pointer_size) : configured_minimum;
    span.attribute("recode.analyzer.mapped_bytes", static_cast<std::int64_t>(mapped_bytes));
    span.attribute("recode.analyzer.configured_minimum_entries", static_cast<std::int64_t>(configured_minimum));
    span.attribute("recode.analyzer.effective_minimum_entries", static_cast<std::int64_t>(minimum_entries));
    // The scheduler supplies discrete changed addresses, so determine whether any table start is even eligible
    // before building indexes over every reference and listing item in a large program.
    std::set<std::pair<Address, Address>> scan_ranges;
    if (events.empty()) {
        for (const auto& region : context.image().memory_regions()) {
            if (region.size >= pointer_size) {
                scan_ranges.emplace(region.start, region.start + region.size - pointer_size);
            }
        }
    } else {
        for (const auto& event : events) {
            if (event.kind != EventKind::memory_added && event.kind != EventKind::data_added &&
                event.kind != EventKind::code_added) {
                continue;
            }
            if (event.kind == EventKind::memory_added && !event.memory_ranges.empty()) {
                // The manager coalesces adjacent PE sections into AddressSet ranges. Their range start may belong
                // only to the first section, so resolving just event.addresses would silently omit every later
                // memory region in that coalesced interval. AddressTableAnalyzer receives the whole changed set;
                // intersect each supplied range with every initialized PE region to preserve that coverage.
                for (const AddressRange& memory_range : event.memory_ranges) {
                    for (const auto& region : context.image().memory_regions()) {
                        if (!region.initialized || region.size < pointer_size) {
                            continue;
                        }
                        const Address region_last_start = region.start + region.size - pointer_size;
                        if (memory_range.end < region.start || memory_range.start > region_last_start) {
                            continue;
                        }
                        scan_ranges.emplace(std::max(memory_range.start, region.start),
                                            std::min(memory_range.end, region_last_start));
                    }
                }
            }
            for (const Address address : event.addresses) {
                const bool covered_by_bulk_memory_range =
                    event.kind == EventKind::memory_added &&
                    std::ranges::any_of(event.memory_ranges, [address](const AddressRange& range) {
                        return address >= range.start && address <= range.end;
                    });
                if (covered_by_bulk_memory_range) {
                    continue;
                }
                const auto region = context.image().find_memory_region(address);
                if (!region || !region->initialized || region->size < pointer_size ||
                    address - region->start > region->size - pointer_size) {
                    continue;
                }
                const Address region_end = region->start + region->size - pointer_size;
                const bool complete_block = event.kind == EventKind::memory_added && address == region->start;
                scan_ranges.emplace(address, complete_block ? region_end : address);
            }
        }
    }
    span.attribute("recode.analyzer.scan_range_count", static_cast<std::int64_t>(scan_ranges.size()));
    std::uint64_t scanned_address_count = 0U;
    for (const auto& [range_start, range_end] : scan_ranges) {
        const std::uint64_t range_size = range_end - range_start + 1U;
        scanned_address_count = range_size > std::numeric_limits<std::uint64_t>::max() - scanned_address_count
                                    ? std::numeric_limits<std::uint64_t>::max()
                                    : scanned_address_count + range_size;
    }
    span.attribute("recode.analyzer.scan_address_count", static_cast<std::int64_t>(scanned_address_count));
    std::uint64_t candidate_start_count = scanned_address_count;
    if (relocation_indexed_scan) {
        candidate_start_count = 0U;
        for (const auto& [range_start, range_end] : scan_ranges) {
            const auto first = std::lower_bound(relocation_addresses.begin(), relocation_addresses.end(), range_start);
            const auto last = std::upper_bound(first, relocation_addresses.end(), range_end);
            const auto range_count = static_cast<std::uint64_t>(last - first);
            candidate_start_count = range_count > std::numeric_limits<std::uint64_t>::max() - candidate_start_count
                                        ? std::numeric_limits<std::uint64_t>::max()
                                        : candidate_start_count + range_count;
        }
    }
    span.attribute("recode.analyzer.candidate_start_count", static_cast<std::int64_t>(candidate_start_count));
    const auto reference_refresh_started = std::chrono::steady_clock::now();
    std::size_t reference_entries_processed{};
    const auto refresh_reference_index = [&] {
        // References are append-only for target/class identity; access refinements do not affect CTA boundaries.
        const auto& references = context.references();
        auto& incoming_references = snapshot_state->incoming_references;
        bool destinations_changed = false;
        while (snapshot_state->indexed_reference_count < references.size()) {
            const auto& reference = references[snapshot_state->indexed_reference_count];
            if (incoming_references.destinations.insert(reference.target).second) {
                if (snapshot_state->initial_reference_index_ready) {
                    incoming_references.incremental_sorted_destinations.insert(reference.target);
                } else {
                    incoming_references.sorted_destinations.push_back(reference.target);
                }
                destinations_changed = true;
            }
            if (reference.kind == ReferenceKind::fallthrough) {
                incoming_references.fallthrough_destinations.insert(reference.target);
            } else if (reference.kind == ReferenceKind::data || reference.kind == ReferenceKind::conditional_jump ||
                       reference.kind == ReferenceKind::unconditional_jump ||
                       reference.flow_original_kind == ReferenceKind::conditional_jump ||
                       reference.flow_original_kind == ReferenceKind::unconditional_jump) {
                // Flow overrides preserve the original jump kind, so the cached shared-target class remains valid.
                incoming_references.shared_function_destinations.insert(reference.target);
            }
            ++snapshot_state->indexed_reference_count;
            ++reference_entries_processed;
        }
        if (destinations_changed && !snapshot_state->initial_reference_index_ready) {
            std::sort(incoming_references.sorted_destinations.begin(), incoming_references.sorted_destinations.end());
            incoming_references.sorted_destinations.erase(
                std::unique(incoming_references.sorted_destinations.begin(),
                            incoming_references.sorted_destinations.end()),
                incoming_references.sorted_destinations.end());
        }
    };
    const auto clear_snapshot_indexes = [&] {
        snapshot_state->incoming_references = {};
        snapshot_state->indexed_reference_count = 0U;
        snapshot_state->initial_reference_index_ready = false;
        snapshot_state->listing_conflicts = ListingConflictIndex{};
        snapshot_state->existing_address_table_bookmarks.clear();
        snapshot_state->snapshot_indexes_ready = false;
    };
    const bool requires_full_snapshot_reset =
        events.empty() || std::ranges::any_of(events, [](const AnalysisEvent& event) {
            return event.removed || event.kind == EventKind::memory_added;
        });
    if (snapshot_state->snapshot_indexes_ready && requires_full_snapshot_reset) {
        // Direct full scans and memory/removal events may follow arbitrary Listing edits, so discard every cached fact.
        clear_snapshot_indexes();
    }
    std::size_t incremental_instruction_ranges{};
    bool snapshot_cache_reused = snapshot_state->snapshot_indexes_ready;
    if (snapshot_cache_reused) {
        refresh_reference_index();
        // Data and table ownership can be replaced by later analyzers; refresh these smaller mutable collections while
        // keeping the million-entry instruction snapshot and reference ordering intact.
        snapshot_state->listing_conflicts.rebuild_data(context);
        snapshot_state->listing_conflicts.rebuild_address_tables(context);
        for (const auto& event : events) {
            if (event.kind != EventKind::code_added || event.removed) {
                continue;
            }
            for (const Address address : event.addresses) {
                const auto instruction = context.instructions().find(address);
                if (instruction != context.instructions().end() &&
                    snapshot_state->listing_conflicts.add_instruction(
                        address, instruction->second.instruction.length)) {
                    ++incremental_instruction_ranges;
                }
            }
        }
        auto& bookmarks = snapshot_state->existing_address_table_bookmarks;
        bookmarks.clear();
        bookmarks.reserve(context.bookmarks().size());
        for (const auto& bookmark : context.bookmarks()) {
            if (bookmark.category == "Address Table") {
                bookmarks.insert(bookmark.address);
            }
        }
    }
    if (scan_ranges.empty() || (relocation_indexed_scan && candidate_start_count == 0U)) {
        // No candidate means the first CTA callback need not allocate whole-program indexes; an existing cache is still
        // synchronized above so the next event-scoped callback sees the current references and Listing ownership.
        span.attribute("recode.analyzer.reference_index_skipped", !snapshot_state->snapshot_indexes_ready);
        span.attribute("recode.analyzer.listing_index_skipped", !snapshot_state->snapshot_indexes_ready);
        span.attribute("recode.analyzer.snapshot_index_cache_reused", snapshot_cache_reused);
        span.attribute("recode.analyzer.reference_index_entries_processed",
                       static_cast<std::int64_t>(reference_entries_processed));
        span.attribute("recode.analyzer.incremental_instruction_range_count",
                       static_cast<std::int64_t>(incremental_instruction_ranges));
        span.attribute("recode.analyzer.index_prepare_elapsed_milliseconds",
                       static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                     std::chrono::steady_clock::now() - reference_refresh_started)
                                                     .count()));
        span.attribute("recode.analyzer.scanned_cells", static_cast<std::int64_t>(0));
        span.attribute("recode.analyzer.accepted_tables", static_cast<std::int64_t>(0));
        span.attribute("recode.analyzer.skip_reason", std::string{"no_candidate_start_in_changed_ranges"});
        span.result("no_match");
        telemetry::log(telemetry::Severity::debug, "analyzer",
                       "Address table scan skipped before candidate validation",
                       std::array{telemetry::Field{"recode.analyzer.result", std::string{"no_match"}},
                                  telemetry::Field{"recode.analyzer.candidate_source",
                                                   std::string{relocation_indexed_scan ? "relocation_index"
                                                                                       : "address_scan"}},
                                  telemetry::Field{"recode.analyzer.scan_address_count",
                                                   static_cast<std::int64_t>(scanned_address_count)},
                                  telemetry::Field{"recode.analyzer.candidate_start_count",
                                                   static_cast<std::int64_t>(candidate_start_count)},
                                  telemetry::Field{"recode.analyzer.snapshot_index_cache_reused",
                                                   snapshot_cache_reused},
                                  telemetry::Field{"recode.analyzer.relocation_cell_count",
                                                   static_cast<std::int64_t>(relocation_addresses.size())}});
        return;
    }
    const auto requested_index_workers = std::clamp<std::size_t>(context.options().address_table_index_workers, 1U, 2U);
    const auto available_index_workers = std::max(1U, std::thread::hardware_concurrency());
    const auto effective_index_workers = std::min<std::size_t>(requested_index_workers, available_index_workers);
    bool parallel_index_build = !snapshot_state->snapshot_indexes_ready && effective_index_workers > 1U;
    span.attribute("recode.analyzer.snapshot_index_worker_count",
                   static_cast<std::int64_t>(parallel_index_build ? 2U : 1U));
    if (!snapshot_state->snapshot_indexes_ready) {
        std::exception_ptr reference_index_error;
        std::thread reference_index_worker;
        if (parallel_index_build) {
            try {
                // Only immutable context reads happen here; reference and Listing indexes remain worker-owned until the
                // snapshot barrier, while all candidate commits stay ordered on this analyzer thread.
                reference_index_worker = std::thread([&] {
                    try {
                        refresh_reference_index();
                    } catch (...) {
                        reference_index_error = std::current_exception();
                    }
                });
            } catch (const std::system_error&) {
                // Resource pressure must not turn an optional speedup into an analysis failure.
                parallel_index_build = false;
                span.attribute("recode.analyzer.snapshot_index_worker_fallback", true);
                telemetry::log(telemetry::Severity::warning, "analyzer",
                               "Address table index worker could not start; using serial snapshot construction",
                               std::array{telemetry::Field{"recode.analyzer.result", std::string{"serial_fallback"}}});
            }
        }
        // Build the immutable instruction snapshot once; later code additions use the sparse byte index.
        if (reference_index_worker.joinable()) {
            std::exception_ptr listing_index_error;
            try {
                snapshot_state->listing_conflicts.rebuild(context);
            } catch (...) {
                listing_index_error = std::current_exception();
            }
            reference_index_worker.join();
            if (reference_index_error) {
                std::rethrow_exception(reference_index_error);
            }
            if (listing_index_error) {
                std::rethrow_exception(listing_index_error);
            }
        } else {
            refresh_reference_index();
            snapshot_state->listing_conflicts.rebuild(context);
        }
        auto& indexed_references = snapshot_state->incoming_references;
        std::size_t relocation_reference_destinations{};
        for (const auto& block : context.image().relocations()) {
            for (const auto& relocation : block.entries) {
                // The PE loader creates default DATA references for full-width DIR64/HIGHLOW relocations before
                // analyzers run. Native Reference materializes some of these later, so include their immutable
                // destinations in CTA's boundary view even when the source data is not yet typed in the Listing.
                const std::uint32_t cell_size = relocation.type == 10U ? 8U : relocation.type == 3U ? 4U : 0U;
                if (cell_size == 0U || cell_size > pointer_size || !relocation.target_file_offset) {
                    continue;
                }
                const auto raw = read_pointer(context, relocation.target_va, cell_size);
                if (!raw) {
                    continue;
                }
                const auto target = CreateAddressTablesAnalyzer::resolve_pointer_target(
                    context.image(), *raw, cell_size, context.options().address_table_pointer_shift);
                if (!target) {
                    continue;
                }
                indexed_references.sorted_destinations.push_back(*target);
                const auto* function = context.function_containing(*target);
                if (function != nullptr && function->entry != *target) {
                    // Relocation-generated pointers are data references; Ghidra allows them to mark shared routines.
                    indexed_references.shared_function_destinations.insert(*target);
                }
                ++relocation_reference_destinations;
            }
        }
        std::sort(indexed_references.sorted_destinations.begin(), indexed_references.sorted_destinations.end());
        indexed_references.sorted_destinations.erase(
            std::unique(indexed_references.sorted_destinations.begin(), indexed_references.sorted_destinations.end()),
            indexed_references.sorted_destinations.end());
        span.attribute("recode.analyzer.relocation_reference_destination_count",
                       static_cast<std::int64_t>(relocation_reference_destinations));
        snapshot_state->initial_reference_index_ready = true;
        snapshot_state->snapshot_indexes_ready = true;
        snapshot_state->existing_address_table_bookmarks.reserve(context.bookmarks().size());
        for (const auto& bookmark : context.bookmarks()) {
            if (bookmark.category == "Address Table") {
                snapshot_state->existing_address_table_bookmarks.insert(bookmark.address);
            }
        }
    }
    // References and instructions are now run-scoped; mutable data/table ranges were refreshed for this callback.
    auto& incoming_references = snapshot_state->incoming_references;
    auto& listing_conflicts = snapshot_state->listing_conflicts;
    auto& existing_address_table_bookmarks = snapshot_state->existing_address_table_bookmarks;
    const auto index_prepare_elapsed_milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                        std::chrono::steady_clock::now() - reference_refresh_started)
                                                        .count();
    snapshot_cache_reused = snapshot_cache_reused && snapshot_state->snapshot_indexes_ready;
    span.attribute("recode.analyzer.snapshot_index_cache_reused", snapshot_cache_reused);
    span.attribute("recode.analyzer.snapshot_index_parallel", parallel_index_build);
    span.attribute("recode.analyzer.reference_index_entries_processed",
                   static_cast<std::int64_t>(reference_entries_processed));
    span.attribute("recode.analyzer.incremental_instruction_range_count",
                   static_cast<std::int64_t>(incremental_instruction_ranges));
    span.attribute("recode.analyzer.index_prepare_elapsed_milliseconds",
                   static_cast<std::int64_t>(index_prepare_elapsed_milliseconds));
    // Flow disassembly can introduce code ranges while the byte-address scan is active; recording them at insertion
    // time keeps later candidates exact without repeating the full instruction-map traversal for every table.
    const DisassemblyFlowInstructionHandler index_disassembled_instruction =
        [&](Address address, std::uint32_t length) {
            if (!listing_conflicts.add_instruction(address, length)) {
                throw std::logic_error("A decoded instruction range could not be added to the address-table index.");
            }
            const auto decoded = context.instructions().find(address);
            if (decoded == context.instructions().end() || decoded->second.instruction.mnemonic == "LEA") {
                // LEA computes an address but Ghidra does not publish a reference for its x86 address operand.
                return;
            }
            for (const auto& operand : decoded->second.instruction.operands) {
                if (operand.kind != sleigh_runtime::OperandKind::memory &&
                    operand.kind != sleigh_runtime::OperandKind::address) {
                    continue;
                }
                const auto target = disassembled_reference_target(context, operand);
                if (target && incoming_references.destinations.insert(*target).second) {
                    // Ghidra's disassembler adds explicit operand references as code is defined; retain the same
                    // same-pass boundary even though native Reference publishes the Reference entity later.
                    incoming_references.incremental_sorted_destinations.insert(*target);
                }
            }
        };
    span.attribute("recode.analyzer.unique_reference_destination_count",
                   static_cast<std::int64_t>(incoming_references.sorted_destinations.size() +
                                             incoming_references.incremental_sorted_destinations.size()));
    const auto scan_started_at = std::chrono::steady_clock::now();
    auto next_progress_log_at = scan_started_at + std::chrono::seconds{30};
    std::size_t progress_checkpoint_count = 0U;
    const std::string candidate_source = relocation_indexed_scan ? "relocation_index" : "address_scan";
    telemetry::log(telemetry::Severity::info, "analyzer", "Address table scan started",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{"scanning"}},
                              telemetry::Field{"recode.analyzer.candidate_source", candidate_source},
                              telemetry::Field{"recode.analyzer.scan_address_count",
                                               static_cast<std::int64_t>(scanned_address_count)},
                              telemetry::Field{"recode.analyzer.candidate_start_count",
                                               static_cast<std::int64_t>(candidate_start_count)},
                              telemetry::Field{"recode.analyzer.relocation_cell_count",
                                               static_cast<std::int64_t>(relocation_addresses.size())},
                              telemetry::Field{"recode.analyzer.snapshot_index_worker_count",
                                               static_cast<std::int64_t>(parallel_index_build ? 2U : 1U)},
                              telemetry::Field{"recode.analyzer.snapshot_index_cache_reused", snapshot_cache_reused},
                              telemetry::Field{"recode.analyzer.index_prepare_elapsed_milliseconds",
                                               static_cast<std::int64_t>(index_prepare_elapsed_milliseconds)},
                              telemetry::Field{"recode.analyzer.reference_index_entries_processed",
                                               static_cast<std::int64_t>(reference_entries_processed)},
                              telemetry::Field{"recode.analyzer.incremental_instruction_range_count",
                                               static_cast<std::int64_t>(incremental_instruction_ranges)},
                              telemetry::Field{"recode.analyzer.reference_destination_count",
                                               static_cast<std::int64_t>(incoming_references.sorted_destinations.size() +
                                                                         incoming_references.incremental_sorted_destinations.size())}});
    std::size_t scanned_cells = 0;
    std::size_t unaligned_cells = 0;
    std::size_t main_listing_conflicts = 0;
    std::size_t existing_tables = 0;
    std::size_t short_runs = 0;
    std::size_t accepted_tables = 0;
    std::size_t duplicate_tables = 0;
    std::size_t target_entries = 0;
    std::size_t disassembly_attempts = 0;
    std::size_t disassembly_successes = 0;
    TableScanCounters table_counters;
    // Emit bounded checkpoints from the nested candidate and pointer loops so a watchdog cancellation still leaves
    // evidence about throughput in Loki before the analyzer span can be forcefully terminated.
    const auto report_scan_progress = [&] {
        const auto now = std::chrono::steady_clock::now();
        if (now < next_progress_log_at) {
            return;
        }
        ++progress_checkpoint_count;
        next_progress_log_at = now + std::chrono::seconds{30};
        const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now - scan_started_at).count();
        telemetry::log(telemetry::Severity::info, "analyzer", "Address table scan progress",
                       std::array{telemetry::Field{"recode.analyzer.result", std::string{"in_progress"}},
                                  telemetry::Field{"recode.analyzer.candidate_source", candidate_source},
                                  telemetry::Field{"recode.analyzer.elapsed_milliseconds",
                                                   static_cast<std::int64_t>(elapsed_ms)},
                                  telemetry::Field{"recode.analyzer.scanned_cells",
                                                   static_cast<std::int64_t>(scanned_cells)},
                                  telemetry::Field{"recode.analyzer.candidate_start_count",
                                                   static_cast<std::int64_t>(candidate_start_count)},
                                  telemetry::Field{"recode.analyzer.validated_targets",
                                                   static_cast<std::int64_t>(table_counters.accepted_targets)},
                                  telemetry::Field{"recode.analyzer.accepted_tables",
                                                   static_cast<std::int64_t>(accepted_tables)},
                                  telemetry::Field{"recode.analyzer.reference_boundary_queries",
                                                   static_cast<std::int64_t>(
                                                       table_counters.reference_boundary_queries)}});
    };
    for (const auto& region : context.image().memory_regions()) {

        if (cancellation.is_cancelled()) {
            break;
        }
        if (!region.initialized || (!region.readable && !region.writable && !region.executable) ||
            region.size < pointer_size) {
            continue;
        }
        for (const auto& [scan_start, scan_end] : scan_ranges) {
            if (scan_start < region.start || scan_start - region.start >= region.size || scan_end < scan_start ||
                scan_end - region.start > region.size - pointer_size) {
                continue;
            }
            for (Address start = scan_start; start <= scan_end; ++start) {
                if (cancellation.is_cancelled()) {
                    break;
                }
                if (relocation_indexed_scan) {
                    // The Java relocation guard makes unindexed starts provably ineligible. A binary lower bound
                    // avoids testing every byte in a large mapped block while retaining changed-range scoping.
                    const auto candidate = std::lower_bound(relocation_addresses.begin(), relocation_addresses.end(), start);
                    if (candidate == relocation_addresses.end() || *candidate > scan_end) {
                        break;
                    }
                    start = *candidate;
                }
                ++scanned_cells;
                if ((scanned_cells & 0xFFFU) == 0U) {
                    report_scan_progress();
                }
                if (start % table_alignment != 0U) {
                    ++unaligned_cells;
                    continue;
                }
                if (listing_conflicts.conflicts_with_listing(start, true)) {
                    ++main_listing_conflicts;
                    continue;
                }
                // The Ghidra analysis bookmark also acts as a durable duplicate-detection marker after reload.
                if (listing_conflicts.contains_address_table(start) || existing_address_table_bookmarks.contains(start)) {
                    ++existing_tables;
                    continue;
                }
                auto targets = read_table(context, start, region, pointer_size, context.options(), relocation_backed,
                                          relocation_addresses, incoming_references, listing_conflicts, cancellation,
                                          &table_counters, report_scan_progress);
                if (targets.size() < minimum_entries) {
                    ++short_runs;
                    continue;
                }
                auto secondary_index =
                    read_secondary_index(context, start, region, pointer_size, targets, cancellation);
                if (cancellation.is_cancelled()) {
                    break;
                }
                const auto primary_size = static_cast<std::uint64_t>(targets.size()) * pointer_size;
                const auto candidate_size = primary_size + secondary_index.values.size();
                const auto read_ahead_size = candidate_size <= std::numeric_limits<std::uint64_t>::max() / 2U
                                                 ? candidate_size * 2U
                                                 : std::numeric_limits<std::uint64_t>::max();
                const auto region_remaining = region.size - (start - region.start);
                const auto available_size = std::min(read_ahead_size, region_remaining);
                if (const auto table_bytes = context.image().read_memory(start, available_size)) {
                    const auto unicode_entry = first_possible_unicode_string_entry(
                        *table_bytes, static_cast<std::size_t>(candidate_size), targets.size(), pointer_size);

                    if (unicode_entry) {
                        targets.resize(*unicode_entry);
                        secondary_index = {};
                        if (targets.size() < minimum_entries) {
                            continue;
                        }
                    }
                }
                const std::size_t secondary_index_size = secondary_index.values.size();
                AddressTableRecord table{start, pointer_size, targets, false, relocation_backed, false};
                table.secondary_index_address = secondary_index.address;
                table.secondary_index_values = std::move(secondary_index.values);
                if (!context.add_address_table(std::move(table))) {

                    ++duplicate_tables;
                    continue;
                }

                ++accepted_tables;
                // AddressTable materialization changes only data bytes. The added primary range is pointer data,
                // which preserves the pointer-tolerant conflict result while making new data coverage visible to
                // code-target checks.
                if (!listing_conflicts.add_pointer_data(start, primary_size, pointer_size)) {
                    throw std::logic_error("An accepted address-table range could not be added to the listing index.");
                }
                const auto indexed_table_size = primary_size + secondary_index_size;
                if (!listing_conflicts.add_address_table(start, indexed_table_size)) {
                    throw std::logic_error("An accepted address-table body could not be added to the ownership index.");
                }
                // Ghidra's ReferenceManager sees each pointer edge as soon as makeTable commits it. Refresh here so a
                // later candidate in this same pass stops at a cell targeted by the table just materialized.
                refresh_reference_index();
                target_entries += targets.size();
                if (context.options().address_table_create_bookmarks && context.options().create_analysis_bookmarks) {
                    if (context.add_bookmark(Bookmark{
                            start, "Address Table", "Address table[" + std::to_string(targets.size()) + "] created"})) {
                        existing_address_table_bookmarks.insert(start);
                    }
                }
                if (context.options().address_table_auto_label) {
                    const std::string prefix = "AddrTable" + address_suffix(start);
                    // Ghidra only creates a table/index label when no real name exists, or refreshes its own generated
                    // prefix; keeping that rule here prevents analysis labels from taking over meaningful names.
                    const auto add_table_label = [&](Address address, std::string name, std::string kind,
                                                     std::string_view replaceable_prefix) {
                        const auto primary = std::find_if(
                            context.symbols().begin(), context.symbols().end(),
                            [&](const SymbolRecord& symbol) { return symbol.address == address && symbol.primary; });
                        const bool no_primary = primary == context.symbols().end();
                        const bool default_primary = !no_primary && primary->source == SymbolSource::default_source;
                        const bool replace_table_label = !no_primary && primary->source == SymbolSource::analysis &&
                                                         primary->demangled_name.starts_with(replaceable_prefix);
                        if (no_primary || default_primary || replace_table_label) {
                            static_cast<void>(context.add_symbol(SymbolRecord{address,
                                                                              {},
                                                                              std::move(name),
                                                                              {},
                                                                              std::move(kind),
                                                                              false,
                                                                              true,
                                                                              SymbolSource::analysis}));
                        }
                    };
                    add_table_label(start, prefix, "address_table", "AddrTable");
                    if (secondary_index.address) {
                        add_table_label(*secondary_index.address,
                                        "IndexToAddrTable" + address_suffix(*secondary_index.address),
                                        "address_table_index", "Index");
                    }
                    // AddressTable.setLabels() deliberately leaves element labels disabled in the original port.
                }
                const bool all_code = std::all_of(targets.begin(), targets.end(), [&](Address target) {
                    return is_valid_code_target(context, target, listing_conflicts);
                });
                if (all_code) {
                    for (const Address target : targets) {
                        if (cancellation.is_cancelled()) {
                            break;
                        }
                        if (!context.instructions().contains(target)) {
                            ++disassembly_attempts;
                            // CTA runs late, but Ghidra reprocesses newly decoded Listing code with earlier
                            // reference analyzers. Requeue its code events from the start of the analyzer priority
                            // range instead of inheriting CTA's late callback floor.
                            if (context.disassemble_flow_at_priority(target, 0, &cancellation, {},
                                                                     index_disassembled_instruction) != 0U) {
                                ++disassembly_successes;
                            }
                        }
                    }
                    // Newly decoded instruction bytes were recorded synchronously by the flow observer above.
                    refresh_reference_index();
                }
                if (cancellation.is_cancelled()) {
                    break;
                }
                if (start > std::numeric_limits<Address>::max() - pointer_size) {
                    break;
                }
                const auto consumed_bytes = static_cast<std::uint64_t>(targets.size()) * pointer_size +
                                            (secondary_index.address ? secondary_index_size : 0U);
                if (consumed_bytes == 0U || consumed_bytes - 1U > std::numeric_limits<Address>::max() - start) {
                    break;
                }
                // Ghidra resumes after the whole table and any recognized byte index, not at the next pointer cell.
                start += consumed_bytes - 1U;
            }
        }
    }
    span.attribute("recode.analyzer.scanned_cells", static_cast<std::int64_t>(scanned_cells));
    span.attribute("recode.analyzer.unaligned_cells", static_cast<std::int64_t>(unaligned_cells));
    span.attribute("recode.analyzer.main_listing_conflicts", static_cast<std::int64_t>(main_listing_conflicts));
    span.attribute("recode.analyzer.existing_table_rejections", static_cast<std::int64_t>(existing_tables));
    span.attribute("recode.analyzer.short_runs", static_cast<std::int64_t>(short_runs));
    span.attribute("recode.analyzer.table_cells_considered", static_cast<std::int64_t>(table_counters.cells_considered));
    span.attribute("recode.analyzer.table_listing_conflicts", static_cast<std::int64_t>(table_counters.listing_conflicts));
    span.attribute("recode.analyzer.relocation_rejections",
                   static_cast<std::int64_t>(table_counters.relocation_rejections));
    span.attribute("recode.analyzer.invalid_targets", static_cast<std::int64_t>(table_counters.invalid_targets));
    span.attribute("recode.analyzer.target_collisions", static_cast<std::int64_t>(table_counters.target_collisions));
    span.attribute("recode.analyzer.target_data_offcuts",
                   static_cast<std::int64_t>(table_counters.target_data_offcuts));
    span.attribute("recode.analyzer.referenced_interiors", static_cast<std::int64_t>(table_counters.referenced_interiors));
    span.attribute("recode.analyzer.distance_rejections", static_cast<std::int64_t>(table_counters.distance_rejections));
    span.attribute("recode.analyzer.validated_targets", static_cast<std::int64_t>(table_counters.accepted_targets));
    span.attribute("recode.analyzer.reference_boundary_queries",
                   static_cast<std::int64_t>(table_counters.reference_boundary_queries));
    span.attribute("recode.analyzer.progress_checkpoint_count",
                   static_cast<std::int64_t>(progress_checkpoint_count));
    span.attribute("recode.analyzer.accepted_tables", static_cast<std::int64_t>(accepted_tables));
    span.attribute("recode.analyzer.duplicate_table_attempts", static_cast<std::int64_t>(duplicate_tables));
    span.attribute("recode.analyzer.target_entry_count", static_cast<std::int64_t>(target_entries));
    span.attribute("recode.analyzer.disassembly_attempts", static_cast<std::int64_t>(disassembly_attempts));
    span.attribute("recode.analyzer.disassembly_successes", static_cast<std::int64_t>(disassembly_successes));
    span.attribute("recode.analyzer.candidate_scan_elapsed_milliseconds",
                   static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                 std::chrono::steady_clock::now() - scan_started_at)
                                                 .count()));
    span.attribute("recode.analyzer.cancelled", cancellation.is_cancelled());
    const auto outcome = cancellation.is_cancelled() ? "cancelled" : accepted_tables != 0U ? "tables_added" : "no_match";
    span.result(outcome);
    telemetry::log(accepted_tables != 0U ? telemetry::Severity::info : telemetry::Severity::debug, "analyzer",
                   "Address table discovery completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.candidate_source",
                                               std::string{relocation_indexed_scan ? "relocation_index" : "address_scan"}},
                              telemetry::Field{"recode.analyzer.relocation_cell_count",
                                               static_cast<std::int64_t>(relocation_addresses.size())},
                              telemetry::Field{"recode.analyzer.scanned_cells", static_cast<std::int64_t>(scanned_cells)},
                              telemetry::Field{"recode.analyzer.accepted_tables", static_cast<std::int64_t>(accepted_tables)},
                              telemetry::Field{"recode.analyzer.snapshot_index_cache_reused", snapshot_cache_reused},
                              telemetry::Field{"recode.analyzer.index_prepare_elapsed_milliseconds",
                                               static_cast<std::int64_t>(index_prepare_elapsed_milliseconds)},
                              telemetry::Field{"recode.analyzer.candidate_scan_elapsed_milliseconds",
                                               static_cast<std::int64_t>(
                                                   std::chrono::duration_cast<std::chrono::milliseconds>(
                                                       std::chrono::steady_clock::now() - scan_started_at)
                                                       .count())},
                              telemetry::Field{"recode.analyzer.reference_index_entries_processed",
                                               static_cast<std::int64_t>(reference_entries_processed)},
                              telemetry::Field{"recode.analyzer.incremental_instruction_range_count",
                                               static_cast<std::int64_t>(incremental_instruction_ranges)},
                              telemetry::Field{"recode.analyzer.target_entry_count",
                                               static_cast<std::int64_t>(target_entries)}});
}

/// Releases cached indexes after a complete analysis attempt.
/// @param context Completed context; the cache is destroyed regardless of its current contents.
/// @param cancelled Whether cancellation ended the run; this does not change cache cleanup.
void CreateAddressTablesAnalyzer::analysis_ended(AnalysisContext& context, bool cancelled) {
    static_cast<void>(context);
    static_cast<void>(cancelled);
    reusable_snapshot_state_.reset();
}

/// Invalidates only monotonic indexes that cannot be repaired from a point removal notification.
/// @param context Context that received the removal; unused because every following invocation can rebuild it.
/// @param events Removed event batches that identify whether instructions or mapped memory changed.
/// @param cancellation Cancellation token ignored because invalidation only drops owned cache memory.
void CreateAddressTablesAnalyzer::removed(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                         CancellationToken& cancellation) {
    static_cast<void>(context);
    static_cast<void>(cancellation);
    if (std::ranges::any_of(events, [](const AnalysisEvent& event) {
            return event.kind == EventKind::memory_added || event.kind == EventKind::code_added;
        })) {
        // Data ranges are rebuilt for every scan, but removing code/memory invalidates cached instruction ownership.
        reusable_snapshot_state_.reset();
    }
}

} // namespace recode::analyzer
