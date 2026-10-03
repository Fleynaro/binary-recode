// Module purpose: Scans mapped PE memory for validated pointer-table runs and materializes their records, per-entry
// pointer data, references, labels, bookmarks, and reachable code. The module owns candidate rules while delegating
// decoding and program-state mutations to the shared analyzer context.

export module analyzer_create_address_tables;

import analyzer;
import std;

/// Owns the Create Address Tables analyzer declaration and implementation.
export namespace recode::analyzer {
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

/// Reports whether an address is inside an existing instruction or non-pointer data object.
[[nodiscard]] bool conflicts_with_listing(const AnalysisContext& context, Address address, bool allow_data_pointer) {
    for (const auto& [start, record] : context.instructions()) {
        if (address >= start && address < start + record.instruction.length) {
            return true;
        }
    }
    for (const auto& [start, data] : context.data()) {
        if (address < start || address >= start + data.size) {
            continue;
        }
        if (!allow_data_pointer || data.type != "pointer") {
            return true;
        }
    }
    return false;
}

/// Applies Ghidra's executable-listing and one-instruction pseudo-disassembly checks to a table destination.
/// @param context Analysis state containing mapped executable bytes and existing code/data units.
/// @param target Absolute destination decoded from a table pointer.
/// @return True when the destination is an instruction start or can be decoded as code without hitting defined data.
[[nodiscard]] bool is_valid_code_target(const AnalysisContext& context, Address target) {
    if (!context.image().is_executable(target)) {
        return false;
    }
    if (context.instructions().contains(target)) {
        return true;
    }
    for (const auto& [start, record] : context.instructions()) {
        if (start < target && target - start < record.instruction.length) {
            return false;
        }
    }
    for (const auto& [start, data] : context.data()) {
        if (start <= target && target - start < data.size) {
            return false;
        }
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
/// @param cancellation Token used to stop long candidate scans promptly.
/// @return Absolute mapped targets accepted before the first invalid or referenced interior cell.
[[nodiscard]] std::vector<Address> read_table(const AnalysisContext& context, Address start,
                                              const pe::MemoryRegion& region, std::uint32_t pointer_size,
                                              const AnalysisOptions& options, bool relocation_backed,
                                              const IncomingReferenceIndex& references,
                                              CancellationToken& cancellation) {
    std::vector<Address> targets;
    Address cursor = start;
    std::optional<Address> previous;
    while (!cancellation.is_cancelled()) {
        const auto offset = cursor - region.start;
        if (offset > region.size || pointer_size > region.size - offset) {
            break;
        }
        if (conflicts_with_listing(context, cursor, true)) {
            break;
        }
        if (options.address_table_relocation_guide && relocation_backed && !has_relocation_at(context, cursor)) {
            break;
        }
        const auto raw = read_pointer(context, cursor, pointer_size);
        if (!raw || *raw == 0U) {
            break;
        }
        const auto target = CreateAddressTablesAnalyzer::resolve_pointer_target(context.image(), *raw, pointer_size,
                                                                                options.address_table_pointer_shift);
        if (!target || *target < options.address_table_minimum_pointer_address ||
            *target % std::max<std::uint32_t>(1U, options.address_table_pointer_alignment) != 0U ||
            has_target_collision(context, *target, options.address_table_allow_offcuts, references)) {
            break;
        }
        if (targets.size() > 1U && references.destinations.contains(cursor)) {
            // Ghidra rejects an interior table cell once two entries establish a candidate run.
            break;
        }
        if (previous) {
            const auto difference = *previous >= *target ? *previous - *target : *target - *previous;
            if (difference > options.address_table_maximum_distance) {
                break;
            }
        }
        targets.push_back(*target);
        previous = *target;
        if (cursor > std::numeric_limits<Address>::max() - pointer_size) {
            break;
        }
        cursor += pointer_size;
    }
    return targets;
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

/// Returns the Create Address Tables priority and memory/data-event contract.
AnalyzerDescriptor CreateAddressTablesAnalyzer::descriptor() const {
    return {"Create Address Tables", 899, {EventKind::memory_added, EventKind::data_added, EventKind::code_added}, {}};
}

/// Finds pointer runs, records tables, adds bookmarks/labels, and disassembles all-code tables.
void CreateAddressTablesAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
                                          CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java
    // Relevant methods: canAnalyze(), added(), processAddressTable(), getEntry(), makeTable(), and
    // getFunctionEntries(). The 32-bit data-organization pointer shift is supplied through AnalysisOptions.
    if (!context.options().create_address_tables) {
        return;
    }
    const std::uint32_t pointer_size = context.image().optional_header().pe32_plus ? 8U : 4U;
    const bool relocation_backed =
        std::any_of(context.image().relocations().begin(), context.image().relocations().end(),
                    [](const auto& block) { return !block.entries.empty(); });
    const std::uint32_t table_alignment = std::max<std::uint32_t>(1U, context.options().address_table_alignment);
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
    for (const auto& region : context.image().memory_regions()) {
        if (cancellation.is_cancelled()) {
            return;
        }
        if (!region.initialized || (!region.readable && !region.writable && !region.executable) ||
            region.size < pointer_size) {
            continue;
        }
        const Address end = region.start + region.size - pointer_size;
        for (Address start = region.start; start <= end; ++start) {
            if (cancellation.is_cancelled()) {
                return;
            }
            if (start % table_alignment != 0U || conflicts_with_listing(context, start, true)) {
                continue;
            }
            const auto targets = read_table(context, start, region, pointer_size, context.options(), relocation_backed,
                                            incoming_references, cancellation);
            if (targets.size() < minimum_entries) {
                continue;
            }
            if (!context.add_address_table(
                    AddressTableRecord{start, pointer_size, targets, false, relocation_backed, false})) {
                continue;
            }
            if (context.options().create_analysis_bookmarks) {
                static_cast<void>(context.add_bookmark(
                    Bookmark{start, "Address Table", "Address table[" + std::to_string(targets.size()) + "] created"}));
            }
            if (context.options().address_table_auto_label) {
                const std::string prefix = "AddrTable" + address_suffix(start);
                static_cast<void>(
                    context.add_symbol(SymbolRecord{start, {}, prefix, {}, "address_table", false, true}));
                for (std::size_t index = 0; index < targets.size(); ++index) {
                    static_cast<void>(context.add_symbol(SymbolRecord{targets[index],
                                                                      {},
                                                                      prefix + "Element" + std::to_string(index),
                                                                      {},
                                                                      "address_table_element",
                                                                      false,
                                                                      true}));
                }
            }
            const bool all_code = std::all_of(targets.begin(), targets.end(),
                                              [&](Address target) { return is_valid_code_target(context, target); });
            if (all_code) {
                for (const Address target : targets) {
                    if (cancellation.is_cancelled()) {
                        return;
                    }
                    if (!context.instructions().contains(target)) {
                        static_cast<void>(context.disassemble_flow(target));
                    }
                }
                refresh_reference_index();
            }
            if (start > std::numeric_limits<Address>::max() - pointer_size) {
                break;
            }
            start += pointer_size - 1U;
        }
    }
}

} // namespace recode::analyzer
