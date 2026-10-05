// Module purpose: This module derives storage-only observations of register bytes that may originate at a candidate
// function's entry, including profile-qualified input slots and exact pre-clobber snapshots at raw call boundaries. It
// uses pre-optimization Low P-Code, candidate-body instruction membership, decoded machine control flow, and
// architecture-declared space kinds; it intentionally does not assign parameter names or source types.
export module recode.core.abi_register_evidence;

import std;
import recode.core.address;
import recode.core.address_range;
import recode.core.abi_calling_convention;
import recode.core.architecture;
import recode.core.diagnostics;
import recode.core.flow;
import recode.core.function;
import recode.core.function_candidates;
import recode.core.instruction;
import recode.core.pcode_opcode;
import recode.core.storage_location;

export namespace recode::core {

/// Records register bytes read by raw P-Code that may still carry a function-entry value.
/// This is storage-level may-evidence only: it has no parameter ordinal, name, type, or calling-convention claim.
struct AbiRegisterInputObservation final {
    /// Machine instruction containing this raw input use.
    Address instruction_address;
    /// Position of the raw P-Code operation within that instruction.
    std::uint32_t operation_ordinal{};
    /// Position of the register storage among that operation's ordered inputs.
    std::uint32_t input_ordinal{};
    /// Exact storage operand read by the operation before native optimization.
    StorageLocation input_storage;
    /// Disjoint byte pieces that may still originate from the function-entry register value on a reachable path.
    std::vector<StorageLocation> entry_backed_pieces;
    /// Whether an unresolved machine branch was overapproximated on a path to this read.
    bool control_flow_overapproximated{};

    /// Compares raw-use identity, exact storage, surviving entry bytes, and path precision.
    friend bool operator==(const AbiRegisterInputObservation&, const AbiRegisterInputObservation&) = default;
};

/// Records entry-backed register bytes immediately before a raw Low P-Code call may clobber them.
/// This call-site snapshot is storage provenance only; convention mapping must still identify argument slots.
struct AbiCallBoundaryObservation final {
    /// Machine instruction containing the call operation.
    Address instruction_address;
    /// Position of the raw call operation within that instruction.
    std::uint32_t operation_ordinal{};
    /// Disjoint register-byte pieces that may still contain values from the caller function's entry state.
    std::vector<StorageLocation> entry_backed_pieces;
    /// Whether unresolved control flow was widened on any path reaching this call boundary.
    bool control_flow_overapproximated{};

    /// Compares the exact call boundary, live entry-backed pieces, and path precision.
    friend bool operator==(const AbiCallBoundaryObservation&, const AbiCallBoundaryObservation&) = default;
};

/// Identifies whether a convention-slot match came from a function-entry use or a raw callsite snapshot.
enum class AbiRegisterSlotObservationSite : std::uint8_t {
    /// A raw function-body register input overlaps one convention argument slot.
    function_entry_input,
    /// A pre-clobber call snapshot retains bytes in one convention argument slot.
    call_argument,
};

/// Relates one raw register observation to a convention-defined logical argument position.
struct AbiRegisterSlotObservation final {
    /// Source collection that supplied this conditional slot match.
    AbiRegisterSlotObservationSite site{AbiRegisterSlotObservationSite::function_entry_input};
    /// Convention profile whose position mapping produced this may-match.
    std::string profile_id;
    /// Zero-based logical argument position selected by the convention profile.
    std::uint32_t ordinal{};
    /// Physical register class selecting this alternative, not a recovered source type.
    AbiValueClass value_class{AbiValueClass::integer_or_pointer};
    /// Full register range assigned to this logical argument position by the profile.
    StorageLocation slot_storage;
    /// Machine instruction containing the exact raw input or call operation.
    Address instruction_address;
    /// Raw Low-Pcode operation ordinal within the instruction.
    std::uint32_t operation_ordinal{};
    /// Raw operation input ordinal for a function-entry observation; absent for a callsite snapshot.
    std::optional<std::uint32_t> input_ordinal;
    /// Exact raw input storage for an entry use; absent for a callsite snapshot.
    std::optional<StorageLocation> input_storage;
    /// Slot bytes that may still carry function-entry values on a reachable path.
    std::vector<StorageLocation> entry_backed_pieces;
    /// Whether unresolved control flow was widened on a path to this observation.
    bool control_flow_overapproximated{};

