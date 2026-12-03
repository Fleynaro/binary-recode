// Module purpose: Creates operand and p-code memory references and follows Ghidra's conservative pointer-to-code
// disassembly path. The module owns address-resolution and bounded pseudo-subroutine validation, while AnalysisContext
// owns listing mutations and later function discovery from code-added events.

export module analyzer_reference;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns the p-code memory-reference analyzer declaration and implementation.
export namespace recode::analyzer {
class ReferenceAnalyzer final : public Analyzer {
public:
    /// Returns the OperandReferenceAnalyzer-compatible contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Creates operand references and referenced strings from changed code and pointer data units.
    /// @param context Listing state, PE mappings, propagated constants, references, and defined data.
    /// @param events Scheduler events bounding code or data sources and invalidating dependent references.
    /// @param cancellation Token that stops processing before another instruction is visited.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;

private:
    /// Context owning the append-only indexes used to avoid rebuilding them after every event batch.
    const AnalysisContext* indexed_context_{};
    /// Number of constant facts already represented in the path-stable lookup buckets.
    std::size_t indexed_fact_count_{};
    /// Hash buckets mapping each function/storage identity to append-ordered fact positions.
    std::unordered_multimap<std::size_t, std::size_t> constant_fact_index_;
    /// Sorted PE relocation target VAs used by Reference's independent relocation-guided pointer probe.
    std::vector<Address> pointer_relocation_targets_;
    /// Marks whether the immutable relocation target list was indexed for the current analysis context.
    bool pointer_relocation_index_initialized_{};
};

/// Identifies which inherited Ghidra operand-reference string check accepted a memory destination.
enum class ReferencedStringEncoding : std::uint8_t {
    /// No enabled ASCII or UTF-16 probe accepted the destination.
    none,
    /// Ghidra's ASCII check accepted the destination before the Unicode check ran.
    ascii,
    /// Ghidra's UTF-16 check accepted the destination after the ASCII check failed.
    unicode,
};

/// Reports the recognition and Listing mutation outcome of one shared operand-reference string probe.
struct ReferencedStringResult final {
    /// Accepted encoding, even when existing Listing ownership prevents a new record from being added.
    ReferencedStringEncoding encoding{ReferencedStringEncoding::none};
    /// True when AnalysisContext accepted the StringRecord and matching DataObject.
    bool added{};
};

/// Result of the side-effect-free bounded pseudo-subroutine flow proof shared by code-discovery analyzers.
struct PseudoSubroutineValidationResult final {
    /// Whether the target passed the decoded-flow and body-overlap checks.
    bool valid{};
    /// Whether cancellation interrupted validation before a verdict was available.
    bool cancelled{};
    /// Number of unique instruction starts visited by the temporary proof.
    std::size_t instruction_count{};
    /// Stable reason for the first rejected proof gate, or "accepted".
    std::string_view reason{"accepted"};
};

/// Applies Ghidra's inherited ASCII-then-Unicode string rules to a reference destination.
/// @param context Analysis listing, mapped image bytes, references, and nested Reference options.
/// @param target Mapped address reached by an operand or data-origin memory reference.
/// @return Which encoding was recognized and whether AnalysisContext accepted the resulting string record.
[[nodiscard]] ReferencedStringResult probe_referenced_string(
    AnalysisContext& context, Address target,
    std::uint64_t reference_sequence_cutoff = std::numeric_limits<std::uint64_t>::max());

/// Runs the Reference module's temporary Ghidra-style subroutine proof without changing the Listing.
/// @param context Listing, image, references, and decoder used to validate the candidate flow.
/// @param target Candidate entry whose flow is checked before ordinary disassembly.
/// @param cancellation Cooperative stop signal polled by the bounded instruction walk.
/// @return Validity, visited instruction count, and a reason suitable for differential tracing.
[[nodiscard]] PseudoSubroutineValidationResult validate_pseudo_subroutine(const AnalysisContext& context,
                                                                          Address target,
                                                                          CancellationToken& cancellation);

/// Applies Reference's bounded Ghidra-style pseudo-disassembly proof to one code address reached from a data unit.
/// @param context Listing, ownership, incoming-reference, memory, and Sleigh state used by the proof.
/// @param target Executable destination of a data-origin DATA reference.
/// @param cancellation Cooperative stop signal polled by the bounded instruction walk.
/// @return True only when the target is unowned (except a supported one-byte provider stub) and proves to be code.
/// @sideeffects None; the function decodes instructions only into temporary proof state.
[[nodiscard]] bool is_valid_data_reference_code_target(const AnalysisContext& context, Address target,
                                                       CancellationToken& cancellation);
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Maps path-stable facts by their owning function and p-code storage, retaining original append positions.
using ConstantFactLocationIndex = std::unordered_multimap<std::size_t, std::size_t>;

/// Recognizes the printable ASCII subset accepted by OperandReferenceAnalyzer, including its three control exceptions.
/// @param value Candidate byte before the string terminator.
/// @return True for printable ASCII, tab, line feed, or carriage return; false for other bytes.
[[nodiscard]] bool is_reference_string_byte(std::uint8_t value) noexcept {
    return value == 0x09U || value == 0x0aU || value == 0x0dU || (value >= 0x20U && value < 0x7fU);
}

/// Checks whether a reference points into a candidate data unit after its first byte.
/// @param context Listing with local incoming-reference indexes and a pinned ProjectQuery for persisted references.
/// @param target First byte of the candidate string or pointer cell.
/// @param range_length Number of bytes covered by the candidate unit.
/// @return True if at least one reference targets target+1 through target+range_length-1.
[[nodiscard]] bool has_reference_inside_range(
    const AnalysisContext& context, Address target, std::size_t range_length,
    std::uint64_t reference_sequence_cutoff = std::numeric_limits<std::uint64_t>::max()) {
    if (range_length <= 1U || range_length - 1U > std::numeric_limits<Address>::max() - target) {
        return false;
    }
    constexpr std::size_t maximum_batch =
        recode::core::contracts::maximum_project_model_enumeration_page_size;
    std::vector<Address> persisted_lookup_batch;
    persisted_lookup_batch.reserve(maximum_batch);
    const auto has_persisted_reference = [&]() {
        if (persisted_lookup_batch.empty())
            return false;
        const auto flags = context.project_incoming_reference_flags(persisted_lookup_batch);
        if (!flags)
            throw std::runtime_error("Reference analyzer failed to read persisted incoming references: " +
                                     flags.error());
        if (flags->size() != persisted_lookup_batch.size())
            throw std::runtime_error("Reference analyzer received misaligned persisted incoming-reference flags");
        const bool found = std::ranges::any_of(*flags, [](std::uint8_t flag) { return flag != 0U; });
        persisted_lookup_batch.clear();
        return found;
    };

    const std::size_t interior_count = range_length - 1U;
    for (std::size_t offset = 1U; offset <= interior_count; ++offset) {
        const Address interior = target + static_cast<Address>(offset);
        const auto* incoming = context.reference_indices_to(interior);
        if (incoming != nullptr) {
            const auto& references = context.references();
            bool found_local_reference{};
            for (const std::size_t reference_index : *incoming) {
                if (reference_index < references.size() &&
                    references[reference_index].reference_added_sequence <= reference_sequence_cutoff) {
                    found_local_reference = true;
                    break;
                }
            }
            if (found_local_reference)
                return true;
        }

        persisted_lookup_batch.push_back(interior);
        if (persisted_lookup_batch.size() == maximum_batch && has_persisted_reference())
            return true;
    }
    return has_persisted_reference();
}

/// Resolves a relocation-guided pointer cell accepted by OperandReferenceAnalyzer's safety checks.
/// @param context Listing, PE mappings, functions, and references used to validate the cell and destination.
/// @param cell Address reached by an instruction reference and therefore eligible for pointer interpretation.
/// @param relocation_targets Sorted nonzero relocation target VAs indexed from the loaded PE image.
/// @return Resolved destination when the cell passes Ghidra's size, relocation, alignment, and offcut gates.
[[nodiscard]] std::optional<Address> referenced_pointer_target(const AnalysisContext& context, Address cell,
                                                               std::span<const Address> relocation_targets,
                                                               std::uint64_t reference_sequence_cutoff) {
    if (!context.options().reference_pointer_references) {
        return std::nullopt;
    }

    const std::size_t pointer_size = context.image().optional_header().pe32_plus ? 8U : 4U;
    if (pointer_size > std::numeric_limits<std::size_t>::max() - cell ||
        (context.options().reference_relocation_guide && !relocation_targets.empty() &&
         !std::binary_search(relocation_targets.begin(), relocation_targets.end(), cell)) ||
         has_reference_inside_range(context, cell, pointer_size, reference_sequence_cutoff)) {
        return std::nullopt;
    }

    // Ghidra's clearAllUndefined accepts an undefined placeholder but leaves strings and interpreted data intact.
    auto data = context.data().upper_bound(cell);
    if (data != context.data().begin()) {
        --data;
        const auto data_end = data->first + static_cast<Address>(data->second.size - 1U);
        if (data->first <= cell && cell <= data_end && !data->second.type.starts_with("undefined") &&
            data->second.type != "pointer" && !data->second.string_data) {
            return std::nullopt;
        }
    }

    const auto bytes = context.image().read_memory_window(cell, pointer_size);
    if (!bytes || bytes->size() != pointer_size) {
        return std::nullopt;
    }
    Address target{};
    for (std::size_t index = 0U; index < bytes->size(); ++index) {
        target |= static_cast<Address>((*bytes)[index]) << (index * 8U);
    }
    const std::uint32_t alignment = context.options().reference_pointer_alignment;
    if (target < 4096U || alignment == 0U || target % alignment != 0U) {
        return std::nullopt;
    }

    // OperandReferenceAnalyzer permits mapped destinations or a non-default symbol; PE exports are the native
    // Listing model's trusted named-address equivalent when a pointer leaves the image's mapped ranges.
    const bool named_target = std::ranges::any_of(context.image().exported_symbols(), [target](const auto& symbol) {
        return symbol.address_va == target;
    });
    if (!context.image().is_mapped(target) && !named_target) {
        return std::nullopt;
    }

    const auto instruction = context.instructions().upper_bound(target);
    if (instruction != context.instructions().begin()) {
        const auto previous = std::prev(instruction);
        const Address instruction_end = previous->first + previous->second.instruction.length - 1U;
        if (target <= instruction_end) {
            if (target != previous->first) {
                return std::nullopt;
            }
            const auto* owner = context.function_containing(target);
            if (owner != nullptr && owner->entry != target) {
                return std::nullopt;
            }
        }
    }
    return target;
}

/// Reads one ASCII candidate with Ghidra's 1,000-byte scan limit and returns its exact Listing extent.
/// @param context PE image and configured Reference string options.
/// @param target Mapped reference destination at which the candidate begins.
/// @return A terminated StringRecord when the bytes pass the minimum-length and character checks.
[[nodiscard]] std::optional<StringRecord> reference_ascii_candidate(const AnalysisContext& context, Address target) {
    constexpr std::size_t maximum_scan_bytes = 1000U;
    const auto bytes = context.image().read_memory_window(target, maximum_scan_bytes);
    if (!bytes) {
        return std::nullopt;
    }
    std::size_t visible_length{};
    bool terminated{};
    for (; visible_length < bytes->size(); ++visible_length) {
        const auto value = (*bytes)[visible_length];
        if (value == 0U) {
            terminated = true;
            break;
        }
        if (!is_reference_string_byte(value)) {
            return std::nullopt;
        }
    }
    if (!terminated || visible_length < context.options().reference_minimum_string_length) {
        return std::nullopt;
    }

    // All currently supported PE language providers are x86, whose Ghidra instruction alignment is one byte. Keep
    // the option explicit so a future provider can supply its real alignment without changing the data contract.
    constexpr std::size_t processor_alignment = 1U;
    std::size_t listing_size = visible_length + 1U;
    if (context.options().reference_align_strings) {
        const auto remainder = listing_size % processor_alignment;
        if (remainder != 0U) {
            const auto padding = processor_alignment - remainder;
            if (padding > bytes->size() - listing_size) {
                return std::nullopt;
            }
            listing_size += padding;
        }
    }
    std::string value;
    value.reserve(visible_length);
    for (std::size_t index = 0; index < visible_length; ++index) {
        value.push_back(static_cast<char>((*bytes)[index]));
    }
    return StringRecord{target, static_cast<std::uint32_t>(listing_size), 1U, std::move(value), "string", true,
                        context.options().reference_align_strings, false};
}

/// Returns the number of valid little-endian ASCII code units before a UTF-16 terminator.
/// @param bytes Mapped byte window starting at the candidate address.
/// @return Visible code-unit count, or no value when the window contains invalid units or no terminator.
[[nodiscard]] std::optional<std::size_t> reference_unicode_visible_length(std::span<const std::uint8_t> bytes) {
    const std::size_t maximum_units = std::min<std::size_t>(1000U, bytes.size() / 2U);
    for (std::size_t unit_index = 0; unit_index < maximum_units; ++unit_index) {
        const auto low = bytes[unit_index * 2U];
        const auto high = bytes[unit_index * 2U + 1U];
        const auto code_unit = static_cast<std::uint16_t>(low) | (static_cast<std::uint16_t>(high) << 8U);
        if (code_unit == 0U) {
            return unit_index;
        }
        if (code_unit > 0x7fU || !is_reference_string_byte(static_cast<std::uint8_t>(code_unit))) {
            return std::nullopt;
        }
    }
    return std::nullopt;
}

/// Reads a candidate UTF-16 ASCII string and applies Ghidra's fixed four-character and preceding-string checks.
/// @param context PE image and Reference option state used to read the candidate.
/// @param target Mapped reference destination at which the candidate begins.
/// @return A terminated width-two StringRecord when the Unicode probe accepts the bytes.
[[nodiscard]] std::optional<StringRecord> reference_unicode_candidate(const AnalysisContext& context, Address target) {
    constexpr std::size_t maximum_scan_bytes = 2000U;
    const auto bytes = context.image().read_memory_window(target, maximum_scan_bytes);
    if (!bytes) {
        return std::nullopt;
    }
    const auto visible_length = reference_unicode_visible_length(*bytes);
    if (!visible_length || *visible_length <= 3U) {
        return std::nullopt;
    }

    // Ghidra rejects a short wide string when a substantially longer UTF-16 candidate begins eight bytes earlier.
    if (target >= 8U) {
        const auto previous_bytes = context.image().read_memory_window(target - 8U, maximum_scan_bytes);
        if (previous_bytes) {
            const auto previous_length = reference_unicode_visible_length(*previous_bytes);
            if (previous_length && *previous_length > *visible_length + 2U) {
                return std::nullopt;
            }
        }
    }
    std::string value;
    value.reserve(*visible_length);
    for (std::size_t unit_index = 0; unit_index < *visible_length; ++unit_index) {
        value.push_back(static_cast<char>((*bytes)[unit_index * 2U]));
    }
    const std::size_t listing_size = (*visible_length + 1U) * 2U;
    return StringRecord{target, static_cast<std::uint32_t>(listing_size), 2U, std::move(value), "unicode", true,
                        false, false};
}

/// Resolves a data-originated reference source through the containing Listing data unit.
/// @param context Listing whose non-overlapping DataObject ranges represent Ghidra CodeUnits.
/// @param source Address reported by a reference or data mutation event; it may be inside a multi-byte pointer unit.
/// @return Referenced target for that data unit, or no value when the address is not a pointer-bearing data unit.
[[nodiscard]] std::optional<Address> referenced_data_target(const AnalysisContext& context, Address source) {
    auto data = context.data().upper_bound(source);
    if (data == context.data().begin()) {
        return std::nullopt;
    }
    --data;
    if (data->second.size == 0U) {
        return std::nullopt;
    }
    const Address extent = static_cast<Address>(data->second.size - 1U);
    if (extent > std::numeric_limits<Address>::max() - data->first || source > data->first + extent) {
        return std::nullopt;
    }
    return data->second.referenced_address;
}

/// Applies Reference's ASCII then Unicode string probes and preserves Ghidra's recognition-versus-mutation behavior.
/// @param context Listing, memory mappings, references, and nested OperandReferenceAnalyzer options.
/// @param target Mapped destination of an instruction memory reference.
/// @return Recognized encoding and whether a new defined string was accepted into the Listing.
[[nodiscard]] ReferencedStringResult probe_reference_string_target(
    AnalysisContext& context, Address target,
    std::uint64_t reference_sequence_cutoff = std::numeric_limits<std::uint64_t>::max()) {
    if (context.options().reference_ascii_strings) {
        auto candidate = reference_ascii_candidate(context, target);
        if (candidate) {
            // The Java check treats a referenced interior as an already-handled ASCII candidate only when its
            // reported length exceeds four; a shorter match can still fall through to the Unicode check.
            const bool interior_reference =
                has_reference_inside_range(context, target, candidate->size, reference_sequence_cutoff);
            if (!interior_reference || candidate->size > 4U) {
                const bool added = interior_reference ? false : context.add_string(std::move(*candidate));
                return {ReferencedStringEncoding::ascii, added};
            }
        }
    }

    if (context.options().reference_unicode_strings) {
        auto candidate = reference_unicode_candidate(context, target);
        if (candidate) {
            // OperandReferenceAnalyzer passes the visible code-unit count (not byte count) to this interior check.
            if (has_reference_inside_range(context, target, candidate->value.size(), reference_sequence_cutoff)) {
                return {};
            }
            const bool added = context.add_string(std::move(*candidate));
            return {ReferencedStringEncoding::unicode, added};
        }
    }
    return {};
}

/// Hashes the lookup fields shared by fact indexing and p-code memory resolution.
/// @param function_entry Entry whose path-local observations are eligible for the lookup.
/// @param location P-code varnode whose storage space, offset, and width identify the fact group.
/// @return Stable process-local hash; callers still compare the complete fields to reject hash collisions.
[[nodiscard]] std::size_t constant_fact_location_hash(Address function_entry,
                                                      const sleigh_runtime::Varnode& location) noexcept {
    const auto combine_hash = [](std::size_t seed, std::size_t value) noexcept {
        return seed ^ (value + static_cast<std::size_t>(0x9e3779b97f4a7c15ULL) + (seed << 6U) + (seed >> 2U));
    };
    std::size_t hash = std::hash<Address>{}(function_entry);
    hash = combine_hash(hash, std::hash<std::string_view>{}(location.space.name()));
    hash = combine_hash(hash, std::hash<std::uint64_t>{}(location.offset));
    return combine_hash(hash, std::hash<std::uint32_t>{}(location.size));
}

/// Accepts provider memory/address kinds and textual x86 memory qualifiers.
[[nodiscard]] bool is_memory_operand(const sleigh_runtime::Operand& operand) {
    // Sleigh distinguishes an address-producing operand (for example LEA or a
    // plain immediate) from an operand that actually reads/writes memory. The
    // original OperandReferenceAnalyzer does not create a data reference for
    // the former without a LOAD/STORE p-code operation.
    if (operand.kind == sleigh_runtime::OperandKind::address)
        return false;
    if (operand.kind == sleigh_runtime::OperandKind::memory)
        return true;
    std::string text = operand.text;
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return text.find('[') != std::string::npos || text.find(" ptr") != std::string::npos;
}

/// Resolves a p-code address operand only when its value is a mapped address in the program space.
/// @param context Analysis listing, PE mapping, owning-function membership, and retained fact vector.
/// @param source Instruction address used to bound path-stable facts to preceding observations.
/// @param value P-code storage value that directly encodes an address or names a register with an address fact.
/// @param constant_fact_index Hash buckets containing only path-stable facts, grouped by function and varnode.
/// @return A directly mapped VA when the operand or newest usable preceding fact resolves; raw values are never
///         reinterpreted as PE RVAs because Ghidra's address spaces do not apply that image-base translation.
[[nodiscard]] std::optional<Address> resolve_memory_value(const AnalysisContext& context, Address source,
                                                          const sleigh_runtime::Varnode& value,
                                                          const ConstantFactLocationIndex& constant_fact_index) {
    // Varnode offsets are coordinates in the language address space. PE loader sections are already mapped at their
    // preferred VAs, so adding the image base to an arbitrary scalar invents references Ghidra does not create.
    if (context.image().find_memory_region(value.offset)) {
        return value.offset;
    }
    const auto function = context.function_containing(source);
    if (function == nullptr) {
        // No path-local function can own an eligible fact, so avoid scanning the historical global fact vector.
        return std::nullopt;
    }
    const auto fact_range = constant_fact_index.equal_range(constant_fact_location_hash(function->entry, value));
    std::size_t latest_usable_fact_index{};
    std::optional<Address> latest_usable_target;
    for (auto candidate = fact_range.first; candidate != fact_range.second; ++candidate) {
        const std::size_t fact_index = candidate->second;
        if (latest_usable_target && fact_index <= latest_usable_fact_index) {
            continue;
        }
        const auto& fact = context.constant_facts()[fact_index];
        if (!fact.path_stable || fact.function_entry != function->entry || fact.instruction > source ||
            fact.location != value) {
            continue;
        }
        // Sleigh's unique space is scratch storage scoped to one decoded instruction. Reusing a unique offset from a
        // prior instruction would let an unrelated temporary masquerade as this operand's effective address.
        if (fact.location.space == "unique" && fact.instruction != source) {
            continue;
        }
        const std::optional<Address> resolved_fact_target = context.image().find_memory_region(fact.value)
                                                                ? std::optional<Address>{fact.value}
                                                                : std::nullopt;
        if (resolved_fact_target) {
            // Reverse insertion order was observable before indexing; selecting the greatest retained position keeps
            // the same newest-usable-fact rule even though unordered hash buckets have no iteration order contract.
            latest_usable_fact_index = fact_index;
            latest_usable_target = resolved_fact_target;
        }
    }
    return latest_usable_target;
}

/// Returns the address input of a LOAD or STORE p-code operation.
/// @param context Analysis listing and PE mappings used to resolve direct or propagated addresses.
/// @param source Instruction whose load/store operation supplied the address operand.
/// @param operation P-code operation whose LOAD/STORE address input is selected.
/// @param constant_fact_index Path-stable facts grouped for bounded function-local resolution.
/// @return Mapped operand target if the selected value resolves; otherwise no address.
[[nodiscard]] std::optional<Address> memory_operand(const AnalysisContext& context, Address source,
                                                    const sleigh_runtime::PcodeOp& operation,
                                                    const ConstantFactLocationIndex& constant_fact_index) {
    if (operation.inputs.empty()) {
        return std::nullopt;
    }
    const auto index = operation.opcode == sleigh_runtime::PcodeOpcode::store && operation.inputs.size() >= 2
                           ? operation.inputs.size() - 2
                           : operation.inputs.size() - 1;
    return resolve_memory_value(context, source, operation.inputs[index], constant_fact_index);
}

/// Resolves an explicit operand as a mapped program address or a loader-indexed external IAT slot.
/// @param context PE-backed Listing used to validate direct program addresses.
/// @param value Numeric address value supplied by the decoded operand.
/// @return The same address when it is mapped or names an imported IAT slot, or no value; scalar operands are never
///         converted from RVA to VA.
[[nodiscard]] std::optional<Address> operand_address(const AnalysisContext& context, std::uint64_t value) {
    return context.image().find_memory_region(value) || context.is_external_iat_address(value)
               ? std::optional<Address>{value}
               : std::nullopt;
}

/// Resolves a concrete hexadecimal address embedded in a printed memory operand.
[[nodiscard]] std::optional<Address> printed_operand_address(const AnalysisContext& context, std::string_view text) {
    const auto lower = [&] {
        std::string value{text};
        std::transform(value.begin(), value.end(), value.begin(),
                       [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
        return value;
    }();
    // A displacement such as `[rsp + 0x8]` is not an absolute address. The
    // original OperandReferenceAnalyzer consumes typed operand objects and
    // never interprets that displacement as an image-relative RVA.
    static constexpr std::array<std::string_view, 33> registers{
        "rax", "rbx", "rcx", "rdx", "rsi", "rdi", "rbp", "rsp", "rip", "eax", "ebx",
        "ecx", "edx", "esi", "edi", "ebp", "esp", "ax",  "bx",  "cx",  "dx",  "si",
        "di",  "bp",  "sp",  "r8",  "r9",  "r10", "r11", "r12", "r13", "r14", "r15"};
    const auto open = lower.find('[');
    const auto close = lower.find(']', open == std::string::npos ? 0 : open + 1);
    if (open != std::string::npos && close != std::string::npos) {
        const auto expression = std::string_view(lower).substr(open, close - open + 1);
        if (std::any_of(registers.begin(), registers.end(), [&](const auto register_name) {
                return expression.find(register_name) != std::string_view::npos;
            })) {
            return std::nullopt;
        }
    }
    const auto start = lower.find("0x");
    if (start == std::string_view::npos)
        return std::nullopt;
    auto end = start + 2;
    while (end < lower.size() && std::isxdigit(static_cast<unsigned char>(lower[end])) != 0)
        ++end;
    std::uint64_t value = 0;
    const auto parsed = std::from_chars(lower.data() + start + 2, lower.data() + end, value, 16);
    if (parsed.ec != std::errc{})
        return std::nullopt;
    return operand_address(context, value);
}

/// Excludes LEA address calculations because they do not read memory and Ghidra does not attach Listing references.
/// @param instruction Decoded instruction whose opcode determines whether an operand is only an effective address.
/// @param operand Operand candidate whose kind distinguishes an address-bearing LEA from other LEA operands.
/// @return True when this operand computes an address without representing a Ghidra DATA relation.
[[nodiscard]] bool is_reference_free_lea_operand(const sleigh_runtime::Instruction& instruction,
                                                 const sleigh_runtime::Operand& operand) {
    if (instruction.mnemonic != "LEA" ||
        (operand.kind != sleigh_runtime::OperandKind::address && !is_memory_operand(operand))) {
        return false;
    }

    // OperandReferenceAnalyzer consumes references already attached to Listing CodeUnits. A mapped LEA destination is
    // still only an address calculation; synthesizing a DATA edge here prematurely claims strings that Ghidra leaves
    // undefined for the later ASCII Strings scan to create with its configured end alignment.
    return true;
}

/// Reports whether an instruction can produce a reference handled by this analyzer.
/// @param record Decoded instruction whose operands and compact p-code eligibility flag determine reference eligibility.
/// @return True when an explicit memory operand or p-code LOAD/STORE can create a reference.
[[nodiscard]] bool has_reference_candidate(const InstructionRecord& record) {
    if (std::any_of(record.instruction.operands.begin(), record.instruction.operands.end(),
                    [&record](const auto& operand) {
                        return !is_reference_free_lea_operand(record.instruction, operand) &&
                               (is_memory_operand(operand) || operand.kind == sleigh_runtime::OperandKind::address);
                    })) {
        return true;
    }
    return record.has_load_store_pcode;
}

/// Filters a pinned project Listing row before its full decoder state is recreated for Reference.
/// @param instruction Canonical persisted Listing record read from the revision-pinned project query.
/// @return True when an operand or p-code operation can produce an operand-reference callback.
/// @remarks This predicate is intentionally allocation-free; only candidate rows are decoded into the transient batch.
[[nodiscard]] bool has_project_reference_candidate(const recode::core::Instruction& instruction) noexcept {
    if (std::ranges::any_of(instruction.operands, [&](const recode::core::InstructionOperand& operand) {
            return operand.kind == sleigh_runtime::OperandKind::memory ||
                   (operand.kind == sleigh_runtime::OperandKind::address && instruction.mnemonic != "LEA");
        }))
        return true;
    return std::ranges::any_of(instruction.pcode.operations, [](const sleigh_runtime::PcodeOp& operation) {
        return operation.opcode == sleigh_runtime::PcodeOpcode::load ||
               operation.opcode == sleigh_runtime::PcodeOpcode::store;
    });
}

/// Classifies p-code varnodes that carry a concrete target in program memory.
/// @param location P-code storage location to inspect.
/// @param target Absolute mapped destination represented by the operand reference.
/// @return True for a non-constant, non-register varnode at the same program-memory address.
[[nodiscard]] bool is_target_memory_location(const sleigh_runtime::Varnode& location, Address target) {
    const std::string_view space = location.space.name();
    return location.offset == target && space != "const" && space != "register" && space != "unique";
}

/// Derives a read/write classification from p-code memory operations and memory-space varnodes.
/// @param instruction Fully decoded instruction whose p-code references the operand.
/// @param operand_index Operand number used by the listing reference.
/// @param target Absolute mapped address resolved from that operand.
/// @return Read, write, or both when p-code exposes direction; otherwise unspecified.
[[nodiscard]] ReferenceAccess access_for_operand(const sleigh_runtime::Instruction& instruction,
                                                 std::size_t operand_index,
                                                 Address target) {
    ReferenceAccess access = ReferenceAccess::unspecified;
    for (const auto& operation : instruction.pcode) {
        ReferenceAccess current = ReferenceAccess::unspecified;
        if (operation.opcode == sleigh_runtime::PcodeOpcode::load ||
            operation.opcode == sleigh_runtime::PcodeOpcode::store) {
            const std::size_t source_operand =
                operation.source_operand.value_or(operation.opcode == sleigh_runtime::PcodeOpcode::load ? 1U : 0U);
            const std::size_t address_operand = operation.opcode == sleigh_runtime::PcodeOpcode::store &&
                                                        operation.inputs.size() >= 2U
                                                    ? operation.inputs.size() - 2U
                                                    : operation.inputs.empty() ? 0U : operation.inputs.size() - 1U;
            if (source_operand != operand_index || operation.inputs.empty()) {
                continue;
            }
            const auto& address_varnode = operation.inputs[address_operand];
            // Absolute LOAD/STORE operands are often represented by a constant-space address varnode. Require the
            // actual address to match the candidate, while rejecting register/unique addresses that are not resolved
            // by this explicit operand.
            if (address_varnode.offset != target || address_varnode.space == "register" ||
                address_varnode.space == "unique") {
                continue;
            }
            current =
                operation.opcode == sleigh_runtime::PcodeOpcode::load ? ReferenceAccess::read : ReferenceAccess::write;
        } else {
            // Sleigh can lower a direct-memory move to COPY with a RAM varnode; its input/output role carries the
            // same read/write fact as LOAD/STORE and is more reliable than guessing from the printed mnemonic.
            const bool reads_target =
                std::any_of(operation.inputs.begin(), operation.inputs.end(),
                            [&](const auto& input) { return is_target_memory_location(input, target); });
            const bool writes_target = operation.output && is_target_memory_location(*operation.output, target);
            if (reads_target && writes_target) {
                current = ReferenceAccess::read_write;
            } else if (reads_target) {
                current = ReferenceAccess::read;
            } else if (writes_target) {
                current = ReferenceAccess::write;
            }
        }
        if (current == ReferenceAccess::unspecified) {
            continue;
        }
        if (access == ReferenceAccess::unspecified || access == current) {
            access = current;
        } else {
            access = ReferenceAccess::read_write;
        }
    }
    return access;
}

/// Retains the decoded byte extents inspected while validating a pointer-to-code target.
struct ReferenceCodeProof final {
    /// Whether every followed pseudo-flow path decoded without a conflict.
    bool valid{true};
    /// Whether cooperative cancellation stopped validation before a verdict was available.
    bool cancelled{};
    /// Stable reason explaining the first gate that rejected the pseudo-subroutine proof.
    std::string_view rejection_reason{"accepted"};
    /// Whether control flow reached a function that was already known to the listing.
    bool reached_existing_function{};
    /// Number of unique pseudo-decoded instruction starts retained in this proof.
    std::size_t instruction_count{};
    /// Inclusive byte ranges used to detect data overlap and offcut references.
    std::vector<AddressRange> body_ranges;
    /// Exact instruction starts used to reject branch targets into instruction interiors.
    std::unordered_set<Address> instruction_starts;
    /// Direct branch destinations retained until the body ranges are known.
    std::vector<Address> branch_targets;
};

/// Resolves a Sleigh flow varnode into a mapped preferred virtual address.
/// @param context Analysis state containing the PE mapping used by the decoder.
/// @param target Optional flow varnode produced for a decoded instruction.
/// @return A mapped absolute address, or no value for a register or unmapped flow target.
[[nodiscard]] std::optional<Address> reference_flow_target(
    const AnalysisContext& context, const std::optional<sleigh_runtime::Varnode>& target) {
    if (!target) {
        return std::nullopt;
    }
    if (context.image().find_memory_region(target->offset)) {
        return target->offset;
    }
    const auto translated = context.image().rva_to_va(static_cast<pe::Rva>(target->offset));
    if (translated && context.image().find_memory_region(*translated)) {
        return *translated;
    }
    return std::nullopt;
}

/// Reports whether a destination already has a memory read or write relation.
/// @param context Analysis listing whose incoming-reference index is queried lazily.
/// @param target Candidate code address whose data-access references disqualify pointer probing.
/// @return True when any incoming relation explicitly reads or writes the candidate location.
[[nodiscard]] bool has_data_access_reference(const AnalysisContext& context, Address target) {
    const auto* incoming = context.reference_indices_to(target);
    if (incoming == nullptr) {
        return false;
    }
    const auto& references = context.references();
    return std::any_of(incoming->begin(), incoming->end(), [&](const std::size_t reference_index) {
        if (reference_index >= references.size()) {
            return false;
        }
        const auto access = references[reference_index].access;
        return access == ReferenceAccess::read || access == ReferenceAccess::write ||
               access == ReferenceAccess::read_write;
    });
}

/// Applies Ghidra's p-code guard against constants that feed arithmetic instead of code pointers.
/// @param instruction Source instruction whose p-code consumes the candidate pointer value.
/// @param target Absolute VA represented by the memory operand.
/// @return True when the value is used by LOAD/STORE or non-COPY computation and should not seed code discovery.
[[nodiscard]] bool is_used_for_calculation(const sleigh_runtime::Instruction& instruction, Address target) {
    std::optional<sleigh_runtime::Varnode> tracked_value;
    for (const auto& operation : instruction.pcode) {
        if ((operation.opcode == sleigh_runtime::PcodeOpcode::load ||
             operation.opcode == sleigh_runtime::PcodeOpcode::store) &&
            operation.inputs.size() > 1U && tracked_value && operation.inputs[1] == *tracked_value) {
            return true;
        }
        for (const auto& input : operation.inputs) {
            const bool carries_target = (tracked_value && input == *tracked_value) ||
                                        (input.space == "const" && input.offset == target);
            if (!carries_target || operation.opcode == sleigh_runtime::PcodeOpcode::load ||
                operation.opcode == sleigh_runtime::PcodeOpcode::store) {
                continue;
            }
            if (operation.opcode != sleigh_runtime::PcodeOpcode::copy) {
                return true;
            }
            if (operation.output) {
                tracked_value = operation.output;
            }
        }
    }
    return false;
}

/// Applies OperandReferenceAnalyzer's execute-memory gate before pointer targets enter pseudo-disassembly.
/// @param context Analysis listing and loaded PE image whose global and execute-specific disassembly rules apply.
/// @param address Candidate instruction start considered for Reference-driven code discovery.
/// @return True when ordinary disassembly permits the address and Ghidra's execute-set policy also permits it.
[[nodiscard]] bool reference_target_is_disassemblable(const AnalysisContext& context, Address address) {
    if (!context.can_disassemble(address)) {
        return false;
    }
    if (!context.options().respect_execute_flag) {
        return true;
    }

    const auto& regions = context.image().memory_regions();
    const bool has_executable_region =
        std::any_of(regions.begin(), regions.end(), [](const pe::MemoryRegion& region) { return region.executable; });
    // Ghidra represents an empty execute set as null, which means there is no memory-range restriction to apply.
    return !has_executable_region || context.image().is_executable(address);
}

/// Recognizes a PE unwind-backed placeholder that has not yet gained a Listing instruction.
/// @param context Analysis listing and function map whose provider boundary metadata is authoritative.
/// @param address Candidate destination that may be owned by a one-byte runtime-function stub.
/// @return True only for an exact provider entry with a one-byte body and no decoded instruction at its start.
/// @remarks Ghidra's Reference analyzer may decode through this loader stub while retaining its placeholder function;
/// ordinary existing functions and interior addresses remain protected from duplicate code discovery.
[[nodiscard]] bool is_unexpanded_runtime_function_stub(const AnalysisContext& context, Address address) {
    const auto* function = context.function_at(address);
    if (function == nullptr || function->entry != address || !function->provider_end ||
        context.instructions().contains(address) || function->body_ranges.size() != 1U) {
        return false;
    }
    const auto& body = function->body_ranges.front();
    return body.start == address && body.end == address;
}

/// Adds a sequential successor after checking address arithmetic for overflow.
/// @param instruction_address Address of the current pseudo-decoded instruction.
/// @param instruction_length Number of bytes occupied by that instruction.
/// @return The next address, or no value when the address space would wrap.
[[nodiscard]] std::optional<Address> reference_fallthrough(Address instruction_address,
                                                           std::uint32_t instruction_length) {
    if (instruction_length == 0U || instruction_length > std::numeric_limits<Address>::max() - instruction_address) {
        return std::nullopt;
    }
    return instruction_address + instruction_length;
}

/// Pseudo-decodes an instruction reference like Ghidra's `isValidSubroutine(target, allowExisting=false)`.
/// @param context Read-only listing and decoder used for flow proof and overlap validation.
/// @param entry Candidate target supplied by an unspecified-access memory reference.
/// @param cancellation Cooperative stop token checked throughout the bounded 4,000-instruction walk.
/// @return Decoded body evidence; `valid` is false for invalid flow, memory, or code-unit conflicts.
[[nodiscard]] ReferenceCodeProof prove_reference_subroutine(const AnalysisContext& context, Address entry,
                                                            CancellationToken& cancellation) {
    ReferenceCodeProof proof;
    constexpr std::size_t maximum_instructions = 4000U;
    const auto first_word = context.image().read_memory(entry, 8U);
    if (!first_word || first_word->size() != 8U ||
        std::all_of(first_word->begin(), first_word->end(), [](const auto byte) { return byte == 0U; })) {
        proof.valid = false;
        proof.rejection_reason = "unreadable_or_zero_entry";
        return proof;
    }

    std::deque<Address> pending{entry};
    std::unordered_set<Address> visited;
    std::map<Address, Address> extents;
    while (!pending.empty() && proof.instruction_count < maximum_instructions) {
        if (cancellation.is_cancelled()) {
            proof.valid = false;
            proof.cancelled = true;
            proof.rejection_reason = "cancelled";
            return proof;
        }
        const Address address = pending.front();
        pending.pop_front();
        if (!visited.insert(address).second) {
            continue;
        }
        if (!reference_target_is_disassemblable(context, address)) {
            proof.valid = false;
            proof.rejection_reason = "flow_target_not_disassemblable";
            return proof;
        }
        const auto decoded = context.decode_flow(address);
        if (!decoded || decoded->length == 0U ||
            decoded->length - 1U > std::numeric_limits<Address>::max() - address) {
            proof.valid = false;
            proof.rejection_reason = "decode_failed_or_invalid_length";
            return proof;
        }
        const Address end = address + static_cast<Address>(decoded->length - 1U);
        const auto next_extent = extents.lower_bound(address);
        if ((next_extent != extents.end() && end >= next_extent->first) ||
            (next_extent != extents.begin() && std::prev(next_extent)->second >= address)) {
            proof.valid = false;
            proof.rejection_reason = "pseudo_instructions_overlap";
            return proof;
        }
        const auto listed_at_or_after = context.instructions().lower_bound(address);
        bool overlaps_existing_instruction =
            listed_at_or_after != context.instructions().end() && listed_at_or_after->first <= end;
        if (!overlaps_existing_instruction && listed_at_or_after != context.instructions().begin()) {
            const auto& [listed_start, listed_record] = *std::prev(listed_at_or_after);
            const auto listed_length = listed_record.instruction.length;
            overlaps_existing_instruction =
                listed_length != 0U && listed_length - 1U <= std::numeric_limits<Address>::max() - listed_start &&
                listed_start + static_cast<Address>(listed_length - 1U) >= address;
        }
        if (overlaps_existing_instruction) {
            // Ghidra passes allowExistingInstructions=false for references originating from instructions.
            proof.valid = false;
            proof.rejection_reason = "overlaps_existing_listing_instruction";
            return proof;
        }
        extents.emplace(address, end);
        proof.body_ranges.push_back(AddressRange{address, end});
        proof.instruction_starts.insert(address);
        ++proof.instruction_count;

        const auto kind = decoded->flow.kind;
        const auto target = reference_flow_target(context, decoded->flow.target);
        const bool is_call = kind == sleigh_runtime::FlowKind::call ||
                             kind == sleigh_runtime::FlowKind::conditional_call ||
                             kind == sleigh_runtime::FlowKind::indirect_call;
        const bool is_jump = kind == sleigh_runtime::FlowKind::branch ||
                             kind == sleigh_runtime::FlowKind::conditional_branch ||
                             kind == sleigh_runtime::FlowKind::indirect_branch;

        if (is_call) {
            const Function* called_function = target ? context.function_at(*target) : nullptr;
            proof.reached_existing_function = proof.reached_existing_function || called_function != nullptr;
            // Ghidra's pseudo-disassembler follows a call's fall-through, not the callee body.
            if (called_function == nullptr || !called_function->no_return) {
                if (decoded->flow.has_fallthrough) {
                    const auto next = reference_fallthrough(address, decoded->length);
                    if (!next) {
                        proof.valid = false;
                        proof.rejection_reason = "call_fallthrough_overflow";
                        return proof;
                    }
                    pending.push_back(*next);
                }
            }
            continue;
        }

        if (is_jump) {
            if (target) {
                const auto next = reference_fallthrough(address, decoded->length);
                if (decoded->flow.has_fallthrough && next && *target == *next) {
                    // x86 has no delay-slot exception for a jump that targets its own fall-through.
                    proof.valid = false;
                    proof.rejection_reason = "jump_targets_own_fallthrough";
                    return proof;
                }
                proof.branch_targets.push_back(*target);
                if (context.function_at(*target) != nullptr) {
                    proof.reached_existing_function = true;
                } else {
                    pending.push_back(*target);
                }
            } else if (decoded->flow.target && kind != sleigh_runtime::FlowKind::indirect_branch) {
                proof.valid = false;
                proof.rejection_reason = "unmapped_direct_branch_target";
                return proof;
            }
            if (kind == sleigh_runtime::FlowKind::conditional_branch || decoded->flow.has_fallthrough) {
                const auto next = reference_fallthrough(address, decoded->length);
                if (!next) {
                    proof.valid = false;
                    proof.rejection_reason = "branch_fallthrough_overflow";
                    return proof;
                }
                pending.push_back(*next);
            }
            continue;
        }

        if (kind == sleigh_runtime::FlowKind::return_op || decoded->flow.terminal) {
            continue;
        }
        if (decoded->flow.has_fallthrough || kind == sleigh_runtime::FlowKind::none) {
            const auto next = reference_fallthrough(address, decoded->length);
            if (!next) {
                proof.valid = false;
                proof.rejection_reason = "fallthrough_overflow";
                return proof;
            }
            pending.push_back(*next);
        }
    }

    // Ghidra deliberately accepts a bounded proof after 4,000 instructions and discards untried forward targets.
    for (const Address branch_target : proof.branch_targets) {
        const auto containing = extents.upper_bound(branch_target);
        if (containing == extents.begin()) {
            continue;
        }
        const auto instruction = std::prev(containing);
        if (branch_target <= instruction->second && !proof.instruction_starts.contains(branch_target)) {
            proof.valid = false;
            proof.rejection_reason = "branch_targets_instruction_interior";
            return proof;
        }
    }

    // When no already-known function provides corroboration, Ghidra rejects a one-instruction code pointer.
    if (proof.instruction_count == 1U && !proof.reached_existing_function) {
        proof.valid = false;
        proof.rejection_reason = "single_instruction_without_known_function";
        return proof;
    }

    // The Java body check rejects defined data and every incoming reference except the entry-point reference.
    for (const auto& [start, end] : extents) {
        auto data = context.data().upper_bound(end);
        if (data != context.data().begin()) {
            --data;
            if (data->second.size == 0U ||
                data->second.size - 1U > std::numeric_limits<Address>::max() - data->first) {
                proof.valid = false;
                proof.rejection_reason = "invalid_defined_data_extent";
                return proof;
            }
            const Address data_end = data->first + static_cast<Address>(data->second.size - 1U);
            if (data_end >= start) {
                proof.valid = false;
                proof.rejection_reason = "overlaps_defined_data";
                return proof;
            }
        }
        if (start != entry) {
            const auto* incoming = context.reference_indices_to(start);
            if (incoming != nullptr && !incoming->empty()) {
                proof.valid = false;
                proof.rejection_reason = "incoming_reference_to_body_instruction";
                return proof;
            }
        }
        for (Address interior = start; interior < end;) {
            ++interior;
            const auto* incoming = context.reference_indices_to(interior);
            if (incoming != nullptr && !incoming->empty()) {
                proof.valid = false;
                proof.rejection_reason = "incoming_reference_to_instruction_interior";
                return proof;
            }
        }
    }
    return proof;
}

} // namespace

/// Runs the Reference module's bounded side-effect-free subroutine proof for analyzer reuse.
PseudoSubroutineValidationResult validate_pseudo_subroutine(const AnalysisContext& context, Address target,
                                                            CancellationToken& cancellation) {
    const auto proof = prove_reference_subroutine(context, target, cancellation);
    return PseudoSubroutineValidationResult{
        .valid = proof.valid,
        .cancelled = proof.cancelled,
        .instruction_count = proof.instruction_count,
        .reason = proof.rejection_reason,
    };
}

/// Applies the shared Ghidra-compatible string probe to references owned by code or data CodeUnits.
/// @param context Analysis listing, mapped image bytes, references, and nested Reference options.
/// @param target Mapped address reached by an operand or data-origin memory reference.
/// @return Which encoding was recognized and whether a new string record was accepted.
ReferencedStringResult probe_referenced_string(AnalysisContext& context, Address target,
                                               std::uint64_t reference_sequence_cutoff) {
    return probe_reference_string_target(context, target, reference_sequence_cutoff);
}

/// Applies Ghidra's `PseudoDisassembler.isValidSubroutine(target, true)` gates to data-origin code references.
/// @param context Listing, ownership, incoming-reference, memory, and Sleigh state used by the proof.
/// @param target Executable destination of a data-origin DATA reference.
/// @param cancellation Cooperative stop signal polled by the bounded instruction walk.
/// @return True only when the target is an eligible unowned code start with a complete bounded flow proof.
/// @sideeffects None; instruction bytes are decoded into temporary proof state without changing the Listing.
[[nodiscard]] bool is_valid_data_reference_code_target(const AnalysisContext& context, Address target,
                                                       CancellationToken& cancellation) {
    const auto* owner = context.function_containing(target);
    const bool provider_stub = owner != nullptr && owner->entry == target &&
                               is_unexpanded_runtime_function_stub(context, target);
    if ((owner != nullptr && !provider_stub) || context.instructions().contains(target) ||
        !reference_target_is_disassemblable(context, target) || has_data_access_reference(context, target)) {
        return false;
    }
    return prove_reference_subroutine(context, target, cancellation).valid;
}

/// Returns the Reference analyzer priority and the source events that mirror Ghidra's callback scheduling.
AnalyzerDescriptor ReferenceAnalyzer::descriptor() const {
    AnalyzerDescriptor descriptor{"Reference",
                                 600,
                                 {EventKind::code_added, EventKind::address_table_added, EventKind::constant_added,
                                  EventKind::external_added, EventKind::reference_added},
                                 {"Constant Propagation"}};
    descriptor.initial_reanalysis_event = EventKind::code_added;
    return descriptor;
}

/// Materializes references from Ghidra-compatible code callback sets, including Data CodeUnits inside those sets.
/// @param context Listing state, PE mappings, propagated constants, data references, and insertion API.
/// @param events Exact code/table additions or dependency changes that determine which sources are revisited.
/// @param cancellation Token that stops the traversal before the next instruction is processed.
void ReferenceAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java
    // Relevant methods: added(), createDisassemblyCommandsForAddress(), and flow-reference handling.
    telemetry::Span span{"analyzer.reference", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                         "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().reference);
    span.attribute("recode.analyzer.event_count", static_cast<std::int64_t>(events.size()));
    span.attribute("recode.analyzer.instruction_count", static_cast<std::int64_t>(context.instructions().size()));
    span.attribute("recode.analyzer.constant_fact_count", static_cast<std::int64_t>(context.constant_facts().size()));
    span.attribute("recode.analyzer.external_symbol_count", static_cast<std::int64_t>(context.external_symbols().size()));
    std::size_t scoped_instructions{};
    std::size_t instructions_skipped_by_scope{};
    std::size_t memory_operands_inspected{};
    std::size_t address_operands_inspected{};
    std::size_t reference_free_lea_operands_skipped{};
    std::size_t concrete_memory_operands{};
    std::size_t printed_operand_fallbacks{};
    std::size_t operand_resolution_failures{};
    std::size_t pcode_load_store_inspected{};
    std::size_t pcode_instructions_redecoded{};
    std::size_t pcode_resolution_failures{};
    std::size_t external_call_references{};
    std::size_t references_attempted{};
    std::size_t references_added{};
    std::size_t existing_data_reference_targets_replayed{};
    std::size_t existing_data_references_after_callback_skipped{};
    std::size_t persisted_outgoing_references_replayed{};
    std::size_t reference_added_sources_replayed{};
    std::size_t reference_added_sources_skipped_preexisting_code{};
    std::size_t cta_pointer_sources_examined{};
    std::size_t cta_pointer_strings_added{};
    std::size_t cta_pointer_code_candidates{};
    std::size_t reference_pointer_targets_examined{};
    std::size_t reference_pointer_targets_accepted{};
    std::size_t reference_pointer_data_added{};
    std::size_t reference_pointer_references_added{};
    std::size_t reference_pointer_code_candidates{};
    std::size_t reference_pointer_incoming_relation_lookups{};
    std::size_t reference_pointer_incoming_relations_examined{};
    std::size_t pointer_relocation_entries_indexed{};
    std::uint64_t pointer_relocation_index_build_microseconds{};
    std::size_t subroutine_candidates{};
    std::size_t subroutine_targets_scheduled{};
    std::size_t subroutine_proofs_attempted{};
    std::size_t subroutine_proofs_rejected{};
    std::size_t subroutine_data_access_rejections{};
    std::size_t subroutine_calculation_rejections{};
    std::size_t subroutine_existing_code_rejections{};
    std::size_t subroutine_instructions_proven{};
    std::size_t indexed_constant_facts{};
    std::uint64_t constant_fact_index_build_microseconds{};
    std::size_t full_rescan_instruction_rows_examined{};
    std::size_t full_rescan_instruction_batch_count{};
    bool broad_rescan = events.empty();
    bool address_tables_changed = false;
    bool cancelled = false;
    if (!context.options().reference) {
        span.result("disabled");
        return;
    }
    const auto flow_cache_before = context.instruction_flow_cache_statistics();
    const auto constant_fact_index_started = std::chrono::steady_clock::now();
    const auto& constant_facts = context.constant_facts();
    const bool reset_indexes = events.empty() || indexed_context_ != &context || indexed_fact_count_ > constant_facts.size();
    if (reset_indexes) {
        // A new context or direct full-scan call must not reuse fact positions or instruction candidates.
        indexed_context_ = &context;
        indexed_fact_count_ = 0U;
        constant_fact_index_.clear();
        pointer_relocation_targets_.clear();
        pointer_relocation_index_initialized_ = false;
    }
    for (std::size_t fact_index = indexed_fact_count_; fact_index < constant_facts.size(); ++fact_index) {
        if ((fact_index % 262144U) == 0U) {
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Reference",
                .phase = "indexing path-stable constant facts",
                .completed = fact_index,
                .total = constant_facts.size(),
                .functions_examined = context.functions().size(),
            });
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
        }
        const auto& fact = constant_facts[fact_index];
        if (fact.path_stable) {
            // Retaining append positions preserves the newest-usable-fact rule in the resolver.
            constant_fact_index_.emplace(constant_fact_location_hash(fact.function_entry, fact.location), fact_index);
            ++indexed_constant_facts;
        }
        indexed_fact_count_ = fact_index + 1U;
    }
    constant_fact_index_build_microseconds = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                              constant_fact_index_started)
            .count());
    span.attribute("recode.analyzer.constant_facts_indexed", static_cast<std::int64_t>(indexed_constant_facts));
    span.attribute("recode.analyzer.constant_fact_index_build_us",
                   static_cast<std::int64_t>(constant_fact_index_build_microseconds));
    if (cancelled) {
        span.attribute("recode.analyzer.cancelled", true);
        span.result("cancelled");
        return;
    }
    if (context.options().reference_pointer_references && context.options().reference_relocation_guide &&
        !pointer_relocation_index_initialized_) {
        const auto relocation_index_started = std::chrono::steady_clock::now();
        for (const auto& block : context.image().relocations()) {
            for (const auto& relocation : block.entries) {
                if (relocation.type == 0U) {
                    continue;
                }
                pointer_relocation_targets_.push_back(relocation.target_va);
                ++pointer_relocation_entries_indexed;
            }
        }
        std::ranges::sort(pointer_relocation_targets_);
        pointer_relocation_targets_.erase(
            std::unique(pointer_relocation_targets_.begin(), pointer_relocation_targets_.end()),
            pointer_relocation_targets_.end());
        pointer_relocation_index_initialized_ = true;
        pointer_relocation_index_build_microseconds = static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                  relocation_index_started)
                .count());
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "Reference",
            .phase = "relocation pointer index ready",
            .completed = pointer_relocation_entries_indexed,
            .total = pointer_relocation_entries_indexed,
            .functions_examined = context.functions().size(),
        });
    }
    std::set<Address> reference_event_candidate_set;
    const auto full_reanalysis_event = std::ranges::find_if(events, [](const AnalysisEvent& event) {
        return event.reanalyze_all_scope;
    });
    broad_rescan = events.empty() || full_reanalysis_event != events.end();
    for (const auto& event : events) {
        if (!event.removed && event.kind == EventKind::address_table_added) {
            address_tables_changed = true;
        }
        if (event.kind == EventKind::constant_added || event.kind == EventKind::external_added) {
            // These dependencies can alter resolved targets or reference kinds beyond the incoming source address.
            broad_rescan = true;
        }
        if (event.kind == EventKind::reference_added) {
            const auto& references = context.references();
            for (const Address address : event.addresses) {
                const auto* outgoing = context.reference_indices_from(address);
                const auto instruction = context.instructions().find(address);
                if (outgoing == nullptr || instruction == context.instructions().end()) {
                    continue;
                }
                const bool x86_reference_in_current_run =
                    (instruction->second.reference_code_callback_generation == 0U ||
                     instruction->second.reference_code_callback_generation == context.analysis_run_generation()) &&
                    std::any_of(outgoing->begin(), outgoing->end(), [&](std::size_t reference_index) {
                        return reference_index < references.size() &&
                               references[reference_index].kind == ReferenceKind::data &&
                               references[reference_index].x86_constant_reference_source &&
                               context.image().find_memory_region(references[reference_index].target);
                    });
                const bool still_unowned_reference_discovery = instruction->second.code_added_by_reference &&
                                                               context.function_containing(address) == nullptr;
                const bool has_mapped_data_reference = std::any_of(
                    outgoing->begin(), outgoing->end(), [&](std::size_t reference_index) {
                        return reference_index < references.size() &&
                               references[reference_index].kind == ReferenceKind::data &&
                               context.image().find_memory_region(references[reference_index].target);
                    });
                if (has_mapped_data_reference &&
                    (x86_reference_in_current_run || still_unowned_reference_discovery)) {
                    // Ghidra replays a source when its x86 edge arrives during the same manager run, even if an earlier
                    // callback already consumed that source. A later manual analysis run is a separate phase and must
                    // not reopen it; Reference-discovered unowned code retains its deferred-source exception.
                    reference_event_candidate_set.insert(address);
                    ++reference_added_sources_replayed;
                } else {
                    // Constant-propagated stores from already-consumed code must not be mistaken for a fresh
                    // instruction-source callback merely because the native queue coalesced their event later.
                    ++reference_added_sources_skipped_preexisting_code;
                }
            }
            continue;
        }
        if (event.kind != EventKind::code_added) {
            continue;
        }
        for (const Address address : event.addresses) {
            const auto instruction = context.instructions().find(address);
            if (instruction == context.instructions().end() ||
                !has_reference_candidate(instruction->second)) {
                continue;
            }
        }
    }
    // Ghidra collects disassembly targets before running its final ASCII/Unicode/pointer probes for a callback.
    std::set<Address> subroutine_targets;
    // Ghidra can discover code through a source instruction's pre-existing x86 LEA relation; keep that provenance so
    // only instruction-originated code targets receive OperandReferenceAnalyzer's `Found Code` bookmark.
    std::set<Address> instruction_derived_subroutine_targets;
    // Keep source provenance only for addresses explicitly selected by the CLI diagnostic filter.
    std::unordered_map<Address, Address> diagnostic_candidate_sources;
    diagnostic_candidate_sources.reserve(context.diagnostic_trace_addresses().size());
    const auto remember_diagnostic_candidate_source = [&](Address target, Address source) {
        if (context.is_diagnostic_trace_address(target)) {
            diagnostic_candidate_sources.try_emplace(target, source);
        }
    };
    const auto trace_reference_candidate = [&](Address target, std::optional<Address> source,
                                               std::string_view decision, std::string_view reason,
                                               std::size_t proof_instruction_count = 0U) {
        if (!context.is_diagnostic_trace_address(target)) {
            return;
        }
        const std::string source_text = source ? std::format("0x{:X}", *source) : "unknown";
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "Reference",
            .phase = std::format("TRACE reference-candidate target=0x{:X} source={} decision={} reason={} proof_instructions={}",
                                 target, source_text, decision, reason, proof_instruction_count),
            .instructions_examined = proof_instruction_count,
            .references_examined = references_attempted,
            .functions_examined = context.functions().size(),
        });
    };
    std::unordered_set<Address> checked_string_targets;
    std::size_t string_reference_targets_checked{};
    std::size_t ascii_string_candidates{};
    std::size_t unicode_string_candidates{};
    std::size_t reference_strings_added{};
    /// Checks one pointer cell's DATA edge by inspecting only the destination's incoming-reference bucket.
    /// @param source Pointer cell that should own the edge.
    /// @param destination Resolved pointer target whose incoming relations are indexed by AnalysisContext.
    /// @return True when the indexed bucket contains the requested source-to-destination DATA relation.
    /// @sideeffects Counts bucket lookups and relations inspected for the aggregate analyzer telemetry.
    const auto has_pointer_data_reference = [&](Address source, Address destination) {
        ++reference_pointer_incoming_relation_lookups;
        const auto* incoming_indices = context.reference_indices_to(destination);
        if (incoming_indices == nullptr) {
            return false;
        }
        const auto& references = context.references();
        for (const std::size_t reference_index : *incoming_indices) {
            ++reference_pointer_incoming_relations_examined;
            const auto& reference = references[reference_index];
            if (reference.source == source && reference.target == destination &&
                reference.kind == ReferenceKind::data) {
                return true;
            }
        }
        return false;
    };
    const auto probe_string_target = [&](
        Address target,
        std::uint64_t reference_sequence_cutoff = std::numeric_limits<std::uint64_t>::max()) -> ReferencedStringResult {
        // Ghidra's checkedTargets set ensures all references to one location share a single probe in one callback.
        if (!checked_string_targets.insert(target).second) {
            return {};
        }
        ++string_reference_targets_checked;
        const auto result = probe_referenced_string(context, target, reference_sequence_cutoff);
        ascii_string_candidates += result.encoding == ReferencedStringEncoding::ascii ? 1U : 0U;
        unicode_string_candidates += result.encoding == ReferencedStringEncoding::unicode ? 1U : 0U;
        reference_strings_added += result.added ? 1U : 0U;
        if (result.encoding == ReferencedStringEncoding::none && !subroutine_targets.contains(target) &&
            context.options().reference_pointer_references) {
            ++reference_pointer_targets_examined;
            const auto pointer_target = referenced_pointer_target(context, target, pointer_relocation_targets_,
                                                                  reference_sequence_cutoff);
            if (pointer_target) {
                ++reference_pointer_targets_accepted;
                const std::size_t pointer_size = context.image().optional_header().pe32_plus ? 8U : 4U;
                const auto existing_data = context.data().find(target);
                const bool had_pointer_data = existing_data != context.data().end() &&
                                              existing_data->second.type == "pointer" &&
                                              existing_data->second.size == pointer_size;
                const bool had_pointer_reference = has_pointer_data_reference(target, *pointer_target);
                static_cast<void>(context.add_pointer_data(target, static_cast<std::uint32_t>(pointer_size),
                                                           *pointer_target));
                const auto retained_data = context.data().find(target);
                reference_pointer_data_added +=
                    !had_pointer_data && retained_data != context.data().end() &&
                            retained_data->second.type == "pointer" && retained_data->second.size == pointer_size
                        ? 1U
                        : 0U;
                const bool pointer_reference_present = has_pointer_data_reference(target, *pointer_target);
                reference_pointer_references_added += !had_pointer_reference && pointer_reference_present ? 1U : 0U;
                // Pointer CodeUnits expose an ordinary DATA relation in Ghidra's ReferenceManager. Evaluate that
                // second-hop destination like the data-source reference that the original analyzer sees later in
                // its address-set callback, while preserving the no-function-from-pointer invariant.
                if (pointer_reference_present && reference_target_is_disassemblable(context, *pointer_target) &&
                    !has_data_access_reference(context, *pointer_target)) {
                    reference_pointer_code_candidates += subroutine_targets.insert(*pointer_target).second ? 1U : 0U;
                }
            }
        }
        return result;
    };

    // Preserve CTA callback boundaries separately from the source-scoped Data callbacks added below; their string
    // overlap decisions can differ when code references to an interior byte arrive before or after a table callback.
    std::vector<Address> changed_table_starts;
    std::unordered_set<Address> seen_changed_table_starts;
    for (const auto& event : events) {
        if (event.removed || event.kind != EventKind::address_table_added) {
            continue;
        }
        for (const Address table_start : event.addresses) {
            // Event coalescing retains first-seen order, which is the only native record of CTA callback order.
            if (seen_changed_table_starts.insert(table_start).second) {
                changed_table_starts.push_back(table_start);
            }
        }
    }
    std::unordered_map<Address, const AddressTableRecord*> changed_tables_by_start;
    changed_tables_by_start.reserve(changed_table_starts.size());
    for (const auto& table : context.address_tables()) {
        if (seen_changed_table_starts.contains(table.address)) {
            changed_tables_by_start.emplace(table.address, &table);
        }
    }
    // A source callback sees all instruction references from its own address set before its string candidates run;
    // separate code-added runs stay separate so a later CTA code table cannot rewrite an earlier callback's state.
    const auto process_instruction_sources = [&](std::span<const Address> callback_addresses,
                                                  std::uint64_t reference_sequence_cutoff,
                                                  const std::map<Address, InstructionRecord>* transient_records = nullptr,
                                                  std::span<const ProjectListingInstructionView> project_views = {},
                                                  std::span<const ProjectInstructionReference> persisted_references = {},
                                                  bool process_instruction_facts = true) {
        checked_string_targets.clear();
        const std::size_t reference_count_before_callback = context.references().size();
        std::uint64_t string_probe_sequence_cutoff = reference_sequence_cutoff;
        if (process_instruction_facts) {
        // CodeManager attaches default operand references while it creates a CodeUnit, after publishing the
        // CODE_ADDED sequence. Those relations are nevertheless part of that source callback's initial Listing state.
        // Include only default relations from this callback's own sources so unrelated later references remain hidden.
        for (const Address address : callback_addresses) {
            const auto* outgoing = context.reference_indices_from(address);
            if (outgoing == nullptr) {
                continue;
            }
            const auto& references = context.references();
            for (const std::size_t reference_index : *outgoing) {
                if (reference_index < references.size() && references[reference_index].source == address &&
                    !references[reference_index].analysis_source) {
                    string_probe_sequence_cutoff =
                        std::max(string_probe_sequence_cutoff,
                                  references[reference_index].reference_added_sequence);
                }
            }
        }
        }
        std::vector<Address> pending_instruction_string_targets;
        if (process_instruction_facts) {
        for (const Address address : callback_addresses) {
        if (cancelled) {
            return;
        }
        const auto instruction = context.instructions().find(address);
        const InstructionRecord* record_pointer =
            instruction != context.instructions().end() ? std::addressof(instruction->second) : nullptr;
        if (record_pointer == nullptr && transient_records != nullptr) {
            const auto transient = transient_records->find(address);
            if (transient != transient_records->end())
                record_pointer = std::addressof(transient->second);
        }
        if (record_pointer == nullptr) {
            continue;
        }
        const auto& record = *record_pointer;
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++scoped_instructions;
        const sleigh_runtime::Instruction* reference_instruction = &record.instruction;
        std::optional<sleigh_runtime::Instruction> decoded_reference_instruction;
        if (!context.options().retain_decoded_pcode && instruction != context.instructions().end()) {
            // Compact listing records keep operands and flow facts but intentionally release p-code; recreate the full
            // instruction only for a Reference candidate so uncommon analyzers do not inflate every listing node.
            auto decoded = context.decode(address);
            if (!decoded) {
                throw std::runtime_error("Reference could not re-decode compact instruction at " +
                                         std::format("0x{:X}", address) + ": " + decoded.error().message);
            }
            decoded_reference_instruction.emplace(std::move(*decoded));
            reference_instruction = &*decoded_reference_instruction;
            ++pcode_instructions_redecoded;
        }
        for (std::size_t operand_index = 0; operand_index < record.instruction.operands.size(); ++operand_index) {
            const auto& operand = record.instruction.operands[operand_index];
            if (is_reference_free_lea_operand(record.instruction, operand)) {
                // Ghidra's matched Listing probes leave both code and string LEAs without outgoing relations, so only
                // actual memory reads or previously attached relations may trigger Reference's string/pointer probes.
                ++reference_free_lea_operands_skipped;
                continue;
            }
            const bool memory_operand = is_memory_operand(operand);
            const bool address_operand = operand.kind == sleigh_runtime::OperandKind::address;
            if (memory_operand || address_operand) {
                memory_operands_inspected += memory_operand ? 1U : 0U;
                address_operands_inspected += address_operand ? 1U : 0U;
                concrete_memory_operands += memory_operand && operand.value.has_value() ? 1U : 0U;
                printed_operand_fallbacks += memory_operand && !operand.value.has_value() ? 1U : 0U;
                const auto target = operand.value ? operand_address(context, *operand.value)
                                                  : printed_operand_address(context, operand.text);
                if (target) {
                    const auto flow_kind = record.instruction.flow.kind;
                    // PE loading already maintains an address hash set, so operand classification stays constant-time
                    // instead of scanning every imported symbol for each memory operand.
                    const bool external = context.is_external_iat_address(*target);
                    const bool call_flow = flow_kind == sleigh_runtime::FlowKind::conditional_call ||
                                           flow_kind == sleigh_runtime::FlowKind::call ||
                                           flow_kind == sleigh_runtime::FlowKind::indirect_call;
                    const bool jump_flow = flow_kind == sleigh_runtime::FlowKind::branch ||
                                           flow_kind == sleigh_runtime::FlowKind::conditional_branch ||
                                           flow_kind == sleigh_runtime::FlowKind::indirect_branch;
                    // Ghidra consumes address references already attached to an instruction but skips flow references.
                    if (address_operand && (call_flow || jump_flow) && flow_kind != sleigh_runtime::FlowKind::indirect_call) {
                        continue;
                    }
                    std::optional<Address> fallthrough;
                    if (external && call_flow) {
                        fallthrough = address + record.instruction.length;
                    }
                    const ReferenceAccess access = access_for_operand(*reference_instruction, operand_index, *target);
                    Reference reference{address,
                                        *target,
                                        external && call_flow ? ReferenceKind::external : ReferenceKind::data,
                                        operand_index,
                                        fallthrough,
                                        FlowOverride::none,
                                        true};
                    reference.access = access;
                    ++references_attempted;
                    references_added += context.add_reference(std::move(reference)) ? 1U : 0U;
                    external_call_references += external && call_flow ? 1U : 0U;
                    if (!call_flow && !jump_flow) {
                        pending_instruction_string_targets.push_back(*target);
                    }

                    const bool unspecified_non_flow = !call_flow && !jump_flow &&
                                                      access == ReferenceAccess::unspecified;
                    const bool disassemblable_candidate =
                        unspecified_non_flow && reference_target_is_disassemblable(context, *target);
                    const bool calculation_candidate =
                        unspecified_non_flow && is_used_for_calculation(*reference_instruction, *target);
                    if (disassemblable_candidate && !calculation_candidate) {
                        subroutine_targets.insert(*target);
                        instruction_derived_subroutine_targets.insert(*target);
                        remember_diagnostic_candidate_source(*target, address);
                    } else if (calculation_candidate) {
                        ++subroutine_calculation_rejections;
                    }
                    if (context.is_diagnostic_trace_address(*target) &&
                        !(disassemblable_candidate && !calculation_candidate)) {
                        const std::string_view reason =
                            (call_flow || jump_flow) ? "source_is_flow_instruction"
                            : access != ReferenceAccess::unspecified ? "reference_access_is_read_or_write"
                            : calculation_candidate ? "value_used_for_calculation"
                                                    : "target_not_disassemblable";
                        trace_reference_candidate(*target, address, "rejected", reason);
                    }
                } else {
                    ++operand_resolution_failures;
                }
            }
        }
        for (const auto& operation : reference_instruction->pcode) {
            if (operation.opcode != sleigh_runtime::PcodeOpcode::load &&
                operation.opcode != sleigh_runtime::PcodeOpcode::store) {
                continue;
            }
            ++pcode_load_store_inspected;
            const auto target = memory_operand(context, address, operation, constant_fact_index_);
            if (!target || !context.image().find_memory_region(*target)) {
                ++pcode_resolution_failures;
                continue;
            }
            const auto operand_index =
                operation.source_operand.value_or(operation.opcode == sleigh_runtime::PcodeOpcode::load ? 1U : 0U);
            // The same loader-owned address set covers p-code-derived targets without a linear import-list walk.
            const bool external = context.is_external_iat_address(*target);
            const bool call_flow = record.instruction.flow.kind == sleigh_runtime::FlowKind::conditional_call ||
                                   record.instruction.flow.kind == sleigh_runtime::FlowKind::call ||
                                   record.instruction.flow.kind == sleigh_runtime::FlowKind::indirect_call;
            const bool jump_flow = record.instruction.flow.kind == sleigh_runtime::FlowKind::branch ||
                                   record.instruction.flow.kind == sleigh_runtime::FlowKind::conditional_branch ||
                                   record.instruction.flow.kind == sleigh_runtime::FlowKind::indirect_branch;
            std::optional<Address> fallthrough;
            if (external && call_flow) {
                fallthrough = address + record.instruction.length;
            }
            Reference reference{
                address,       *target,     external && call_flow ? ReferenceKind::external : ReferenceKind::data,
                operand_index, fallthrough, FlowOverride::none,
                true};
            reference.access =
                operation.opcode == sleigh_runtime::PcodeOpcode::load ? ReferenceAccess::read : ReferenceAccess::write;
            ++references_attempted;
            references_added += context.add_reference(std::move(reference)) ? 1U : 0U;
            external_call_references += external && call_flow ? 1U : 0U;
            if (!call_flow && !jump_flow) {
                pending_instruction_string_targets.push_back(*target);
            }
        }

        // OperandReferenceAnalyzer revisits every existing memory reference from the changed CodeUnit. This includes
        // value-derived DATA edges emitted earlier by Constant Propagation, whose target is not an explicit operand.
        if (const auto* outgoing_indices = context.reference_indices_from(address)) {
            const auto& existing_references = context.references();
            for (const std::size_t reference_index : *outgoing_indices) {
                if (reference_index >= existing_references.size()) {
                    continue;
                }
                const auto& reference = existing_references[reference_index];
                if (reference.reference_added_sequence > reference_sequence_cutoff) {
                    // Coalesced callbacks are replayed against the final context, so exclude relations that did not
                    // exist when this source callback ran; otherwise a stale CODE_ADDED batch can claim later strings.
                    ++existing_data_references_after_callback_skipped;
                    continue;
                }
                if (reference.kind != ReferenceKind::data || !context.image().find_memory_region(reference.target)) {
                    continue;
                }
                pending_instruction_string_targets.push_back(reference.target);
                ++existing_data_reference_targets_replayed;
                const auto source_flow = record.instruction.flow.kind;
                const bool source_is_call = source_flow == sleigh_runtime::FlowKind::conditional_call ||
                                            source_flow == sleigh_runtime::FlowKind::call ||
                                            source_flow == sleigh_runtime::FlowKind::indirect_call;
                const bool source_is_jump = source_flow == sleigh_runtime::FlowKind::branch ||
                                            source_flow == sleigh_runtime::FlowKind::conditional_branch ||
                                            source_flow == sleigh_runtime::FlowKind::indirect_branch;
                // x86 Constant Reference can attach a DATA relation to a LEA after code listing. Ghidra's Reference
                // callback evaluates that existing relation as an operand reference even though LEA reads no memory.
                const bool unspecified_non_flow = reference.access == ReferenceAccess::unspecified &&
                                                  !source_is_call && !source_is_jump;
                const bool disassemblable_candidate =
                    unspecified_non_flow && reference_target_is_disassemblable(context, reference.target);
                const bool calculation_candidate = unspecified_non_flow &&
                                                   is_used_for_calculation(*reference_instruction, reference.target);
                if (disassemblable_candidate && !calculation_candidate) {
                    subroutine_targets.insert(reference.target);
                    instruction_derived_subroutine_targets.insert(reference.target);
                    remember_diagnostic_candidate_source(reference.target, address);
                } else if (context.is_diagnostic_trace_address(reference.target)) {
                    const std::string_view reason =
                        (source_is_call || source_is_jump) ? "source_is_flow_instruction"
                        : reference.access != ReferenceAccess::unspecified ? "reference_access_is_read_or_write"
                        : calculation_candidate ? "value_used_for_calculation"
                                                : "target_not_disassemblable";
                    trace_reference_candidate(reference.target, address, "rejected", reason);
                }
            }
        }
        }
        }

        // The persisted query page belongs to the same revision-pinned Listing callback. Its references are already
        // committed facts and must be replayed for string/code-candidate decisions without adding them to the mutable
        // compatibility reference map or emitting duplicate project events.
        for (const auto& persisted : persisted_references) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                return;
            }
            if (persisted.instruction_index >= project_views.size())
                throw std::runtime_error("Reference received an outgoing relation outside its Listing batch");
            const auto& reference = persisted.reference;
            if (reference.kind != recode::core::ReferenceKind::data || !reference.target ||
                reference.target->space != recode::core::AddressSpaceId{"ram"})
                continue;
            const Address address = project_views[persisted.instruction_index].address;
            if (!std::ranges::binary_search(callback_addresses, address))
                continue;
            const auto instruction = context.instructions().find(address);
            const InstructionRecord* record_pointer =
                instruction != context.instructions().end() ? std::addressof(instruction->second) : nullptr;
            if (record_pointer == nullptr && transient_records != nullptr) {
                const auto transient = transient_records->find(address);
                if (transient != transient_records->end())
                    record_pointer = std::addressof(transient->second);
            }
            if (record_pointer == nullptr)
                throw std::runtime_error("Reference could not resolve a persisted outgoing-reference source at " +
                                         std::format("0x{:X}", address));
            if (reference.source.space != recode::core::AddressSpaceId{"ram"} ||
                reference.source.offset != address)
                continue;
            const Address target = reference.target->offset;
            if (!context.image().find_memory_region(target))
                continue;
            ++persisted_outgoing_references_replayed;
            pending_instruction_string_targets.push_back(target);

            const auto& record = *record_pointer;
            const sleigh_runtime::Instruction* reference_instruction = &record.instruction;
            std::optional<sleigh_runtime::Instruction> decoded_reference_instruction;
            if (!context.options().retain_decoded_pcode && instruction != context.instructions().end()) {
                auto decoded = context.decode(address);
                if (!decoded)
                    throw std::runtime_error("Reference could not re-decode compact persisted source at " +
                                             std::format("0x{:X}", address) + ": " + decoded.error().message);
                decoded_reference_instruction.emplace(std::move(*decoded));
                reference_instruction = &*decoded_reference_instruction;
                ++pcode_instructions_redecoded;
            }
            ++existing_data_reference_targets_replayed;
            const auto source_flow = record.instruction.flow.kind;
            const bool source_is_call = source_flow == sleigh_runtime::FlowKind::conditional_call ||
                                        source_flow == sleigh_runtime::FlowKind::call ||
                                        source_flow == sleigh_runtime::FlowKind::indirect_call;
            const bool source_is_jump = source_flow == sleigh_runtime::FlowKind::branch ||
                                        source_flow == sleigh_runtime::FlowKind::conditional_branch ||
                                        source_flow == sleigh_runtime::FlowKind::indirect_branch;
            const bool unspecified_non_flow = reference.access == recode::core::ReferenceAccess::unspecified &&
                                              !source_is_call && !source_is_jump;
            const bool disassemblable_candidate =
                unspecified_non_flow && reference_target_is_disassemblable(context, target);
            const bool calculation_candidate =
                unspecified_non_flow && is_used_for_calculation(*reference_instruction, target);
            if (disassemblable_candidate && !calculation_candidate) {
                subroutine_targets.insert(target);
                instruction_derived_subroutine_targets.insert(target);
                remember_diagnostic_candidate_source(target, address);
            } else if (context.is_diagnostic_trace_address(target)) {
                const std::string_view reason =
                    (source_is_call || source_is_jump) ? "source_is_flow_instruction"
                    : reference.access != recode::core::ReferenceAccess::unspecified
                        ? "reference_access_is_read_or_write"
                    : calculation_candidate ? "value_used_for_calculation"
                                            : "target_not_disassemblable";
                trace_reference_candidate(target, address, "rejected", reason);
            }
        }

        // References created by this callback also participate in its final string-overlap check. Keep the extension
        // source-local and append-only: pre-existing relations from later callbacks remain excluded by the event cut.
        const auto& references_after_callback = context.references();
        for (std::size_t reference_index = reference_count_before_callback;
             reference_index < references_after_callback.size(); ++reference_index) {
            const auto& reference = references_after_callback[reference_index];
            if (std::ranges::find(callback_addresses, reference.source) != callback_addresses.end()) {
                string_probe_sequence_cutoff =
                    std::max(string_probe_sequence_cutoff, reference.reference_added_sequence);
            }
        }

        // Every source edge from this callback is committed before the interior-reference probe runs, matching
        // `OperandReferenceAnalyzer.addedCore()` over one Ghidra AddressSet.
        for (const Address target : pending_instruction_string_targets) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                return;
            }
            static_cast<void>(probe_string_target(target, string_probe_sequence_cutoff));
        }
        // Commit callback consumption only after its references and string candidates are complete, so a cancelled
        // callback remains eligible for resumption when a later mapped edge arrives.
        for (const Address address : callback_addresses) {
            static_cast<void>(context.mark_reference_code_callback_processed(address,
                                                                              context.analysis_run_generation()));
        }
    };

    /// Replays the revision-pinned project Listing and same-run instruction overlay without a second project-sized index.
    /// @param reference_sequence_cutoff Latest relation visible to this broad callback.
    /// @remarks The Listing visitor retains at most 512 views. Persisted candidates are decoded into a transient
    /// batch only; it is released before the next page. This avoids both a project-sized instruction hydration and
    /// the old repeat-run blind spot where only `context.instructions()` was scanned.
    const auto process_project_full_rescan = [&](std::uint64_t reference_sequence_cutoff) {
        const auto& model_read_source = context.project_model_read_source();
        if (context.project_query() == nullptr &&
            (!model_read_source || !model_read_source->visit_listing_record_batches)) {
            // Preserve the original in-memory callback boundaries for standalone/initial compatibility contexts.
            // These contexts have no persisted Listing provider, so their ordered map is the canonical source.
            constexpr std::size_t listing_batch_size = 512U;
            std::optional<Address> cursor;
            for (;;) {
                if (cancellation.is_cancelled()) {
                    cancelled = true;
                    return;
                }
                const auto& instructions = context.instructions();
                auto instruction = cursor ? instructions.upper_bound(*cursor) : instructions.begin();
                if (instruction == instructions.end())
                    return;

                std::vector<Address> callback_addresses;
                callback_addresses.reserve(listing_batch_size);
                std::size_t scanned_rows{};
                while (instruction != instructions.end() && scanned_rows < listing_batch_size) {
                    if ((full_rescan_instruction_rows_examined & 0x3ffffU) == 0U &&
                        full_rescan_instruction_rows_examined != 0U) {
                        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                            .analyzer = "Reference",
                            .phase = "streaming local Listing sources",
                            .completed = full_rescan_instruction_rows_examined,
                            .total = instructions.size(),
                            .instructions_examined = full_rescan_instruction_rows_examined,
                            .references_examined = references_attempted,
                            .functions_examined = context.functions().size(),
                        });
                        if (cancellation.is_cancelled()) {
                            cancelled = true;
                            return;
                        }
                    }
                    cursor = instruction->first;
                    if (has_reference_candidate(instruction->second))
                        callback_addresses.push_back(instruction->first);
                    ++instruction;
                    ++scanned_rows;
                    ++full_rescan_instruction_rows_examined;
                }
                ++full_rescan_instruction_batch_count;
                if (!callback_addresses.empty())
                    process_instruction_sources(callback_addresses, reference_sequence_cutoff);
                if (cancelled)
                    return;
            }
        }

        std::map<Address, InstructionRecord> transient_records;
        const auto process_listing_page = [&](std::span<const ProjectListingInstructionView> instruction_views,
                                              std::span<const ProjectInstructionReference> persisted_references,
                                              std::size_t reference_page_offset, bool has_more_reference_pages)
            -> std::expected<void, std::string> {
                if (cancellation.is_cancelled()) {
                    cancelled = true;
                    return {};
                }
                if (reference_page_offset == 0U)
                    transient_records.clear();
                std::vector<Address> callback_addresses;
                callback_addresses.reserve(instruction_views.size());
                std::vector<bool> has_persisted_data_reference(instruction_views.size());
                for (const auto& persisted : persisted_references) {
                    if (persisted.instruction_index >= instruction_views.size())
                        return std::unexpected("Reference received an outgoing relation outside its Listing batch");
                    const auto& relation = persisted.reference;
                    if (relation.kind == recode::core::ReferenceKind::data && relation.target &&
                        relation.target->space == recode::core::AddressSpaceId{"ram"})
                        has_persisted_data_reference[persisted.instruction_index] = true;
                }
                if (reference_page_offset == 0U) {
                    for (std::size_t index{}; index < instruction_views.size(); ++index) {
                        const auto& view = instruction_views[index];
                        ++full_rescan_instruction_rows_examined;
                        if (view.local != nullptr) {
                            if (has_reference_candidate(*view.local) || has_persisted_data_reference[index])
                                callback_addresses.push_back(view.address);
                            continue;
                        }
                        if (view.persisted == nullptr ||
                            (!has_project_reference_candidate(*view.persisted) &&
                             !has_persisted_data_reference[index]))
                            continue;
                        auto decoded = context.decode(view.address);
                        if (!decoded || decoded->address != view.address)
                            return std::unexpected(
                                "Reference could not decode persisted Listing candidate at " +
                                std::format("0x{:X}", view.address) +
                                (decoded ? std::string{": decoded address did not match"}
                                         : std::string{": "} + decoded.error().message));
                        InstructionRecord record;
                        record.instruction = std::move(*decoded);
                        record.has_load_store_pcode = std::ranges::any_of(
                            record.instruction.pcode, [](const sleigh_runtime::PcodeOp& operation) {
                                return operation.opcode == sleigh_runtime::PcodeOpcode::load ||
                                       operation.opcode == sleigh_runtime::PcodeOpcode::store;
                            });
                        record.has_indirect_control_transfer_pcode = std::ranges::any_of(
                            record.instruction.pcode, [](const sleigh_runtime::PcodeOp& operation) {
                                return operation.opcode == sleigh_runtime::PcodeOpcode::branch_ind ||
                                       operation.opcode == sleigh_runtime::PcodeOpcode::call_ind;
                            });
                        if (!has_reference_candidate(record) && !has_persisted_data_reference[index])
                            continue;
                        transient_records.emplace(view.address, std::move(record));
                        callback_addresses.push_back(view.address);
                        ++pcode_instructions_redecoded;
                    }
                }
                for (const auto& persisted : persisted_references) {
                    const auto& relation = persisted.reference;
                    if (relation.kind != recode::core::ReferenceKind::data || !relation.target ||
                        relation.target->space != recode::core::AddressSpaceId{"ram"})
                        continue;
                    const Address source_address = instruction_views[persisted.instruction_index].address;
                    if (std::ranges::find(callback_addresses, source_address) == callback_addresses.end())
                        callback_addresses.push_back(source_address);
                }
                std::ranges::sort(callback_addresses);
                callback_addresses.erase(std::unique(callback_addresses.begin(), callback_addresses.end()),
                                         callback_addresses.end());
                if ((full_rescan_instruction_rows_examined & 0x3ffffU) == 0U &&
                    full_rescan_instruction_rows_examined != 0U) {
                    context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                        .analyzer = "Reference",
                        .phase = context.project_query() != nullptr ? "streaming persisted Listing sources"
                                                                    : "streaming local Listing sources",
                        .completed = full_rescan_instruction_rows_examined,
                        .total = 0U,
                        .instructions_examined = full_rescan_instruction_rows_examined,
                        .references_examined = references_attempted,
                        .functions_examined = context.functions().size(),
                    });
                    if (cancellation.is_cancelled()) {
                        cancelled = true;
                        return {};
                    }
                }
                if (reference_page_offset == 0U)
                    ++full_rescan_instruction_batch_count;
                if (!callback_addresses.empty())
                    process_instruction_sources(callback_addresses, reference_sequence_cutoff, &transient_records,
                                                instruction_views, persisted_references,
                                                reference_page_offset == 0U);
                static_cast<void>(has_more_reference_pages);
                return {};
            };
        const auto streamed = context.has_project_listing_instruction_reference_batches()
                                  ? context.visit_project_listing_instruction_reference_batches(process_listing_page)
                                  : context.visit_project_listing_instruction_view_batches(
                                        [&](std::span<const ProjectListingInstructionView> views) {
                                            return process_listing_page(views, {}, 0U, false);
                                        });
        if (!streamed) {
            const FunctionCandidateDecisionFacts facts{{"error", streamed.error()}};
            context.report_analyzer_diagnostic("reference.project_listing", facts);
            telemetry::log(telemetry::Severity::error, "analyzer",
                           "Reference could not stream the revision-pinned project Listing",
                           std::array{telemetry::Field{"recode.analyzer.error", streamed.error()}});
            throw std::runtime_error("Reference could not stream the revision-pinned project Listing: " +
                                     streamed.error());
        }
    };

    std::size_t subroutine_targets_examined{};
    std::size_t subroutine_instructions_disassembled{};
    std::size_t subroutine_found_code_bookmarks{};
    std::set<Address> completed_subroutine_targets;
    std::set<Address> targets_reaching_existing_function;
    const auto validate_and_disassemble_targets = [&](const std::set<Address>& targets,
                                                       bool preserve_table_callback_order) {
        std::set<Address> validated_targets;
        std::size_t targets_examined{};
        for (const Address target : targets) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            if (!completed_subroutine_targets.insert(target).second) {
                continue;
            }
            ++targets_examined;
            ++subroutine_targets_examined;
            if ((subroutine_targets_examined % 128U) == 0U) {
                context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                    .analyzer = "Reference",
                    .phase = "validating operand references as subroutine candidates",
                    .completed = targets_examined,
                    .total = targets.size(),
                    .instructions_examined = subroutine_instructions_proven,
                    .references_examined = references_attempted,
                    .functions_examined = context.functions().size(),
                });
            }
            const auto* owner = context.function_containing(target);
            const auto source_iterator = diagnostic_candidate_sources.find(target);
            const std::optional<Address> diagnostic_source = source_iterator == diagnostic_candidate_sources.end()
                                                                 ? std::nullopt
                                                                 : std::optional<Address>{source_iterator->second};
            if (owner != nullptr &&
                !(owner->entry == target && is_unexpanded_runtime_function_stub(context, target))) {
                ++subroutine_existing_code_rejections;
                trace_reference_candidate(target, diagnostic_source, "rejected", "owned_by_existing_function");
                continue;
            }
            if (context.instructions().contains(target)) {
                // Ghidra routes an already listed target through its existing-code check; it does not schedule decoding.
                ++subroutine_existing_code_rejections;
                trace_reference_candidate(target, diagnostic_source, "rejected", "already_listed_instruction");
                continue;
            }
            if (has_data_access_reference(context, target)) {
                ++subroutine_data_access_rejections;
                trace_reference_candidate(target, diagnostic_source, "rejected", "incoming_read_or_write_reference");
                continue;
            }
            const auto proof = prove_reference_subroutine(context, target, cancellation);
            subroutine_instructions_proven += proof.instruction_count;
            if (proof.cancelled) {
                cancelled = true;
                break;
            }
            ++subroutine_proofs_attempted;
            if (proof.valid) {
                validated_targets.insert(target);
                trace_reference_candidate(target, diagnostic_source, "accepted", "pseudo_subroutine_valid",
                                          proof.instruction_count);
                if (context.options().create_analysis_bookmarks &&
                    instruction_derived_subroutine_targets.contains(target) &&
                    context.add_bookmark(Bookmark{target, "Found Code", "Found code from operand reference"})) {
                    ++subroutine_found_code_bookmarks;
                }
                if (proof.reached_existing_function) {
                    targets_reaching_existing_function.insert(target);
                }
            } else {
                ++subroutine_proofs_rejected;
                trace_reference_candidate(target, diagnostic_source, "rejected", proof.rejection_reason,
                                          proof.instruction_count);
            }
        }

        // Ghidra's OperandReferenceAnalyzer queues one compound disassembly command at
        // REFERENCE_ANALYSIS.after().after(). CTA callback order still requires each table's decoded Listing to be
        // visible before Reference probes the next table, so table callbacks decode synchronously and defer only
        // their analyzer notifications to that command priority.
        // x86 Constant Reference Analysis and Constant Propagation share Ghidra's priority 596. They must consume
        // unowned code decoded from a pointer target; the floor still keeps earlier function-discovery and shared-
        // return phases closed, matching the Java analyzer's late Listing callback behavior.
        constexpr std::int32_t delayed_disassembly_priority = 596;
        if (!cancelled && !validated_targets.empty()) {
            std::vector<Address> scheduled_targets(validated_targets.begin(), validated_targets.end());
            if (preserve_table_callback_order) {
                std::vector<Address> newly_decoded_starts;
                newly_decoded_starts.reserve(scheduled_targets.size());
                std::size_t target_index{};
                for (const Address target : scheduled_targets) {
                    if (cancellation.is_cancelled()) {
                        cancelled = true;
                        break;
                    }
                    ++target_index;
                    const std::size_t decoded_before_target = subroutine_instructions_disassembled;
                    const DisassemblyFlowProgressHandler report_target_progress =
                        [&](const DisassemblyFlowProgress& progress) {
                            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                                .analyzer = "Reference",
                                .phase = "decoding one CTA table before the next callback",
                                .completed = target_index,
                                .total = scheduled_targets.size(),
                                .instructions_examined = decoded_before_target + progress.instructions_decoded,
                                .references_examined = references_attempted,
                                .functions_examined = context.functions().size(),
                            });
                        };
                    // Paired Java fixtures show that a callback reaching a known function can still trigger Shared
                    // Return analysis, while an unowned gap target discovered after that phase must not reopen it.
                    constexpr std::int32_t all_analyzer_priorities = 0;
                    const std::int32_t callback_priority_floor = targets_reaching_existing_function.contains(target)
                                                                     ? all_analyzer_priorities
                                                                     : delayed_disassembly_priority;
                    subroutine_instructions_disassembled += context.disassemble_flow_at_priority(
                        target, callback_priority_floor, &cancellation, report_target_progress,
                        [&](Address address, std::uint32_t) { newly_decoded_starts.push_back(address); });
                }
                if (!cancelled && !newly_decoded_starts.empty()) {
                    // Revisit each new source before the next CTA table so its read references participate in the
                    // subsequent table's string-overlap decision, as in Ghidra's separate codeDefined callbacks.
                    std::ranges::sort(newly_decoded_starts);
                    newly_decoded_starts.erase(std::unique(newly_decoded_starts.begin(), newly_decoded_starts.end()),
                                               newly_decoded_starts.end());
                    const std::array callback_events{
                        AnalysisEvent{EventKind::code_added, std::move(newly_decoded_starts), 0U, false}};
                    analyze(context, callback_events, cancellation);
                }
            } else {
                context.schedule_disassembly(scheduled_targets, delayed_disassembly_priority);
                subroutine_targets_scheduled += scheduled_targets.size();
                context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                    .analyzer = "Reference",
                    .phase = "scheduled validated operand code targets",
                    .completed = subroutine_targets_scheduled,
                    .total = subroutine_targets_examined,
                    .references_examined = references_attempted,
                    .functions_examined = context.functions().size(),
                });
            }
        }
    };

    /// Replays the address-set callbacks whose order matters to Reference string-overlap decisions.
    struct ReferenceCallbackStep {
        /// Callback family represented by this ordered step.
        enum class Kind : std::uint8_t {
            /// An instruction-source callback from one synchronous code-added run.
            code,
            /// A source-scoped revisit after an analyzer adds a mapped memory DATA reference.
            reference,
            /// One CTA table's `codeDefined(tableRange)` callback.
            table,
            /// A dependency mutation that requires the existing whole-listing refresh behavior.
            full_rescan,
        };
        /// Source callback family used by the replay loop.
        Kind kind{};
        /// First context mutation sequence represented by this callback.
        std::uint64_t sequence{};
        /// Non-owning event whose address slice belongs to this callback; it remains alive for the whole invocation.
        const AnalysisEvent* event{};
        /// First address index used by code/table callbacks in the event's address vector.
        std::size_t first_address_index{};
        /// Number of addresses in the callback's event slice.
        std::size_t address_count{};
        /// CTA table start for a table callback; zero for other callback kinds.
        Address table_start{};
        /// Last mutation sequence visible to this callback, used to replay only relations that already existed.
        std::uint64_t last_sequence{};
    };
    std::vector<ReferenceCallbackStep> callback_steps;
    AnalysisEvent legacy_code_callback{EventKind::code_added, {}, 0U, false};
    bool has_legacy_code_callback = false;
    for (const auto& event : events) {
        if (event.removed) {
            continue;
        }
        if (event.kind == EventKind::code_added) {
            if (event.address_batches.empty()) {
                if (!event.addresses.empty()) {
                    // Public callers predating callback metadata supply one coalesced event set; merge those slices
                    // instead of inventing boundaries that the source did not provide.
                    if (!has_legacy_code_callback || event.sequence < legacy_code_callback.sequence) {
                        legacy_code_callback.sequence = event.sequence;
                    }
                    legacy_code_callback.last_sequence = std::max(
                        legacy_code_callback.last_sequence,
                        event.last_sequence == 0U ? event.sequence : event.last_sequence);
                    legacy_code_callback.addresses.insert(legacy_code_callback.addresses.end(), event.addresses.begin(),
                                                          event.addresses.end());
                    has_legacy_code_callback = true;
                }
            } else {
                for (const auto& batch : event.address_batches) {
                    if (batch.address_count != 0U) {
                        callback_steps.push_back(ReferenceCallbackStep{ReferenceCallbackStep::Kind::code,
                                                                       batch.first_sequence, &event,
                                                                       batch.first_address_index, batch.address_count,
                                                                       0U, batch.last_sequence});
                    }
                }
            }
        } else if (event.kind == EventKind::reference_added) {
            if (!event.addresses.empty()) {
                callback_steps.push_back(ReferenceCallbackStep{ReferenceCallbackStep::Kind::reference,
                                                               event.sequence, &event, 0U,
                                                               event.addresses.size(), 0U, event.last_sequence});
            }
        } else if (event.kind == EventKind::address_table_added) {
            if (event.address_batches.empty()) {
                for (std::size_t index = 0U; index < event.addresses.size(); ++index) {
                    callback_steps.push_back(ReferenceCallbackStep{ReferenceCallbackStep::Kind::table, event.sequence,
                                                                   &event, index, 1U, event.addresses[index],
                                                                   event.last_sequence});
                }
            } else {
                for (const auto& batch : event.address_batches) {
                    const std::size_t batch_end = std::min(event.addresses.size(),
                                                           batch.first_address_index + batch.address_count);
                    for (std::size_t index = batch.first_address_index; index < batch_end; ++index) {
                        callback_steps.push_back(ReferenceCallbackStep{ReferenceCallbackStep::Kind::table,
                                                                       batch.first_sequence, &event, index, 1U,
                                                                       event.addresses[index], batch.last_sequence});
                    }
                }
            }
        }
    }
    if (has_legacy_code_callback) {
        callback_steps.push_back(ReferenceCallbackStep{ReferenceCallbackStep::Kind::code,
                                                       legacy_code_callback.sequence, &legacy_code_callback, 0U,
                                                       legacy_code_callback.addresses.size(), 0U,
                                                       legacy_code_callback.last_sequence});
    }
    if (events.empty()) {
        // Direct analyzer tests and explicit full scans have no scheduler callback history to replay.
        callback_steps.push_back(ReferenceCallbackStep{ReferenceCallbackStep::Kind::full_rescan, 0U, nullptr, 0U, 0U,
                                                       0U});
    } else if (full_reanalysis_event != events.end()) {
        const std::uint64_t sequence_cutoff = full_reanalysis_event->last_sequence != 0U
                                                  ? full_reanalysis_event->last_sequence
                                                  : full_reanalysis_event->sequence;
        callback_steps.push_back(ReferenceCallbackStep{ReferenceCallbackStep::Kind::full_rescan,
                                                       full_reanalysis_event->sequence, nullptr, 0U, 0U, 0U,
                                                       sequence_cutoff});
    } else if (broad_rescan) {
        const auto dependency_event = std::find_if(events.begin(), events.end(), [](const AnalysisEvent& event) {
            return !event.removed && (event.kind == EventKind::constant_added || event.kind == EventKind::external_added);
        });
        if (dependency_event != events.end()) {
            callback_steps.push_back(ReferenceCallbackStep{ReferenceCallbackStep::Kind::full_rescan,
                                                           dependency_event->sequence, nullptr, 0U, 0U, 0U,
                                                           dependency_event->sequence});
        }
    }
    std::ranges::stable_sort(callback_steps, {}, &ReferenceCallbackStep::sequence);

    // CTA's table-local callback must run at its source mutation sequence, before later table code is reflected into
    // the ReferenceManager-style overlap check. Its all-code disassemble(AddressSet) callback may emit several
    // discontiguous code-added runs, so consume adjacent code runs as one Reference source set until a table callback
    // establishes the next observation boundary.
    for (std::size_t step_index = 0U; step_index < callback_steps.size();) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        const auto& step = callback_steps[step_index];
        if (step.kind == ReferenceCallbackStep::Kind::code) {
            std::vector<Address> callback_addresses;
            std::uint64_t reference_sequence_cutoff{};
            std::size_t next_step_index = step_index;
            while (next_step_index < callback_steps.size() &&
                   callback_steps[next_step_index].kind == ReferenceCallbackStep::Kind::code) {
                const auto& code_step = callback_steps[next_step_index];
                const std::uint64_t code_step_cutoff =
                    code_step.last_sequence != 0U
                        ? code_step.last_sequence
                        : code_step.event != nullptr && code_step.event->last_sequence != 0U
                              ? code_step.event->last_sequence
                              : code_step.sequence;
                reference_sequence_cutoff = std::max(reference_sequence_cutoff, code_step_cutoff);
                if (code_step.event != nullptr) {
                    const std::size_t end = std::min(code_step.event->addresses.size(),
                                                     code_step.first_address_index + code_step.address_count);
                    for (std::size_t index = code_step.first_address_index; index < end; ++index) {
                        const Address address = code_step.event->addresses[index];
                        const auto instruction = context.instructions().find(address);
                        if (instruction != context.instructions().end() &&
                            has_reference_candidate(instruction->second)) {
                            callback_addresses.push_back(address);
                        }
                    }
                }
                ++next_step_index;
            }
            std::ranges::sort(callback_addresses);
            callback_addresses.erase(std::unique(callback_addresses.begin(), callback_addresses.end()),
                                     callback_addresses.end());
            process_instruction_sources(callback_addresses,
                                        reference_sequence_cutoff == 0U
                                            ? std::numeric_limits<std::uint64_t>::max()
                                            : reference_sequence_cutoff);
            if (cancelled) {
                break;
            }
            step_index = next_step_index;
            continue;
        }
        if (step.kind == ReferenceCallbackStep::Kind::reference) {
            std::vector<Address> callback_addresses;
            const std::size_t end = std::min(step.event->addresses.size(),
                                             step.first_address_index + step.address_count);
            callback_addresses.reserve(step.address_count);
            for (std::size_t index = step.first_address_index; index < end; ++index) {
                const Address address = step.event->addresses[index];
                if (reference_event_candidate_set.contains(address)) {
                    callback_addresses.push_back(address);
                }
            }
            const std::uint64_t reference_sequence_cutoff =
                step.last_sequence != 0U ? step.last_sequence
                                         : step.sequence == 0U ? std::numeric_limits<std::uint64_t>::max()
                                                               : step.sequence;
            process_instruction_sources(callback_addresses, reference_sequence_cutoff);
            if (cancelled) {
                break;
            }
            ++step_index;
            continue;
        }
        if (step.kind == ReferenceCallbackStep::Kind::full_rescan) {
            const std::uint64_t reference_sequence_cutoff =
                step.last_sequence != 0U ? step.last_sequence
                                         : step.sequence == 0U ? std::numeric_limits<std::uint64_t>::max()
                                                               : step.sequence;
            process_project_full_rescan(reference_sequence_cutoff);
            if (cancelled) {
                break;
            }
            ++step_index;
            continue;
        }
            const Address table_start = step.table_start;
            const auto table_iterator = changed_tables_by_start.find(table_start);
            if (table_iterator == changed_tables_by_start.end()) {
                ++step_index;
                continue;
            }
            const auto& table = *table_iterator->second;
            const std::uint64_t table_reference_sequence_cutoff =
                step.last_sequence != 0U
                    ? step.last_sequence
                    : step.sequence == 0U ? std::numeric_limits<std::uint64_t>::max() : step.sequence;
            checked_string_targets.clear();
            std::set<Address> table_subroutine_targets;
            std::vector<Address> table_string_targets;
            for (std::size_t index = 0U; index < table.targets.size(); ++index) {
                if (cancellation.is_cancelled()) {
                    cancelled = true;
                    break;
                }
                // Each table record owns the pointer-cell range passed to Ghidra's codeDefined callback.
                const Address source = table.address + static_cast<Address>(index * table.entry_size);
                const auto target = referenced_data_target(context, source);
                if (!target) {
                    continue;
                }
                ++cta_pointer_sources_examined;
                table_string_targets.push_back(*target);
                // Reference validates executable pointer targets in this callback without acting as Data Reference.
                const auto* owner = context.function_containing(*target);
                const bool provider_stub_target = owner != nullptr && owner->entry == *target &&
                                                  is_unexpanded_runtime_function_stub(context, *target);
                if (!context.instructions().contains(*target) && (owner == nullptr || provider_stub_target) &&
                    reference_target_is_disassemblable(context, *target) &&
                    !has_data_access_reference(context, *target)) {
                    table_subroutine_targets.insert(*target);
                    subroutine_targets.insert(*target);
                    ++cta_pointer_code_candidates;
                }
            }
            // As in Ghidra, all valid code destinations in this source set are known before string or pointer probes.
            for (const Address target : table_string_targets) {
                const auto result = probe_string_target(target, table_reference_sequence_cutoff);
                cta_pointer_strings_added += result.added ? 1U : 0U;
            }
            if (!cancelled) {
                validate_and_disassemble_targets(table_subroutine_targets, true);
            }
            if (cancelled) {
                break;
            }
            ++step_index;
    }

    subroutine_candidates = subroutine_targets.size();
    // Instruction-derived targets belong to the current code callback; CTA-derived targets were handled in table order.
    if (!cancelled) {
        validate_and_disassemble_targets(subroutine_targets, false);
    }
    if (!cancelled) {
        // Track even sources that Reference's candidate index omits, such as a bare LEA. A later x86 edge during this
        // same manager run may trigger a legitimate replay; the next manager run must recognize it as a late phase.
        for (const auto& event : events) {
            if (event.removed || event.kind != EventKind::code_added) {
                continue;
            }
            for (const Address address : event.addresses) {
                static_cast<void>(context.mark_reference_code_callback_processed(
                    address, context.analysis_run_generation()));
            }
        }
    }
    instructions_skipped_by_scope = context.instructions().size() - scoped_instructions;
    const auto flow_cache_after = context.instruction_flow_cache_statistics();
    const auto flow_cache_lookups = flow_cache_after.lookups - flow_cache_before.lookups;
    const auto flow_cache_hits = flow_cache_after.hits - flow_cache_before.hits;
    const auto flow_cache_misses = flow_cache_after.misses - flow_cache_before.misses;
    const auto flow_cache_evictions = flow_cache_after.evictions - flow_cache_before.evictions;
    span.attribute("recode.analyzer.flow_decode_cache.lookups", static_cast<std::int64_t>(flow_cache_lookups));
    span.attribute("recode.analyzer.flow_decode_cache.hits", static_cast<std::int64_t>(flow_cache_hits));
    span.attribute("recode.analyzer.flow_decode_cache.misses", static_cast<std::int64_t>(flow_cache_misses));
    span.attribute("recode.analyzer.flow_decode_cache.evictions", static_cast<std::int64_t>(flow_cache_evictions));
    span.attribute("recode.analyzer.flow_decode_cache.entries", static_cast<std::int64_t>(flow_cache_after.entries));
    span.attribute("recode.analyzer.broad_rescan", broad_rescan);
    span.attribute("recode.analyzer.scoped_instructions", static_cast<std::int64_t>(scoped_instructions));
    span.attribute("recode.analyzer.instructions_skipped_by_scope",
                   static_cast<std::int64_t>(instructions_skipped_by_scope));
    span.attribute("recode.analyzer.full_rescan_instruction_rows_examined",
                   static_cast<std::int64_t>(full_rescan_instruction_rows_examined));
    span.attribute("recode.analyzer.full_rescan_instruction_batch_count",
                   static_cast<std::int64_t>(full_rescan_instruction_batch_count));
    span.attribute("recode.analyzer.memory_operands_inspected", static_cast<std::int64_t>(memory_operands_inspected));
    span.attribute("recode.analyzer.address_operands_inspected", static_cast<std::int64_t>(address_operands_inspected));
    span.attribute("recode.analyzer.reference_free_lea_operands_skipped",
                   static_cast<std::int64_t>(reference_free_lea_operands_skipped));
    span.attribute("recode.analyzer.concrete_memory_operands", static_cast<std::int64_t>(concrete_memory_operands));
    span.attribute("recode.analyzer.printed_operand_fallbacks", static_cast<std::int64_t>(printed_operand_fallbacks));
    span.attribute("recode.analyzer.operand_resolution_failures", static_cast<std::int64_t>(operand_resolution_failures));
    span.attribute("recode.analyzer.pcode_load_store_inspected", static_cast<std::int64_t>(pcode_load_store_inspected));
    span.attribute("recode.analyzer.pcode_instructions_redecoded",
                   static_cast<std::int64_t>(pcode_instructions_redecoded));
    span.attribute("recode.analyzer.pcode_resolution_failures", static_cast<std::int64_t>(pcode_resolution_failures));
    span.attribute("recode.analyzer.external_call_references", static_cast<std::int64_t>(external_call_references));
    span.attribute("recode.analyzer.references_attempted", static_cast<std::int64_t>(references_attempted));
    span.attribute("recode.analyzer.references_added", static_cast<std::int64_t>(references_added));
    span.attribute("recode.analyzer.existing_data_reference_targets_replayed",
                   static_cast<std::int64_t>(existing_data_reference_targets_replayed));
    span.attribute("recode.analyzer.existing_data_references_after_callback_skipped",
                   static_cast<std::int64_t>(existing_data_references_after_callback_skipped));
    span.attribute("recode.analyzer.persisted_outgoing_references_replayed",
                   static_cast<std::int64_t>(persisted_outgoing_references_replayed));
    span.attribute("recode.analyzer.reference_added_sources_replayed",
                   static_cast<std::int64_t>(reference_added_sources_replayed));
    span.attribute("recode.analyzer.reference_added_sources_skipped_preexisting_code",
                   static_cast<std::int64_t>(reference_added_sources_skipped_preexisting_code));
    span.attribute("recode.analyzer.address_tables_changed", address_tables_changed);
    span.attribute("recode.analyzer.cta_pointer_sources_examined",
                   static_cast<std::int64_t>(cta_pointer_sources_examined));
    span.attribute("recode.analyzer.cta_pointer_strings_added",
                   static_cast<std::int64_t>(cta_pointer_strings_added));
    span.attribute("recode.analyzer.cta_pointer_code_candidates",
                   static_cast<std::int64_t>(cta_pointer_code_candidates));
    span.attribute("recode.analyzer.reference_pointer_targets_examined",
                   static_cast<std::int64_t>(reference_pointer_targets_examined));
    span.attribute("recode.analyzer.reference_pointer_targets_accepted",
                   static_cast<std::int64_t>(reference_pointer_targets_accepted));
    span.attribute("recode.analyzer.reference_pointer_data_added",
                   static_cast<std::int64_t>(reference_pointer_data_added));
    span.attribute("recode.analyzer.reference_pointer_references_added",
                   static_cast<std::int64_t>(reference_pointer_references_added));
    span.attribute("recode.analyzer.reference_pointer_incoming_relation_lookups",
                   static_cast<std::int64_t>(reference_pointer_incoming_relation_lookups));
    span.attribute("recode.analyzer.reference_pointer_incoming_relations_examined",
                   static_cast<std::int64_t>(reference_pointer_incoming_relations_examined));
    span.attribute("recode.analyzer.reference_pointer_code_candidates",
                   static_cast<std::int64_t>(reference_pointer_code_candidates));
    span.attribute("recode.analyzer.pointer_relocation_targets_indexed",
                   static_cast<std::int64_t>(pointer_relocation_targets_.size()));
    span.attribute("recode.analyzer.pointer_relocation_entries_indexed_this_call",
                   static_cast<std::int64_t>(pointer_relocation_entries_indexed));
    span.attribute("recode.analyzer.pointer_relocation_index_build_us",
                   static_cast<std::int64_t>(pointer_relocation_index_build_microseconds));
    span.attribute("recode.analyzer.string_reference_targets_checked",
                   static_cast<std::int64_t>(string_reference_targets_checked));
    span.attribute("recode.analyzer.ascii_string_candidates", static_cast<std::int64_t>(ascii_string_candidates));
    span.attribute("recode.analyzer.unicode_string_candidates", static_cast<std::int64_t>(unicode_string_candidates));
    span.attribute("recode.analyzer.reference_strings_added", static_cast<std::int64_t>(reference_strings_added));
    span.attribute("recode.analyzer.subroutine_candidates", static_cast<std::int64_t>(subroutine_candidates));
    span.attribute("recode.analyzer.subroutine_targets_scheduled",
                   static_cast<std::int64_t>(subroutine_targets_scheduled));
    span.attribute("recode.analyzer.subroutine_instructions_disassembled",
                   static_cast<std::int64_t>(subroutine_instructions_disassembled));
    span.attribute("recode.analyzer.subroutine_proofs_attempted",
                   static_cast<std::int64_t>(subroutine_proofs_attempted));
    span.attribute("recode.analyzer.subroutine_proofs_rejected",
                   static_cast<std::int64_t>(subroutine_proofs_rejected));
    span.attribute("recode.analyzer.subroutine_data_access_rejections",
                   static_cast<std::int64_t>(subroutine_data_access_rejections));
    span.attribute("recode.analyzer.subroutine_calculation_rejections",
                   static_cast<std::int64_t>(subroutine_calculation_rejections));
    span.attribute("recode.analyzer.subroutine_existing_code_rejections",
                   static_cast<std::int64_t>(subroutine_existing_code_rejections));
    span.attribute("recode.analyzer.subroutine_instructions_proven",
                   static_cast<std::int64_t>(subroutine_instructions_proven));
    span.attribute("recode.analyzer.found_code_bookmarks_added",
                   static_cast<std::int64_t>(subroutine_found_code_bookmarks));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const char* outcome = "no_reference_changes";
    if (cancelled) {
        outcome = "cancelled";
    } else if (references_added != 0U || subroutine_targets_scheduled != 0U ||
               subroutine_instructions_disassembled != 0U || reference_pointer_data_added != 0U) {
        // Keep queued and synchronously decoded CTA paths distinct in traces so a callback-order regression is
        // visible without inferring whether Reference mutated the Listing during its own invocation.
        outcome = subroutine_targets_scheduled != 0U ? "references_or_subroutine_code_scheduled"
                                                     : "references_or_subroutine_code_added";
    }
    span.result(outcome);
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : references_added != 0U ? telemetry::Severity::info : telemetry::Severity::debug,
                   "analyzer", "Operand and p-code reference analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.references_attempted",
                                               static_cast<std::int64_t>(references_attempted)},
                              telemetry::Field{"recode.analyzer.references_added",
                                               static_cast<std::int64_t>(references_added)},
                              telemetry::Field{"recode.analyzer.existing_data_reference_targets_replayed",
                                               static_cast<std::int64_t>(existing_data_reference_targets_replayed)},
                              telemetry::Field{"recode.analyzer.cta_pointer_sources_examined",
                                               static_cast<std::int64_t>(cta_pointer_sources_examined)},
                              telemetry::Field{"recode.analyzer.cta_pointer_strings_added",
                                               static_cast<std::int64_t>(cta_pointer_strings_added)},
                              telemetry::Field{"recode.analyzer.cta_pointer_code_candidates",
                                               static_cast<std::int64_t>(cta_pointer_code_candidates)},
                              telemetry::Field{"recode.analyzer.reference_pointer_targets_examined",
                                               static_cast<std::int64_t>(reference_pointer_targets_examined)},
                              telemetry::Field{"recode.analyzer.reference_pointer_targets_accepted",
                                               static_cast<std::int64_t>(reference_pointer_targets_accepted)},
                              telemetry::Field{"recode.analyzer.reference_pointer_data_added",
                                               static_cast<std::int64_t>(reference_pointer_data_added)},
                              telemetry::Field{"recode.analyzer.reference_pointer_references_added",
                                               static_cast<std::int64_t>(reference_pointer_references_added)},
                              telemetry::Field{"recode.analyzer.reference_pointer_incoming_relation_lookups",
                                               static_cast<std::int64_t>(reference_pointer_incoming_relation_lookups)},
                              telemetry::Field{"recode.analyzer.reference_pointer_incoming_relations_examined",
                                               static_cast<std::int64_t>(reference_pointer_incoming_relations_examined)},
                              telemetry::Field{"recode.analyzer.reference_pointer_code_candidates",
                                               static_cast<std::int64_t>(reference_pointer_code_candidates)},
                               telemetry::Field{"recode.analyzer.string_reference_targets_checked",
                                                static_cast<std::int64_t>(string_reference_targets_checked)},
                               telemetry::Field{"recode.analyzer.ascii_string_candidates",
                                                static_cast<std::int64_t>(ascii_string_candidates)},
                               telemetry::Field{"recode.analyzer.unicode_string_candidates",
                                                static_cast<std::int64_t>(unicode_string_candidates)},
                               telemetry::Field{"recode.analyzer.reference_strings_added",
                                                static_cast<std::int64_t>(reference_strings_added)},
                              telemetry::Field{"recode.analyzer.reference_free_lea_operands_skipped",
                                               static_cast<std::int64_t>(reference_free_lea_operands_skipped)},
                              telemetry::Field{"recode.analyzer.subroutine_candidates",
                                               static_cast<std::int64_t>(subroutine_candidates)},
                              telemetry::Field{"recode.analyzer.subroutine_proofs_attempted",
                                               static_cast<std::int64_t>(subroutine_proofs_attempted)},
                              telemetry::Field{"recode.analyzer.subroutine_proofs_rejected",
                                               static_cast<std::int64_t>(subroutine_proofs_rejected)},
                              telemetry::Field{"recode.analyzer.subroutine_data_access_rejections",
                                               static_cast<std::int64_t>(subroutine_data_access_rejections)},
                              telemetry::Field{"recode.analyzer.subroutine_calculation_rejections",
                                               static_cast<std::int64_t>(subroutine_calculation_rejections)},
                              telemetry::Field{"recode.analyzer.subroutine_existing_code_rejections",
                                               static_cast<std::int64_t>(subroutine_existing_code_rejections)},
                              telemetry::Field{"recode.analyzer.subroutine_instructions_proven",
                                               static_cast<std::int64_t>(subroutine_instructions_proven)},
                              telemetry::Field{"recode.analyzer.subroutine_targets_scheduled",
                                               static_cast<std::int64_t>(subroutine_targets_scheduled)},
                              telemetry::Field{"recode.analyzer.subroutine_instructions_disassembled",
                                               static_cast<std::int64_t>(subroutine_instructions_disassembled)},
                              telemetry::Field{"recode.analyzer.flow_decode_cache_lookups",
                                               static_cast<std::int64_t>(flow_cache_lookups)},
                              telemetry::Field{"recode.analyzer.flow_decode_cache_hits",
                                               static_cast<std::int64_t>(flow_cache_hits)},
                              telemetry::Field{"recode.analyzer.flow_decode_cache_misses",
                                               static_cast<std::int64_t>(flow_cache_misses)},
                              telemetry::Field{"recode.analyzer.flow_decode_cache_evictions",
                                               static_cast<std::int64_t>(flow_cache_evictions)},
                              telemetry::Field{"recode.analyzer.found_code_bookmarks_added",
                                               static_cast<std::int64_t>(subroutine_found_code_bookmarks)},
                              telemetry::Field{"recode.analyzer.pcode_resolution_failures",
                                               static_cast<std::int64_t>(pcode_resolution_failures)}});
}

} // namespace recode::analyzer
