// Module purpose: Finds new function starts in executable bytes by combining repeated instruction shapes with bounded
// flow proofs. It owns the late, opt-in candidate search while delegating Listing mutations to the shared analyzer
// context; independent Sleigh runtimes compute bounded signature windows concurrently, then the caller validates and
// materializes candidates in ascending order before returning control to the manager.
export module analyzer_aggressive_instruction_finder;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns the Aggressive Instruction Finder analyzer declaration and implementation.
export namespace recode::analyzer {

namespace telemetry = recode::observability::telemetry;
class AggressiveInstructionFinderAnalyzer final : public Analyzer {
public:
    /// Creates the analyzer with bounded candidate batches and an optional private-decoder worker count.
    /// @param maximum_candidates_per_invocation Positive discovery limit; zero is clamped to one to ensure progress.
    /// @param shape_decode_workers Worker count for read-only signature scans; zero selects up to four available cores.
    AggressiveInstructionFinderAnalyzer(std::size_t maximum_candidates_per_invocation = 128U,
                                        std::size_t shape_decode_workers = 0U);

    /// Returns the late, opt-in aggressive finder contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Searches undefined executable bytes for repeated, valid function starts.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;

    /// Applies the instruction mask before a decoded instruction participates in a repeated-start signature.
    /// @param instruction Decoded instruction whose fixed bits define its Ghidra-compatible signature bytes.
    /// @return The instruction bytes with relocatable and context-dependent bits cleared.
    [[nodiscard]] static std::vector<std::uint8_t>
    masked_instruction_bytes(const sleigh_runtime::Instruction& instruction);

    /// Resets the residual-address cursor after one analysis lifecycle ends.
    /// @param context Context whose one-time scan state is no longer eligible for callbacks.
    /// @param cancelled True when the manager stopped the scan before its residual set was exhausted.
    void analysis_ended(AnalysisContext& context, bool cancelled) override;

private:
    /// Clears cached frequencies and one-time executable-range continuation state.
    void reset_search_state();