    /// Compares slot identity, raw site, surviving bytes, and path precision.
    friend bool operator==(const AbiRegisterSlotObservation&, const AbiRegisterSlotObservation&) = default;
};

/// Holds register-address-space context and entry-origin observations derived without a prototype assumption.
struct AbiRegisterInputEvidence final {
    /// Architecture-declared register space names whose byte offsets can be modeled precisely.
    std::vector<std::string> register_address_spaces;
    /// Register spaces omitted from byte-range inference because their addressable unit is not one byte.
    std::vector<std::string> unsupported_register_address_spaces;
    /// Ordered raw input observations that may retain function-entry bytes.
    std::vector<AbiRegisterInputObservation> observations;
    /// Ordered pre-clobber call snapshots for register bytes that may still originate at function entry.
    std::vector<AbiCallBoundaryObservation> call_boundaries;
    /// Complete explicit convention alternatives whose register-class slots were matched.
    std::vector<AbiCallingConventionProfile> convention_profiles;
    /// Ordered may-matches from raw register uses and call boundaries to convention argument positions.
    std::vector<AbiRegisterSlotObservation> register_slot_observations;
    /// Whether the slot mapper exceeded its independent comparison/record budget and discarded all slot matches.
    bool convention_mapping_budget_exceeded{};
    /// Whether every exact body instruction start had a captured provider instruction row.
    bool body_instructions_complete{};
    /// Whether a documented analysis bound prevented complete entry-origin data-flow evaluation.
    bool analysis_budget_exceeded{};

    /// Compares the exact classification context and all occurrence-level observations.
    friend bool operator==(const AbiRegisterInputEvidence&, const AbiRegisterInputEvidence&) = default;
};

/// Finds register inputs and call-boundary snapshots that may retain bytes from the candidate's entry state.
/// @param body Exact immutable candidate-body payload defining instruction membership and entry.
/// @param instructions Exact materialized instruction and raw Low P-Code snapshots captured before optimization.
/// @param address_spaces Architecture descriptors; only byte-addressable spaces declared as `reg` are modeled.
/// @param convention_profiles Optional validated compiler-ABI alternatives whose input slots seed entry provenance
/// even when a no-prototype raw CALL has no explicit register operands.
/// @return Storage-level input/call evidence and its architecture/body coverage, or a diagnostic for inconsistent
/// input.
[[nodiscard]] Result<AbiRegisterInputEvidence>
find_abi_register_input_observations(const FunctionBodyHypothesisPayload& body,
                                     std::span<const Instruction> instructions,
                                     std::span<const AddressSpaceDescriptor> address_spaces,
                                     std::span<const AbiCallingConventionProfile> convention_profiles = {});

} // namespace recode::core

