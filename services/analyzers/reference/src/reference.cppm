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

    /// Creates memory references for changed code and refreshes dependencies when constants or external symbols change.
    /// @param context Listing state, PE mappings, propagated constants, and reference insertion API.
    /// @param events Scheduler events bounding code scans or invalidating dependent references.
    /// @param cancellation Token that stops processing before another instruction is visited.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;

private:
    /// Context owning the append-only indexes used to avoid rebuilding them after every event batch.
    const AnalysisContext* indexed_context_{};
    /// Number of constant facts already represented in the path-stable lookup buckets.
    std::size_t indexed_fact_count_{};
    /// Hash buckets mapping each function/storage identity to append-ordered fact positions.
    std::unordered_multimap<std::size_t, std::size_t> constant_fact_index_;
    /// Sorted instruction addresses that can emit explicit-memory or p-code load/store references.
    std::vector<Address> reference_candidate_addresses_;
    /// Marks whether the initial reference-producing instruction inventory is complete.
    bool candidate_index_initialized_{};
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Maps path-stable facts by their owning function and p-code storage, retaining original append positions.
using ConstantFactLocationIndex = std::unordered_multimap<std::size_t, std::size_t>;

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

/// Recognizes either printed operand of an x86 LEA that computes an address without creating a Listing reference.
/// @param instruction Decoded instruction whose address-generation semantics determine Listing reference presence.
/// @param operand Operand candidate whose value might otherwise be promoted to a data reference.
/// @return True for LEA's destination or effective-address operand; Ghidra's Reference analyzer has no reference row.
[[nodiscard]] bool is_reference_free_lea_operand(const sleigh_runtime::Instruction& instruction,
                                                 const sleigh_runtime::Operand& operand) {
    return instruction.mnemonic == "LEA" &&
           (operand.kind == sleigh_runtime::OperandKind::address || is_memory_operand(operand));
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

/// Resolves a p-code address operand into a mapped preferred virtual address.
/// @param context Analysis listing, PE mapping, owning-function membership, and retained fact vector.
/// @param source Instruction address used to bound path-stable facts to preceding observations.
/// @param value P-code storage value that may directly encode or receive an address.
/// @param constant_fact_index Hash buckets containing only path-stable facts, grouped by function and varnode.
/// @return A mapped VA when direct decoding or the newest usable preceding fact resolves the operand.
[[nodiscard]] std::optional<Address> resolve_memory_value(const AnalysisContext& context, Address source,
                                                          const sleigh_runtime::Varnode& value,
                                                          const ConstantFactLocationIndex& constant_fact_index) {
    if (value.space == "const") {
        const auto translated = context.image().rva_to_va(static_cast<pe::Rva>(value.offset));
        if (translated && context.image().find_memory_region(*translated)) {
            return *translated;
        }
    }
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
        std::optional<Address> resolved_fact_target;
        if (context.image().find_memory_region(fact.value)) {
            resolved_fact_target = fact.value;
        } else if (const auto translated = context.image().rva_to_va(static_cast<pe::Rva>(fact.value));
                   translated && context.image().find_memory_region(*translated)) {
            resolved_fact_target = *translated;
        }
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

/// Resolves an explicit instruction operand address as VA or image-relative RVA.
[[nodiscard]] std::optional<Address> operand_address(const AnalysisContext& context, std::uint64_t value) {
    if (context.image().find_memory_region(value)) {
        return value;
    }
    const auto translated = context.image().rva_to_va(static_cast<pe::Rva>(value));
    if (translated && context.image().find_memory_region(*translated)) {
        return *translated;
    }
    return std::nullopt;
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
            if (source_operand != operand_index) {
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
        return proof;
    }

    std::deque<Address> pending{entry};
    std::unordered_set<Address> visited;
    std::map<Address, Address> extents;
    while (!pending.empty() && proof.instruction_count < maximum_instructions) {
        if (cancellation.is_cancelled()) {
            proof.valid = false;
            proof.cancelled = true;
            return proof;
        }
        const Address address = pending.front();
        pending.pop_front();
        if (!visited.insert(address).second) {
            continue;
        }
        if (!reference_target_is_disassemblable(context, address)) {
            proof.valid = false;
            return proof;
        }
        const auto decoded = context.decode(address);
        if (!decoded || decoded->length == 0U ||
            decoded->length - 1U > std::numeric_limits<Address>::max() - address) {
            proof.valid = false;
            return proof;
        }
        const Address end = address + static_cast<Address>(decoded->length - 1U);
        const auto next_extent = extents.lower_bound(address);
        if ((next_extent != extents.end() && end >= next_extent->first) ||
            (next_extent != extents.begin() && std::prev(next_extent)->second >= address)) {
            proof.valid = false;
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
                return proof;
            }
            if (kind == sleigh_runtime::FlowKind::conditional_branch || decoded->flow.has_fallthrough) {
                const auto next = reference_fallthrough(address, decoded->length);
                if (!next) {
                    proof.valid = false;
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
            return proof;
        }
    }

    // When no already-known function provides corroboration, Ghidra rejects a one-instruction code pointer.
    if (proof.instruction_count == 1U && !proof.reached_existing_function) {
        proof.valid = false;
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
                return proof;
            }
            const Address data_end = data->first + static_cast<Address>(data->second.size - 1U);
            if (data_end >= start) {
                proof.valid = false;
                return proof;
            }
        }
        if (start != entry) {
            const auto* incoming = context.reference_indices_to(start);
            if (incoming != nullptr && !incoming->empty()) {
                proof.valid = false;
                return proof;
            }
        }
        for (Address interior = start; interior < end;) {
            ++interior;
            const auto* incoming = context.reference_indices_to(interior);
            if (incoming != nullptr && !incoming->empty()) {
                proof.valid = false;
                return proof;
            }
        }
    }
    return proof;
}

} // namespace