    /// Context whose memory map and function signatures own the retained scan cursor.
    const AnalysisContext* scan_context_{};
    /// Index of the first executable region that still contains an unscanned address.
    std::size_t next_region_index_{};
    /// First address not consumed by the prior scan, meaningful within `next_region_index_`.
    Address next_scan_address_{};
    /// Total executable address count used to report cumulative scan progress.
    std::uint64_t total_scan_addresses_{};
    /// Number of executable addresses already consumed by the residual scan.
    std::uint64_t scanned_addresses_{};
    /// Function count at the last signature-frequency rebuild, matching Ghidra's ten-percent refresh rule.
    std::size_t last_frequency_function_count_{};
    /// Cached masked-byte signatures reused until the known function population grows by more than ten percent.
    std::map<std::vector<std::uint8_t>, std::size_t> start_frequencies_;
    /// Code addresses emitted by the last candidate disassembly that authorize exactly one continuation pass.
    std::unordered_set<Address> continuation_code_addresses_;
    /// Whether the executable residual set has been initialized for the current context.
    bool scan_initialized_{};
    /// Whether the one-time residual set has been exhausted or rejected by its initial safety gates.
    bool scan_complete_{};
    /// Maximum candidates materialized before the manager processes accumulated code events.
    std::size_t maximum_candidates_per_invocation_{};
    /// Maximum parallel signature decoders selected once from the requested/hardware worker count.
    std::size_t shape_decode_worker_count_{};
    /// Independent mutable Sleigh translators; each is used by one async signature worker at a time.
    std::vector<sleigh_runtime::Decoder> shape_decode_workers_;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace {

/// Describes one decoded instruction range retained by pseudo-flow validation.
struct InstructionExtent {
    /// First byte owned by the decoded instruction.
    Address start{};
    /// Number of bytes owned by the decoded instruction.
    std::size_t length{};
};

/// Describes the bounded pseudo-flow validation result for one candidate.
struct CandidateProof {
    /// Instruction ranges decoded during proof, reused by later overlap validation.
    std::vector<InstructionExtent> instructions;
    /// Number of unique flow instructions accepted before proof termination.
    std::size_t count{};
    /// Whether the body contains a call or a branch to already-listed code.
    bool adds_information{};
    /// Whether every decoded flow and instruction met the conservative proof rules.
    bool valid{true};
};

/// Holds the masked bytes and length needed to build a two-instruction start signature.
struct ShapeInstruction {
    /// Exact program address represented by this shape, used to reject ring-cache collisions.
    Address address{};
    /// Ghidra-compatible fixed instruction bytes after applying the Sleigh instruction mask.
    std::vector<std::uint8_t> masked_bytes;
    /// Decoded byte length used both in the key and to find the following instruction.
    std::size_t length{};
};

/// Applies a Sleigh constructor mask without requiring callers to materialize a complete decoded instruction.
/// @param bytes Exact instruction bytes from the parsed constructor.
/// @param instruction_mask Fixed-bit mask returned by the same Sleigh parser.
/// @return Masked bytes used by the repeated-start signature.
[[nodiscard]] std::vector<std::uint8_t> masked_bytes(std::span<const std::uint8_t> bytes,
                                                     std::span<const std::uint8_t> instruction_mask);

/// Reuses each look-ahead decode when the byte scan later reaches that exact address.
/// The fixed ring bounds temporary memory, and exact-address checks make collisions an ordinary cache miss.
struct ShapeDecodeLookaheadCache {
    /// Number of future instruction addresses retained in the small ring.
    static constexpr std::size_t capacity = 64U;

    /// Bounded address-tagged decoded shapes; overwriting an entry only loses a possible reuse.
    std::array<std::optional<ShapeInstruction>, capacity> entries{};
    /// Number of look-ahead shapes reused at their exact address during one analyzer invocation.
    std::size_t hits{};
    /// Number of fresh Sleigh decodes requested by the shape scan during one invocation.
    std::size_t decode_attempts{};

    /// Gets a shape from the listing, the ring, or Sleigh while optionally consuming a ring entry.
    /// @param context Analysis state providing authoritative listing records and instruction decoding.
    /// @param address Exact address whose mnemonic and length form part of a candidate key.
    /// @param consume_cached Whether a matching ring entry can be cleared because the byte scan reached it.
    /// @param address_known_undefined True when the monotonic scan cursor already proved no listing instruction owns it.
    /// @param worker_decoder Optional isolated decoder used only during immutable parallel signature prefetch.
    /// @return The address-tagged shape, or no value when decoding the address fails.
    [[nodiscard]] std::optional<ShapeInstruction> read(AnalysisContext& context, Address address,
                                                       bool consume_cached, bool address_known_undefined,
                                                       sleigh_runtime::Decoder* worker_decoder = nullptr) {
        auto& slot = entries[static_cast<std::size_t>(address % capacity)];
        if (!address_known_undefined) {
            const auto listed = context.instructions().find(address);
            if (listed != context.instructions().end()) {
                if (slot && slot->address == address) {
                    slot.reset();
                }
                return ShapeInstruction{address,
                                        AggressiveInstructionFinderAnalyzer::masked_instruction_bytes(
                                            listed->second.instruction),
                                        listed->second.instruction.length};
            }
        }
        if (slot && slot->address == address) {
            ++hits;
            const ShapeInstruction result = *slot;
            if (consume_cached) {
                slot.reset();
            }
            return result;
        }
        ++decode_attempts;
        // Private worker decoders avoid the shared translator mutex; serial callers keep the context-owned decoder.
        auto decoded = worker_decoder == nullptr ? context.decode_shape(address)
                                                 : context.decode_shape(address, *worker_decoder);
        if (!decoded) {
            return std::nullopt;
        }
        return ShapeInstruction{address, masked_bytes(decoded->bytes, decoded->instruction_mask), decoded->length};
    }

    /// Retains the second instruction so a later scan iteration can reuse its decoded shape.
    /// @param instruction Successfully decoded look-ahead instruction with its original address.
    void retain(const ShapeInstruction& instruction) {
        if (instruction.length != 0U) {
            entries[static_cast<std::size_t>(instruction.address % capacity)] = instruction;
        }
    }
};

/// Retains bounded, read-only signature results for the next sequential scan window.
struct PrefetchedShapeBatch {
    /// Exclusive end of the address window represented by this batch.
    Address end_exclusive{};
    /// Undefined candidate starts captured in ascending address order before worker decoding begins.
    std::vector<Address> addresses;
    /// Optional signatures indexed exactly like `addresses`; failed decodes remain empty.
    std::vector<std::optional<std::vector<std::uint8_t>>> keys;
    /// First not-yet-consumed address index as the main thread advances through the Listing.
    std::size_t next_index{};
};

/// Captures cache activity from one private-decoder worker so progress reflects speculative scan work.
struct ShapeDecodeWorkerMeasurements {
    /// Look-ahead shapes reused at the exact address by this worker.
    std::size_t cache_hits{};
    /// Fresh Sleigh shape decodes requested by this worker.
    std::size_t decode_attempts{};
};

/// Bounds default AIF decode fan-out so separate Sleigh tables do not multiply memory without limit.
/// @param requested Explicit count, or zero to use the reported hardware concurrency.
/// @return At least one worker and no more than four, also respecting a smaller explicit or hardware count.
[[nodiscard]] std::size_t effective_shape_decode_workers(std::size_t requested) {
    constexpr std::size_t maximum_workers = 4U;
    const std::size_t hardware_workers = std::max<std::size_t>(1U, std::thread::hardware_concurrency());
    const std::size_t desired = requested == 0U ? hardware_workers : requested;
    return std::clamp<std::size_t>(desired, 1U, maximum_workers);
}

/// Builds the masked instruction-byte key used by the original two-instruction hash.
[[nodiscard]] std::vector<std::uint8_t> masked_bytes(std::span<const std::uint8_t> bytes,
                                                     std::span<const std::uint8_t> instruction_mask) {
    std::vector<std::uint8_t> result(bytes.begin(), bytes.end());
    if (instruction_mask.size() == 1U && !result.empty()) {
        result[0] &= 0xffU;
        return result;
    }
    if (instruction_mask.size() == result.size()) {
        for (std::size_t index = 0; index < result.size(); ++index) {
            result[index] &= instruction_mask[index];
        }
    }
    return result;
}

/// Applies the instruction's fixed-bit signature mask to its byte window.
/// @param instruction Complete decode record whose bytes and constructor mask define one key component.
/// @return The bytes used by the original repeated-start hash.
[[nodiscard]] std::vector<std::uint8_t> masked_bytes(const sleigh_runtime::Instruction& instruction) {
    return masked_bytes(instruction.bytes, instruction.instruction_mask);
}

/// Builds the masked Listing-byte key used by Ghidra's known-function start-frequency table.
[[nodiscard]] std::optional<std::vector<std::uint8_t>> start_key(AnalysisContext& context, Address entry) {
    const auto first = context.instructions().find(entry);
    if (first == context.instructions().end() || first->second.instruction.length == 0U ||
        first->first > std::numeric_limits<Address>::max() - first->second.instruction.length) {
        return std::nullopt;
    }
    const Address second_address = first->first + first->second.instruction.length;
    const auto second = context.instructions().find(second_address);
    auto key = masked_bytes(first->second.instruction);
    if (second == context.instructions().end() || second->second.instruction.length == 0U) {
        // Ghidra stores a one-instruction key when the next Listing unit is missing. Candidate keys still contain two
        // masked instructions, so an ordinary length-sensitive key cannot borrow that partial frequency.
        return key;
    }
    const auto suffix = masked_bytes(second->second.instruction);
    key.insert(key.end(), suffix.begin(), suffix.end());
    return key;
}

/// Returns the masked bytes of two sequential instructions, reusing listing records and look-ahead decodes.
/// @param context Analysis state providing cached instruction records and decoding for undefined candidate bytes.
/// @param entry Candidate function entry whose first two sequential instructions define its signature.
/// @param lookahead_cache Optional invocation-local cache used by the executable-byte scan; null for direct decoding.
/// @param entry_known_undefined Whether the caller already proved the entry has no Listing instruction.
/// @param worker_decoder Optional worker-owned decoder; null selects the context's serial shared decoder.
/// @return A stable masked-byte signature, or no value when either instruction cannot be decoded safely.
[[nodiscard]] std::optional<std::vector<std::uint8_t>> instruction_shape_key(
    AnalysisContext& context, Address entry, ShapeDecodeLookaheadCache* lookahead_cache = nullptr,
    bool entry_known_undefined = false, sleigh_runtime::Decoder* worker_decoder = nullptr) {
    // Listing records avoid decoding code that earlier analyzers already materialized; undefined candidate bytes still
    // pass through Sleigh so their fixed-byte signature matches the Java hash key.
    /// Resolves one exact masked-byte signature component without retaining full p-code or operand state.
    /// @param address Exact instruction address to read or decode.
    /// @param consume_cached Whether a matching future shape has reached its scan address.
    /// @return The compact shape, or no value when the instruction cannot be decoded.
    /// @param address Exact instruction start selected as the candidate or its sequential look-ahead.
    /// @param consume_cached Whether the byte scanner has reached this address and can clear its ring slot.
    /// @param address_known_undefined Whether the Listing cursor already ruled out an owner at this address.
    /// @return The exact masked shape, or no value when the current decoder cannot parse the bytes.
    const auto shape_at = [&](Address address, bool consume_cached,
                              bool address_known_undefined) -> std::optional<ShapeInstruction> {
        if (lookahead_cache != nullptr) {
            return lookahead_cache->read(context, address, consume_cached, address_known_undefined, worker_decoder);
        }
        if (!address_known_undefined) {
            if (const auto cached = context.instructions().find(address); cached != context.instructions().end()) {
                return ShapeInstruction{address,
                                        AggressiveInstructionFinderAnalyzer::masked_instruction_bytes(
                                            cached->second.instruction),
                                        cached->second.instruction.length};
            }
        }
        auto decoded = worker_decoder == nullptr ? context.decode_shape(address)
                                                 : context.decode_shape(address, *worker_decoder);
        if (!decoded) {
            return std::nullopt;
        }
        return ShapeInstruction{address, masked_bytes(decoded->bytes, decoded->instruction_mask), decoded->length};
    };
    const auto first = shape_at(entry, true, entry_known_undefined);
    if (!first || first->length == 0U || first->length > std::numeric_limits<Address>::max() - first->address) {
        return std::nullopt;
    }
    const Address second_address = first->address + static_cast<Address>(first->length);
    const auto second = shape_at(second_address, false, false);
    if (!second || second->length == 0U) {
        return std::nullopt;
    }
    if (lookahead_cache != nullptr) {
        lookahead_cache->retain(*second);
    }
    std::vector<std::uint8_t> result;
    result.reserve(first->masked_bytes.size() + second->masked_bytes.size());
    result.insert(result.end(), first->masked_bytes.begin(), first->masked_bytes.end());
    result.insert(result.end(), second->masked_bytes.begin(), second->masked_bytes.end());
    return result;
}

/// Resolves a Sleigh flow varnode into a mapped preferred virtual address.
[[nodiscard]] std::optional<Address> flow_target(const AnalysisContext& context,
                                                 const std::optional<sleigh_runtime::Varnode>& target) {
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

/// Advances through the ordered Listing maps while AIF scans executable addresses in ascending order.
/// This keeps byte-level membership checks linear in the number of code/data ranges, not logarithmic in map size.
class ListingDefinitionCursor final {
public:
    /// Binds monotonic cursors to the instruction and data maps owned by one analysis context.
    /// @param context Analysis listing whose code/data ranges determine whether a candidate byte is already defined.
    /// @post Both cursors start at their respective map beginnings and must be positioned with `seek()` before use.
    explicit ListingDefinitionCursor(const AnalysisContext& context)
        : context_(context), instruction_cursor_(context.instructions().begin()), data_cursor_(context.data().begin()) {}

    /// Positions both map cursors at the range that might contain an address or the next later range.
    /// @param address First address in a new executable region or a resumed scan segment.
    /// @return No direct value; each cursor is placed at the previous overlapping interval or the lower bound.
    /// @sideeffects Resets monotonic traversal state so region order does not affect membership results.
    void seek(Address address) {
        instruction_cursor_ = context_.instructions().lower_bound(address);
        if (instruction_cursor_ != context_.instructions().begin()) {
            const auto previous = std::prev(instruction_cursor_);
            if (address >= previous->first &&
                address - previous->first < previous->second.instruction.length) {
                instruction_cursor_ = previous;
            }
        }

        data_cursor_ = context_.data().lower_bound(address);
        if (data_cursor_ != context_.data().begin()) {
            const auto previous = std::prev(data_cursor_);
            if (address >= previous->first && address - previous->first < previous->second.size) {
                data_cursor_ = previous;
            }
        }
    }

    /// Refreshes the instruction cursor after a candidate flow adds Listing code during this scan callback.
    /// @param address First address AIF will examine after the just-materialized candidate.
    /// @return No direct value; newly inserted instruction starts at or after the scan point become visible.
    /// @sideeffects Repositions only the code cursor because candidate disassembly does not mutate Listing data.
    void refresh_instructions(Address address) {
        instruction_cursor_ = context_.instructions().lower_bound(address);
        if (instruction_cursor_ != context_.instructions().begin()) {
            const auto previous = std::prev(instruction_cursor_);
            if (address >= previous->first &&
                address - previous->first < previous->second.instruction.length) {
                instruction_cursor_ = previous;
            }
        }
    }

    /// Reports how many consecutive bytes from an address are already owned by code or defined data.
    /// @param address Address visited by the executable-byte scan; it must not move backward until the next `seek()`.
    /// @return The longest current instruction/data extent containing the address, or no value for undefined memory.
    /// @sideeffects Advances expired range cursors and records their aggregate traversal counts.
    [[nodiscard]] std::optional<std::uint64_t> defined_bytes_remaining(Address address) {
        const auto& instructions = context_.instructions();
        std::optional<std::uint64_t> remaining;
        while (instruction_cursor_ != instructions.end() && instruction_cursor_->first <= address) {
            const auto extent_length = static_cast<std::uint64_t>(instruction_cursor_->second.instruction.length);
            const auto distance = address - instruction_cursor_->first;
            if (distance < extent_length) {
                remaining = extent_length - distance;
                break;
            }
            ++instruction_cursor_;
            ++instruction_ranges_advanced_;
        }

        const auto& data = context_.data();
        while (data_cursor_ != data.end() && data_cursor_->first <= address) {
            const auto extent_length = static_cast<std::uint64_t>(data_cursor_->second.size);
            const auto distance = address - data_cursor_->first;
            if (distance < extent_length) {
                const auto data_remaining = extent_length - distance;
                remaining = remaining ? std::max(*remaining, data_remaining) : data_remaining;
                break;
            }
            ++data_cursor_;
            ++data_ranges_advanced_;
        }
        return remaining;
    }

    /// Returns the number of expired code intervals skipped during the current analyzer invocation.
    /// @return Aggregate instruction-range cursor advances used to validate linear traversal work.
    [[nodiscard]] std::size_t instruction_ranges_advanced() const noexcept {
        return instruction_ranges_advanced_;
    }

    /// Returns the number of expired data intervals skipped during the current analyzer invocation.
    /// @return Aggregate data-range cursor advances used to validate linear traversal work.
    [[nodiscard]] std::size_t data_ranges_advanced() const noexcept {
        return data_ranges_advanced_;
    }

private:
    /// AnalysisContext that owns the ordered maps and outlives this short-lived scan cursor.
    const AnalysisContext& context_;
    /// Current instruction interval considered by the monotonic executable-address scan.
    std::map<Address, InstructionRecord>::const_iterator instruction_cursor_;
    /// Current data interval considered by the monotonic executable-address scan.
    std::map<Address, DataObject>::const_iterator data_cursor_;
    /// Number of expired instruction intervals skipped without another map lookup.
    std::size_t instruction_ranges_advanced_{};
    /// Number of expired data intervals skipped without another map lookup.
    std::size_t data_ranges_advanced_{};
};

/// Implements ArmAggressiveInstructionFinderAnalyzer's filler-instruction guard.
[[nodiscard]] bool is_arm_filler(const sleigh_runtime::Instruction& instruction) {
    std::string mnemonic = instruction.mnemonic;
    std::transform(mnemonic.begin(), mnemonic.end(), mnemonic.begin(),
                   [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
    if (mnemonic == "nop") {
        return true;
    }
    if (mnemonic != "mov" && mnemonic != "movs") {
        return false;
    }
    if (instruction.operands.size() < 2U) {
        return false;
    }
    std::string left = instruction.operands[0].text;
    std::string right = instruction.operands[1].text;
    std::transform(left.begin(), left.end(), left.begin(),
                   [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
    std::transform(right.begin(), right.end(), right.begin(),
                   [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
    return left == right;
}

/// Recognizes the byte marker that Ghidra's repeat tracker uses for a single pseudo-instruction.
/// @param instruction Successfully decoded instruction whose encoding is checked byte by byte.
/// @return The repeated byte when every encoded byte is identical, or `std::nullopt` for empty or variable bytes.
/// @details The caller resets the consecutive-run state on `std::nullopt`, matching Ghidra's tracker contract.
[[nodiscard]] std::optional<std::uint8_t> repeated_instruction_byte(
    const sleigh_runtime::Instruction& instruction) {
    if (instruction.bytes.empty()) {
        return std::nullopt;
    }
    const std::uint8_t repeated_byte = instruction.bytes.front();
    if (std::ranges::all_of(instruction.bytes,
                            [repeated_byte](std::uint8_t byte) { return byte == repeated_byte; })) {
        return repeated_byte;
    }
    return std::nullopt;
}

/// Pseudo-disassembles an aggressive candidate after applying Ghidra's entry-byte validity guard.
/// @param context Analysis state used for memory reads, instruction decoding, and code/data overlap checks; this
/// function does not mutate the caller's listing or function database.
/// @param entry Preferred virtual address of a repeated-start candidate that has not yet been defined as code.
/// @return A proof describing the decoded flow body and whether its instructions provide enough useful flow evidence.
/// @details Ghidra validates the first eight memory bytes before following candidate flow. Unreadable or entirely zero
/// prefixes are rejected before disassembly, and accepted candidates remain bounded to 4000 decoded instructions.
[[nodiscard]] CandidateProof prove_candidate(AnalysisContext& context, Address entry) {
    CandidateProof proof;
    const auto entry_prefix = context.image().read_memory_window(entry, 8U);
    // Ghidra's `memory.getLong(entry)` rejects both unreadable prefixes and an all-zero 64-bit entry marker.
    if (!entry_prefix || entry_prefix->size() != 8U ||
        std::ranges::all_of(*entry_prefix, [](std::uint8_t byte) { return byte == 0U; })) {
        proof.valid = false;
        return proof;
    }

    // Preserve the pseudo-flow walk's FIFO order while avoiding per-edge deque nodes and tree-node allocations.
    std::vector<Address> work;
    work.reserve(64U);
    work.push_back(entry);
    std::size_t next_work_index = 0U;
    std::unordered_set<Address> visited;
    visited.reserve(64U);
    proof.instructions.reserve(32U);
    std::optional<std::uint8_t> previous_repeated_byte;
    std::size_t repeated_byte_run = 0U;
    while (next_work_index < work.size() && proof.count < 4000U) {
        const Address address = work[next_work_index++];
        if (!visited.insert(address).second) {
            continue;
        }
        const auto decoded = context.decode(address);
        if (!decoded || decoded->length == 0U) {
            proof.valid = false;
            break;
        }
        if (!decoded->is_x86 && is_arm_filler(*decoded)) {
            proof.valid = false;
            break;
        }
        // Ghidra limits consecutive instructions whose individual bytes are all the same value; it does not
        // reject repeated mnemonics or operands that reappear later in a flow body.
        const auto repeated_byte = repeated_instruction_byte(*decoded);
        if (!repeated_byte) {
            previous_repeated_byte.reset();
            repeated_byte_run = 0U;
        } else if (previous_repeated_byte == repeated_byte) {
            if (++repeated_byte_run > 4U) {
                proof.valid = false;
                break;
            }
        } else {
            previous_repeated_byte = repeated_byte;
            repeated_byte_run = 1U;
        }
        proof.instructions.push_back(InstructionExtent{address, decoded->length});
        ++proof.count;
        const auto kind = decoded->flow.kind;
        const bool is_call = kind == sleigh_runtime::FlowKind::call ||
                             kind == sleigh_runtime::FlowKind::conditional_call ||
                             kind == sleigh_runtime::FlowKind::indirect_call;
        const bool is_jump = kind == sleigh_runtime::FlowKind::branch ||
                             kind == sleigh_runtime::FlowKind::conditional_branch ||
                             kind == sleigh_runtime::FlowKind::indirect_branch;
        // Ghidra excludes terminal flow types from the adds-information test, but its pseudo-flow walker still
        // follows jump destinations when proving the candidate body. Calls only contribute mapped-target evidence;
        // followSubFlows continues at their fallthrough and never adds the callee to the candidate's pseudo-body.
        if (kind != sleigh_runtime::FlowKind::return_op) {
            if (const auto target = flow_target(context, decoded->flow.target)) {
                if (!decoded->flow.terminal) {
                    // Ghidra counts a call as useful evidence only when its first flow destination is mapped.
                    if (is_call) {
                        proof.adds_information = true;
                    }
                    if (is_jump) {
                        if (context.instructions().contains(*target)) {
                            proof.adds_information = true;
                        }
                    }
                }
                // Calls return through their fallthrough; pseudo-flow must not count the callee's bytes as body bytes.
                if (!is_call) {
                    work.push_back(*target);
                }
            } else if (decoded->flow.target) {
                if (is_call) {
                    // Ghidra stops the callback at an unmapped call destination and clears weak-flow evidence.
                    proof.adds_information = false;
                    break;
                }
                proof.valid = false;
                break;
            }
        }
        if (decoded->flow.terminal) {
            // Returns and unconditional branches have no sequential successor; branch targets were queued above.
            continue;
        }
        if (decoded->flow.has_fallthrough || kind == sleigh_runtime::FlowKind::none) {
            if (address > std::numeric_limits<Address>::max() - decoded->length) {
                proof.valid = false;
                break;
            }
            work.push_back(address + decoded->length);
        }
    }
    if (proof.count >= 4000U && next_work_index < work.size()) {
        proof.valid = false;
    }
    return proof;
}

/// Returns whether a pseudo-flow body intersects an existing defined data object.
/// @param context Current immutable analysis state containing ordered, non-overlapping data objects.
/// @param instructions Decoded instruction extents retained by the candidate proof.
/// @return True when any proven instruction range intersects an existing data range.
[[nodiscard]] bool body_contains_data(const AnalysisContext& context,
                                      std::span<const InstructionExtent> instructions) {
    for (const auto& instruction : instructions) {
        if (instruction.length == 0U ||
            instruction.length - 1U > std::numeric_limits<Address>::max() - instruction.start) {
            continue;
        }
        const Address instruction_end = instruction.start + static_cast<Address>(instruction.length - 1U);
        const auto after = context.data().upper_bound(instruction_end);
        if (after == context.data().begin()) {
            continue;
        }
        // AnalysisContext keeps data ranges non-overlapping, so only the last data start at or before this
        // instruction's end can intersect it. Reusing the proof extent also avoids decoding each instruction again.
        const auto& [data_start, data] = *std::prev(after);
        if (data.size == 0U ||
            static_cast<Address>(data.size - 1U) > std::numeric_limits<Address>::max() - data_start) {
            continue;
        }
        const Address data_end = data_start + static_cast<Address>(data.size - 1U);
        if (data_end >= instruction.start) {
            return true;
        }
    }
    return false;
}

/// Returns whether an existing reference targets a byte inside the pseudo-flow body but not an instruction start.
/// @param context Analysis state whose destination index contains committed code, data, and scalar references.
/// @param instructions Instruction extents accepted during candidate proof.
/// @return True when an offcut destination would make Ghidra's `checkPseudoBody()` reject the candidate.
/// @remarks Reuses AnalysisContext's exact-destination index rather than rescanning every reference for each candidate.
[[nodiscard]] bool body_has_offcut_reference(const AnalysisContext& context,
                                             std::span<const InstructionExtent> instructions) {
    std::unordered_set<Address> instruction_starts;
    instruction_starts.reserve(instructions.size());
    for (const auto& instruction : instructions) {
        instruction_starts.insert(instruction.start);
    }
    for (const auto& instruction : instructions) {
        for (std::uint32_t offset = 1U; offset < instruction.length; ++offset) {
            if (offset > std::numeric_limits<Address>::max() - instruction.start) {
                break;
            }
            const Address interior = instruction.start + offset;
            if (instruction_starts.contains(interior)) {
                continue;
            }
            const auto* incoming = context.reference_indices_to(interior);
            if (incoming != nullptr && !incoming->empty()) {
                return true;
            }
        }
    }
    return false;
}

/// Collects repeated two-instruction start keys from already known functions.
[[nodiscard]] std::map<std::vector<std::uint8_t>, std::size_t> function_start_frequencies(AnalysisContext& context) {
    std::map<std::vector<std::uint8_t>, std::size_t> frequencies;
    for (const auto& [entry, function] : context.functions()) {
        static_cast<void>(function);
        const auto key = start_key(context, entry);
        if (key) {
            ++frequencies[*key];
        }
    }
    return frequencies;
}

} // namespace

/// Applies the original Sleigh instruction mask to bytes used by function-start hashing.
/// @param instruction Decoded instruction whose fixed bits contribute to the start signature.
/// @return Instruction bytes with non-fixed bits cleared; an absent full-length mask preserves stored bytes.
std::vector<std::uint8_t> AggressiveInstructionFinderAnalyzer::masked_instruction_bytes(
    const sleigh_runtime::Instruction& instruction) {
    return masked_bytes(instruction);
}

/// Clears one-time scan cursors and per-context signature data when the manager closes an analysis lifecycle.
/// @param context Context whose current scan state is being released.
/// @param cancelled Whether cancellation interrupted the residual scan before it naturally completed.
/// @return No direct value; the next independent run starts from a fresh executable address set.
void AggressiveInstructionFinderAnalyzer::analysis_ended(AnalysisContext& context, bool cancelled) {
    static_cast<void>(context);
    static_cast<void>(cancelled);
    reset_search_state();
}

/// Discards cached state and private decoder runtimes so a new context cannot inherit another binary's scan facts.
/// @sideeffects Releases worker-local SLA runtimes and clears the one-time scan cursor/frequency state.
void AggressiveInstructionFinderAnalyzer::reset_search_state() {
    scan_context_ = nullptr;
    next_region_index_ = 0U;
    next_scan_address_ = 0U;
    total_scan_addresses_ = 0U;
    scanned_addresses_ = 0U;
    last_frequency_function_count_ = 0U;
    start_frequencies_.clear();
    continuation_code_addresses_.clear();
    shape_decode_workers_.clear();
    scan_initialized_ = false;
    scan_complete_ = false;
}

/// Stores a positive batch bound so each continuation yields after a finite number of discoveries.
/// @param maximum_candidates_per_invocation Requested discovery limit; zero becomes one.
/// @param shape_decode_workers Requested scan worker count; zero uses hardware concurrency, capped at four.
/// @post The worker runtimes remain unloaded until a sufficiently large undefined signature window is encountered.
AggressiveInstructionFinderAnalyzer::AggressiveInstructionFinderAnalyzer(std::size_t maximum_candidates_per_invocation,
                                                                         std::size_t shape_decode_workers)
    : maximum_candidates_per_invocation_(std::max<std::size_t>(1U, maximum_candidates_per_invocation)),
      shape_decode_worker_count_(effective_shape_decode_workers(shape_decode_workers)) {}

/// Returns the opt-in late byte-analysis contract for Aggressive Instruction Finder.
AnalyzerDescriptor AggressiveInstructionFinderAnalyzer::descriptor() const {
    return {"Aggressive Instruction Finder",
            901,
            {EventKind::memory_added, EventKind::code_added, EventKind::function_added, EventKind::data_added},
            {}};
}

/// Searches the remaining executable address set using repeated masked-byte starts and pseudo-flow evidence.
void AggressiveInstructionFinderAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                                  CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/prototype/analysis/AggressiveInstructionFinderAnalyzer.java
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/prototype/analysis/ArmAggressiveInstructionFinderAnalyzer.java
    // Relevant methods: added(), checkExecBlocks(), function-start hashing, checkValidARMTMode(),
    // doValidStart(), and the PseudoDisassembler flow processor.
    telemetry::Span span{"analyzer.aggressive_instruction_finder", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().aggressive_instruction_finder);
    span.attribute("recode.analyzer.function_count", static_cast<std::int64_t>(context.functions().size()));
    span.attribute("recode.analyzer.instruction_count", static_cast<std::int64_t>(context.instructions().size()));
    span.attribute("recode.analyzer.minimum_function_threshold",
                   static_cast<std::int64_t>(std::max<std::size_t>(20U, context.options().aggressive_minimum_functions)));
    span.attribute("recode.analyzer.proof_instruction_limit", std::int64_t{4000});
    span.attribute("recode.analyzer.maximum_candidates_per_invocation",
                   static_cast<std::int64_t>(maximum_candidates_per_invocation_));
    std::size_t executable_regions = 0;
    std::size_t bytes_scanned = 0;
    std::size_t defined_addresses = 0;
    std::size_t shape_candidates = 0;
    std::size_t frequency_rejections = 0;
    ShapeDecodeLookaheadCache shape_decode_cache;
    std::size_t proofs_attempted = 0;
    std::size_t invalid_proofs = 0;
    std::size_t short_body_rejections = 0;
    std::size_t insufficient_information_rejections = 0;
    std::size_t data_overlap_rejections = 0;
    std::size_t offcut_reference_rejections = 0;
    std::size_t disassembly_rejections = 0;
    bool candidate_found = false;
    std::size_t candidates_materialized = 0U;
    std::size_t parallel_prefetch_batches = 0U;
    std::size_t parallel_prefetch_addresses = 0U;
    std::size_t parallel_cache_hits = 0U;
    std::size_t parallel_decode_attempts = 0U;
    std::uint64_t parallel_decode_microseconds = 0U;
    std::string first_candidate_address;
    std::string gate_result = "ready";
    if (scan_context_ != &context) {
        // The analyzer instance can be reused by the registry; a context swap must not inherit another image's cursor.
        reset_search_state();
        scan_context_ = &context;
        for (const auto& region : context.image().memory_regions()) {
            if (!region.executable || region.size == 0U) {
                continue;
            }
            total_scan_addresses_ =
                region.size > std::numeric_limits<std::uint64_t>::max() - total_scan_addresses_
                    ? std::numeric_limits<std::uint64_t>::max()
                    : total_scan_addresses_ + region.size;
        }
    }
    if (scan_complete_) {
        span.attribute("recode.analyzer.gate_result", "residual_scan_complete");
        span.result("residual_scan_complete");
        return;
    }
    if (!continuation_code_addresses_.empty()) {
        bool scheduled_follow_up = false;
        for (const auto& event : events) {
            if (event.kind != EventKind::code_added) {
                continue;
            }
            if (std::ranges::any_of(event.addresses, [&](Address address) {
                    return continuation_code_addresses_.contains(address);
                })) {
                scheduled_follow_up = true;
                break;
            }
        }
        if (!scheduled_follow_up) {
            // Ghidra reruns this one-time analyzer only for its disassembly continuation, not for unrelated events.
            span.attribute("recode.analyzer.gate_result", "waiting_for_scheduled_follow_up");
            span.result("waiting_for_scheduled_follow_up");
            return;
        }
        continuation_code_addresses_.clear();
    }
    if (!context.options().aggressive_instruction_finder) {
        scan_complete_ = true;
        gate_result = "disabled";
        span.attribute("recode.analyzer.gate_result", gate_result);
        span.result("disabled");
        telemetry::log(telemetry::Severity::debug, "analyzer", "Aggressive instruction discovery is disabled",
                       std::array{telemetry::Field{"recode.analyzer.result", std::string{"disabled"}}});
        return;
    }
    constexpr std::size_t java_minimum_functions = 20U;
    const std::size_t minimum_functions =
        std::max<std::size_t>(java_minimum_functions, context.options().aggressive_minimum_functions);
    span.attribute("recode.analyzer.effective_minimum_function_threshold",
                   static_cast<std::int64_t>(minimum_functions));
    if (context.functions().size() < minimum_functions || context.instructions().empty()) {
        // The Java one-time analyzer does not schedule another pass when its initial safety gates reject the scan.
        scan_complete_ = true;
        gate_result = context.functions().size() < minimum_functions ? "too_few_functions" : "no_instructions";
        span.attribute("recode.analyzer.gate_result", gate_result);
        span.result(gate_result);
        return;
    }
    const std::size_t function_count = context.functions().size();
    if (start_frequencies_.empty() ||
        static_cast<long double>(function_count) > static_cast<long double>(last_frequency_function_count_) * 1.10L) {
        // Ghidra rebuilds the signature table only after the known function population grows by more than ten percent.
        start_frequencies_ = function_start_frequencies(context);
        last_frequency_function_count_ = function_count;
    }
    if (start_frequencies_.empty()) {
        scan_complete_ = true;
        gate_result = "no_shape_frequency";
        span.attribute("recode.analyzer.gate_result", gate_result);
        span.result(gate_result);
        return;
    }
    const auto& regions = context.image().memory_regions();
    if (!scan_initialized_) {
        next_region_index_ = 0U;
        next_scan_address_ = 0U;
        scan_initialized_ = true;
    }
    ListingDefinitionCursor definition_cursor{context};
    for (std::size_t region_index = next_region_index_; region_index < regions.size(); ++region_index) {
        const auto& region = regions[region_index];
        if (cancellation.is_cancelled()) {
            return;
        }
        if (!region.executable || region.size == 0U) {
            next_region_index_ = region_index + 1U;
            continue;
        }
        ++executable_regions;
        std::uint64_t offset = 0U;
        if (region_index == next_region_index_ && next_scan_address_ > region.start) {
            offset = next_scan_address_ - region.start;
        }
        if (offset >= region.size) {
            next_region_index_ = region_index + 1U;
            next_scan_address_ = 0U;
            continue;
        }
        definition_cursor.seek(region.start + offset);
        PrefetchedShapeBatch prefetched_shapes;
        // Prefetch reads only the immutable PE image and builds a bounded snapshot of starts not yet owned by Listing.
        const auto prefetch_shape_window = [&](Address first_address) {
            prefetched_shapes = PrefetchedShapeBatch{};
            constexpr std::uint64_t scan_window_bytes = 16U * 1024U;
            constexpr std::size_t minimum_parallel_starts = 64U;
            const Address region_end = region.start + region.size;
            const std::uint64_t remaining = region_end - first_address;
            const Address scan_end = first_address + std::min(scan_window_bytes, remaining);
            ListingDefinitionCursor snapshot_cursor{context};
            snapshot_cursor.seek(first_address);
            for (Address address = first_address; address < scan_end;) {
                if (cancellation.is_cancelled()) {
                    return;
                }
                // Preserve the serial scanner's definition filter so workers spend time only on candidate starts.
                if (const auto defined_bytes = snapshot_cursor.defined_bytes_remaining(address)) {
                    address += std::min(*defined_bytes, scan_end - address);
                    continue;
                }
                prefetched_shapes.addresses.push_back(address);
                ++address;
            }
            // Keep a serial fallback window so sparse residual regions are not re-indexed for every address.
            if (prefetched_shapes.addresses.size() < minimum_parallel_starts) {
                prefetched_shapes.end_exclusive = scan_end;
                prefetched_shapes.addresses.clear();
                return;
            }

            if (shape_decode_workers_.empty()) {
                try {
                    shape_decode_workers_.reserve(shape_decode_worker_count_);
                    for (std::size_t worker = 0; worker < shape_decode_worker_count_; ++worker) {
                        // Separate translators remove the shared parser mutex from the read-only scan stage.
                        shape_decode_workers_.push_back(context.make_isolated_decoder());
                    }
                } catch (const std::exception&) {
                    // An unavailable private runtime must not disable AIF; preserve the serial decode path instead.
                    shape_decode_workers_.clear();
                    shape_decode_worker_count_ = 1U;
                    prefetched_shapes.end_exclusive = scan_end;
                    prefetched_shapes.addresses.clear();
                    telemetry::log(telemetry::Severity::warning, "analyzer",
                                   "AIF private decoder initialization failed; using serial shape decoding",
                                   std::array{telemetry::Field{"recode.analyzer.result",
                                                               std::string{"serial_fallback"}}});
                    return;
                }
            }
            if (shape_decode_workers_.size() < 2U) {
                prefetched_shapes.end_exclusive = scan_end;
                prefetched_shapes.addresses.clear();
                return;
            }

            prefetched_shapes.end_exclusive = scan_end;
            prefetched_shapes.keys.resize(prefetched_shapes.addresses.size());
            const std::size_t worker_count = std::min(shape_decode_workers_.size(),
                                                       prefetched_shapes.addresses.size());
            std::vector<std::future<ShapeDecodeWorkerMeasurements>> tasks;
            tasks.reserve(worker_count);
            const auto decode_started = std::chrono::steady_clock::now();
            // Worker ranges are disjoint and ordered; their private caches cannot affect candidate acceptance order.
            for (std::size_t worker = 0; worker < worker_count; ++worker) {
                const std::size_t first_index = prefetched_shapes.addresses.size() * worker / worker_count;
                const std::size_t last_index = prefetched_shapes.addresses.size() * (worker + 1U) / worker_count;
                tasks.push_back(std::async(std::launch::async, [&, worker, first_index, last_index] {
                    ShapeDecodeWorkerMeasurements measurements;
                    ShapeDecodeLookaheadCache worker_cache;
                    for (std::size_t index = first_index; index < last_index; ++index) {
                        if (cancellation.is_cancelled()) {
                            break;
                        }
                        prefetched_shapes.keys[index] = instruction_shape_key(
                            context, prefetched_shapes.addresses[index], &worker_cache, true,
                            &shape_decode_workers_[worker]);
                    }
                    measurements.cache_hits = worker_cache.hits;
                    measurements.decode_attempts = worker_cache.decode_attempts;
                    return measurements;
                }));
            }
            for (auto& task : tasks) {
                const ShapeDecodeWorkerMeasurements measurements = task.get();
                parallel_cache_hits += measurements.cache_hits;
                parallel_decode_attempts += measurements.decode_attempts;
            }
            parallel_decode_microseconds += static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - decode_started)
                    .count());
            ++parallel_prefetch_batches;
            parallel_prefetch_addresses += prefetched_shapes.addresses.size();
        };
        for (; offset < region.size; ++offset) {
            if (cancellation.is_cancelled()) {
                return;
            }
            ++bytes_scanned;
            const Address entry = region.start + offset;
            ++scanned_addresses_;
            if (offset + 1U < region.size) {
                next_region_index_ = region_index;
                next_scan_address_ = entry + 1U;
            } else {
                next_region_index_ = region_index + 1U;
                next_scan_address_ = 0U;
            }
            if (const auto defined_bytes = definition_cursor.defined_bytes_remaining(entry)) {
                // Existing Listing intervals cannot yield a new AIF start; jump across their covered bytes while
                // preserving address-progress counters and the exact next-byte continuation position.
                const std::uint64_t bytes_to_skip = std::min(*defined_bytes, region.size - offset);
                defined_addresses += static_cast<std::size_t>(bytes_to_skip);
                if (bytes_to_skip > 1U) {
                    bytes_scanned += static_cast<std::size_t>(bytes_to_skip - 1U);
                    scanned_addresses_ += bytes_to_skip - 1U;
                }
                const std::uint64_t next_offset = offset + bytes_to_skip;
                if (next_offset < region.size) {
                    next_region_index_ = region_index;
                    next_scan_address_ = region.start + next_offset;
                } else {
                    next_region_index_ = region_index + 1U;
                    next_scan_address_ = 0U;
                }
                offset = next_offset - 1U;
                continue;
            }
            std::optional<std::vector<std::uint8_t>> key;
            if (shape_decode_worker_count_ > 1U) {
                if (prefetched_shapes.end_exclusive == 0U || entry >= prefetched_shapes.end_exclusive) {
                    prefetch_shape_window(entry);
                }
                while (prefetched_shapes.next_index < prefetched_shapes.addresses.size() &&
                       prefetched_shapes.addresses[prefetched_shapes.next_index] < entry) {
                    ++prefetched_shapes.next_index;
                }
                if (prefetched_shapes.next_index < prefetched_shapes.addresses.size() &&
                    prefetched_shapes.addresses[prefetched_shapes.next_index] == entry) {
                    key = std::move(prefetched_shapes.keys[prefetched_shapes.next_index]);
                    ++prefetched_shapes.next_index;
                } else {
                    key = instruction_shape_key(context, entry, &shape_decode_cache, true);
                }
            } else {
                key = instruction_shape_key(context, entry, &shape_decode_cache, true);
            }
            if (cancellation.is_cancelled()) {
                return;
            }
            if (!key) {
                continue;
            }
            ++shape_candidates;
            const auto frequency = start_frequencies_.find(*key);
            if (frequency == start_frequencies_.end() || frequency->second < 4U) {
                ++frequency_rejections;
                continue;
            }
            ++proofs_attempted;
            const auto proof = prove_candidate(context, entry);
            if (!proof.valid) {
                ++invalid_proofs;
                continue;
            }
            if (proof.count <= 2U) {
                ++short_body_rejections;
                continue;
            }
            // Ghidra accepts a weak pseudo-flow only when its two-instruction start is exceptionally common.
            // Otherwise the flow must call somewhere or jump to code already present in the listing.
            if (!proof.adds_information && frequency->second < 50U) {
                ++insufficient_information_rejections;
                continue;
            }
            if (body_contains_data(context, proof.instructions)) {
                ++data_overlap_rejections;
                continue;
            }
            if (body_has_offcut_reference(context, proof.instructions)) {
                ++offcut_reference_rejections;
                continue;
            }
            std::unordered_set<Address> disassembled_addresses;
            const DisassemblyFlowInstructionHandler record_continuation_address =
                [&](Address address, std::uint32_t) { disassembled_addresses.insert(address); };
            if (context.disassemble_flow(entry, &cancellation, {}, record_continuation_address) == 0U) {
                ++disassembly_rejections;
                continue;
            }
            if (next_scan_address_ != 0U) {
                // Disassembly inserted code ahead of the cursor; reposition once so the remaining scan skips it.
                definition_cursor.refresh_instructions(next_scan_address_);
            }
            candidate_found = true;
            ++candidates_materialized;
            if (first_candidate_address.empty()) {
                std::ostringstream address_text;
                address_text << std::hex << std::nouppercase << entry;
                first_candidate_address = address_text.str();
            }
            // Preserve every code mutation as the continuation token so unrelated later events cannot resume the scan.
            continuation_code_addresses_.insert(disassembled_addresses.begin(), disassembled_addresses.end());
            if (disassembled_addresses.empty()) {
                // Without newly emitted code there is no manager event that can represent a Ghidra one-time follow-up.
                scan_complete_ = true;
            }
            if (context.options().create_analysis_bookmarks) {
                static_cast<void>(context.add_bookmark(Bookmark{entry, "Aggressive Instruction Finder", "Found code"}));
            }
            // Yield after a bounded number of candidates so callees, references, and function signatures can catch up.
            if (candidates_materialized >= maximum_candidates_per_invocation_ || scan_complete_) {
                break;
            }
        }
        if (candidates_materialized >= maximum_candidates_per_invocation_ || scan_complete_ ||
            cancellation.is_cancelled()) {
            break;
        }
    }
    if (!candidate_found && !cancellation.is_cancelled()) {
        scan_complete_ = true;
    }
    span.attribute("recode.analyzer.executable_region_count", static_cast<std::int64_t>(executable_regions));
    span.attribute("recode.analyzer.bytes_considered", static_cast<std::int64_t>(bytes_scanned));
    span.attribute("recode.analyzer.defined_address_rejections", static_cast<std::int64_t>(defined_addresses));
    span.attribute("recode.analyzer.instruction_definition_ranges_advanced",
                   static_cast<std::int64_t>(definition_cursor.instruction_ranges_advanced()));
    span.attribute("recode.analyzer.data_definition_ranges_advanced",
                   static_cast<std::int64_t>(definition_cursor.data_ranges_advanced()));
    span.attribute("recode.analyzer.shape_candidates", static_cast<std::int64_t>(shape_candidates));
    span.attribute("recode.analyzer.frequency_rejections", static_cast<std::int64_t>(frequency_rejections));
    span.attribute("recode.analyzer.shape_decode_cache_hits",
                   static_cast<std::int64_t>(shape_decode_cache.hits + parallel_cache_hits));
    span.attribute("recode.analyzer.shape_decode_attempts",
                   static_cast<std::int64_t>(shape_decode_cache.decode_attempts + parallel_decode_attempts));
    span.attribute("recode.analyzer.shape_decode_parallel_workers",
                   static_cast<std::int64_t>(shape_decode_worker_count_));
    span.attribute("recode.analyzer.shape_decode_parallel_batches",
                   static_cast<std::int64_t>(parallel_prefetch_batches));
    span.attribute("recode.analyzer.shape_decode_parallel_addresses",
                   static_cast<std::int64_t>(parallel_prefetch_addresses));
    span.attribute("recode.analyzer.shape_decode_parallel_cache_hits",
                   static_cast<std::int64_t>(parallel_cache_hits));
    span.attribute("recode.analyzer.shape_decode_parallel_decode_attempts",
                   static_cast<std::int64_t>(parallel_decode_attempts));
    span.attribute("recode.analyzer.shape_decode_parallel_microseconds",
                   static_cast<std::int64_t>(parallel_decode_microseconds));
    span.attribute("recode.analyzer.pseudo_flow_proofs_attempted", static_cast<std::int64_t>(proofs_attempted));
    span.attribute("recode.analyzer.invalid_proofs", static_cast<std::int64_t>(invalid_proofs));
    span.attribute("recode.analyzer.short_body_rejections", static_cast<std::int64_t>(short_body_rejections));
    span.attribute("recode.analyzer.insufficient_information_rejections",
                   static_cast<std::int64_t>(insufficient_information_rejections));
    span.attribute("recode.analyzer.data_overlap_rejections", static_cast<std::int64_t>(data_overlap_rejections));
    span.attribute("recode.analyzer.offcut_reference_rejections",
                   static_cast<std::int64_t>(offcut_reference_rejections));
    span.attribute("recode.analyzer.disassembly_rejections", static_cast<std::int64_t>(disassembly_rejections));
    span.attribute("recode.analyzer.candidates_materialized", static_cast<std::int64_t>(candidates_materialized));
    span.attribute("recode.analyzer.cancelled", cancellation.is_cancelled());
    span.attribute("recode.analyzer.cumulative_addresses_scanned", static_cast<std::int64_t>(scanned_addresses_));
    const std::string work_phase =
        candidate_found ? "candidate materialized; one-time continuation scheduled"
                        : scan_complete_ ? "executable residual set exhausted" : "executable residual scan";
    const std::string scan_detail = std::format(
        "scan bytes {}; signature starts {}; shape decodes serial/parallel {}/{}; look-ahead hits {}; "
        "parallel windows/addresses/workers {}/{}/{}; parallel decode time {} ms; flow proofs {}; "
        "offcut-reference rejections {}",
        bytes_scanned, shape_candidates, shape_decode_cache.decode_attempts, parallel_decode_attempts,
        shape_decode_cache.hits + parallel_cache_hits, parallel_prefetch_batches, parallel_prefetch_addresses,
        shape_decode_worker_count_, parallel_decode_microseconds / 1000U, proofs_attempted,
        offcut_reference_rejections);
    context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
        .analyzer = "Aggressive Instruction Finder",
        .phase = work_phase + " | " + scan_detail,
        .completed = scanned_addresses_,
        .total = total_scan_addresses_,
        .instructions_examined = shape_candidates,
        .references_examined = proofs_attempted,
        .functions_examined = context.functions().size(),
    });
    if (candidate_found) {
        span.attribute("recode.analyzer.candidate_address_hex", "0x" + first_candidate_address);
        span.attribute("recode.analyzer.gate_result", "candidate_found");
        span.result("candidate_found");
        telemetry::log(telemetry::Severity::info, "analyzer", "Aggressive instruction candidate batch was materialized",
                       std::array{telemetry::Field{"recode.analyzer.candidate_address_hex",
                                                   std::string{"0x" + first_candidate_address}},
                                  telemetry::Field{"recode.analyzer.candidates_materialized",
                                                   static_cast<std::int64_t>(candidates_materialized)},
                                  telemetry::Field{"recode.analyzer.shape_decode_parallel_workers",
                                                   static_cast<std::int64_t>(shape_decode_worker_count_)},
                                  telemetry::Field{"recode.analyzer.shape_decode_parallel_batches",
                                                   static_cast<std::int64_t>(parallel_prefetch_batches)},
                                  telemetry::Field{"recode.analyzer.shape_decode_parallel_addresses",
                                                   static_cast<std::int64_t>(parallel_prefetch_addresses)},
                                  telemetry::Field{"recode.analyzer.shape_decode_parallel_microseconds",
                                                   static_cast<std::int64_t>(parallel_decode_microseconds)},
                                  telemetry::Field{"recode.analyzer.instruction_definition_ranges_advanced",
                                                   static_cast<std::int64_t>(
                                                       definition_cursor.instruction_ranges_advanced())},
                                  telemetry::Field{"recode.analyzer.data_definition_ranges_advanced",
                                                   static_cast<std::int64_t>(definition_cursor.data_ranges_advanced())},
                                  telemetry::Field{"recode.analyzer.proof_instruction_limit", std::int64_t{4000}}});
    } else {
        span.attribute("recode.analyzer.gate_result", cancellation.is_cancelled() ? "cancelled" : "no_candidate");
        span.result(cancellation.is_cancelled() ? "cancelled" : "no_candidate");
        telemetry::log(telemetry::Severity::debug, "analyzer", "Aggressive instruction scan found no candidate",
                       std::array{telemetry::Field{"recode.analyzer.bytes_considered",
                                                   static_cast<std::int64_t>(bytes_scanned)},
                                  telemetry::Field{"recode.analyzer.instruction_definition_ranges_advanced",
                                                   static_cast<std::int64_t>(
                                                       definition_cursor.instruction_ranges_advanced())},
                                  telemetry::Field{"recode.analyzer.data_definition_ranges_advanced",
                                                   static_cast<std::int64_t>(definition_cursor.data_ranges_advanced())},
                                  telemetry::Field{"recode.analyzer.proofs_attempted",
                                                   static_cast<std::int64_t>(proofs_attempted)},
                                  telemetry::Field{"recode.analyzer.shape_decode_parallel_workers",
                                                   static_cast<std::int64_t>(shape_decode_worker_count_)},
                                  telemetry::Field{"recode.analyzer.shape_decode_parallel_batches",
                                                   static_cast<std::int64_t>(parallel_prefetch_batches)},
                                  telemetry::Field{"recode.analyzer.shape_decode_parallel_microseconds",
                                                   static_cast<std::int64_t>(parallel_decode_microseconds)}});
    }
}

} // namespace recode::analyzer