namespace recode::core::abi_register_evidence_detail {

/// Bounds register interval growth before a candidate graph can trigger quadratic analyzer memory use.
inline constexpr std::size_t maximum_register_ranges{100'000U};
/// Bounds block count so bounded byte-state joins retain predictable memory use.
inline constexpr std::size_t maximum_cfg_blocks{100'000U};
/// Bounds persisted call-site register snapshots independently of raw input-use observations.
inline constexpr std::size_t maximum_call_boundaries{100'000U};
/// Bounds explicit known and widened edges materialized by the analysis.
inline constexpr std::size_t maximum_cfg_edges{2'000'000U};
/// Bounds repeated Low P-Code transfer visits when loops require a fixed-point solve.
inline constexpr std::size_t maximum_transfer_steps{4'000'000U};
/// Bounds aggregate byte-range scanning and normalization work across CFG joins.
inline constexpr std::size_t maximum_range_merge_elements{1'000'000U};
/// Bounds interval comparisons performed while matching input uses and partial writes.
inline constexpr std::size_t maximum_range_scan_steps{16'000'000U};
/// Bounds raw-observation/profile-slot comparisons before they create convention-qualified graph rows.
inline constexpr std::size_t maximum_convention_slot_comparisons{16'000'000U};
/// Bounds persisted convention-qualified register observation rows independently of raw graph rows.
inline constexpr std::size_t maximum_convention_slot_observations{100'000U};

/// Identifies one half-open register-byte interval in the storage coordinate system supplied by P-Code.
struct RegisterByteRange final {
    /// Register address-space identity; equal offsets in other spaces remain unrelated.
    std::string space;
    /// First byte whose value may still originate at function entry.
    std::uint64_t begin{};
    /// First byte after the represented interval.
    std::uint64_t end{};

    /// Compares the complete interval used by range joins and deterministic ordering.
    friend bool operator==(const RegisterByteRange&, const RegisterByteRange&) = default;
};

/// Converts one byte-sized storage value into a checked half-open interval.
/// @param storage Exact storage operand from raw Low P-Code.
/// @return Non-empty interval, or no value when its end would overflow.
[[nodiscard]] std::optional<RegisterByteRange> register_byte_range(const StorageLocation& storage) {
    if (storage.space.name().empty() || storage.size == 0U ||
        storage.size > std::numeric_limits<std::uint64_t>::max() - storage.offset)
        return std::nullopt;
    return RegisterByteRange{storage.space.name(), storage.offset, storage.offset + storage.size};
}

/// Sorts and merges overlapping or adjacent byte ranges without crossing address spaces.
/// @param ranges Mutable ranges collected from raw register operands or CFG joins.
void normalize_register_ranges(std::vector<RegisterByteRange>& ranges) {
    std::ranges::sort(ranges, [](const auto& left, const auto& right) {
        return std::tie(left.space, left.begin, left.end) < std::tie(right.space, right.begin, right.end);
    });
    std::vector<RegisterByteRange> normalized;
    normalized.reserve(ranges.size());
    for (auto& range : ranges) {
        if (!normalized.empty() && normalized.back().space == range.space && range.begin <= normalized.back().end) {
            normalized.back().end = std::max(normalized.back().end, range.end);
        } else {
            normalized.push_back(std::move(range));
        }
    }
    ranges = std::move(normalized);
}

/// Adds may-entry intervals from one CFG path to a sorted register taint set.
/// @param target Existing incoming may-evidence ranges to widen.
/// @param additions New path ranges whose values can originate from function entry.
/// @return Whether the destination changed and must be reprocessed.
[[nodiscard]] bool join_register_ranges(std::vector<RegisterByteRange>& target,
                                        const std::vector<RegisterByteRange>& additions) {
    const auto original = target;
    target.insert(target.end(), additions.begin(), additions.end());
    normalize_register_ranges(target);
    return target != original;
}

/// Removes the bytes definitely replaced by one exact register output range.
/// @param ranges Current may-entry ranges crossing a decoded operation.
/// @param overwritten Storage range written by that operation.
void kill_register_range(std::vector<RegisterByteRange>& ranges, const RegisterByteRange& overwritten) {
    std::vector<RegisterByteRange> survivors;
    survivors.reserve(ranges.size() + 1U);
    for (const auto& range : ranges) {
        if (range.space != overwritten.space || range.end <= overwritten.begin || overwritten.end <= range.begin) {
            survivors.push_back(range);
            continue;
        }
        if (range.begin < overwritten.begin)
            survivors.push_back(RegisterByteRange{range.space, range.begin, overwritten.begin});
        if (overwritten.end < range.end)
            survivors.push_back(RegisterByteRange{range.space, overwritten.end, range.end});
    }
    ranges = std::move(survivors);
}

/// Intersects an exact P-Code input with the current entry-origin state.
/// @param storage Register input operand whose surviving bytes are being observed.
/// @param state Sorted entry-origin ranges reaching the operation along at least one CFG path.
/// @return Normalized pieces intersecting both the operand and the may-entry state.
[[nodiscard]] std::vector<RegisterByteRange> entry_intersections(const RegisterByteRange& storage,
                                                                 const std::vector<RegisterByteRange>& state) {
    std::vector<RegisterByteRange> result;
    for (const auto& live : state) {
        if (live.space == storage.space && live.end > storage.begin && storage.end > live.begin)
            result.push_back(
                RegisterByteRange{live.space, std::max(live.begin, storage.begin), std::min(live.end, storage.end)});
    }
    normalize_register_ranges(result);
    return result;
}

} // namespace recode::core::abi_register_evidence_detail

export namespace recode::core {

/// Finds raw register inputs that may still contain function-entry bytes on a reachable candidate CFG path.
/// @param body Exact immutable candidate-body payload defining instruction membership and entry.
/// @param instructions Exact materialized instruction and raw Low P-Code snapshots captured before optimization.
/// @param address_spaces Architecture descriptors; only byte-addressable spaces declared as `reg` are modeled.
/// @param convention_profiles Optional validated ABI alternatives whose entry slots remain trackable when provider
/// Low-Pcode omits no-prototype call operands.
/// @return Storage-level may-evidence and its architecture/body coverage, or a diagnostic for inconsistent input.
Result<AbiRegisterInputEvidence>
find_abi_register_input_observations(const FunctionBodyHypothesisPayload& body,
                                     std::span<const Instruction> instructions,
                                     std::span<const AddressSpaceDescriptor> address_spaces,
                                     std::span<const AbiCallingConventionProfile> convention_profiles) {
    using namespace abi_register_evidence_detail;
    AbiRegisterInputEvidence evidence;
    std::map<std::string, std::uint32_t> register_addressable_units;
    for (const auto& descriptor : address_spaces) {
        if (descriptor.id.name().empty() || descriptor.addressable_unit_size == 0U)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "ABI evidence requires named spaces with nonzero addressable units"));
        if (descriptor.kind != AddressSpaceKind::reg)
            continue;
        const auto [existing, inserted] =
            register_addressable_units.emplace(descriptor.id.name(), descriptor.addressable_unit_size);
        if (!inserted && existing->second != descriptor.addressable_unit_size)
            return std::unexpected(Error::make(DiagnosticCode::conflict,
                                               "An architecture describes one register space with conflicting units"));
    }
    for (const auto& [space, unit_size] : register_addressable_units) {
        if (unit_size == 1U)
            evidence.register_address_spaces.push_back(space);
        else
            evidence.unsupported_register_address_spaces.push_back(space);
    }

    // Avoid allocating candidate-start maps or CFG nodes for a body beyond the solver's documented node bound.
    if (body.instruction_starts.size() > maximum_cfg_blocks || body.body_ranges.size() > maximum_cfg_blocks) {
        evidence.analysis_budget_exceeded = true;
        return evidence;
    }
    const std::set<std::uint64_t> candidate_starts(body.instruction_starts.begin(), body.instruction_starts.end());
    std::map<std::uint64_t, const Instruction*> body_instructions;
    for (const auto& instruction : instructions) {
        if (instruction.key.address.space != body.entry.space ||
            !candidate_starts.contains(instruction.key.address.offset))
            continue;
        if (!body_instructions.emplace(instruction.key.address.offset, &instruction).second)
            return std::unexpected(Error::make(
                DiagnosticCode::conflict, "ABI evidence received duplicate raw rows for one candidate instruction"));
    }
    evidence.body_instructions_complete =
        !body.instruction_starts.empty() && body_instructions.size() == body.instruction_starts.size();
    if (!evidence.body_instructions_complete)
        return evidence;

    const auto is_register_space = [&](std::string_view name) {
        return std::ranges::binary_search(evidence.register_address_spaces, name);
    };
    std::vector<RegisterByteRange> entry_domain;
    if (convention_profiles.size() > maximum_abi_calling_convention_profiles)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "ABI entry seeding exceeds the bounded convention profile count"));
    std::set<std::string> profile_ids;
    for (const auto& profile : convention_profiles) {
        if (const auto valid = validate_abi_calling_convention_profile(profile); !valid)
            return std::unexpected(valid.error());
        if (!profile_ids.insert(profile.id).second)
            return std::unexpected(
                Error::make(DiagnosticCode::conflict, "ABI entry seeding received a duplicate convention profile"));
        for (const auto& slot : profile.argument_register_slots) {
            if (!std::ranges::binary_search(evidence.register_address_spaces, slot.storage.space.name()))
                continue;
            const auto range = register_byte_range(slot.storage);
            if (!range)
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "ABI entry seeding received invalid register-slot storage"));
            entry_domain.push_back(*range);
        }
    }
    for (const auto& [address, instruction] : body_instructions) {
        static_cast<void>(address);
        for (const auto& operation : instruction->pcode.operations) {
            for (const auto& input : operation.inputs) {
                if (!is_register_space(input.space.name()))
                    continue;
                const auto range = register_byte_range(input);
                if (!range)
                    return std::unexpected(
                        Error::make(DiagnosticCode::invalid_argument,
                                    "ABI register input storage has zero width or an overflowing byte interval"));
                if (entry_domain.size() >= maximum_register_ranges) {
                    evidence.analysis_budget_exceeded = true;
                    return evidence;
                }
                entry_domain.push_back(*range);
            }
            if (operation.output && is_register_space(operation.output->space.name()) &&
                !register_byte_range(*operation.output))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                                "ABI register output storage has zero width or an overflowing byte interval"));
        }
    }
    normalize_register_ranges(entry_domain);
    if (entry_domain.size() > maximum_register_ranges) {
        evidence.analysis_budget_exceeded = true;
        return evidence;
    }
    if (entry_domain.empty())
        return evidence;

    FunctionSnapshot function;
    function.key = FunctionKey{EntityId{"abi-register-evidence"}, body.entry};
    function.instruction_starts = body.instruction_starts;
    for (const auto& range : body.body_ranges) {
        if (range.start >= range.end_exclusive)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "ABI evidence received an empty candidate body range"));
        function.body.add(
            AddressRange{Address{body.entry.space, range.start}, Address{body.entry.space, range.end_exclusive - 1U}});
    }
    std::vector<Instruction> candidate_instructions;
    candidate_instructions.reserve(body_instructions.size());
    for (const auto& [address, instruction] : body_instructions) {
        static_cast<void>(address);
        candidate_instructions.push_back(*instruction);
    }
    function.blocks = build_basic_blocks(function, candidate_instructions);
    if (function.blocks.empty()) {
        evidence.body_instructions_complete = false;
        return evidence;
    }
    if (function.blocks.size() > maximum_cfg_blocks) {
        evidence.analysis_budget_exceeded = true;
        return evidence;
    }

    std::map<std::uint64_t, std::size_t> block_by_instruction;
    std::map<EntityId, std::size_t> block_by_id;
    for (std::size_t block_index = 0; block_index < function.blocks.size(); ++block_index) {
        const auto& block = function.blocks[block_index];
        block_by_id.emplace(block.id, block_index);
        for (const auto address : block.instruction_starts)
            block_by_instruction.emplace(address, block_index);
    }
    const auto entry = block_by_instruction.find(body.entry.offset);
    if (entry == block_by_instruction.end()) {
        evidence.body_instructions_complete = false;
        return evidence;
    }

    std::vector<std::map<std::size_t, bool>> successors(function.blocks.size());
    std::size_t cfg_edge_count = 0U;
    for (std::size_t block_index = 0; block_index < function.blocks.size(); ++block_index) {
        const auto& block = function.blocks[block_index];
        for (const auto& successor_id : block.successors) {
            const auto successor = block_by_id.find(successor_id);
            if (successor != block_by_id.end() && successors[block_index].emplace(successor->second, false).second)
                ++cfg_edge_count;
        }
        if (block.instruction_starts.empty())
            continue;
        const auto last = body_instructions.find(block.instruction_starts.back());
        if (last == body_instructions.end())
            continue;
        const auto& flow = last->second->flow;
        // Indirect control flow may reach any body block; retaining all such edges prevents false negatives.
        bool widen_targets =
            flow.kind == FlowKind::indirect_branch ||
            ((flow.kind == FlowKind::branch || flow.kind == FlowKind::conditional_branch) && !flow.target);
        if (flow.target && (flow.kind == FlowKind::branch || flow.kind == FlowKind::conditional_branch ||
                            flow.kind == FlowKind::indirect_branch)) {
            const bool target_in_body = std::ranges::any_of(body.body_ranges, [&](const auto& range) {
                return flow.target->space == body.entry.space && range.start <= flow.target->offset &&
                       flow.target->offset < range.end_exclusive;
            });
            widen_targets |= target_in_body && !candidate_starts.contains(flow.target->offset);
        }
        if (widen_targets)
            for (std::size_t target = 0; target < function.blocks.size(); ++target) {
                const auto [edge, inserted] = successors[block_index].emplace(target, true);
                if (inserted)
                    ++cfg_edge_count;
                else
                    edge->second = true;
                if (cfg_edge_count > maximum_cfg_edges) {
                    evidence.analysis_budget_exceeded = true;
                    return evidence;
                }
            }
        if (cfg_edge_count > maximum_cfg_edges) {
            evidence.analysis_budget_exceeded = true;
            return evidence;
        }
    }

    std::vector<std::vector<RegisterByteRange>> incoming_ranges(function.blocks.size());
    std::vector<bool> incoming_overapproximated(function.blocks.size());
    std::vector<bool> queued(function.blocks.size());
    std::deque<std::size_t> worklist;
    incoming_ranges[entry->second] = entry_domain;
    queued[entry->second] = true;
    worklist.push_back(entry->second);
    using ObservationKey = std::tuple<std::string, std::uint64_t, std::uint32_t, std::uint32_t>;
    struct ObservationAccumulator final {
        /// Exact original register operand associated with the use key.
        StorageLocation input_storage;
        /// Union of bytes that survive from function entry along at least one modeled path.
        std::vector<RegisterByteRange> entry_pieces;
        /// Whether a branch-widened path reached this particular occurrence.
        bool control_flow_overapproximated{};
    };
    std::map<ObservationKey, ObservationAccumulator> observations_by_use;
    using CallBoundaryKey = std::tuple<std::string, std::uint64_t, std::uint32_t>;
    struct CallBoundaryAccumulator final {
        /// Union of entry-origin bytes visible immediately before this call on at least one modeled path.
        std::vector<RegisterByteRange> entry_pieces;
        /// Whether a branch-widened path reached this particular call operation.
        bool control_flow_overapproximated{};
    };
    std::map<CallBoundaryKey, CallBoundaryAccumulator> call_boundaries_by_operation;
    std::size_t transfer_steps = 0U;
    std::size_t range_merge_elements = 0U;
    std::size_t range_scan_steps = 0U;
    // Count the size of each merge and interval scan so dense graphs cannot multiply bounded rows into unbounded work.
    const auto account_range_merge = [&](std::size_t existing, std::size_t additions) {
        const auto work = existing + additions;
        if (work > maximum_range_merge_elements - range_merge_elements)
            return false;
        range_merge_elements += work;
        return true;
    };
    const auto account_range_scan = [&](std::size_t examined) {
        if (examined > maximum_range_scan_steps - range_scan_steps)
            return false;
        range_scan_steps += examined;
        return true;
    };

    while (!worklist.empty()) {
        const auto block_index = worklist.front();
        worklist.pop_front();
        queued[block_index] = false;
        auto state = incoming_ranges[block_index];
        bool overapproximated = incoming_overapproximated[block_index];
        const auto& block = function.blocks[block_index];
        for (const auto instruction_address : block.instruction_starts) {
            const auto instruction_found = body_instructions.find(instruction_address);
            if (instruction_found == body_instructions.end()) {
                state.clear();
                continue;
            }
            const auto& operations = instruction_found->second->pcode.operations;
            if (operations.empty()) {
                // Missing instruction semantics may clobber any register, so entry taint stops at this boundary.
                state.clear();
                continue;
            }
            if (operations.size() > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "ABI evidence operation ordinal exceeds the wire format"));
            for (std::size_t operation_index = 0; operation_index < operations.size(); ++operation_index) {
                if (++transfer_steps > maximum_transfer_steps) {
                    evidence.analysis_budget_exceeded = true;
                    evidence.observations.clear();
                    return evidence;
                }
                const auto& operation = operations[operation_index];
                if (operation.inputs.size() > std::numeric_limits<std::uint32_t>::max())
                    return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                       "ABI evidence input ordinal exceeds the wire format"));
                for (std::size_t input_index = 0; input_index < operation.inputs.size(); ++input_index) {
                    const auto& input = operation.inputs[input_index];
                    if (!is_register_space(input.space.name()))
                        continue;
                    const auto input_range = register_byte_range(input);
                    if (!input_range)
                        return std::unexpected(
                            Error::make(DiagnosticCode::invalid_argument,
                                        "ABI register input storage has zero width or an overflowing byte interval"));
                    if (!account_range_scan(state.size())) {
                        evidence.analysis_budget_exceeded = true;
                        return evidence;
                    }
                    auto entry_pieces = entry_intersections(*input_range, state);
                    if (entry_pieces.empty())
                        continue;
                    const ObservationKey key{instruction_found->second->key.address.space.name(), instruction_address,
                                             static_cast<std::uint32_t>(operation_index),
                                             static_cast<std::uint32_t>(input_index)};
                    auto [observation, inserted] =
                        observations_by_use.try_emplace(key, ObservationAccumulator{input, {}, false});
                    if (!inserted && observation->second.input_storage != input)
                        return std::unexpected(
                            Error::make(DiagnosticCode::conflict,
                                        "One raw P-Code input occurrence changed storage across CFG revisits"));
                    if (!account_range_merge(observation->second.entry_pieces.size(), entry_pieces.size())) {
                        evidence.analysis_budget_exceeded = true;
                        return evidence;
                    }
                    static_cast<void>(join_register_ranges(observation->second.entry_pieces, entry_pieces));
                    if (observation->second.entry_pieces.size() > maximum_register_ranges) {
                        evidence.analysis_budget_exceeded = true;
                        evidence.observations.clear();
                        return evidence;
                    }
                    observation->second.control_flow_overapproximated |= overapproximated;
                }

                const auto semantics = pcode_operation_semantics(operation.opcode);
                if (semantics.effects.may_call && !state.empty()) {
                    const CallBoundaryKey key{instruction_found->second->key.address.space.name(), instruction_address,
                                              static_cast<std::uint32_t>(operation_index)};
                    auto boundary_found = call_boundaries_by_operation.find(key);
                    if (boundary_found == call_boundaries_by_operation.end()) {
                        if (call_boundaries_by_operation.size() >= maximum_call_boundaries) {
                            evidence.analysis_budget_exceeded = true;
                            return evidence;
                        }
                        boundary_found = call_boundaries_by_operation.emplace(key, CallBoundaryAccumulator{}).first;
                    }
                    auto& boundary = boundary_found->second;
                    if (!account_range_merge(boundary.entry_pieces.size(), state.size())) {
                        evidence.analysis_budget_exceeded = true;
                        return evidence;
                    }
                    static_cast<void>(join_register_ranges(boundary.entry_pieces, state));
                    if (boundary.entry_pieces.size() > maximum_register_ranges) {
                        evidence.analysis_budget_exceeded = true;
                        return evidence;
                    }
                    boundary.control_flow_overapproximated |= overapproximated;
                }
                if (semantics.effects.unknown_effect || semantics.effects.may_call) {
                    // Calls and unmodeled effects may clobber every register without an independently proven ABI rule.
                    state.clear();
                } else if (operation.output && is_register_space(operation.output->space.name())) {
                    const auto output_range = register_byte_range(*operation.output);
                    if (!output_range)
                        return std::unexpected(
                            Error::make(DiagnosticCode::invalid_argument,
                                        "ABI register output storage has zero width or an overflowing byte interval"));
                    if (!account_range_scan(state.size())) {
                        evidence.analysis_budget_exceeded = true;
                        return evidence;
                    }
                    kill_register_range(state, *output_range);
                }
                if (state.size() > maximum_register_ranges) {
                    evidence.analysis_budget_exceeded = true;
                    evidence.observations.clear();
                    return evidence;
                }
            }
        }

        for (const auto& [target, widened] : successors[block_index]) {
            if (!account_range_merge(incoming_ranges[target].size(), state.size())) {
                evidence.analysis_budget_exceeded = true;
                return evidence;
            }
            const bool ranges_changed = join_register_ranges(incoming_ranges[target], state);
            if (incoming_ranges[target].size() > maximum_register_ranges) {
                evidence.analysis_budget_exceeded = true;
                evidence.observations.clear();
                return evidence;
            }
            const bool precision_changed = (overapproximated || widened) && !incoming_overapproximated[target];
            if (precision_changed)
                incoming_overapproximated[target] = true;
            if ((ranges_changed || precision_changed) && !queued[target]) {
                queued[target] = true;
                worklist.push_back(target);
            }
        }
    }

    for (const auto& [key, accumulated] : observations_by_use) {
        const auto& [space, address, operation_ordinal, input_ordinal] = key;
        AbiRegisterInputObservation observation;
        observation.instruction_address = Address{AddressSpaceId{space}, address};
        observation.operation_ordinal = operation_ordinal;
        observation.input_ordinal = input_ordinal;
        observation.input_storage = accumulated.input_storage;
        observation.control_flow_overapproximated = accumulated.control_flow_overapproximated;
        for (const auto& range : accumulated.entry_pieces) {
            const auto width = range.end - range.begin;
            if (width == 0U || width > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "ABI evidence byte range exceeds the storage width limit"));
            observation.entry_backed_pieces.push_back(
                StorageLocation{AddressSpaceId{range.space}, range.begin, static_cast<std::uint32_t>(width)});
        }
        evidence.observations.push_back(std::move(observation));
    }
    for (const auto& [key, accumulated] : call_boundaries_by_operation) {
        const auto& [space, address, operation_ordinal] = key;
        AbiCallBoundaryObservation observation;
        observation.instruction_address = Address{AddressSpaceId{space}, address};
        observation.operation_ordinal = operation_ordinal;
        observation.control_flow_overapproximated = accumulated.control_flow_overapproximated;
        for (const auto& range : accumulated.entry_pieces) {
            const auto width = range.end - range.begin;
            if (width == 0U || width > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "ABI call-boundary byte range exceeds the storage width limit"));
            observation.entry_backed_pieces.push_back(
                StorageLocation{AddressSpaceId{range.space}, range.begin, static_cast<std::uint32_t>(width)});
        }
        evidence.call_boundaries.push_back(std::move(observation));
    }
    return evidence;
}

