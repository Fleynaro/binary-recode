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
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace {

/// Indexes incoming reference classes used by AddressTable candidate validation.
/// AnalysisContext appends references, allowing this index to be extended after target disassembly.
struct IncomingReferenceIndex {
    /// Destinations of all references, used to split runs at referenced interior table cells.
    std::unordered_set<Address> destinations;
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
    /// Runs stopped because an interior pointer cell already had an incoming reference.
    std::size_t referenced_interiors{};
    /// Runs stopped because adjacent targets exceeded the configured maximum distance.
    std::size_t distance_rejections{};
    /// Entries accepted before a stable boundary or rejection ended a run.
    std::size_t accepted_targets{};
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

/// Holds a snapshot of code and data ranges for the analyzer's repeated listing-conflict checks.
struct ListingConflictIndex {
    /// Existing instruction code units, including synthetic overlapping units from adapters and tests.
    ListingRangeIndex instructions;
    /// Existing data units with their undefined and pointer classifications.
    ListingRangeIndex data;

    /// Rebuilds the snapshot after table materialization or destination disassembly changes the listing.
    /// @param context Current analysis state whose listing maps supply the indexed ranges.
    void rebuild(const AnalysisContext& context) {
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

        data.ranges.clear();
        data.ranges.reserve(context.data().size());
        for (const auto& [start, object] : context.data()) {
            const auto length = static_cast<Address>(object.size);
            // AnalysisContext normally validates data bounds; retain an overflow guard for imported snapshots.
            if (length == 0U || length - 1U > std::numeric_limits<Address>::max() - start) {
                continue;
            }
            data.ranges.push_back(
                ListingRange{start, start + length - 1U, is_undefined_data(object), object.type == "pointer"});
        }
        data.finalize();
    }

    /// Reports whether a candidate overlaps code or data that the address-table rules cannot reuse.
    /// @param address Candidate pointer-cell or table-start address.
    /// @param allow_data_pointer Whether existing pointer units are permitted as table cells.
    /// @return True when an instruction or disallowed defined data covers the address.
    [[nodiscard]] bool conflicts_with_listing(Address address, bool allow_data_pointer) const {
        if (instructions.contains_if(address, [](const ListingRange&) { return true; })) {
            return true;
        }
        return data.contains_if(address, [&](const ListingRange& range) {
            return !range.undefined_data && (!allow_data_pointer || !range.pointer_data);
        });
    }

    /// Reports whether any existing instruction code unit contains an address.
    /// @param address Destination address to check against existing instruction bytes.
    /// @return True when an instruction range covers the address.
    [[nodiscard]] bool contains_instruction(Address address) const {
        return instructions.contains_if(address, [](const ListingRange&) { return true; });
    }

    /// Reports whether any existing data unit contains an address, including undefined placeholders.
    /// @param address Destination address to check against existing data bytes.
    /// @return True when a data range covers the address.
    [[nodiscard]] bool contains_data(Address address) const {
        return data.contains_if(address, [](const ListingRange&) { return true; });
    }
};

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

/// Reports whether an address is already owned by a validated table or its retained byte index.
/// @param context Analysis state containing previously accepted address tables.
/// @param address Candidate source address being checked.
/// @return True when the address lies in an existing table's primary entries or secondary index.
[[nodiscard]] bool belongs_to_existing_table(const AnalysisContext& context, Address address) {
    for (const auto& table : context.address_tables()) {
        if (address < table.address || table.entry_size == 0U ||
            table.targets.size() > std::numeric_limits<std::uint64_t>::max() / table.entry_size) {
            continue;
        }
        const auto primary_size = static_cast<std::uint64_t>(table.targets.size()) * table.entry_size;
        const auto total_size = primary_size + table.secondary_index_values.size();
        if (address - table.address < total_size) {
            return true;
        }
    }
    return false;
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

/// Reports whether a relocation exists at a pointer cell.
[[nodiscard]] bool has_relocation_at(const AnalysisContext& context, Address address) {
    for (const auto& block : context.image().relocations()) {
        for (const auto& relocation : block.entries) {
            if (relocation.target_va == address) {
                return true;
            }
        }
    }
    return false;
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
/// @param references Indexed incoming references used for candidate and target validation.
/// @param listing Indexed instruction and data ranges used to reject conflicting candidate cells.
/// @param cancellation Token used to stop long candidate scans promptly.
/// @param counters Optional aggregate counters updated for each inspected pointer cell.
/// @return Absolute mapped targets accepted before the first invalid or referenced interior cell.
[[nodiscard]] std::vector<Address> read_table(const AnalysisContext& context, Address start,
                                              const pe::MemoryRegion& region, std::uint32_t pointer_size,
                                              const AnalysisOptions& options, bool relocation_backed,
                                              const IncomingReferenceIndex& references,
                                              const ListingConflictIndex& listing,
                                              CancellationToken& cancellation, TableScanCounters* counters = nullptr) {
    std::vector<Address> targets;
    Address cursor = start;
    std::optional<Address> previous;
    while (!cancellation.is_cancelled()) {
        if (counters != nullptr) {
            ++counters->cells_considered;
        }
        // Reanalysis events include the pointer data just created by this pass. Treat those
        // bytes as owned table storage instead of rediscovering shifted overlapping runs.
        if (cursor != start && belongs_to_existing_table(context, cursor)) {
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
        if (options.address_table_relocation_guide && relocation_backed && !has_relocation_at(context, cursor)) {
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
        if (!target || *target < options.address_table_minimum_pointer_address ||
            *target % std::max<std::uint32_t>(1U, options.address_table_pointer_alignment) != 0U ||
            has_target_collision(context, *target, options.address_table_allow_offcuts, references)) {
            if (counters != nullptr) {
                if (!target || *target < options.address_table_minimum_pointer_address ||
                    *target % std::max<std::uint32_t>(1U, options.address_table_pointer_alignment) != 0U) {
                    ++counters->invalid_targets;
                } else {
                    ++counters->target_collisions;
                }
            }
            break;
        }
        if (targets.size() > 1U && references.destinations.contains(cursor)) {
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
            for (const auto& reference : context.references()) {
                consider_boundary(reference.target);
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
    const std::uint32_t pointer_size = context.image().optional_header().pe32_plus ? 8U : 4U;
    const bool relocation_backed =
        std::any_of(context.image().relocations().begin(), context.image().relocations().end(),
                    [](const auto& block) { return !block.entries.empty(); });
    const std::uint32_t table_alignment = std::max<std::uint32_t>(1U, context.options().address_table_alignment);
    span.attribute("recode.analyzer.pointer_width_bytes", static_cast<std::int64_t>(pointer_size));
    span.attribute("recode.analyzer.table_alignment", static_cast<std::int64_t>(table_alignment));
    span.attribute("recode.analyzer.pointer_alignment",
                   static_cast<std::int64_t>(context.options().address_table_pointer_alignment));
    span.attribute("recode.analyzer.maximum_target_distance",
                   static_cast<std::int64_t>(context.options().address_table_maximum_distance));
    span.attribute("recode.analyzer.relocation_evidence_present", relocation_backed);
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
    IncomingReferenceIndex incoming_references;
    std::size_t indexed_reference_count = 0U;
    const auto refresh_reference_index = [&] {
        // AnalysisContext appends references as instructions are discovered, so only new targets need indexing.
        const auto& references = context.references();
        while (indexed_reference_count < references.size()) {
            const auto& reference = references[indexed_reference_count];
            incoming_references.destinations.insert(reference.target);
            if (reference.kind == ReferenceKind::fallthrough) {
                incoming_references.fallthrough_destinations.insert(reference.target);
            } else if (reference.kind == ReferenceKind::data || reference.kind == ReferenceKind::conditional_jump ||
                       reference.kind == ReferenceKind::unconditional_jump ||
                       reference.flow_original_kind == ReferenceKind::conditional_jump ||
                       reference.flow_original_kind == ReferenceKind::unconditional_jump) {
                // Flow overrides expose the changed edge kind while preserving its original direct-jump identity.
                incoming_references.shared_function_destinations.insert(reference.target);
            }
            ++indexed_reference_count;
        }
    };
    refresh_reference_index();
    ListingConflictIndex listing_conflicts;
    listing_conflicts.rebuild(context);
    // Ghidra's ByteAnalyzer receives an AddressSet and scans only that set. Scheduler events retain discrete seeds;
    // only a memory-block start represents the full block in this native event model.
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
            for (const Address address : event.addresses) {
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
    std::uint64_t scanned_address_count = 0;
    for (const auto& [range_start, range_end] : scan_ranges) {
        const std::uint64_t range_size = range_end - range_start + 1U;
        scanned_address_count = range_size > std::numeric_limits<std::uint64_t>::max() - scanned_address_count
                                    ? std::numeric_limits<std::uint64_t>::max()
                                    : scanned_address_count + range_size;
    }
    span.attribute("recode.analyzer.scan_address_count", static_cast<std::int64_t>(scanned_address_count));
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
                ++scanned_cells;
                if (start % table_alignment != 0U) {
                    ++unaligned_cells;
                    continue;
                }
                if (listing_conflicts.conflicts_with_listing(start, true)) {
                    ++main_listing_conflicts;
                    continue;
                }
                const bool has_existing_table_bookmark =
                    std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [&](const Bookmark& bookmark) {
                        return bookmark.address == start && bookmark.category == "Address Table";
                    });
                // The Ghidra analysis bookmark also acts as a durable duplicate-detection marker after reload.
                if (belongs_to_existing_table(context, start) || has_existing_table_bookmark) {
                    ++existing_tables;
                    continue;
                }
                auto targets = read_table(context, start, region, pointer_size, context.options(), relocation_backed,
                                          incoming_references, listing_conflicts, cancellation, &table_counters);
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
                listing_conflicts.rebuild(context);
                target_entries += targets.size();
                if (context.options().address_table_create_bookmarks && context.options().create_analysis_bookmarks) {
                    static_cast<void>(context.add_bookmark(Bookmark{
                        start, "Address Table", "Address table[" + std::to_string(targets.size()) + "] created"}));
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
                            disassembly_successes += context.disassemble_flow(target) != 0U ? 1U : 0U;
                        }
                    }
                    listing_conflicts.rebuild(context);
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
    span.attribute("recode.analyzer.referenced_interiors", static_cast<std::int64_t>(table_counters.referenced_interiors));
    span.attribute("recode.analyzer.distance_rejections", static_cast<std::int64_t>(table_counters.distance_rejections));
    span.attribute("recode.analyzer.validated_targets", static_cast<std::int64_t>(table_counters.accepted_targets));
    span.attribute("recode.analyzer.accepted_tables", static_cast<std::int64_t>(accepted_tables));
    span.attribute("recode.analyzer.duplicate_table_attempts", static_cast<std::int64_t>(duplicate_tables));
    span.attribute("recode.analyzer.target_entry_count", static_cast<std::int64_t>(target_entries));
    span.attribute("recode.analyzer.disassembly_attempts", static_cast<std::int64_t>(disassembly_attempts));
    span.attribute("recode.analyzer.disassembly_successes", static_cast<std::int64_t>(disassembly_successes));
    span.attribute("recode.analyzer.cancelled", cancellation.is_cancelled());
    const auto outcome = cancellation.is_cancelled() ? "cancelled" : accepted_tables != 0U ? "tables_added" : "no_match";
    span.result(outcome);
    telemetry::log(accepted_tables != 0U ? telemetry::Severity::info : telemetry::Severity::debug, "analyzer",
                   "Address table discovery completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.scanned_cells", static_cast<std::int64_t>(scanned_cells)},
                              telemetry::Field{"recode.analyzer.accepted_tables", static_cast<std::int64_t>(accepted_tables)},
                              telemetry::Field{"recode.analyzer.target_entry_count",
                                               static_cast<std::int64_t>(target_entries)}});
}

} // namespace recode::analyzer