/// Returns the Reference analyzer priority and code-event contract.
AnalyzerDescriptor ReferenceAnalyzer::descriptor() const {
    return {"Reference",
            600,
            {EventKind::code_added, EventKind::constant_added, EventKind::external_added},
            {"Constant Propagation"}};
}

/// Materializes direct memory references represented by typed operands and decoded p-code.
/// @param context Listing state, PE mappings, propagated constants, and reference insertion API.
/// @param events Exact code additions or dependency changes that determine which instructions must be revisited.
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
    std::size_t subroutine_candidates{};
    std::size_t subroutine_proofs_attempted{};
    std::size_t subroutine_proofs_rejected{};
    std::size_t subroutine_data_access_rejections{};
    std::size_t subroutine_calculation_rejections{};
    std::size_t subroutine_existing_code_rejections{};
    std::size_t subroutine_instructions_proven{};
    std::size_t subroutine_instructions_disassembled{};
    std::size_t indexed_constant_facts{};
    std::uint64_t constant_fact_index_build_microseconds{};
    bool broad_rescan = events.empty();
    bool cancelled = false;
    if (!context.options().reference) {
        span.result("disabled");
        return;
    }
    const auto constant_fact_index_started = std::chrono::steady_clock::now();
    const auto& constant_facts = context.constant_facts();
    const bool reset_indexes = events.empty() || indexed_context_ != &context || indexed_fact_count_ > constant_facts.size();
    if (reset_indexes) {
        // A new context or direct full-scan call must not reuse fact positions or instruction candidates.
        indexed_context_ = &context;
        indexed_fact_count_ = 0U;
        constant_fact_index_.clear();
        reference_candidate_addresses_.clear();
        candidate_index_initialized_ = false;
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
    if (!candidate_index_initialized_) {
        for (const auto& [address, record] : context.instructions()) {
            if (has_reference_candidate(record)) {
                reference_candidate_addresses_.push_back(address);
            }
        }
        candidate_index_initialized_ = true;
    }
    std::set<Address> new_candidate_set;
    broad_rescan = events.empty();
    for (const auto& event : events) {
        if (event.kind == EventKind::constant_added || event.kind == EventKind::external_added) {
            // These dependencies can alter resolved targets or reference kinds beyond the incoming source address.
            broad_rescan = true;
        }
        if (event.kind != EventKind::code_added) {
            continue;
        }
        for (const Address address : event.addresses) {
            const auto instruction = context.instructions().find(address);
            if (instruction == context.instructions().end() || !has_reference_candidate(instruction->second)) {
                continue;
            }
            new_candidate_set.insert(address);
        }
    }
    std::vector<Address> new_candidate_addresses(new_candidate_set.begin(), new_candidate_set.end());
    if (!new_candidate_addresses.empty()) {
        std::vector<Address> merged_candidates;
        merged_candidates.reserve(reference_candidate_addresses_.size() + new_candidate_addresses.size());
        std::merge(reference_candidate_addresses_.begin(), reference_candidate_addresses_.end(),
                   new_candidate_addresses.begin(), new_candidate_addresses.end(),
                   std::back_inserter(merged_candidates));
        merged_candidates.erase(std::unique(merged_candidates.begin(), merged_candidates.end()), merged_candidates.end());
        reference_candidate_addresses_ = std::move(merged_candidates);
    }
    const auto& candidate_addresses = broad_rescan ? reference_candidate_addresses_ : new_candidate_addresses;
    std::set<Address> subroutine_targets;
    for (const Address address : candidate_addresses) {
        const auto instruction = context.instructions().find(address);
        if (instruction == context.instructions().end()) {
            continue;
        }
        const auto& record = instruction->second;
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++scoped_instructions;
        const sleigh_runtime::Instruction* reference_instruction = &record.instruction;
        std::optional<sleigh_runtime::Instruction> decoded_reference_instruction;
        if (!context.options().retain_decoded_pcode) {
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
                // Ghidra's x86 Listing leaves LEA address expressions without a ReferenceManager row; synthesizing one
                // here incorrectly turns an address calculation into a pointer-to-code discovery chain.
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
                    const bool external =
                        std::any_of(context.external_symbols().begin(), context.external_symbols().end(),
                                    [&](const ExternalSymbol& symbol) { return symbol.iat_address == *target; });
                    const bool call_flow = flow_kind == sleigh_runtime::FlowKind::conditional_call ||
                                           flow_kind == sleigh_runtime::FlowKind::call ||
                                           flow_kind == sleigh_runtime::FlowKind::indirect_call;
                    const bool jump_flow = flow_kind == sleigh_runtime::FlowKind::branch ||
                                           flow_kind == sleigh_runtime::FlowKind::conditional_branch ||
                                           flow_kind == sleigh_runtime::FlowKind::indirect_branch;
                    // Ghidra consumes address references already attached to an instruction but skips flow references.
                    if (address_operand && (call_flow || jump_flow)) {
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

                    if (!call_flow && !jump_flow && access == ReferenceAccess::unspecified &&
                        reference_target_is_disassemblable(context, *target) &&
                        !is_used_for_calculation(*reference_instruction, *target)) {
                        subroutine_targets.insert(*target);
                    } else if (!call_flow && !jump_flow && access == ReferenceAccess::unspecified &&
                               is_used_for_calculation(*reference_instruction, *target)) {
                        ++subroutine_calculation_rejections;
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
            const bool external =
                std::any_of(context.external_symbols().begin(), context.external_symbols().end(),
                            [&](const ExternalSymbol& symbol) { return symbol.iat_address == *target; });
            const bool call_flow = record.instruction.flow.kind == sleigh_runtime::FlowKind::conditional_call ||
                                   record.instruction.flow.kind == sleigh_runtime::FlowKind::call ||
                                   record.instruction.flow.kind == sleigh_runtime::FlowKind::indirect_call;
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
        }
    }

    subroutine_candidates = subroutine_targets.size();
    std::set<Address> validated_subroutine_targets;
    std::size_t subroutine_targets_examined{};
    for (const Address target : subroutine_targets) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++subroutine_targets_examined;
        if ((subroutine_targets_examined % 128U) == 0U) {
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Reference",
                .phase = "validating operand references as subroutine candidates",
                .completed = subroutine_targets_examined,
                .total = subroutine_candidates,
                .instructions_examined = subroutine_instructions_proven,
                .references_examined = references_attempted,
                .functions_examined = context.functions().size(),
            });
        }
        if (context.function_containing(target) != nullptr) {
            ++subroutine_existing_code_rejections;
            continue;
        }
        if (context.instructions().contains(target)) {
            // Ghidra routes an already listed target through its existing-code check; it does not schedule decoding.
            ++subroutine_existing_code_rejections;
            continue;
        }
        if (has_data_access_reference(context, target)) {
            ++subroutine_data_access_rejections;
            continue;
        }
        const auto proof = prove_reference_subroutine(context, target, cancellation);
        subroutine_instructions_proven += proof.instruction_count;
        if (proof.cancelled) {
            cancelled = true;
            break;
        }
        ++subroutine_proofs_attempted;
        if (!proof.valid) {
            ++subroutine_proofs_rejected;
            continue;
        }
        validated_subroutine_targets.insert(target);
    }

    // OperandReferenceAnalyzer schedules validated targets for later disassembly and deliberately does not create
    // functions from them. Code-added events therefore let FunctionAnalyzer and the other normal consumers decide.
    std::size_t validated_target_index{};
    for (const Address target : validated_subroutine_targets) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++validated_target_index;
        if (!context.instructions().contains(target)) {
            const std::size_t previously_disassembled = subroutine_instructions_disassembled;
            const DisassemblyFlowProgressHandler report_target_progress =
                [&](const DisassemblyFlowProgress& progress) {
                    context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                        .analyzer = "Reference",
                        .phase = "disassembling validated operand code targets",
                        .completed = validated_target_index,
                        .total = validated_subroutine_targets.size(),
                        .instructions_examined = previously_disassembled + progress.instructions_decoded,
                        .references_examined = references_attempted,
                        .functions_examined = context.functions().size(),
                    });
                };
            subroutine_instructions_disassembled +=
                context.disassemble_flow(target, &cancellation, report_target_progress);
        }
    }
    instructions_skipped_by_scope = context.instructions().size() - scoped_instructions;
    span.attribute("recode.analyzer.broad_rescan", broad_rescan);
    span.attribute("recode.analyzer.scoped_instructions", static_cast<std::int64_t>(scoped_instructions));
    span.attribute("recode.analyzer.instructions_skipped_by_scope",
                   static_cast<std::int64_t>(instructions_skipped_by_scope));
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
    span.attribute("recode.analyzer.subroutine_candidates", static_cast<std::int64_t>(subroutine_candidates));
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
    span.attribute("recode.analyzer.subroutine_instructions_disassembled",
                   static_cast<std::int64_t>(subroutine_instructions_disassembled));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled"
                                   : references_added != 0U || subroutine_instructions_disassembled != 0U
                                         ? "references_or_subroutine_code_added"
                                         : "no_reference_changes";
    span.result(outcome);
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : references_added != 0U ? telemetry::Severity::info : telemetry::Severity::debug,
                   "analyzer", "Operand and p-code reference analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.references_attempted",
                                               static_cast<std::int64_t>(references_attempted)},
                              telemetry::Field{"recode.analyzer.references_added",
                                               static_cast<std::int64_t>(references_added)},
                              telemetry::Field{"recode.analyzer.reference_free_lea_operands_skipped",
                                               static_cast<std::int64_t>(reference_free_lea_operands_skipped)},
                              telemetry::Field{"recode.analyzer.subroutine_candidates",
                                               static_cast<std::int64_t>(subroutine_candidates)},
                              telemetry::Field{"recode.analyzer.subroutine_proofs_attempted",
                                               static_cast<std::int64_t>(subroutine_proofs_attempted)},
                              telemetry::Field{"recode.analyzer.subroutine_instructions_disassembled",
                                               static_cast<std::int64_t>(subroutine_instructions_disassembled)},
                              telemetry::Field{"recode.analyzer.pcode_resolution_failures",
                                               static_cast<std::int64_t>(pcode_resolution_failures)}});
}

} // namespace recode::analyzer