/// Adds conditional convention-position matches while retaining the raw storage observations as their source.
/// @param evidence Mutable storage-only evidence produced for one exact function-body candidate.
/// @param profiles Complete convention profiles resolved from the active processor language.
/// @return Success after adding bounded slot rows, or a diagnostic for an invalid profile/input shape.
Result<void> map_abi_register_slots(AbiRegisterInputEvidence& evidence,
                                    std::span<const AbiCallingConventionProfile> profiles) {
    using namespace abi_register_evidence_detail;
    if (!std::ranges::is_sorted(evidence.register_address_spaces) ||
        std::ranges::adjacent_find(evidence.register_address_spaces) != evidence.register_address_spaces.end())
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
                        "ABI convention mapping requires sorted and unique register-space identities"));
    for (const auto& space : evidence.register_address_spaces)
        if (space.empty())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                            "ABI convention mapping cannot classify an empty register-space identity"));
    if (profiles.size() > maximum_abi_calling_convention_profiles)
        return std::unexpected(
            Error::make(DiagnosticCode::resource_unavailable, "An ABI convention query exceeds its profile bound"));
    std::set<std::string> profile_ids;
    for (const auto& profile : profiles) {
        if (const auto valid = validate_abi_calling_convention_profile(profile); !valid)
            return valid;
        if (!profile_ids.insert(profile.id).second)
            return std::unexpected(Error::make(DiagnosticCode::conflict,
                                               "One ABI convention query contains a duplicate profile identity"));
    }
    evidence.convention_profiles.assign(profiles.begin(), profiles.end());
    std::ranges::sort(evidence.convention_profiles, {}, &AbiCallingConventionProfile::id);
    evidence.register_slot_observations.clear();
    evidence.convention_mapping_budget_exceeded = false;
    if (!evidence.body_instructions_complete || evidence.analysis_budget_exceeded)
        return {};

    std::size_t comparisons{};
    bool budget_exceeded{};
    /// Intersects entry-backed byte pieces with one profile slot and the exact raw operand when present.
    /// @param pieces May-origin ranges supplied by a validated raw register observation or call snapshot.
    /// @param slot Exact register range assigned to one logical position by the convention.
    /// @param input_constraint Raw input range that narrows a function-entry use; absent for call snapshots.
    /// @return Normalized slot bytes supported by every requested storage constraint.
    const auto intersect_pieces = [&](std::span<const StorageLocation> pieces, const StorageLocation& slot,
                                      const std::optional<StorageLocation>& input_constraint) {
        std::vector<RegisterByteRange> intersections;
        const auto slot_range = register_byte_range(slot);
        const auto input_range =
            input_constraint ? register_byte_range(*input_constraint) : std::optional<RegisterByteRange>{};
        if (!slot_range || (input_constraint && !input_range))
            return intersections;
        for (const auto& piece : pieces) {
            if (++comparisons > maximum_convention_slot_comparisons) {
                budget_exceeded = true;
                return std::vector<RegisterByteRange>{};
            }
            const auto piece_range = register_byte_range(piece);
            if (!piece_range || piece_range->space != slot_range->space)
                continue;
            const auto begin = std::max(piece_range->begin, slot_range->begin);
            const auto end = std::min(piece_range->end, slot_range->end);
            if (input_range) {
                if (input_range->space != slot_range->space)
                    continue;
                const auto restricted_begin = std::max(begin, input_range->begin);
                const auto restricted_end = std::min(end, input_range->end);
                if (restricted_begin < restricted_end)
                    intersections.push_back(RegisterByteRange{slot_range->space, restricted_begin, restricted_end});
            } else if (begin < end) {
                intersections.push_back(RegisterByteRange{slot_range->space, begin, end});
            }
        }
        if (!budget_exceeded)
            normalize_register_ranges(intersections);
        return intersections;
    };
    /// Appends one fully sourced positional row while enforcing global comparison and record budgets.
    /// @param site Raw entry use or pre-clobber call snapshot that supplied the candidate bytes.
    /// @param profile_id Stable convention identity that defines the logical ordinal.
    /// @param slot Complete positional register alternative from that profile.
    /// @param address Instruction address containing the exact low-P-Code observation.
    /// @param operation_ordinal Raw operation position within the instruction.
    /// @param input_ordinal Raw operand position; absent for a whole call-boundary snapshot.
    /// @param input_storage Exact raw register input; absent for a whole call-boundary snapshot.
    /// @param pieces Entry-backed pieces from the raw may-origin analysis.
    /// @param overapproximated Whether unresolved control flow widened the source path set.
    /// @return No value; an empty intersection emits no row and budget overflow fails closed for the whole mapping.
    const auto append_match = [&](AbiRegisterSlotObservationSite site, std::string_view profile_id,
                                  const AbiRegisterSlot& slot, const Address& address, std::uint32_t operation_ordinal,
                                  std::optional<std::uint32_t> input_ordinal,
                                  std::optional<StorageLocation> input_storage, std::span<const StorageLocation> pieces,
                                  bool overapproximated) {
        auto matched_pieces = intersect_pieces(pieces, slot.storage, input_storage);
        if (budget_exceeded || matched_pieces.empty())
            return;
        if (evidence.register_slot_observations.size() >= maximum_convention_slot_observations) {
            budget_exceeded = true;
            return;
        }
        AbiRegisterSlotObservation observation;
        observation.site = site;
        observation.profile_id = profile_id;
        observation.ordinal = slot.ordinal;
        observation.value_class = slot.value_class;
        observation.slot_storage = slot.storage;
        observation.instruction_address = address;
        observation.operation_ordinal = operation_ordinal;
        observation.input_ordinal = input_ordinal;
        observation.input_storage = input_storage;
        observation.control_flow_overapproximated = overapproximated;
        for (const auto& range : matched_pieces) {
            const auto width = range.end - range.begin;
            if (width == 0U || width > std::numeric_limits<std::uint32_t>::max()) {
                budget_exceeded = true;
                return;
            }
            observation.entry_backed_pieces.emplace_back(AddressSpaceId{range.space}, range.begin,
                                                         static_cast<std::uint32_t>(width));
        }
        evidence.register_slot_observations.push_back(std::move(observation));
    };

    for (const auto& profile : profiles) {
        for (const auto& slot : profile.argument_register_slots) {
            if (!std::ranges::binary_search(evidence.register_address_spaces, slot.storage.space.name()))
                continue;
            for (const auto& input : evidence.observations) {
                if (++comparisons > maximum_convention_slot_comparisons) {
                    budget_exceeded = true;
                    break;
                }
                append_match(AbiRegisterSlotObservationSite::function_entry_input, profile.id, slot,
                             input.instruction_address, input.operation_ordinal, input.input_ordinal,
                             input.input_storage, input.entry_backed_pieces, input.control_flow_overapproximated);
                if (budget_exceeded)
                    break;
            }
            if (budget_exceeded)
                break;
            for (const auto& boundary : evidence.call_boundaries) {
                if (++comparisons > maximum_convention_slot_comparisons) {
                    budget_exceeded = true;
                    break;
                }
                append_match(AbiRegisterSlotObservationSite::call_argument, profile.id, slot,
                             boundary.instruction_address, boundary.operation_ordinal, std::nullopt, std::nullopt,
                             boundary.entry_backed_pieces, boundary.control_flow_overapproximated);
                if (budget_exceeded)
                    break;
            }
            if (budget_exceeded)
                break;
        }
        if (budget_exceeded)
            break;
    }
    if (budget_exceeded) {
        evidence.register_slot_observations.clear();
        evidence.convention_mapping_budget_exceeded = true;
        return {};
    }
    /// Orders mapped rows by stable profile, site, raw operation, operand, class, and physical storage identity.
    /// @param left First conditional slot row being compared.
    /// @param right Second conditional slot row being compared.
    /// @return True when left belongs before right in the durable graph order.
    std::ranges::sort(evidence.register_slot_observations, [](const auto& left, const auto& right) {
        return std::tie(left.profile_id, left.site, left.instruction_address.space, left.instruction_address.offset,
                        left.operation_ordinal, left.input_ordinal, left.ordinal, left.value_class,
                        left.slot_storage.space, left.slot_storage.offset, left.slot_storage.size) <
               std::tie(right.profile_id, right.site, right.instruction_address.space, right.instruction_address.offset,
                        right.operation_ordinal, right.input_ordinal, right.ordinal, right.value_class,
                        right.slot_storage.space, right.slot_storage.offset, right.slot_storage.size);
    });
    return {};
}

} // namespace recode::core
