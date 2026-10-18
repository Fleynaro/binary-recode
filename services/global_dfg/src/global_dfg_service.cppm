// Module purpose: This module owns immutable function-local Low P-code graphs and mutable virtual call-target links.
// It supplies thread-safe demand-driven register, stack, memory, guard, slice, context, and discriminator queries
// while keeping late target discovery out of the canonical per-function DFG and CFG.
export module recode.service.global_dfg;

import std;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.address_space;
import recode.core.diagnostics;
import recode.core.function;
import recode.core.hypothesis;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.core.contracts.global_dfg;
import recode.runtime.telemetry;
import recode.service.global_dfg.builder;
import recode.service.global_dfg.snapshot_codec;

namespace recode::services::global_dfg::detail {

using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::DiagnosticCode;
using recode::core::Error;
using recode::core::FunctionKey;
using recode::core::hypothesis_digest_hex;
using recode::core::PcodeOpcode;
using recode::core::Result;
using recode::core::StorageLocation;
using namespace recode::core::contracts;
namespace telemetry = recode::runtime::telemetry;

/// Limits recursive call-summary expansion independently of iterative slice-route depth.
/// The slice worklist can track long parent-linked routes, but nested summary helpers still use host recursion; this
/// cap turns excessive summary expansion into an explicit incomplete result before it can exhaust the process stack.
inline constexpr std::size_t maximum_recursive_call_resolution_depth = 256U;

/// Appends one length-prefixed inventory field so binary and textual components cannot alias.
/// @param destination Canonical machine-data identity material under construction.
/// @param value Exact bytes or text component to append.
void append_machine_data_identity_component(std::string& destination, std::string_view value) {
    destination.append(std::to_string(value.size()));
    destination.push_back(':');
    destination.append(value);
}

/// Appends one unsigned range coordinate using the stable decimal wire-independent representation.
/// @param destination Canonical machine-data identity material under construction.
/// @param value Address, count, or width to append.
void append_machine_data_identity_integer(std::string& destination, std::uint64_t value) {
    const auto encoded = std::to_string(value);
    append_machine_data_identity_component(destination, encoded);
}

/// Folds an exact byte stream into a fixed-size SHA-256 chain without copying a whole image region.
/// Relocation slots are zero-filled before reaching this accumulator so the result can be compared across rebases;
/// the associated relocation expressions remain separate canonical facts in the inventory.
class MachineDataDigestChain final {
public:
    /// Initializes a domain-separated accumulator for one region's relocation-normalized byte stream.
    MachineDataDigestChain() : state_("recode.global_dfg.machine_data_normalized_bytes.v1") {
        buffer_.reserve(chunk_capacity);
    }

    /// Appends exact non-relocation bytes while preserving their order and bounded scratch usage.
    /// @param bytes Source bytes that are not covered by a loader relocation.
    void append(std::span<const std::uint8_t> bytes) {
        while (!bytes.empty()) {
            const auto available = chunk_capacity - buffer_.size();
            const auto count = std::min(available, bytes.size());
            buffer_.insert(buffer_.end(), bytes.begin(), bytes.begin() + static_cast<std::ptrdiff_t>(count));
            bytes = bytes.subspan(count);
            byte_count_ += count;
            // Fixed-size chunks keep peak scratch memory independent of the image region size.
            if (buffer_.size() == chunk_capacity)
                flush_chunk();
        }
    }

    /// Appends zero bytes for a relocation slot whose value is represented by its loader expression.
    /// @param count Number of relocated bytes to mask in the normalized byte stream.
    void append_relocation_mask(std::size_t count) {
        while (count != 0U) {
            const auto available = chunk_capacity - buffer_.size();
            const auto appended = std::min(available, count);
            buffer_.insert(buffer_.end(), appended, 0U);
            count -= appended;
            byte_count_ += appended;
            // Flush on the same boundaries as ordinary input so normalized hashes remain streaming and deterministic.
            if (buffer_.size() == chunk_capacity)
                flush_chunk();
        }
    }

    /// Completes the deterministic digest after adding any final partial chunk.
    /// @return Full lowercase SHA-256 hex digest for the exact-length normalized byte stream.
    [[nodiscard]] std::string finish() {
        if (!buffer_.empty())
            flush_chunk();
        std::string final_material{"recode.global_dfg.machine_data_normalized_finish.v1"};
        append_machine_data_identity_component(final_material, state_);
        append_machine_data_identity_integer(final_material, chunk_count_);
        append_machine_data_identity_integer(final_material, byte_count_);
        return hypothesis_digest_hex(final_material);
    }

private:
    /// Maximum temporary byte buffer retained while hashing one large mapped region.
    static constexpr std::size_t chunk_capacity = 64U * 1024U;

    /// Folds one full or final chunk into the rolling digest state.
    void flush_chunk() {
        const auto chunk_digest = hypothesis_digest_hex(std::span<const std::uint8_t>{buffer_});
        std::string next_state{"recode.global_dfg.machine_data_normalized_step.v1"};
        append_machine_data_identity_component(next_state, state_);
        append_machine_data_identity_component(next_state, chunk_digest);
        append_machine_data_identity_integer(next_state, chunk_count_);
        state_ = hypothesis_digest_hex(next_state);
        ++chunk_count_;
        buffer_.clear();
    }

    /// Fixed-size rolling digest state for all chunks already consumed.
    std::string state_;
    /// At most one fixed-size chunk of exact or masked bytes.
    std::vector<std::uint8_t> buffer_;
    /// Number of bytes represented, including masked relocation positions.
    std::uint64_t byte_count_{};
    /// Number of fixed-size digest chunks already folded into state_.
    std::uint64_t chunk_count_{};
};

/// Hashes one region while replacing every validated relocation slot with zero bytes.
/// @param region Exact mapped region whose raw bytes remain owned by the Global DFG service.
/// @param relocations Address-sorted relocations that belong to region's address space.
/// @return Stable digest for all non-relocation bytes and zero-filled relocation spans.
[[nodiscard]] std::string relocation_normalized_region_digest(
    const GlobalDfgMachineDataRegion& region, std::span<const GlobalDfgMachineDataRelocation> relocations) {
    MachineDataDigestChain digest;
    const auto region_begin = region.start.offset;
    const auto region_end = region_begin + region.bytes.size();
    auto cursor = region_begin;
    for (const auto& relocation : relocations) {
        // The caller supplies one address-space group; relocations outside this region belong to another digest row.
        if (relocation.place.offset < region_begin || relocation.place.offset >= region_end)
            continue;
        const auto relocation_begin = relocation.place.offset;
        const auto relocation_end = relocation_begin + relocation.width_bytes;
        const auto begin_index = static_cast<std::size_t>(cursor - region_begin);
        const auto relocation_index = static_cast<std::size_t>(relocation_begin - region_begin);
        digest.append(std::span<const std::uint8_t>{region.bytes}.subspan(begin_index,
                                                                          relocation_index - begin_index));
        digest.append_relocation_mask(relocation.width_bytes);
        // Advance past the relocation slot so its original loaded bytes never enter the normalized stream.
        cursor = relocation_end;
    }
    const auto tail_index = static_cast<std::size_t>(cursor - region_begin);
    digest.append(std::span<const std::uint8_t>{region.bytes}.subspan(tail_index));
    return std::string{"gdf-machine-data-region-relocation-normalized-sha256-v1-"} + digest.finish();
}

/// Computes a digest-only view of every published machine-data region and relocation.
/// @param regions All validated non-overlapping regions, grouped and sorted by address space.
/// @param relocations All validated loader expressions, grouped and sorted by place address.
/// @return Canonically ordered metadata and content digests with no copy of source bytes.
[[nodiscard]] GlobalDfgMachineDataManifest make_machine_data_manifest(
    const std::map<std::string, std::vector<GlobalDfgMachineDataRegion>, std::less<>>& regions,
    const std::map<std::string, std::vector<GlobalDfgMachineDataRelocation>, std::less<>>& relocations) {
    GlobalDfgMachineDataManifest manifest;
    std::string identity_material{"recode.global_dfg.machine_data_manifest.v2"};
    for (const auto& [space_name, space_regions] : regions) {
        const auto relocation_group = relocations.find(space_name);
        const std::span<const GlobalDfgMachineDataRelocation> space_relocations =
            relocation_group == relocations.end()
                ? std::span<const GlobalDfgMachineDataRelocation>{}
                : std::span<const GlobalDfgMachineDataRelocation>{relocation_group->second};
        for (const auto& region : space_regions) {
            const auto content_id = std::string{"gdf-machine-data-region-sha256-v1-"} +
                hypothesis_digest_hex(std::span<const std::uint8_t>{region.bytes});
            const auto relocation_normalized_content_id =
                relocation_normalized_region_digest(region, space_relocations);
            const auto size_bytes = static_cast<std::uint64_t>(region.bytes.size());
            manifest.regions.push_back(GlobalDfgMachineDataRegionIdentity{
                region.start, size_bytes, content_id, relocation_normalized_content_id,
                region.read_only, region.executable, region.memory_big_endian});
            manifest.mapped_byte_count += size_bytes;

            append_machine_data_identity_component(identity_material, space_name);
            append_machine_data_identity_integer(identity_material, region.start.offset);
            append_machine_data_identity_integer(identity_material, size_bytes);
            append_machine_data_identity_component(identity_material, content_id);
            append_machine_data_identity_component(identity_material, relocation_normalized_content_id);
            append_machine_data_identity_integer(identity_material, region.read_only ? 1U : 0U);
            append_machine_data_identity_integer(identity_material, region.executable ? 1U : 0U);
            append_machine_data_identity_integer(
                identity_material, region.memory_big_endian ? (*region.memory_big_endian ? 2U : 1U) : 0U);
        }
    }
    for (const auto& [space_name, space_relocations] : relocations) {
        for (const auto& relocation : space_relocations) {
            manifest.relocations.push_back(relocation);
            append_machine_data_identity_component(identity_material, space_name);
            append_machine_data_identity_integer(identity_material, relocation.place.offset);
            append_machine_data_identity_integer(identity_material, relocation.width_bytes);
            append_machine_data_identity_integer(identity_material, std::to_underlying(relocation.kind));
            append_machine_data_identity_integer(identity_material, relocation.target.has_value() ? 1U : 0U);
            if (relocation.target) {
                append_machine_data_identity_component(identity_material, relocation.target->space.name());
                append_machine_data_identity_integer(identity_material, relocation.target->offset);
            }
            append_machine_data_identity_component(identity_material, std::to_string(relocation.addend));
        }
    }
    manifest.content_id = std::string{"gdf-machine-data-inventory-sha256-v2-"} +
                          hypothesis_digest_hex(identity_material);
    return manifest;
}

/// Produces one project-local key for a function identity and its code entry.
/// @param function Stable function entity and entry address to encode.
/// @return Canonical key used by graph, target, and reverse-caller indexes.
[[nodiscard]] std::string function_key(const FunctionKey& function) {
    return function.entity.value() + "@" + function.entry.space.name() + ":" +
           std::to_string(function.entry.offset);
}

/// Produces an address-only lookup key for direct call targets without scanning installed functions.
/// @param space Code address-space name carried by the caller's machine snapshot.
/// @param offset Constant direct-target address bits from the raw Low P-code operand.
/// @return Stable composite key for the entry-address index.
[[nodiscard]] std::string function_entry_key(std::string_view space, std::uint64_t offset) {
    return std::string{space} + ":" + std::to_string(offset);
}

/// Keeps only the entry address and explicit no-return declaration needed to reason about direct caller continuations.
/// Stable identity remains the surrounding catalog key, avoiding another copy of every function key in this fact.
struct FunctionReturnabilityFact final {
    /// Address-space-qualified function entry used to match direct Low P-code CALL operands.
    Address entry;
    /// Whether every modeled invocation is known not to return normally.
    bool no_return{};
};

/// Summarizes all stable function identities that currently share one machine entry address.
/// The count pair makes alias-safe no-return proofs maintainable in constant expected time per graph update.
struct FunctionEntryReturnabilitySummary final {
    /// Number of stable function identities currently installed at this exact entry.
    std::size_t identity_count{};
    /// Number of installed identities whose metadata explicitly promises no normal return.
    std::size_t no_return_count{};
};

/// Describes only the eligibility changes caused by one function publication or removal.
struct NoReturnEligibilityDelta final {
    /// Entry keys that become proven non-returning in the staged graph view.
    std::unordered_set<std::string> added;
    /// Entry keys that stop being proven non-returning in the staged graph view.
    std::unordered_set<std::string> removed;

    /// Returns all affected keys for direct-caller invalidation.
    /// @return Each entry whose no-return proof changed, in deterministic key order.
    [[nodiscard]] std::vector<std::string> changed_keys() const {
        std::vector<std::string> result;
        result.reserve(added.size() + removed.size());
        result.insert(result.end(), added.begin(), added.end());
        result.insert(result.end(), removed.begin(), removed.end());
        std::ranges::sort(result);
        return result;
    }
};

/// Checks whether every installed identity at an entry is explicitly marked non-returning.
/// @param summary Alias counts for one exact address; an empty summary is never an eligible target.
/// @return True only when at least one identity exists and every identity agrees on no-return behavior.
[[nodiscard]] bool proves_no_return(const FunctionEntryReturnabilitySummary& summary) {
    return summary.identity_count != 0U && summary.identity_count == summary.no_return_count;
}

/// Adjusts one address summary for the addition or removal of a function identity.
/// @param summary Mutable count pair associated with one exact function entry.
/// @param fact Entry address and no-return declaration being applied.
/// @param add True to add the identity; false to remove the same previously installed fact.
/// @post Counts never underflow when callers pass the exact previously installed fact.
void adjust_returnability_summary(FunctionEntryReturnabilitySummary& summary,
                                  const FunctionReturnabilityFact& fact, bool add) {
    if (add) {
        ++summary.identity_count;
        summary.no_return_count += fact.no_return ? 1U : 0U;
        return;
    }
    if (summary.identity_count == 0U || (fact.no_return && summary.no_return_count == 0U))
        return;
    --summary.identity_count;
    summary.no_return_count -= fact.no_return ? 1U : 0U;
}

/// Computes local proof changes without scanning unrelated installed functions.
/// @param summaries Current per-entry alias counts protected by the service graph lock.
/// @param previous Function fact being replaced or removed, when present.
/// @param replacement New fact being published, when present.
/// @return Entry keys whose all-alias proof flips, plus constant-size added/removed lookup sets.
[[nodiscard]] NoReturnEligibilityDelta compute_no_return_delta(
    const std::unordered_map<std::string, FunctionEntryReturnabilitySummary>& summaries,
    const std::optional<FunctionReturnabilityFact>& previous,
    const std::optional<FunctionReturnabilityFact>& replacement) {
    std::unordered_map<std::string, FunctionEntryReturnabilitySummary> before;
    std::unordered_map<std::string, FunctionEntryReturnabilitySummary> after;
    const auto touch = [&](const FunctionReturnabilityFact& fact) {
        const auto key = function_entry_key(fact.entry.space.name(), fact.entry.offset);
        if (!before.contains(key)) {
            if (const auto existing = summaries.find(key); existing != summaries.end())
                before.emplace(key, existing->second);
            else
                before.emplace(key, FunctionEntryReturnabilitySummary{0U, 0U});
            after.emplace(key, before.at(key));
        }
        return key;
    };
    if (previous)
        static_cast<void>(touch(*previous));
    if (replacement)
        static_cast<void>(touch(*replacement));
    if (previous)
        adjust_returnability_summary(after.at(function_entry_key(previous->entry.space.name(),
                                                   previous->entry.offset)), *previous, false);
    if (replacement)
        adjust_returnability_summary(after.at(function_entry_key(replacement->entry.space.name(),
                                                                  replacement->entry.offset)),
                                     *replacement, true);

    NoReturnEligibilityDelta delta;
    for (const auto& [key, before_summary] : before) {
        const auto was_proven = proves_no_return(before_summary);
        const auto becomes_proven = proves_no_return(after.at(key));
        if (was_proven == becomes_proven)
            continue;
        (becomes_proven ? delta.added : delta.removed).insert(key);
    }
    return delta;
}

/// Selects exact entry keys for which every installed function identity is marked non-returning.
/// @param facts One current fact per stable function identity in the service's closed local graph view.
/// @return Constant-time lookup set safe for suppressing direct normal-call continuation; aliases must agree.
[[nodiscard]] std::unordered_set<std::string> known_no_return_entry_keys(
    const std::map<std::string, FunctionReturnabilityFact, std::less<>>& facts) {
    std::map<std::string, FunctionEntryReturnabilitySummary, std::less<>> summaries;
    for (const auto& [identity, fact] : facts) {
        static_cast<void>(identity);
        auto& summary = summaries[function_entry_key(fact.entry.space.name(), fact.entry.offset)];
        ++summary.identity_count;
        summary.no_return_count += fact.no_return ? 1U : 0U;
    }

    std::unordered_set<std::string> result;
    result.reserve(summaries.size());
    for (const auto& [entry_key, summary] : summaries) {
        // Multiple project entities can share one machine address; a returning alias keeps the call continuation.
        if (proves_no_return(summary))
            result.insert(entry_key);
    }
    return result;
}

/// Finds changed no-return entry eligibility between two immutable service catalogs.
/// @param before Previously published per-function returnability facts.
/// @param after Proposed catalog after one graph publication or removal.
/// @return Sorted address keys whose all-aliases no-return proof changed.
[[nodiscard]] std::vector<std::string> changed_no_return_entries(
    const std::map<std::string, FunctionReturnabilityFact, std::less<>>& before,
    const std::map<std::string, FunctionReturnabilityFact, std::less<>>& after) {
    const auto previous = known_no_return_entry_keys(before);
    const auto current = known_no_return_entry_keys(after);
    std::vector<std::string> changed;
    changed.reserve(previous.size() + current.size());
    for (const auto& entry : previous) {
        if (!current.contains(entry))
            changed.push_back(entry);
    }
    for (const auto& entry : current) {
        if (!previous.contains(entry))
            changed.push_back(entry);
    }
    std::ranges::sort(changed);
    return changed;
}

/// Removes only redundant copies of the same conjunct from a readable path-condition expression.
/// @param expression Existing and newly accumulated guard expression.
/// @param maximum_length Upper bound for the rendered result; overflow becomes an explicit unknown guard.
/// @return A precedence-preserving conjunction with exact duplicate atoms removed.
/// @sideeffects None; callers retain ownership of the input expression.
[[nodiscard]] std::string conjoin_guard_expressions(std::string_view expression,
                                                    std::size_t maximum_length = 512U) {
    const auto trim = [](std::string_view value) {
        while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front())) != 0)
            value.remove_prefix(1U);
        while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back())) != 0)
            value.remove_suffix(1U);
        return value;
    };
    const auto unwrap = [&](std::string_view value) {
        value = trim(value);
        while (value.size() >= 2U && value.front() == '(' && value.back() == ')') {
            std::size_t depth{};
            bool encloses_all = true;
            for (std::size_t index = 0U; index < value.size(); ++index) {
                if (value[index] == '(')
                    ++depth;
                else if (value[index] == ')') {
                    if (depth == 0U) {
                        encloses_all = false;
                        break;
                    }
                    --depth;
                    if (depth == 0U && index + 1U != value.size()) {
                        encloses_all = false;
                        break;
                    }
                }
            }
            if (!encloses_all || depth != 0U)
                break;
            value = trim(value.substr(1U, value.size() - 2U));
        }
        return value;
    };
    std::vector<std::string> factors;
    const auto append_factors = [&](auto&& self, std::string_view input) -> void {
        const auto value = unwrap(input);
        std::size_t depth{};
        std::size_t segment_start{};
        bool split{};
        for (std::size_t index = 0U; index + 1U < value.size(); ++index) {
            if (value[index] == '(')
                ++depth;
            else if (value[index] == ')' && depth > 0U)
                --depth;
            else if (depth == 0U && value[index] == '&' && value[index + 1U] == '&') {
                self(self, value.substr(segment_start, index - segment_start));
                segment_start = index + 2U;
                ++index;
                split = true;
            }
        }
        if (split) {
            self(self, value.substr(segment_start));
            return;
        }
        const auto factor = trim(value);
        if (factor.empty() || factor == "true")
            return;
        // An OR expression remains parenthesized when it becomes one factor of a larger conjunction.
        depth = 0U;
        bool has_top_level_or{};
        for (std::size_t index = 0U; index + 1U < factor.size(); ++index) {
            if (factor[index] == '(')
                ++depth;
            else if (factor[index] == ')' && depth > 0U)
                --depth;
            else if (depth == 0U && factor[index] == '|' && factor[index + 1U] == '|') {
                has_top_level_or = true;
                break;
            }
        }
        std::string normalized{factor};
        if (has_top_level_or)
            normalized = "(" + normalized + ")";
        if (std::ranges::find(factors, normalized) == factors.end())
            factors.push_back(std::move(normalized));
    };
    append_factors(append_factors, expression);
    if (factors.empty())
        return "true";
    // Preserve the established incomplete-result signal instead of hiding it inside a rendered conjunction.
    if (const auto unknown = std::ranges::find_if(factors, [](const std::string& factor) {
            return factor.starts_with("unknown");
        }); unknown != factors.end())
        return *unknown;
    std::string combined;
    for (const auto& factor : factors) {
        if (!combined.empty())
            combined += " && ";
        combined += factor;
        if (combined.size() > maximum_length)
            return "unknown(guard_expression_budget)";
    }
    return factors.size() == 1U ? combined : "(" + combined + ")";
}

/// Allocates a process-local discriminator so a saved cursor cannot address another service instance's session.
/// @return Monotonic service identity; the value is ephemeral and has no persistence or graph-identity meaning.
[[nodiscard]] std::uint64_t next_service_cursor_identity() {
    static std::atomic<std::uint64_t> next_identity{1U};
    return next_identity.fetch_add(1U, std::memory_order_relaxed);
}

/// One matched call edge shared by a resumable Global DFG traversal route.
struct SliceCallFrame final {
    /// Stable call-site identity in the caller graph.
    std::string call_site;
    /// Canonical callee key selected for this invocation.
    std::string callee_key;
};

/// One immutable parent-linked call frame shared by traversal states below this invocation.
struct SliceCallContextNode final {
    /// Outer route prefix, or null for the first call boundary from the query root.
    std::shared_ptr<const SliceCallContextNode> parent;
    /// Exact call site and callee represented by this invocation step.
    SliceCallFrame frame;
    /// Result-local ID indexing the public compact route record.
    std::uint32_t id{};
    /// Number of call frames from the root through this node.
    std::uint32_t depth{};
};

/// A cheap shared handle to an immutable exact call-route prefix.
struct SliceCallContext final {
    /// Last immutable frame; following parent links describes the complete route.
    std::shared_ptr<const SliceCallContextNode> tail;

    /// Returns the result-local route ID, with zero reserved for an empty root context.
    /// @return Interned route ID or zero when no call frame is active.
    [[nodiscard]] std::uint32_t id() const noexcept {
        return tail ? tail->id : 0U;
    }

    /// Returns the route depth used for limits and compatibility materialization.
    /// @return Number of active call frames, or zero for the root context.
    [[nodiscard]] std::uint32_t size() const noexcept {
        return tail ? tail->depth : 0U;
    }

    /// Reports whether no call boundary has been entered from the query root.
    /// @return True for the empty route context.
    [[nodiscard]] bool empty() const noexcept {
        return !tail;
    }

    /// Returns the newest matched frame for exact caller/callee unwinding.
    /// @return The immutable last frame; callers must check that the context is non-empty.
    [[nodiscard]] const SliceCallFrame& back() const {
        return tail->frame;
    }

    /// Removes one matched frame by moving to its already shared parent prefix.
    /// @return No value; an empty route remains empty for conservative query-root fallback.
    void pop_back() noexcept {
        if (tail)
            tail = tail->parent;
    }
};

/// One pending local or interprocedural node in a resumable bounded slice worklist.
struct SliceState final {
    /// Function containing the local graph node or symbolic entry.
    FunctionKey function;
    /// Local operation or value identity, unused for an implicit entry.
    GlobalDfgId node{};
    /// Indicates that this state is a call-context-only entry with no persistent local ID.
    bool implicit{};
    /// Whether node names an operation rather than an SSA value.
    bool is_operation{};
    /// Storage needed to resolve an implicit entry across the next caller boundary.
    std::optional<StorageLocation> storage;
    /// Number of nested call links already followed.
    std::size_t call_depth{};
    /// Parent-linked call context used to match entries/returns without copying complete route prefixes.
    SliceCallContext call_context;
    /// Bounded conjunction of local edge predicates accumulated for this dependency route.
    std::string guard{"true"};
    /// Concrete relay node used only to draw and preserve paths through transit-only entries.
    std::optional<GlobalDfgNodeRef> linkage_anchor;
    /// Shared absolute-memory vertex when this state represents global rather than local data.
    std::optional<GlobalDfgGlobalMemoryLocation> global_memory_location;
    /// Function already represented by a shared global vertex; prevents local self-aliasing.
    std::optional<std::string> global_memory_excluded_function;
};

/// Persistent worklist checkpoint used to pause and resume one direction-specific slice query.
struct SliceTraversalCheckpoint final {
    /// True after the initial origins and pinned query snapshot have been accepted.
    bool initialized{};
    /// Direction captured on the first page and fixed for every continuation.
    bool forward{};
    /// True when this invocation yielded at its page limit while eligible work remains queued.
    bool paused_for_page{};
    /// Policy captured on the first page so continuation cannot change proof or work budgets.
    GlobalDfgQueryPolicy policy;
    /// Accumulated result metadata and the currently produced output page.
    GlobalDfgSliceResult result;
    /// Not-yet-expanded states retained across cursor calls.
    std::vector<SliceState> pending;
    /// Context-qualified states already expanded by earlier pages.
    std::set<std::string> visited;
    /// Positive storage-input summaries proved while exploring this pinned query's call-target snapshot.
    std::map<std::string, GlobalDfgInputSummaryResult, std::less<>> positive_input_summaries;
    /// Intern table keeping result-local call-route IDs stable across page boundaries.
    std::map<std::tuple<std::uint32_t, std::string, std::string>,
             std::shared_ptr<const SliceCallContextNode>> interned_call_contexts;
    /// Number of interned route records already delivered to earlier pages.
    std::size_t emitted_call_context_count{};
    /// Number of unique top-level worklist states expanded by the latest page.
    std::size_t last_page_work_items{};
};

/// Immutable strongly-connected-component labels for one call-target snapshot and optional analysis overlay.
struct FunctionCallComponentSnapshot final {
    /// Target revision whose known call edges were used to form the components.
    std::uint64_t target_snapshot_version{};
    /// Alias-candidate cap that shaped the call graph represented by this snapshot.
    std::size_t maximum_alias_candidates{};
    /// Overlay identity pinned with the derived edges; null denotes the service-wide target view.
    std::shared_ptr<const GlobalDfgQueryAnalysisTargetOverlay> analysis_target_overlay;
    /// Component label for each graph body pointer, which remains stable while the service snapshot is pinned.
    std::unordered_map<const GlobalDfgLocalGraph*, std::size_t> component_by_graph;
    /// Entry-reachable blocks per graph, used to keep dead call sites out of recursion components and summaries.
    std::unordered_map<const GlobalDfgLocalGraph*, std::vector<bool>> reachable_blocks_by_graph;
};

/// Retains a bounded resumable DFG worklist without holding the immutable source graphs alive.
struct SliceCursorSession final {
    /// Exact pending work, visited keys, result-local routes, and pinned query policy.
    SliceTraversalCheckpoint checkpoint;
    /// Monotonic sequence expected from the next continuation request.
    std::uint64_t next_page_sequence{1U};
    /// Approximate memory charged to the bounded service-local continuation cache.
    std::size_t estimated_bytes{};
    /// LRU sequence updated only when a page is consumed.
    std::uint64_t last_access_sequence{};
};

/// One selected canonical value range and context in the transparent value-flow worklist.
struct ValueFlowTraversalState final {
    /// Function-local SSA value currently being explained.
    GlobalDfgNodeRef value;
    /// Selected LSB-first intervals that still contribute to the query result.
    std::vector<GlobalDfgBitRange> ranges;
    /// Bounded conjunction of local and interprocedural path conditions.
    std::string guard{"true"};
    /// Confidence of the path relation, independent from bit-map precision.
    GlobalDfgProofState certainty{GlobalDfgProofState::must};
    /// Matched call-site route required to keep repeated invocations distinct.
    std::vector<GlobalDfgCallSiteId> call_chain;
};

/// Carries one resolved LOAD result and its exact raw slice routes into the range projection phase.
struct ValueFlowMemoryLoad final {
    /// Canonical local LOAD operation whose payload is being projected.
    GlobalDfgNodeRef operation;
    /// Canonical SSA output of the LOAD.
    GlobalDfgNodeRef output;
    /// Resolved byte fragments or explicit unknown remainder at the operation's pre-state.
    GlobalDfgResolutionResult resolution;
    /// Raw slice edges that establish the call/context route to this memory access.
    std::vector<GlobalDfgSliceEdge> routes;
    /// True only after the resolver produced a value result for the access.
    bool resolved{};
};

/// Resumable transparent-flow analysis state; canonical source graphs are looked up anew under each page lock.
struct ValueFlowTraversalCheckpoint final {
    /// Set after origin validation, raw-slice construction, and range-aware memory setup complete.
    bool initialized{};
    /// Direction selected by the original query and fixed across every continuation.
    bool forward{};
    /// True when the latest invocation yielded voluntarily with pending work.
    bool paused_for_page{};
    /// True when semantic exploration is exhausted, even if already computed output still awaits paging.
    bool work_complete{};
    /// Origin and normalized query policy pinned by the first page.
    GlobalDfgValueFlowOrigin origin;
    /// Initial call, alias, state, range, and revision policy pinned by the first page.
    GlobalDfgValueFlowPolicy policy;
    /// Cumulative query status and the not-yet-emitted output buffer for the current continuation.
    GlobalDfgValueFlowResult result;
    /// Exact result of the raw matched-context slice reused by range-aware processing.
    GlobalDfgSliceResult raw_slice;
    /// Normalized initial bit intervals requested at the root.
    std::vector<GlobalDfgBitRange> initial_ranges;
    /// Graph-qualified root value used for fallback frontier evidence.
    GlobalDfgNodeRef root_ref;
    /// Context-sensitive semantic worklist retained between requests.
    std::vector<ValueFlowTraversalState> pending;
    /// Visited state keys prevent cycles and duplicate expansion across page boundaries.
    std::set<std::string> visited;
    /// Range projections of memory accesses discovered in the raw slice.
    std::map<std::string, ValueFlowMemoryLoad> memory_load_flows;
    /// Number of unique worklist states expanded by the latest requested work page.
    std::size_t last_page_work_items{};
    /// Graph revisions read during preflight; a changed revision invalidates a suspended traversal.
    std::map<std::string, std::uint64_t> referenced_graph_versions;
};

/// Retains one semantic worklist and its accumulated value-flow records between bounded page requests.
struct ValueFlowCursorSession final {
    /// Resumable query state; it contains graph identities and derived evidence, never graph-body handles.
    ValueFlowTraversalCheckpoint checkpoint;
    /// Next page position expected for graph nodes.
    std::size_t next_node_index{};
    /// Next page position expected for semantic transitions.
    std::size_t next_transition_index{};
    /// Next page position expected for structured incomplete-frontier records.
    std::size_t next_frontier_index{};
    /// Exact sequence required from the next continuation request.
    std::uint64_t next_page_sequence{1U};
    /// Approximate resident bytes charged against the bounded cursor cache.
    std::size_t estimated_bytes{};
    /// LRU sequence updated only when a page is consumed.
    std::uint64_t last_access_sequence{};
};

/// Caps externally supplied identity text before it becomes an indexed telemetry attribute.
/// @param value Profile or protocol identity from a portable service input.
/// @return The original bounded label, or its first 128 bytes when the provider supplied an oversized value.
[[nodiscard]] std::string bounded_telemetry_label(std::string_view value) {
    constexpr std::size_t maximum_label_bytes = 128U;
    return std::string{value.substr(0U, std::min(value.size(), maximum_label_bytes))};
}

/// Selects a stack-safe ceiling for one nested resolver expansion.
/// @param policy User query policy that bounds explicit call-summary work.
/// @return The stricter of the user budget and this implementation's recursion-safety limit.
[[nodiscard]] std::size_t recursive_call_depth_limit(const GlobalDfgQueryPolicy& policy) noexcept {
    return std::min(policy.maximum_call_depth, maximum_recursive_call_resolution_depth);
}

/// Attaches bounded function and logical-operation identity to one public service span.
/// @param span Public query span that must be distinguishable inside a multi-function trace.
/// @param function Stable function key named by the client's query.
/// @return No value; identity text is capped before it reaches indexed telemetry attributes.
void annotate_query_identity(telemetry::Span& span, const FunctionKey& function) {
    auto identity = function_key(function);
    if (identity.size() > 256U)
        identity.resize(256U);
    span.attribute("recode.global_dfg.function_identity", identity);
    const auto operation_id = telemetry::current_operation_id();
    if (!operation_id.empty())
        span.attribute("recode.global_dfg.operation_id", operation_id.value());
}

/// Records bounded range-query totals on the public value-flow span.
/// @param span Active service boundary whose result must be correlated with its trace.
/// @param result Completed range traversal, including any explicit frontier.
/// @return No value; records aggregate counts rather than hot-loop events.
void annotate_value_flow_result(telemetry::Span& span, const GlobalDfgValueFlowResult& result) {
    std::size_t exact_count{};
    std::size_t computed_count{};
    std::size_t unresolved_count{};
    std::size_t preserved_call_effect_count{};
    for (const auto& transition : result.transitions) {
        exact_count += transition.precision == GlobalDfgValueFlowPrecision::exact_mapping ? 1U : 0U;
        computed_count += transition.semantics == GlobalDfgValueFlowSemantics::computed_dependency ? 1U : 0U;
        unresolved_count += transition.precision == GlobalDfgValueFlowPrecision::unresolved ? 1U : 0U;
        preserved_call_effect_count += transition.detail ==
            "ABI-preserved register state crosses this CALL unchanged" ? 1U : 0U;
    }
    span.attribute("recode.global_dfg.value_flow.node_count", static_cast<std::int64_t>(result.nodes.size()));
    span.attribute("recode.global_dfg.value_flow.transition_count",
                   static_cast<std::int64_t>(result.transitions.size()));
    span.attribute("recode.global_dfg.value_flow.exact_transition_count",
                   static_cast<std::int64_t>(exact_count));
    span.attribute("recode.global_dfg.value_flow.computed_transition_count",
                   static_cast<std::int64_t>(computed_count));
    span.attribute("recode.global_dfg.value_flow.unresolved_transition_count",
                   static_cast<std::int64_t>(unresolved_count));
    span.attribute("recode.global_dfg.value_flow.preserved_call_effect_count",
                   static_cast<std::int64_t>(preserved_call_effect_count));
    span.attribute("recode.global_dfg.value_flow.frontier_count",
                   static_cast<std::int64_t>(result.frontiers.size()));
    span.attribute("recode.global_dfg.value_flow.frontiers_truncated", result.frontiers_truncated);
    span.attribute("recode.global_dfg.value_flow.visited_states",
                   static_cast<std::int64_t>(result.visited_states));
    span.attribute("recode.global_dfg.target_snapshot_version",
                   static_cast<std::int64_t>(result.target_snapshot_version));
    span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
    span.attribute("recode.global_dfg.incomplete", result.incomplete);
    span.result(result.incomplete ? "partial" : "ok");
}

/// Emits one aggregate warning when value-flow must stop at an unsupported or bounded frontier.
/// @param direction Stable traversal direction used for the bounded log category.
/// @param result Partial result whose stable reason and cost explain why traversal stopped.
/// @return No value; records no Low P-code contents or unbounded witness payload.
void log_value_flow_frontier(std::string_view direction, const GlobalDfgValueFlowResult& result) {
    telemetry::log(telemetry::Severity::warning, "global_dfg", "Value-flow traversal stopped at a modeled frontier",
                   std::array{telemetry::Field{"recode.global_dfg.value_flow.direction", std::string{direction}},
                              telemetry::Field{"recode.global_dfg.value_flow.incomplete_reason",
                                               result.incomplete_reason},
                              telemetry::Field{"recode.global_dfg.value_flow.visited_states",
                                               static_cast<std::int64_t>(result.visited_states)},
                              telemetry::Field{"recode.global_dfg.value_flow.transition_count",
                                               static_cast<std::int64_t>(result.transitions.size())},
                              telemetry::Field{"recode.global_dfg.value_flow.frontier_count",
                                               static_cast<std::int64_t>(result.frontiers.size())}});
}

/// Emits one bounded warning when a materialized or batched slice cannot cover every requested dependency path.
/// @param direction Stable query direction (`backward` or `forward`) used for the log category.
/// @param origin_count Number of roots sharing this traversal and budget.
/// @param result Partial union result whose stable frontier reason and work count explain the stop.
/// @return No value; node identities, guards, and Low P-code contents are excluded from this aggregate record.
void log_slice_frontier(std::string_view direction, std::size_t origin_count,
                        const GlobalDfgSliceResult& result) {
    telemetry::log(telemetry::Severity::warning, "global_dfg", "DFG slice stopped at a modeled frontier",
                   std::array{telemetry::Field{"recode.global_dfg.slice.direction", std::string{direction}},
                              telemetry::Field{"recode.global_dfg.slice.origin_count",
                                               static_cast<std::int64_t>(origin_count)},
                              telemetry::Field{"recode.global_dfg.slice.incomplete_reason",
                                               result.incomplete_reason},
                              telemetry::Field{"recode.global_dfg.slice.visited_states",
                                               static_cast<std::int64_t>(result.visited_states)},
                              telemetry::Field{"recode.global_dfg.slice.edge_count",
                                               static_cast<std::int64_t>(result.edges.size())},
                              telemetry::Field{"recode.global_dfg.slice.call_context_count",
                                               static_cast<std::int64_t>(result.call_contexts.size())},
                              telemetry::Field{"recode.global_dfg.slice.frontier_count",
                                               static_cast<std::int64_t>(result.frontiers.size())},
                              telemetry::Field{"recode.global_dfg.slice.frontiers_truncated",
                                               result.frontiers_truncated}});
}

/// Counts edge and frontier records whose compatibility call-chain vector was intentionally omitted.
/// @param result Completed or partial slice with compact result-local route identities.
/// @return Aggregate count of records that require call-context-table reconstruction.
[[nodiscard]] std::size_t truncated_slice_route_record_count(const GlobalDfgSliceResult& result) {
    return static_cast<std::size_t>(std::ranges::count_if(
               result.edges, &GlobalDfgSliceEdge::call_chain_truncated)) +
           static_cast<std::size_t>(std::ranges::count_if(
               result.frontiers, &GlobalDfgTraversalFrontier::call_chain_truncated));
}

/// Produces one exact storage key without merging adjacent or overlapping bit ranges.
/// @param storage Storage slice selected by a value or memory-state query.
/// @return Canonical local key used by effect and candidate indexes.
[[nodiscard]] std::string storage_key(const StorageLocation& storage) {
    return storage.space.name() + ":" + std::to_string(storage.offset) + ":" + std::to_string(storage.size);
}

/// Compares two storage ranges and reports any overlapping byte interval in the same address space.
/// @param first First address-space-qualified byte slice.
/// @param second Second address-space-qualified byte slice.
/// @return True when both intervals overlap; overflowed endpoints conservatively count as overlapping.
[[nodiscard]] bool storage_overlaps(const StorageLocation& first, const StorageLocation& second) {
    if (first.space != second.space)
        return false;
    const auto first_end = first.offset + first.size;
    const auto second_end = second.offset + second.size;
    if (first_end < first.offset || second_end < second.offset)
        return true;
    return first.offset < second_end && second.offset < first_end;
}

/// Checks whether one explicit machine-effect slice fully covers another without overflowing its endpoints.
/// @param covering Storage range claimed to remain preserved across a call boundary.
/// @param requested Storage range whose post-call value is being resolved.
/// @return True only when the same address space and every requested byte are included.
[[nodiscard]] bool storage_covers(const StorageLocation& covering, const StorageLocation& requested) {
    if (covering.space != requested.space || covering.offset > requested.offset)
        return false;
    const auto covering_end = covering.offset + covering.size;
    const auto requested_end = requested.offset + requested.size;
    return covering_end >= covering.offset && requested_end >= requested.offset && covering_end >= requested_end;
}

/// Checks whether one demanded entry storage can carry an argument under a complete ABI profile.
/// @param profile Resolved register classes and stack-placement facts for the target function.
/// @param location Requested target-entry value or stack slot.
/// @return True for a configured argument register or bytes within the incoming stack-argument area; unrelated spaces stay broad.
[[nodiscard]] bool convention_allows_argument(const recode::core::AbiCallingConventionProfile& profile,
                                              const GlobalDfgLocation& location) {
    if (location.memory_contents)
        return true;
    if (location.storage.space.name() == "register") {
        return std::ranges::any_of(profile.argument_register_slots, [&](const auto& slot) {
            return storage_covers(slot.storage, location.storage);
        });
    }
    if (location.storage.space.name() == "stack") {
        // A byte-slice query may start inside a wider stack argument, so alignment applies to argument placement,
        // not to every queried subrange. The profile's first-argument boundary still excludes return/shadow slots.
        return location.storage.offset >= profile.first_stack_argument_offset_from_entry_sp;
    }
    return true;
}

/// Checks whether one machine register is a declared function result or preserved ABI state.
/// @param profile Resolved return slots and callee-preserved register ranges for one candidate target.
/// @param storage Caller register range requested after the call.
/// @return Pair of return-slot and preserved-register classifications, both false for volatile non-results.
[[nodiscard]] std::pair<bool, bool> convention_register_effect(
    const recode::core::AbiCallingConventionProfile& profile, const StorageLocation& storage) {
    const bool is_return = std::ranges::any_of(profile.return_register_slots, [&](const auto& slot) {
        return storage_covers(slot.storage, storage);
    });
    const bool is_preserved = std::ranges::any_of(profile.callee_preserved_registers, [&](const auto& preserved) {
        return storage_covers(preserved, storage);
    });
    return {is_return, is_preserved};
}

/// Finds an operation by stable ID through the immutable graph's prebuilt position index.
/// @param graph Local graph snapshot owning the operation.
/// @param id Stable operation ID requested by a point, slice, or access query.
/// @return Indexed vector position, or `operations.end()` when the ID is absent or the index is invalid.
[[nodiscard]] std::vector<GlobalDfgOperation>::const_iterator find_operation(
    const GlobalDfgLocalGraph& graph, GlobalDfgId id) {
    const auto index = graph.operation_index.find(id);
    if (index == graph.operation_index.end() || index->second >= graph.operations.size())
        return graph.operations.end();
    const auto found = graph.operations.cbegin() + static_cast<std::ptrdiff_t>(index->second);
    return found->id == id ? found : graph.operations.end();
}

/// Finds an SSA value by stable ID through the immutable graph's prebuilt position index.
/// @param graph Local graph snapshot owning the value.
/// @param id Stable SSA value ID requested by a resolver or slice query.
/// @return Indexed vector position, or `values.end()` when the ID is absent or the index is invalid.
[[nodiscard]] std::vector<GlobalDfgValue>::const_iterator find_value(
    const GlobalDfgLocalGraph& graph, GlobalDfgId id) {
    const auto index = graph.value_index.find(id);
    if (index == graph.value_index.end() || index->second >= graph.values.size())
        return graph.values.end();
    const auto found = graph.values.cbegin() + static_cast<std::ptrdiff_t>(index->second);
    return found->id == id ? found : graph.values.end();
}

/// Renders one linked comparison operand using the exact SSA identity emitted by the CFG guard builder.
/// @param graph Immutable local graph owning the linked value.
/// @param value_id Stable SSA value ID consumed by the comparison.
/// @return Width-qualified storage for constants/entry values or definition-qualified storage for derived values.
[[nodiscard]] std::string guard_value_key(const GlobalDfgLocalGraph& graph, GlobalDfgId value_id) {
    const auto value = find_value(graph, value_id);
    if (value == graph.values.end())
        return "value:v" + std::to_string(value_id);
    if ((value->kind == GlobalDfgValueKind::constant || value->kind == GlobalDfgValueKind::local_entry) &&
        value->storage)
        return storage_key(*value->storage);
    if (value->storage)
        return "value:v" + std::to_string(value->id) + "[" + storage_key(*value->storage) + "]";
    return "value:v" + std::to_string(value->id);
}

/// Stores one typed comparison against an object-relative field loaded by a local access.
struct GuardTagConstraint final {
    /// Signed byte offset of the discriminator load from its normalized object base.
    std::int64_t field_offset{};
    /// Effective bit-vector comparison selected by the exact CFG edge.
    GlobalDfgPredicateOperator predicate{GlobalDfgPredicateOperator::equal};
    /// Width of the compared bit-vector, used to preserve signed and unsigned ordering semantics.
    std::uint32_t width_bits{};
    /// AND mask applied to the field value; the width mask means the comparison observes the whole field.
    std::uint64_t value_mask{};
    /// True only when the comparison observes the complete untransformed discriminator value.
    bool full_value_comparison{};
    /// True when the comparison accepts exactly the recorded constant.
    bool equality{};
    /// Constant value compared with the loaded tag bits.
    std::uint64_t value{};
    /// Exact SSA value produced by the object-relative discriminator load.
    GlobalDfgId tag_value{};
    /// Comparison operation identified by the typed CFG predicate, absent for a direct zero/nonzero test.
    std::optional<GlobalDfgId> comparison_operation;
    /// Index of the disjunctive CFG route containing this conjunctive fact.
    std::size_t route_index{};
};

/// Carries the root and exact constant transform recovered from one predicate operand.
/// This small value exists so discriminator reasoning can keep a masked comparison attached to its original LOAD
/// without treating the masked bits as the full field value.
struct NormalizedGuardOperand final {
    /// Root SSA value after supported COPY and constant-mask operations.
    GlobalDfgId value{};
    /// Constant value when the supported expression is entirely constant.
    std::optional<std::uint64_t> constant;
    /// Composed AND mask when at least one supported INT_AND was traversed.
    std::optional<std::uint64_t> mask;
};

/// Resolves a value through only bit-preserving copies and constant AND masks.
/// @param graph Graph that owns the SSA value and any supported defining operation.
/// @param value_id SSA value used by one typed predicate operand.
/// @return Root value, composed constant mask, or constant result; unsupported transforms stop at their output.
/// @pre The value identity belongs to graph and has already passed graph-version validation.
[[nodiscard]] NormalizedGuardOperand normalize_guard_operand(const GlobalDfgLocalGraph& graph,
                                                              GlobalDfgId value_id) {
    auto current = value_id;
    std::optional<std::uint64_t> composed_mask;
    std::set<GlobalDfgId> visited;
    for (std::size_t depth = 0U; depth < 32U && visited.insert(current).second; ++depth) {
        const auto value = find_value(graph, current);
        if (value == graph.values.end())
            return {current, std::nullopt, composed_mask};
        if (value->kind == GlobalDfgValueKind::constant && value->constant_value) {
            const auto bits = value->storage && value->storage->size > 0U && value->storage->size <= 8U
                                  ? static_cast<std::uint32_t>(value->storage->size * 8U)
                                  : 64U;
            const auto width_mask = bits == 64U ? std::numeric_limits<std::uint64_t>::max()
                                                : (std::uint64_t{1U} << bits) - 1U;
            const auto constant = *value->constant_value & width_mask;
            return {current, composed_mask ? std::optional<std::uint64_t>{constant & *composed_mask}
                                           : std::optional<std::uint64_t>{constant}, composed_mask};
        }
        if (!value->defining_operation)
            return {current, std::nullopt, composed_mask};
        const auto definition = find_operation(graph, *value->defining_operation);
        if (definition == graph.operations.end())
            return {current, std::nullopt, composed_mask};
        if (definition->low_pcode.opcode == PcodeOpcode::copy && definition->inputs.size() == 1U) {
            current = definition->inputs.front();
            continue;
        }
        if (definition->low_pcode.opcode != PcodeOpcode::int_and || definition->inputs.size() != 2U)
            return {current, std::nullopt, composed_mask};
        const auto left = find_value(graph, definition->inputs[0]);
        const auto right = find_value(graph, definition->inputs[1]);
        const auto left_constant = left != graph.values.end() && left->kind == GlobalDfgValueKind::constant
                                       ? left->constant_value : std::nullopt;
        const auto right_constant = right != graph.values.end() && right->kind == GlobalDfgValueKind::constant
                                        ? right->constant_value : std::nullopt;
        if (left_constant && right_constant) {
            const auto width = value->storage && value->storage->size > 0U && value->storage->size <= 8U
                                   ? static_cast<std::uint32_t>(value->storage->size * 8U) : 64U;
            const auto width_mask = width == 64U ? std::numeric_limits<std::uint64_t>::max()
                                                  : (std::uint64_t{1U} << width) - 1U;
            const auto constant = *left_constant & *right_constant & width_mask;
            return {current, composed_mask ? std::optional<std::uint64_t>{constant & *composed_mask}
                                           : std::optional<std::uint64_t>{constant}, composed_mask};
        }
        if (left_constant.has_value() == right_constant.has_value())
            return {current, std::nullopt, composed_mask};
        const auto mask = (left_constant ? *left_constant : *right_constant);
        const auto width = value->storage && value->storage->size > 0U && value->storage->size <= 8U
                               ? static_cast<std::uint32_t>(value->storage->size * 8U) : 64U;
        const auto width_mask = width == 64U ? std::numeric_limits<std::uint64_t>::max()
                                             : (std::uint64_t{1U} << width) - 1U;
        composed_mask = composed_mask ? (*composed_mask & mask & width_mask) : (mask & width_mask);
        current = left_constant ? definition->inputs[1] : definition->inputs[0];
    }
    // A cycle or excessive wrapper chain is not simplified into a false field identity.
    return {current, std::nullopt, composed_mask};
}

/// Swaps a comparison when the object field is the right operand of the Low P-code operation.
/// @param predicate Original effective predicate from the CFG edge.
/// @return Equivalent operator with operands exchanged; equality and inequality are symmetric.
[[nodiscard]] GlobalDfgPredicateOperator reverse_guard_predicate(GlobalDfgPredicateOperator predicate) {
    switch (predicate) {
    case GlobalDfgPredicateOperator::signed_less: return GlobalDfgPredicateOperator::signed_greater;
    case GlobalDfgPredicateOperator::signed_less_equal: return GlobalDfgPredicateOperator::signed_greater_equal;
    case GlobalDfgPredicateOperator::signed_greater: return GlobalDfgPredicateOperator::signed_less;
    case GlobalDfgPredicateOperator::signed_greater_equal: return GlobalDfgPredicateOperator::signed_less_equal;
    case GlobalDfgPredicateOperator::unsigned_less: return GlobalDfgPredicateOperator::unsigned_greater;
    case GlobalDfgPredicateOperator::unsigned_less_equal: return GlobalDfgPredicateOperator::unsigned_greater_equal;
    case GlobalDfgPredicateOperator::unsigned_greater: return GlobalDfgPredicateOperator::unsigned_less;
    case GlobalDfgPredicateOperator::unsigned_greater_equal: return GlobalDfgPredicateOperator::unsigned_less_equal;
    default: return predicate;
    }
}

/// Finds typed constant predicates whose source is an exact object-relative discriminator LOAD.
/// @param graph Graph whose SSA values and memory base relations own the path predicates.
/// @param object_base Machine storage proven to represent the same object in this caller or callee.
/// @param guard Structured guard paths attached to the selected operation.
/// @return Same-object constant comparison facts with route, mask, width, and operation provenance; unsupported or
///         incomplete paths remain unclassified.
[[nodiscard]] std::vector<GuardTagConstraint> guard_tag_constraints(
    const GlobalDfgLocalGraph& graph, const StorageLocation& object_base, const GlobalDfgGuardResult& guard) {
    std::vector<GuardTagConstraint> constraints;
    if (!guard.typed_alternatives)
        return constraints;
    const auto bit_width = [](const GlobalDfgValue& value) -> std::optional<std::uint32_t> {
        if (!value.storage || value.storage->size == 0U ||
            value.storage->size > std::numeric_limits<std::uint32_t>::max() / 8U)
            return std::nullopt;
        return static_cast<std::uint32_t>(value.storage->size * 8U);
    };
    for (std::size_t route_index = 0U; route_index < guard.typed_alternatives->size(); ++route_index) {
        const auto& route = (*guard.typed_alternatives)[route_index];
        // An untyped conjunct can make a route incomplete without invalidating the exact atoms already attached
        // to that same route. Keep those facts for conservative compatibility checks; route coverage separately
        // gates any conclusion that every possible route contradicts.
        for (const auto& atom : route.atoms) {
            const auto& predicate = atom.predicate;
            const bool direct_truth = !predicate.right_value &&
                (predicate.predicate == GlobalDfgPredicateOperator::zero ||
                 predicate.predicate == GlobalDfgPredicateOperator::nonzero);
            const bool supported_comparison = predicate.predicate == GlobalDfgPredicateOperator::equal ||
                predicate.predicate == GlobalDfgPredicateOperator::not_equal ||
                predicate.predicate == GlobalDfgPredicateOperator::signed_less ||
                predicate.predicate == GlobalDfgPredicateOperator::signed_less_equal ||
                predicate.predicate == GlobalDfgPredicateOperator::signed_greater ||
                predicate.predicate == GlobalDfgPredicateOperator::signed_greater_equal ||
                predicate.predicate == GlobalDfgPredicateOperator::unsigned_less ||
                predicate.predicate == GlobalDfgPredicateOperator::unsigned_less_equal ||
                predicate.predicate == GlobalDfgPredicateOperator::unsigned_greater ||
                predicate.predicate == GlobalDfgPredicateOperator::unsigned_greater_equal;
            if ((!direct_truth && (!predicate.right_value || !predicate.comparison_operation ||
                                   !supported_comparison)) ||
                predicate.left_width_bits == 0U ||
                (!direct_truth && predicate.left_width_bits != predicate.right_width_bits))
                continue;
            const auto left_operand = normalize_guard_operand(graph, predicate.left_value);
            const auto right_operand = predicate.right_value
                ? normalize_guard_operand(graph, *predicate.right_value)
                : NormalizedGuardOperand{0U, std::uint64_t{0U}, std::nullopt};
            const auto left_root = find_value(graph, left_operand.value);
            const auto right_root = find_value(graph, right_operand.value);
            const bool left_is_object_load = left_root != graph.values.end() && left_root->storage &&
                                             left_root->kind != GlobalDfgValueKind::constant &&
                                             bit_width(*left_root) == predicate.left_width_bits;
            const bool right_is_object_load = !direct_truth && right_root != graph.values.end() &&
                                              right_root->storage &&
                                              right_root->kind != GlobalDfgValueKind::constant &&
                                              bit_width(*right_root) == predicate.right_width_bits;
            const bool left_is_constant = left_operand.constant.has_value();
            const bool right_is_constant = right_operand.constant.has_value();
            const bool use_left = left_is_object_load && right_is_constant;
            const bool use_right = right_is_object_load && left_is_constant;
            if (!use_left && !use_right)
                continue;
            const auto tag_value_id = use_left ? left_operand.value : right_operand.value;
            const auto compared_constant = use_left ? *right_operand.constant : *left_operand.constant;
            const auto compared_width = predicate.left_width_bits;
            const auto width_mask = compared_width >= 64U ? std::numeric_limits<std::uint64_t>::max()
                : (std::uint64_t{1U} << compared_width) - 1U;
            auto effective_predicate = use_left ? predicate.predicate
                                                : reverse_guard_predicate(predicate.predicate);
            if (direct_truth && effective_predicate == GlobalDfgPredicateOperator::zero)
                effective_predicate = GlobalDfgPredicateOperator::equal;
            else if (direct_truth && effective_predicate == GlobalDfgPredicateOperator::nonzero)
                effective_predicate = GlobalDfgPredicateOperator::not_equal;
            const auto tag_mask = use_left ? left_operand.mask.value_or(width_mask)
                                           : right_operand.mask.value_or(width_mask);
            const auto access = std::ranges::find_if(graph.memory_accesses, [&](const auto& row) {
                return !row.is_write && row.normalized_base == object_base && row.normalized_offset &&
                       row.content_value == tag_value_id;
            });
            if (access == graph.memory_accesses.end())
                continue;
            const auto comparison = predicate.comparison_operation
                ? find_operation(graph, *predicate.comparison_operation) : graph.operations.end();
            if (predicate.comparison_operation && comparison == graph.operations.end())
                continue;
            constraints.push_back(GuardTagConstraint{
                *access->normalized_offset, effective_predicate, compared_width, tag_mask,
                tag_mask == width_mask, effective_predicate == GlobalDfgPredicateOperator::equal,
                compared_constant & width_mask, tag_value_id,
                predicate.comparison_operation ? std::optional<GlobalDfgId>{comparison->id} : std::nullopt,
                route_index});
        }
    }
    return constraints;
}

/// Represents a closed raw bit-vector interval while checking whether typed route facts can overlap.
/// @param lower Inclusive smallest raw value in the interval.
/// @param upper Inclusive largest raw value in the interval.
struct GuardValueInterval final {
    /// Inclusive lower endpoint in the unsigned encoding of the compared bits.
    std::uint64_t lower{};
    /// Inclusive upper endpoint in the unsigned encoding of the compared bits.
    std::uint64_t upper{};
};

/// Converts one comparison against a constant into its exact set of raw bit-vector intervals.
/// @param predicate Effective signed, unsigned, equality, or inequality comparison.
/// @param constant Raw constant bits after comparison-width truncation.
/// @param width_bits Compared bit-vector width, restricted to the supported scalar range.
/// @return Disjoint raw intervals that exactly satisfy the comparison; unsupported predicates return no set.
[[nodiscard]] std::vector<GuardValueInterval> guard_predicate_intervals(
    GlobalDfgPredicateOperator predicate, std::uint64_t constant, std::uint32_t width_bits) {
    if (width_bits == 0U || width_bits > 64U)
        return {};
    const auto maximum = width_bits == 64U ? std::numeric_limits<std::uint64_t>::max()
                                           : (std::uint64_t{1U} << width_bits) - 1U;
    const auto sign_bit = std::uint64_t{1U} << (width_bits - 1U);
    constant &= maximum;
    std::vector<GuardValueInterval> intervals;
    const auto append = [&](std::uint64_t lower, std::uint64_t upper) {
        if (lower <= upper)
            intervals.push_back({lower, upper});
    };
    switch (predicate) {
    case GlobalDfgPredicateOperator::equal: append(constant, constant); break;
    case GlobalDfgPredicateOperator::not_equal:
        if (constant > 0U)
            append(0U, constant - 1U);
        if (constant < maximum)
            append(constant + 1U, maximum);
        break;
    case GlobalDfgPredicateOperator::unsigned_less:
        if (constant > 0U) append(0U, constant - 1U);
        break;
    case GlobalDfgPredicateOperator::unsigned_less_equal: append(0U, constant); break;
    case GlobalDfgPredicateOperator::unsigned_greater:
        if (constant < maximum) append(constant + 1U, maximum);
        break;
    case GlobalDfgPredicateOperator::unsigned_greater_equal: append(constant, maximum); break;
    case GlobalDfgPredicateOperator::signed_less:
        if ((constant & sign_bit) != 0U) {
            append(sign_bit, constant - 1U);
        } else {
            append(sign_bit, maximum);
            if (constant > 0U) append(0U, constant - 1U);
        }
        break;
    case GlobalDfgPredicateOperator::signed_less_equal:
        if ((constant & sign_bit) != 0U) {
            append(sign_bit, constant);
        } else {
            append(sign_bit, maximum);
            append(0U, constant);
        }
        break;
    case GlobalDfgPredicateOperator::signed_greater:
        if ((constant & sign_bit) != 0U) {
            if (constant < maximum) append(constant + 1U, maximum);
            append(0U, sign_bit - 1U);
        } else if (constant < sign_bit - 1U) {
            append(constant + 1U, sign_bit - 1U);
        }
        break;
    case GlobalDfgPredicateOperator::signed_greater_equal:
        if ((constant & sign_bit) != 0U) {
            append(constant, maximum);
            append(0U, sign_bit - 1U);
        } else {
            append(constant, sign_bit - 1U);
        }
        break;
    default: break;
    }
    return intervals;
}

/// Intersects two disjoint interval sets without widening a contradiction into an overlap.
/// @param left Current feasible raw values accumulated for one exact subject.
/// @param right Values accepted by the next predicate atom.
/// @return Exact intersections; an empty result proves that the conjunction is infeasible.
[[nodiscard]] std::vector<GuardValueInterval> intersect_guard_intervals(
    const std::vector<GuardValueInterval>& left, const std::vector<GuardValueInterval>& right) {
    std::vector<GuardValueInterval> intersections;
    for (const auto& a : left) {
        for (const auto& b : right) {
            const auto lower = std::max(a.lower, b.lower);
            const auto upper = std::min(a.upper, b.upper);
            if (lower <= upper)
                intersections.push_back({lower, upper});
        }
    }
    return intersections;
}

/// Determines whether an inclusive interval contains any value representable by a composed AND mask.
/// @param interval Inclusive range accepted by the conjunction accumulated so far.
/// @param value_mask Bits that may remain set after the exact mask expression.
/// @param width_bits Width of the compared bit-vector, between one and sixty-four bits.
/// @return True only when a legal masked value exists inside the interval.
[[nodiscard]] bool masked_value_exists_in_interval(GuardValueInterval interval, std::uint64_t value_mask,
                                                   std::uint32_t width_bits) {
    if (width_bits == 0U || width_bits > 64U)
        return false;
    const auto width_mask = width_bits == 64U ? std::numeric_limits<std::uint64_t>::max()
                                              : (std::uint64_t{1U} << width_bits) - 1U;
    interval.lower &= width_mask;
    interval.upper &= width_mask;
    value_mask &= width_mask;
    if (interval.lower > interval.upper)
        return false;

    // Digit-DP checks at most four tightness states per bit, avoiding enumeration of a potentially 64-bit value set.
    std::array<std::array<std::array<std::int8_t, 2U>, 2U>, 65U> memo{};
    for (auto& bit_states : memo)
        for (auto& lower_states : bit_states)
            lower_states.fill(-1);
    const auto search = [&](auto&& self, int bit, bool lower_tight, bool upper_tight) -> bool {
        if (bit < 0)
            return true;
        auto& cached = memo[static_cast<std::size_t>(bit + 1)][lower_tight ? 1U : 0U]
                            [upper_tight ? 1U : 0U];
        if (cached >= 0)
            return cached != 0;
        const auto bit_mask = std::uint64_t{1U} << static_cast<unsigned>(bit);
        const auto lower_bit = (interval.lower & bit_mask) != 0U ? 1U : 0U;
        const auto upper_bit = (interval.upper & bit_mask) != 0U ? 1U : 0U;
        const auto first = lower_tight ? lower_bit : 0U;
        const auto last = upper_tight ? upper_bit : 1U;
        for (auto candidate = first; candidate <= last; ++candidate) {
            if (candidate != 0U && (value_mask & bit_mask) == 0U)
                continue;
            const bool next_lower_tight = lower_tight && candidate == lower_bit;
            const bool next_upper_tight = upper_tight && candidate == upper_bit;
            if (self(self, bit - 1, next_lower_tight, next_upper_tight)) {
                cached = 1;
                return true;
            }
        }
        cached = 0;
        return false;
    };
    return search(search, static_cast<int>(width_bits) - 1, true, true);
}

/// Detects a contradictory conjunction over the same loaded field value and exact mask in one CFG route.
/// Cross-route facts are deliberately not combined, and separate LOAD identities remain separate epochs.
/// @param constraints Typed same-object comparison facts for all branch routes.
/// @param route_index Disjunctive route whose conjunction is checked.
/// @return True only when exact same-SSA subject constraints have an empty value-set intersection.
[[nodiscard]] bool guard_route_is_infeasible(const std::vector<GuardTagConstraint>& constraints,
                                             std::size_t route_index) {
    using Subject = std::tuple<std::int64_t, GlobalDfgId, std::uint32_t, std::uint64_t>;
    std::map<Subject, std::vector<GuardValueInterval>> feasible;
    for (const auto& constraint : constraints) {
        if (constraint.route_index != route_index)
            continue;
        const Subject subject{constraint.field_offset, constraint.tag_value, constraint.width_bits,
                              constraint.value_mask};
        const auto accepted = guard_predicate_intervals(constraint.predicate, constraint.value,
                                                        constraint.width_bits);
        // All records reaching this helper are supported scalar predicates, so an empty set means the route itself
        // requires an impossible comparison (for example, an unsigned value less than zero).
        if (accepted.empty())
            return true;
        const auto found = feasible.find(subject);
        if (found == feasible.end())
            feasible.emplace(subject, accepted);
        else
            found->second = intersect_guard_intervals(found->second, accepted);
        if (feasible[subject].empty())
            return true;
    }
    for (const auto& [subject, intervals] : feasible) {
        const auto value_mask = std::get<3>(subject);
        const auto width_bits = std::get<2>(subject);
        if (std::ranges::none_of(intervals, [&](const GuardValueInterval& interval) {
                return masked_value_exists_in_interval(interval, value_mask, width_bits);
            }))
            return true;
    }
    return false;
}

/// Checks whether one exact SSA value participates in any structured path predicate.
/// @param guard Guard paths whose atoms retain local SSA operand identities.
/// @param value Value whose role in a condition is queried.
/// @return True when at least one typed atom uses the value; textual guard spelling is ignored.
[[nodiscard]] bool guard_references_value(const GlobalDfgGuardResult& guard, GlobalDfgId value) {
    if (!guard.typed_alternatives)
        return false;
    return std::ranges::any_of(*guard.typed_alternatives, [&](const auto& route) {
        return std::ranges::any_of(route.atoms, [&](const auto& atom) {
            return atom.predicate.left_value == value || atom.predicate.right_value == value;
        });
    });
}

/// Checks whether one comparison definition actually selects a typed CFG path.
/// @param guard Structured alternatives attached to a branch or guarded operation.
/// @param operation Exact comparison operation referenced by a predicate atom.
/// @return True when the comparison is named by an atom; a similar rendered expression is insufficient.
[[nodiscard]] bool guard_references_comparison(const GlobalDfgGuardResult& guard, GlobalDfgId operation) {
    if (!guard.typed_alternatives)
        return false;
    return std::ranges::any_of(*guard.typed_alternatives, [&](const auto& route) {
        return std::ranges::any_of(route.atoms, [&](const auto& atom) {
            return atom.predicate.comparison_operation == operation;
        });
    });
}

/// Checks whether a comparison reaches a path with one effective typed operator.
/// @param guard Structured alternatives attached to the branch or guarded operation.
/// @param operation Comparison definition to locate.
/// @param expected Effective operator after edge polarity and BOOL_NEGATE have been applied.
/// @return True only when an atom records that exact comparison and operator.
[[nodiscard]] bool guard_has_effective_comparison(const GlobalDfgGuardResult& guard, GlobalDfgId operation,
                                                  GlobalDfgPredicateOperator expected) {
    if (!guard.typed_alternatives)
        return false;
    return std::ranges::any_of(*guard.typed_alternatives, [&](const auto& route) {
        return std::ranges::any_of(route.atoms, [&](const auto& atom) {
            return atom.predicate.comparison_operation == operation && atom.predicate.predicate == expected;
        });
    });
}

/// Reports whether any typed path carries a branch predicate rather than an unconditional guard.
/// @param guard Local CFG condition attached to a function operation.
/// @return True when at least one available typed route contains a predicate atom.
[[nodiscard]] bool guard_has_typed_predicate(const GlobalDfgGuardResult& guard) {
    if (!guard.typed_alternatives)
        return false;
    return std::ranges::any_of(*guard.typed_alternatives, [](const auto& route) { return !route.atoms.empty(); });
}

/// Compares local and caller tag predicates after both loads have been tied to the same object argument.
/// @param local_graph Graph containing the local access and its private object-relative tag loads.
/// @param local_base Object storage used by the callee access.
/// @param local_guard Local CFG predicate attached to that access.
/// @param caller_graph Graph containing the call-site path condition.
/// @param caller_base Caller storage obtained by mapping the callee object through this call.
/// @param caller_guard Caller-side typed path predicate at the selected call boundary.
/// @param caller_complete True when all accumulated caller guard paths are modeled.
/// @return Incompatible only for a definite same-field contradiction; absent or incomplete facts remain Unknown.
[[nodiscard]] GlobalDfgContextCompatibility compare_context_guards(
    const GlobalDfgLocalGraph& local_graph, const StorageLocation& local_base,
    const GlobalDfgGuardResult& local_guard, const GlobalDfgLocalGraph& caller_graph,
    const StorageLocation& caller_base, const GlobalDfgGuardResult& caller_guard, bool caller_complete) {
    if (!local_guard.typed_alternatives || !caller_guard.typed_alternatives)
        return GlobalDfgContextCompatibility::unknown;
    const auto local_constraints = guard_tag_constraints(local_graph, local_base, local_guard);
    const auto caller_constraints = guard_tag_constraints(caller_graph, caller_base, caller_guard);
    bool saw_route_pair = false;
    bool every_route_pair_contradicts = true;
    bool saw_compatible_route = false;
    for (std::size_t local_route = 0U; local_route < local_guard.typed_alternatives->size(); ++local_route) {
        for (std::size_t caller_route = 0U; caller_route < caller_guard.typed_alternatives->size(); ++caller_route) {
            saw_route_pair = true;
            bool saw_comparable_field = false;
            bool contradiction = false;
            for (const auto& local : local_constraints) {
                if (local.route_index != local_route)
                    continue;
                for (const auto& caller : caller_constraints) {
                    if (caller.route_index != caller_route || local.field_offset != caller.field_offset)
                        continue;
                    // Caller/callee comparison is deliberately limited to unmasked exact equality facts. The
                    // call boundary may separate their memory epochs, so ordering and partial-mask facts remain
                    // visible as contexts but cannot filter an invocation without a current-state proof.
                    const bool local_exact_tag = local.predicate == GlobalDfgPredicateOperator::equal ||
                                                 local.predicate == GlobalDfgPredicateOperator::not_equal;
                    const bool caller_exact_tag = caller.predicate == GlobalDfgPredicateOperator::equal ||
                                                  caller.predicate == GlobalDfgPredicateOperator::not_equal;
                    if (!local.full_value_comparison || !caller.full_value_comparison ||
                        !local_exact_tag || !caller_exact_tag)
                        continue;
                    saw_comparable_field = true;
                    if (local.full_value_comparison && caller.full_value_comparison &&
                        ((local.equality && caller.equality && local.value != caller.value) ||
                         (local.equality && !caller.equality && local.value == caller.value) ||
                         (!local.equality && caller.equality && local.value == caller.value)))
                        contradiction = true;
                }
            }
            if (contradiction)
                continue;
            every_route_pair_contradicts = false;
            if (saw_comparable_field) {
                saw_compatible_route = true;
            }
        }
    }
    if (saw_compatible_route)
        return GlobalDfgContextCompatibility::compatible;
    if (saw_route_pair && every_route_pair_contradicts && caller_complete &&
        local_guard.typed_route_coverage_complete && caller_guard.typed_route_coverage_complete)
        return GlobalDfgContextCompatibility::incompatible;
    return GlobalDfgContextCompatibility::unknown;
}

/// Finds a memory access by stable ID through the immutable graph's prebuilt position index.
/// @param graph Local graph snapshot owning the access.
/// @param id Stable access ID requested by a memory resolver or slice query.
/// @return Indexed vector position, or `memory_accesses.end()` when absent or invalid.
[[nodiscard]] std::vector<GlobalDfgMemoryAccess>::const_iterator find_memory_access(
    const GlobalDfgLocalGraph& graph, GlobalDfgId id) {
    const auto index = graph.memory_access_index.find(id);
    if (index == graph.memory_access_index.end() || index->second >= graph.memory_accesses.size())
        return graph.memory_accesses.end();
    const auto found = graph.memory_accesses.cbegin() + static_cast<std::ptrdiff_t>(index->second);
    return found->id == id ? found : graph.memory_accesses.end();
}

/// Combines local input facts for every tracked slice that overlaps a requested machine-storage range.
/// @param graph Immutable graph carrying deterministic per-storage local input summaries.
/// @param requested Caller-selected register or stack storage range, which may be narrower or wider than a fixture.
/// @return Must if an overlapping slice is consumed on every path, May if consumption is possible, Unknown if only
///         incomplete evidence overlaps, and ProvenNo when complete summaries contain no overlapping consumer.
[[nodiscard]] GlobalDfgProofState local_input_state(const GlobalDfgLocalGraph& graph,
                                                    const StorageLocation& requested) {
    const auto exact = std::ranges::find(graph.input_summaries, requested, &GlobalDfgInputSummary::storage);
    if (exact != graph.input_summaries.end())
        return exact->state;

    bool saw_may = false;
    bool saw_unknown = false;
    bool saw_byte_slice = false;
    for (const auto& summary : graph.input_summaries) {
        if (summary.storage.size != 1U || !storage_overlaps(summary.storage, requested))
            continue;
        saw_byte_slice = true;
        if (summary.state == GlobalDfgProofState::must)
            return GlobalDfgProofState::must;
        saw_may = saw_may || summary.state == GlobalDfgProofState::may;
        saw_unknown = saw_unknown || summary.state == GlobalDfgProofState::unknown;
    }
    if (!saw_byte_slice) {
        // Oversized or overflowed varnodes intentionally keep one Unknown range instead of expanding byte-by-byte.
        for (const auto& summary : graph.input_summaries) {
            if (!storage_overlaps(summary.storage, requested))
                continue;
            saw_unknown = saw_unknown || summary.state == GlobalDfgProofState::unknown;
        }
    }
    if (saw_may)
        return GlobalDfgProofState::may;
    if (saw_unknown || graph.cfg_incomplete)
        return GlobalDfgProofState::unknown;
    return GlobalDfgProofState::proven_no;
}

/// Interprets one Low P-code constant as a signed byte-width bit vector for stack arithmetic.
/// @param value Value node that must be a constant with a known width from one to eight bytes.
/// @return Sign-extended value, or no result when the node cannot be interpreted safely.
[[nodiscard]] std::optional<std::int64_t> signed_constant(const GlobalDfgValue& value) {
    if (value.kind != GlobalDfgValueKind::constant || !value.constant_value || !value.storage ||
        value.storage->size == 0U || value.storage->size > sizeof(std::uint64_t))
        return std::nullopt;
    const auto width = value.storage->size * 8U;
    auto bits = *value.constant_value;
    if (width < 64U) {
        const auto mask = (std::uint64_t{1U} << width) - 1U;
        bits &= mask;
        const auto sign_bit = std::uint64_t{1U} << (width - 1U);
        if ((bits & sign_bit) != 0U)
            bits |= ~mask;
    }
    return std::bit_cast<std::int64_t>(bits);
}

/// Adds signed frame offsets without wrapping the ABI-relative stack coordinate.
/// @param first Existing displacement from the function-entry stack pointer.
/// @param second Signed displacement introduced by one Low P-code arithmetic operation.
/// @return Exact sum, or no result when signed overflow would make the frame address ambiguous.
[[nodiscard]] std::optional<std::int64_t> checked_stack_add(std::int64_t first, std::int64_t second) {
    if ((second > 0 && first > std::numeric_limits<std::int64_t>::max() - second) ||
        (second < 0 && first < std::numeric_limits<std::int64_t>::min() - second))
        return std::nullopt;
    return first + second;
}

/// Subtracts signed frame offsets without wrapping the ABI-relative stack coordinate.
/// @param first Existing displacement from the function-entry stack pointer.
/// @param second Signed displacement removed by one Low P-code arithmetic operation.
/// @return Exact difference, or no result when signed overflow would make the frame address ambiguous.
[[nodiscard]] std::optional<std::int64_t> checked_stack_subtract(std::int64_t first, std::int64_t second) {
    if ((second < 0 && first > std::numeric_limits<std::int64_t>::max() + second) ||
        (second > 0 && first < std::numeric_limits<std::int64_t>::min() + second))
        return std::nullopt;
    return first - second;
}

/// Converts a direct constant-address memory access into an overflow-checked absolute byte interval.
/// @param access Local LOAD or STORE carrying a normalized memory address and access width.
/// @return Half-open absolute address range, or no range for symbolic pointers, missing spaces, or overflow.
[[nodiscard]] std::optional<std::pair<std::uint64_t, std::uint64_t>> absolute_memory_interval(
    const GlobalDfgMemoryAccess& access) {
    if (!access.memory_space || !access.normalized_base || !access.normalized_offset ||
        access.normalized_base->space.name() != "const" || access.size_bytes == 0U)
        return std::nullopt;

    auto start = access.normalized_base->offset;
    const auto displacement = *access.normalized_offset;
    if (displacement >= 0) {
        const auto delta = static_cast<std::uint64_t>(displacement);
        if (start > std::numeric_limits<std::uint64_t>::max() - delta)
            return std::nullopt;
        start += delta;
    } else {
        // Avoid negating INT64_MIN directly while converting a signed displacement to its magnitude.
        const auto delta = static_cast<std::uint64_t>(-(displacement + 1)) + 1U;
        if (start < delta)
            return std::nullopt;
        start -= delta;
    }
    if (start > std::numeric_limits<std::uint64_t>::max() - access.size_bytes)
        return std::nullopt;
    return std::pair{start, start + access.size_bytes};
}

/// Finds CFG blocks reachable from a function entry when excluding absent paths is sound.
/// @param graph Immutable local graph whose absolute memory accesses may enter the program-wide interval index.
/// @return Known reachable block IDs, or no value when incomplete CFG facts require retaining all blocks.
[[nodiscard]] std::optional<std::unordered_set<GlobalDfgId>> reachable_blocks_for_global_memory(
    const GlobalDfgLocalGraph& graph) {
    if (graph.cfg_incomplete)
        return std::nullopt;

    const auto entry_block = std::ranges::find_if(graph.blocks, [&](const GlobalDfgBlock& block) {
        return std::ranges::any_of(block.instructions, [&](const Address& instruction) {
            return instruction.space.name() == graph.function.entry.space.name() &&
                   instruction.offset == graph.function.entry.offset;
        });
    });
    if (entry_block == graph.blocks.end())
        return std::nullopt;

    std::unordered_map<GlobalDfgId, std::vector<GlobalDfgId>> outgoing_blocks;
    for (const auto& edge : graph.cfg_edges) {
        if (edge.destination)
            outgoing_blocks[edge.source].push_back(*edge.destination);
    }

    std::unordered_set<GlobalDfgId> reachable{entry_block->id};
    std::vector<GlobalDfgId> pending{entry_block->id};
    for (std::size_t cursor = 0U; cursor < pending.size(); ++cursor) {
        const auto outgoing = outgoing_blocks.find(pending[cursor]);
        if (outgoing == outgoing_blocks.end())
            continue;
        for (const auto successor : outgoing->second) {
            // A cycle is ordinary CFG structure; enqueue each block once so indexing remains linear in the graph.
            if (reachable.insert(successor).second)
                pending.push_back(successor);
        }
    }
    return reachable;
}

/// Checks whether two normalized memory accesses must be disjoint or may address overlapping bytes.
/// @param first First access retaining its address-space, symbolic base, offset, and width.
/// @param second Second access compared against the first.
/// @return False only when the memory spaces differ or one exact common-base interval is disjoint.
[[nodiscard]] bool memory_accesses_may_alias(const GlobalDfgMemoryAccess& first,
                                             const GlobalDfgMemoryAccess& second) {
    if (first.memory_space && second.memory_space && first.memory_space != second.memory_space)
        return false;
    if (first.normalized_base && second.normalized_base && first.normalized_offset &&
        second.normalized_offset && first.normalized_base->space.name() == "const" &&
        second.normalized_base->space.name() == "const" && first.size_bytes != 0U &&
        second.size_bytes != 0U) {
        // Constant-space bases denote absolute addresses here; checked signed coordinates keep overflow a may-alias.
        const auto absolute_start = [](const StorageLocation& base, std::int64_t displacement)
            -> std::optional<std::int64_t> {
            if (base.offset > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                return std::nullopt;
            const auto signed_base = static_cast<std::int64_t>(base.offset);
            if ((displacement > 0 &&
                 signed_base > std::numeric_limits<std::int64_t>::max() - displacement) ||
                (displacement < 0 &&
                 signed_base < std::numeric_limits<std::int64_t>::min() - displacement))
                return std::nullopt;
            return signed_base + displacement;
        };
        const auto first_start = absolute_start(*first.normalized_base, *first.normalized_offset);
        const auto second_start = absolute_start(*second.normalized_base, *second.normalized_offset);
        if (!first_start || !second_start ||
            *first_start > std::numeric_limits<std::int64_t>::max() - first.size_bytes ||
            *second_start > std::numeric_limits<std::int64_t>::max() - second.size_bytes)
            return true;
        return *first_start < *second_start + second.size_bytes &&
               *second_start < *first_start + first.size_bytes;
    }
    if (!first.normalized_base || !second.normalized_base ||
        *first.normalized_base != *second.normalized_base || !first.normalized_offset ||
        !second.normalized_offset || first.size_bytes == 0U || second.size_bytes == 0U)
        return true;
    const auto max_offset = std::numeric_limits<std::int64_t>::max();
    if (*first.normalized_offset > max_offset - first.size_bytes ||
        *second.normalized_offset > max_offset - second.size_bytes)
        return true;
    const auto first_end = *first.normalized_offset + first.size_bytes;
    const auto second_end = *second.normalized_offset + second.size_bytes;
    return *first.normalized_offset < second_end && *second.normalized_offset < first_end;
}

/// Detects writes or opaque calls that may change a tag read before a later call boundary.
/// @param graph Caller snapshot containing both the tag access and the selected call.
/// @param tag_access Memory read whose historical comparison guarded the call.
/// @param call_operation Operation ID at which the guarded call reads its arguments.
/// @return True when an intervening call or may-alias STORE could invalidate the observed tag value.
[[nodiscard]] bool memory_observation_may_be_stale(const GlobalDfgLocalGraph& graph,
                                                    const GlobalDfgMemoryAccess& tag_access,
                                                    GlobalDfgId call_operation) {
    if (tag_access.operation >= call_operation)
        return true;
    if (std::ranges::any_of(graph.call_boundaries, [&](const GlobalDfgCallBoundary& boundary) {
            return boundary.operation > tag_access.operation && boundary.operation < call_operation;
        }))
        return true;
    // A tag observation is about the object selected by its base expression. Reassigning that base register
    // changes the object identity even when no memory write touches the tag bytes.
    if (tag_access.normalized_base &&
        std::ranges::any_of(graph.operations, [&](const GlobalDfgOperation& operation) {
            return operation.id > tag_access.operation && operation.id < call_operation &&
                   operation.low_pcode.output &&
                   storage_overlaps(*operation.low_pcode.output, *tag_access.normalized_base);
        }))
        return true;
    return std::ranges::any_of(graph.memory_accesses, [&](const GlobalDfgMemoryAccess& write) {
        return write.is_write && write.operation > tag_access.operation && write.operation < call_operation &&
               memory_accesses_may_alias(tag_access, write);
    });
}

/// Detects callee-side changes that can invalidate caller tag evidence before a selected field read.
/// @param tag_access Caller memory read whose value controls the call path.
/// @param callee Callee graph that owns the contextual field access.
/// @param field_access Memory access whose object base and operation bound the check.
/// @return True when a callee base rewrite, memory write, or opaque call may invalidate the earlier observation.
[[nodiscard]] bool contextual_memory_observation_may_be_stale(const GlobalDfgMemoryAccess& tag_access,
                                                               const GlobalDfgLocalGraph& callee,
                                                               const GlobalDfgMemoryAccess& field_access) {
    if (!field_access.normalized_base)
        return true;
    if (std::ranges::any_of(callee.operations, [&](const GlobalDfgOperation& operation) {
            return operation.id < field_access.operation && operation.low_pcode.output &&
                   storage_overlaps(*operation.low_pcode.output, *field_access.normalized_base);
        }))
        return true;
    if (std::ranges::any_of(callee.call_boundaries, [&](const GlobalDfgCallBoundary& boundary) {
            return boundary.operation < field_access.operation;
        }))
        return true;
    for (const auto& write : callee.memory_accesses) {
        if (write.is_write && write.operation < field_access.operation &&
            memory_accesses_may_alias(tag_access, write))
            return true;
    }
    return false;
}

/// Names the candidate callee set and residual uncertainty for one call-site revision.
struct CallTargetSet final {
    /// Candidate functions retained even when the list is known to be incomplete.
    std::vector<FunctionKey> candidates;
    /// Candidate entry addresses whose function identities are resolved by the current service index.
    std::vector<Address> candidate_entries;
    /// True while a target or effect alternative remains outside the listed candidates.
    bool residual_unknown{true};
    /// Revision incremented whenever candidate membership or completeness changes.
    std::uint64_t version{};
    /// Last accepted ordered producer sequence; absent rows retain legacy unordered update semantics.
    std::optional<std::uint64_t> source_change_sequence;
};

/// Stores one producer-owned candidate row without mixing it into externally authoritative target facts.
struct AnalysisCallTargetRow final {
    /// Known function identities contributed by the owning analysis pass.
    std::vector<FunctionKey> candidates;
    /// Known addresses retained until an installed body can resolve them.
    std::vector<Address> candidate_entries;
    /// Residual uncertainty contributed by this row.
    bool residual_unknown{true};
};

/// Owns a complete replaceable set of call-target facts and its publication revision.
struct AnalysisCallTargetSource final {
    /// Monotone row revision shared by this producer's current facts.
    std::uint64_t version{};
    /// Full producer output indexed by stable call-boundary identity.
    std::unordered_map<std::string, AnalysisCallTargetRow> rows;
};

/// Locates one immutable caller graph and the call boundary stored inside it.
struct LocatedCall final {
    /// Owning graph retained through the current shared-lock scope.
    std::shared_ptr<const GlobalDfgLocalGraph> graph;
    /// Boundary record owned by graph.
    const GlobalDfgCallBoundary* boundary{};
};

/// Represents one predecessor state while resolving a local program point.
struct LocalQueryPoint final {
    /// Block whose terminal or interior machine state is examined.
    GlobalDfgId block{};
    /// Exclusive local operation ordinal for the reverse reaching-definition walk.
    std::size_t operation_count{};
    /// Guard accumulated while traversing exact CFG predecessor edges.
    std::string guard{"true"};
    /// Number of interprocedural effect boundaries expanded on this path.
    std::size_t call_depth{};
};

/// Tracks explicit graph-body leases independently from ordinary compatibility shared-pointer queries.
struct GraphLeaseBudget final {
    /// Creates one service-local counter with a fixed upper bound on concurrent lease permits.
    /// @param maximum Maximum permits allowed; zero disables explicit leases.
    explicit GraphLeaseBudget(std::size_t maximum) : maximum_active_leases(maximum) {}

    /// Reserves one permit unless the configured bound has already been reached.
    /// @return New active count when reserved; no value when the lease budget is exhausted.
    [[nodiscard]] std::optional<std::size_t> try_acquire() {
        std::lock_guard lock{mutex};
        // Using >= keeps a zero-sized budget disabled and guards against a corrupted counter ever wrapping forward.
        if (active_leases >= maximum_active_leases)
            return std::nullopt;
        return ++active_leases;
    }

    /// Returns one previously reserved permit to the shared service-local budget.
    /// @post Active leases never underflow, including teardown after service destruction.
    void release() noexcept {
        std::lock_guard lock{mutex};
        if (active_leases != 0U)
            --active_leases;
    }

    /// Reads the current permit count for bounded telemetry without exposing lease identities.
    /// @return Number of active service-issued graph leases under the counter lock.
    [[nodiscard]] std::size_t active_count() const {
        std::lock_guard lock{mutex};
        return active_leases;
    }

    /// Serializes reserve/release operations across independent graph readers.
    mutable std::mutex mutex;
    /// Maximum simultaneously active explicit graph leases for this service.
    std::size_t maximum_active_leases{};
    /// Number of permits currently owned by live lease tokens.
    std::size_t active_leases{};
};

/// Releases exactly one graph lease permit when its last move-only wrapper is destroyed.
class GraphLeasePermit final {
public:
    /// Retains the counter state independently so a lease can safely outlive its service object.
    /// @param budget Shared service-owned lease accounting state.
    explicit GraphLeasePermit(std::shared_ptr<GraphLeaseBudget> budget) : budget_(std::move(budget)) {}

    /// Attempts to acquire this permit once; failed acquisition leaves destruction inert.
    /// @return True when the permit is now included in the budget count.
    [[nodiscard]] bool acquire() {
        // A permit is single-use: its shared lifetime token, rather than this helper object, represents the one slot.
        if (acquired_ || !budget_ || !budget_->try_acquire())
            return false;
        acquired_ = true;
        return true;
    }

    /// Returns an acquired permit while leaving the shared counter valid after service teardown.
    ~GraphLeasePermit() {
        if (acquired_)
            budget_->release();
    }

    /// Prevents one accounting token from being duplicated outside its owning lease.
    /// @param other Existing token that must remain the sole owner of its acquired permit.
    GraphLeasePermit(const GraphLeasePermit& other) = delete;
    /// Prevents assignment from duplicating one accounting token.
    /// @param other Existing token whose permit cannot be copied into this token.
    /// @return No value; copy assignment is deleted by contract.
    GraphLeasePermit& operator=(const GraphLeasePermit& other) = delete;

private:
    /// Shared budget state remains alive until the final outstanding lease is released.
    std::shared_ptr<GraphLeaseBudget> budget_;
    /// True only after the budget granted one active slot to this token.
    bool acquired_{};
};

/// Provides isolated local graphs, versioned call links, and bounded global query operations.
class GlobalDataFlowService final : public IGlobalDataFlowService {
public:
    /// Constructs an empty project-scoped service with an optional ABI default for otherwise unannotated functions.
    /// @param options Global defaults applied only when an individual function does not provide an override.
    explicit GlobalDataFlowService(GlobalDfgServiceOptions options = {})
        : options_(std::move(options)),
          graph_lease_budget_(std::make_shared<GraphLeaseBudget>(options_.maximum_active_graph_leases)),
          maximum_value_flow_cursor_sessions_(options_.maximum_value_flow_cursor_sessions),
          maximum_value_flow_cursor_bytes_(options_.maximum_value_flow_cursor_bytes),
          maximum_slice_cursor_sessions_(options_.maximum_slice_cursor_sessions),
          maximum_slice_cursor_bytes_(options_.maximum_slice_cursor_bytes),
          cursor_service_identity_(next_service_cursor_identity()) {}

    /// Builds and publishes one immutable local graph from the supplied Low P-code snapshot.
    /// @param input Function metadata, decoded instruction flow, and raw Low P-code machine facts.
    /// @return Immutable graph handle or a typed input/build diagnostic.
    [[nodiscard]] Result<std::shared_ptr<const GlobalDfgLocalGraph>>
    build_function(const GlobalDfgFunctionInput& input) override {
        std::unique_lock publication_lock{publication_mutex_};
        telemetry::Span span{"global_dfg.service.build_function", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        const auto owner_key = function_key(input.function.key);
        const FunctionReturnabilityFact replacement_fact{input.function.key.entry, input.function.no_return};
        std::optional<FunctionReturnabilityFact> previous_fact;
        NoReturnEligibilityDelta no_return_delta;
        {
            std::shared_lock lock{mutex_};
            if (const auto previous = source_inputs_.find(owner_key); previous != source_inputs_.end())
                previous_fact = FunctionReturnabilityFact{previous->second.function.key.entry,
                                                          previous->second.function.no_return};
            no_return_delta = compute_no_return_delta(no_return_entry_summaries_, previous_fact,
                                                       replacement_fact);
        }

        const auto graph_version = reserve_graph_version(input.body_revision);
        auto revision_input = input;
        revision_input.body_revision = graph_version;
        // Resolve the service default once per immutable function revision so later target queries never depend on
        // mutable process configuration and a per-function profile remains an explicit override.
        if (!revision_input.calling_convention_profile)
            revision_input.calling_convention_profile = options_.default_calling_convention_profile;

        const auto changed_entries = no_return_delta.changed_keys();
        std::vector<GlobalDfgFunctionInput> dependent_inputs;
        if (!changed_entries.empty()) {
            std::shared_lock lock{mutex_};
            std::set<std::string, std::less<>> dependent_keys;
            for (const auto& entry : changed_entries) {
                const auto callers = direct_callers_by_entry_.find(entry);
                if (callers == direct_callers_by_entry_.end())
                    continue;
                dependent_keys.insert(callers->second.begin(), callers->second.end());
            }
            dependent_keys.erase(owner_key);
            for (const auto& dependent_key : dependent_keys) {
                if (const auto source = source_inputs_.find(dependent_key); source != source_inputs_.end())
                    dependent_inputs.push_back(source->second);
            }
        }

        auto built = build_global_dfg_local_graph(revision_input, known_no_return_entry_keys_,
                                                  no_return_delta.added, no_return_delta.removed);
        if (!built) {
            span.fail(built.error(), "local_graph_build");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg", "local_graph_build", built.error());
            return std::unexpected(built.error());
        }
        auto graph = std::make_shared<const GlobalDfgLocalGraph>(std::move(*built));
        std::vector<GlobalDfgFunctionInput> revised_dependent_inputs;
        std::vector<std::shared_ptr<const GlobalDfgLocalGraph>> revised_dependent_graphs;
        revised_dependent_inputs.reserve(dependent_inputs.size());
        revised_dependent_graphs.reserve(dependent_inputs.size());
        for (auto dependent_input : dependent_inputs) {
            dependent_input.body_revision = reserve_graph_version(dependent_input.body_revision);
            if (!dependent_input.calling_convention_profile)
                dependent_input.calling_convention_profile = options_.default_calling_convention_profile;
            auto dependent_graph = build_global_dfg_local_graph(dependent_input, known_no_return_entry_keys_,
                                                                no_return_delta.added, no_return_delta.removed);
            if (!dependent_graph) {
                span.fail(dependent_graph.error(), "direct_caller_rebuild");
                telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg", "direct_caller_rebuild",
                                          dependent_graph.error());
                return std::unexpected(dependent_graph.error());
            }
            revised_dependent_inputs.push_back(std::move(dependent_input));
            revised_dependent_graphs.push_back(
                std::make_shared<const GlobalDfgLocalGraph>(std::move(*dependent_graph)));
        }
        std::size_t invalidated_target_set_count = 0U;
        {
            std::unique_lock lock{mutex_};
            // A stable call-site ID can survive a body rebuild even when its CALL target or effect changed. Target
            // overlays describe the old machine snapshot, so retire them before exposing the replacement graph.
            invalidated_target_set_count = invalidate_replaced_target_sets_locked(function_key(graph->function));
            invalidate_replaced_analysis_targets_locked(function_key(graph->function));
            replace_returnability_summary_locked(previous_fact, replacement_fact);
            functions_.insert_or_assign(function_key(graph->function), graph);
            source_inputs_.insert_or_assign(function_key(graph->function), revision_input);
            for (std::size_t index = 0U; index < revised_dependent_graphs.size(); ++index) {
                const auto dependent_key = function_key(revised_dependent_graphs[index]->function);
                invalidated_target_set_count += invalidate_replaced_target_sets_locked(dependent_key);
                invalidate_replaced_analysis_targets_locked(dependent_key);
                functions_.insert_or_assign(dependent_key, revised_dependent_graphs[index]);
                source_inputs_.insert_or_assign(dependent_key, std::move(revised_dependent_inputs[index]));
            }
            discard_orphaned_target_sets_locked();
            rebuild_reverse_callers_locked();
            ++target_snapshot_version_;
        }
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(graph->graph_version));
        span.attribute("recode.global_dfg.function_operation_count",
                       static_cast<std::int64_t>(graph->operations.size()));
        span.attribute("recode.global_dfg.function_call_count",
                       static_cast<std::int64_t>(graph->call_boundaries.size()));
        span.attribute("recode.global_dfg.invalidated_call_target_set_count",
                       static_cast<std::int64_t>(invalidated_target_set_count));
        span.attribute("recode.global_dfg.no_return_dependent_graph_count",
                       static_cast<std::int64_t>(revised_dependent_graphs.size()));
        span.attribute("recode.global_dfg.calling_convention_profile",
                       graph->calling_convention_profile
                           ? bounded_telemetry_label(graph->calling_convention_profile->id)
                           : "none");
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "global_dfg", "Function-local graph published",
                       std::array{telemetry::Field{"recode.global_dfg.graph_version",
                                                   static_cast<std::int64_t>(graph->graph_version)},
                                  telemetry::Field{"recode.global_dfg.operation_count",
                                                   static_cast<std::int64_t>(graph->operations.size())},
                                  telemetry::Field{"recode.global_dfg.call_count",
                                                   static_cast<std::int64_t>(graph->call_boundaries.size())},
                                  telemetry::Field{"recode.global_dfg.invalidated_call_target_set_count",
                                                   static_cast<std::int64_t>(invalidated_target_set_count)},
                                  telemetry::Field{"recode.global_dfg.no_return_dependent_graph_count",
                                                   static_cast<std::int64_t>(revised_dependent_graphs.size())},
                                  telemetry::Field{"recode.global_dfg.calling_convention_profile",
                                                   graph->calling_convention_profile
                                                       ? bounded_telemetry_label(graph->calling_convention_profile->id)
                                                       : "none"}});
        return graph;
    }

    /// Stages many immutable local graphs and rebuilds cross-function indexes once after atomic publication.
    /// @param inputs Function snapshots in any order; direct calls resolve against the complete published set.
    /// @return Immutable graph handles in input order, or an empty vector for an empty batch.
    /// @errors Returns invalid_argument for duplicate function keys and the first graph validation/build error;
    ///         no graph from the batch is visible if staging fails.
    [[nodiscard]] Result<std::vector<std::shared_ptr<const GlobalDfgLocalGraph>>> build_functions(
        std::span<const GlobalDfgFunctionInput> inputs) override {
        telemetry::Span span{"global_dfg.service.build_functions", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        span.attribute("recode.global_dfg.batch_function_count", static_cast<std::int64_t>(inputs.size()));
        if (inputs.empty()) {
            span.attribute("recode.global_dfg.batch_graph_count", std::int64_t{0});
            span.attribute("recode.global_dfg.batch_result", "empty");
            span.result("ok");
            return std::vector<std::shared_ptr<const GlobalDfgLocalGraph>>{};
        }

        std::unique_lock publication_lock{publication_mutex_};
        std::set<std::string, std::less<>> staged_keys;
        std::vector<GlobalDfgFunctionInput> staged_inputs;
        std::vector<std::shared_ptr<const GlobalDfgLocalGraph>> staged_graphs;
        std::map<std::string, FunctionReturnabilityFact, std::less<>> returnability_before;
        {
            std::shared_lock lock{mutex_};
            returnability_before = function_returnability_catalog_locked();
        }
        staged_inputs.reserve(inputs.size());
        staged_graphs.reserve(inputs.size());
        for (const auto& input : inputs) {
            const auto key = function_key(input.function.key);
            if (!staged_keys.insert(key).second) {
                const auto error = Error::make(
                    DiagnosticCode::invalid_argument,
                    "Global DFG batch contains a duplicate function identity",
                    "Provide one body revision per function key in each atomic graph batch.");
                span.fail(error, "validate_batch_identity");
                telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg", "validate_batch_identity",
                                          error);
                return std::unexpected(error);
            }
        }

        auto returnability_after = returnability_before;
        for (const auto& input : inputs) {
            const auto identity = function_key(input.function.key);
            returnability_after.insert_or_assign(
                identity, FunctionReturnabilityFact{input.function.key.entry, input.function.no_return});
        }
        const auto no_return_targets = known_no_return_entry_keys(returnability_after);
        const auto changed_entries = changed_no_return_entries(returnability_before, returnability_after);
        std::vector<GlobalDfgFunctionInput> dependent_inputs;
        if (!changed_entries.empty()) {
            std::shared_lock lock{mutex_};
            std::set<std::string, std::less<>> dependent_keys;
            for (const auto& entry : changed_entries) {
                const auto callers = direct_callers_by_entry_.find(entry);
                if (callers == direct_callers_by_entry_.end())
                    continue;
                for (const auto& caller_key : callers->second) {
                    if (!staged_keys.contains(caller_key))
                        dependent_keys.insert(caller_key);
                }
            }
            for (const auto& dependent_key : dependent_keys) {
                if (const auto source = source_inputs_.find(dependent_key); source != source_inputs_.end())
                    dependent_inputs.push_back(source->second);
            }
        }

        // The complete final catalog makes build order irrelevant for exact direct no-return calls.
        for (const auto& input : inputs) {
            auto revision_input = input;
            revision_input.body_revision = reserve_graph_version(input.body_revision);
            if (!revision_input.calling_convention_profile)
                revision_input.calling_convention_profile = options_.default_calling_convention_profile;
            auto built = build_global_dfg_local_graph(revision_input, no_return_targets);
            if (!built) {
                span.fail(built.error(), "stage_local_graph");
                telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg", "stage_local_graph",
                                          built.error());
                return std::unexpected(built.error());
            }
            staged_inputs.push_back(std::move(revision_input));
            staged_graphs.push_back(std::make_shared<const GlobalDfgLocalGraph>(std::move(*built)));
        }

        std::vector<GlobalDfgFunctionInput> revised_dependent_inputs;
        std::vector<std::shared_ptr<const GlobalDfgLocalGraph>> revised_dependent_graphs;
        revised_dependent_inputs.reserve(dependent_inputs.size());
        revised_dependent_graphs.reserve(dependent_inputs.size());
        for (auto dependent_input : dependent_inputs) {
            dependent_input.body_revision = reserve_graph_version(dependent_input.body_revision);
            if (!dependent_input.calling_convention_profile)
                dependent_input.calling_convention_profile = options_.default_calling_convention_profile;
            auto dependent_graph = build_global_dfg_local_graph(dependent_input, no_return_targets);
            if (!dependent_graph) {
                span.fail(dependent_graph.error(), "direct_caller_rebuild");
                telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg", "direct_caller_rebuild",
                                          dependent_graph.error());
                return std::unexpected(dependent_graph.error());
            }
            revised_dependent_inputs.push_back(std::move(dependent_input));
            revised_dependent_graphs.push_back(
                std::make_shared<const GlobalDfgLocalGraph>(std::move(*dependent_graph)));
        }

        std::size_t invalidated_target_set_count = 0U;
        {
            std::unique_lock lock{mutex_};
            // Retire boundary-owned overlays before exposing replacement bodies, then index the complete batch in
            // one pass so callers can resolve targets regardless of input order.
            for (std::size_t index = 0U; index < staged_graphs.size(); ++index) {
                const auto key = function_key(staged_graphs[index]->function);
                invalidated_target_set_count += invalidate_replaced_target_sets_locked(key);
                invalidate_replaced_analysis_targets_locked(key);
                functions_.insert_or_assign(key, staged_graphs[index]);
                source_inputs_.insert_or_assign(key, std::move(staged_inputs[index]));
            }
            for (std::size_t index = 0U; index < revised_dependent_graphs.size(); ++index) {
                const auto key = function_key(revised_dependent_graphs[index]->function);
                invalidated_target_set_count += invalidate_replaced_target_sets_locked(key);
                invalidate_replaced_analysis_targets_locked(key);
                functions_.insert_or_assign(key, revised_dependent_graphs[index]);
                source_inputs_.insert_or_assign(key, std::move(revised_dependent_inputs[index]));
            }
            rebuild_no_return_summary_index_locked();
            discard_orphaned_target_sets_locked();
            rebuild_reverse_callers_locked();
            ++target_snapshot_version_;
        }

        span.attribute("recode.global_dfg.batch_graph_count", static_cast<std::int64_t>(staged_graphs.size()));
        span.attribute("recode.global_dfg.invalidated_call_target_set_count",
                       static_cast<std::int64_t>(invalidated_target_set_count));
        span.attribute("recode.global_dfg.no_return_dependent_graph_count",
                       static_cast<std::int64_t>(revised_dependent_graphs.size()));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(target_snapshot_version_));
        span.attribute("recode.global_dfg.batch_result", "published");
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "global_dfg", "Function graph batch published",
                       std::array{telemetry::Field{"recode.global_dfg.batch_graph_count",
                                                   static_cast<std::int64_t>(staged_graphs.size())},
                                  telemetry::Field{"recode.global_dfg.no_return_dependent_graph_count",
                                                   static_cast<std::int64_t>(revised_dependent_graphs.size())},
                                  telemetry::Field{"recode.global_dfg.invalidated_call_target_set_count",
                                                   static_cast<std::int64_t>(invalidated_target_set_count)}});
        return staged_graphs;
    }

    /// Removes one graph and its call links from the project-local service index.
    /// @param function Stable identity of the local graph to remove.
    /// @return Success when the graph existed and its links were removed.
    /// @errors Returns resource_unavailable when no graph with this exact identity is installed.
    [[nodiscard]] Result<void> remove_function(const FunctionKey& function) override {
        std::unique_lock publication_lock{publication_mutex_};
        telemetry::Span span{"global_dfg.service.remove_function", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        const auto owner_key = function_key(function);
        std::optional<FunctionReturnabilityFact> previous_fact;
        NoReturnEligibilityDelta no_return_delta;
        std::vector<GlobalDfgFunctionInput> dependent_inputs;
        {
            std::shared_lock lock{mutex_};
            if (!functions_.contains(owner_key)) {
                auto error = Error::make(DiagnosticCode::resource_unavailable,
                                         "Global DFG function graph is not installed",
                                         "Build the exact function revision before removing it.");
                span.fail(error, "remove_function");
                return std::unexpected(std::move(error));
            }
            const auto source = source_inputs_.find(owner_key);
            if (source != source_inputs_.end())
                previous_fact = FunctionReturnabilityFact{source->second.function.key.entry,
                                                          source->second.function.no_return};
            no_return_delta = compute_no_return_delta(no_return_entry_summaries_, previous_fact, std::nullopt);
        }

        const auto changed_entries = no_return_delta.changed_keys();
        if (!changed_entries.empty()) {
            std::shared_lock lock{mutex_};
            std::set<std::string, std::less<>> dependent_keys;
            for (const auto& entry : changed_entries) {
                const auto callers = direct_callers_by_entry_.find(entry);
                if (callers != direct_callers_by_entry_.end())
                    dependent_keys.insert(callers->second.begin(), callers->second.end());
            }
            dependent_keys.erase(owner_key);
            for (const auto& dependent_key : dependent_keys) {
                if (const auto source = source_inputs_.find(dependent_key); source != source_inputs_.end())
                    dependent_inputs.push_back(source->second);
            }
        }

        std::vector<GlobalDfgFunctionInput> revised_dependent_inputs;
        std::vector<std::shared_ptr<const GlobalDfgLocalGraph>> revised_dependent_graphs;
        revised_dependent_inputs.reserve(dependent_inputs.size());
        revised_dependent_graphs.reserve(dependent_inputs.size());
        for (auto dependent_input : dependent_inputs) {
            dependent_input.body_revision = reserve_graph_version(dependent_input.body_revision);
            auto dependent_graph = build_global_dfg_local_graph(dependent_input, known_no_return_entry_keys_,
                                                                no_return_delta.added, no_return_delta.removed);
            if (!dependent_graph) {
                span.fail(dependent_graph.error(), "direct_caller_rebuild");
                telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg", "direct_caller_rebuild",
                                          dependent_graph.error());
                return std::unexpected(dependent_graph.error());
            }
            revised_dependent_inputs.push_back(std::move(dependent_input));
            revised_dependent_graphs.push_back(
                std::make_shared<const GlobalDfgLocalGraph>(std::move(*dependent_graph)));
        }

        std::size_t invalidated_target_set_count{};
        {
            std::unique_lock lock{mutex_};
            invalidated_target_set_count = invalidate_replaced_target_sets_locked(owner_key);
            invalidate_replaced_analysis_targets_locked(owner_key);
            replace_returnability_summary_locked(previous_fact, std::nullopt);
            functions_.erase(owner_key);
            source_inputs_.erase(owner_key);
            for (std::size_t index = 0U; index < revised_dependent_graphs.size(); ++index) {
                const auto dependent_key = function_key(revised_dependent_graphs[index]->function);
                invalidated_target_set_count += invalidate_replaced_target_sets_locked(dependent_key);
                invalidate_replaced_analysis_targets_locked(dependent_key);
                functions_.insert_or_assign(dependent_key, revised_dependent_graphs[index]);
                source_inputs_.insert_or_assign(dependent_key, std::move(revised_dependent_inputs[index]));
            }
            discard_orphaned_target_sets_locked();
            rebuild_reverse_callers_locked();
            ++target_snapshot_version_;
        }
        span.attribute("recode.global_dfg.no_return_dependent_graph_count",
                       static_cast<std::int64_t>(revised_dependent_graphs.size()));
        span.attribute("recode.global_dfg.invalidated_call_target_set_count",
                       static_cast<std::int64_t>(invalidated_target_set_count));
        span.result("ok");
        return {};
    }

    /// Returns one immutable local graph by stable function identity.
    /// @param function Stable identity of the graph to find.
    /// @return Immutable graph handle or a typed missing-resource diagnostic.
    [[nodiscard]] Result<std::shared_ptr<const GlobalDfgLocalGraph>>
    get_local_graph(const FunctionKey& function,
                    std::optional<std::uint64_t> expected_graph_version = {}) const override {
        telemetry::Span span{"global_dfg.service.get_local_graph", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, function);
        std::shared_lock lock{mutex_};
        const auto found = functions_.find(function_key(function));
        if (found == functions_.end()) {
            auto error = Error::make(DiagnosticCode::resource_unavailable,
                                     "Global DFG function graph is not installed",
                                     "Build the function from its Low P-code snapshot before querying it.");
            span.fail(error, "get_local_graph");
            return std::unexpected(std::move(error));
        }
        if (expected_graph_version && *expected_graph_version != found->second->graph_version) {
            auto error = stale_revision_error("graph", *expected_graph_version, found->second->graph_version);
            span.fail(error, "get_local_graph");
            return std::unexpected(std::move(error));
        }
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(found->second->graph_version));
        span.result("ok");
        return found->second;
    }

    /// Acquires a move-only graph-body handle under the configured active-lease limit.
    /// @param function Stable identity of the graph to lease.
    /// @param expected_graph_version Optional inventory revision that must still be installed.
    /// @return Immutable graph access whose destruction returns one active slot to the lease budget.
    /// @errors Returns resource_unavailable for a missing graph or exhausted budget and invalid_argument for a stale
    ///         graph revision. The compatibility get_local_graph API remains available without this lease limit.
    [[nodiscard]] Result<GlobalDfgLocalGraphLease>
    lease_local_graph(const FunctionKey& function,
                      std::optional<std::uint64_t> expected_graph_version = {}) const override {
        telemetry::Span span{"global_dfg.service.lease_local_graph", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, function);

        // Capture the immutable revision under the graph-state lock, then release that lock before doing resource
        // accounting so a concurrent lease never lengthens graph publication's critical section.
        std::shared_ptr<const GlobalDfgLocalGraph> graph;
        {
            std::shared_lock lock{mutex_};
            const auto found = functions_.find(function_key(function));
            if (found == functions_.end()) {
                auto error = Error::make(DiagnosticCode::resource_unavailable,
                                         "Global DFG function graph is not installed",
                                         "Build the function from its Low P-code snapshot before leasing it.");
                span.fail(error, "graph_not_installed");
                telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg",
                                          "lease_local_graph", error);
                return std::unexpected(std::move(error));
            }
            if (expected_graph_version && *expected_graph_version != found->second->graph_version) {
                auto error = stale_revision_error("graph", *expected_graph_version, found->second->graph_version);
                span.fail(error, "stale_graph_revision");
                telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg",
                                          "lease_local_graph", error);
                return std::unexpected(std::move(error));
            }
            graph = found->second;
        }

        auto permit = std::make_shared<GraphLeasePermit>(graph_lease_budget_);
        // User-configurable size_t limits can exceed signed OTEL integer range, so clamp only their telemetry view.
        const auto bounded_telemetry_count = [](std::size_t count) {
            const auto maximum = static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max());
            return static_cast<std::int64_t>(std::min(count, maximum));
        };
        if (!permit->acquire()) {
            const auto active_leases = graph_lease_budget_->active_count();
            span.attribute("recode.global_dfg.active_graph_lease_count",
                           bounded_telemetry_count(active_leases));
            span.attribute("recode.global_dfg.maximum_graph_lease_count",
                           bounded_telemetry_count(graph_lease_budget_->maximum_active_leases));
            auto error = Error::make(DiagnosticCode::resource_unavailable,
                                     "Global DFG graph lease limit has been reached",
                                     "Release an existing graph lease before requesting another graph body.");
            span.fail(error, "graph_lease_limit");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg", "lease_local_graph", error);
            return std::unexpected(std::move(error));
        }

        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(graph->graph_version));
        span.attribute("recode.global_dfg.active_graph_lease_count",
                       bounded_telemetry_count(graph_lease_budget_->active_count()));
        span.attribute("recode.global_dfg.maximum_graph_lease_count",
                       bounded_telemetry_count(graph_lease_budget_->maximum_active_leases));
        span.result("ok");
        return GlobalDfgLocalGraphLease{std::move(graph), std::move(permit)};
    }

    /// Copies immutable graph handles and their shared mutation revision for automatic semantic scans.
    /// @return Deterministic graph inventory whose members were all current at target_snapshot_version.
    [[nodiscard]] GlobalDfgFunctionInventorySnapshot get_function_inventory_snapshot() const override {
        telemetry::Span span{"global_dfg.service.function_inventory_snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        GlobalDfgFunctionInventorySnapshot snapshot;
        snapshot.target_snapshot_version = target_snapshot_version_;
        snapshot.machine_data_snapshot_version = machine_data_snapshot_version_;
        snapshot.functions.reserve(functions_.size());
        for (const auto& [key, graph] : functions_) {
            static_cast<void>(key);
            snapshot.functions.push_back(graph);
        }
        std::ranges::sort(snapshot.functions, [](const auto& left, const auto& right) {
            if (left->function.entry != right->function.entry)
                return left->function.entry < right->function.entry;
            return left->function.entity.value() < right->function.entity.value();
        });
        span.attribute("recode.global_dfg.function_count", static_cast<std::int64_t>(snapshot.functions.size()));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(snapshot.target_snapshot_version));
        span.attribute("recode.global_dfg.machine_data_snapshot_version",
                       static_cast<std::int64_t>(snapshot.machine_data_snapshot_version));
        span.result("ok");
        return snapshot;
    }

    /// Pages deterministic graph metadata while holding only one bounded result and one shared service lock.
    /// @param request Page size and revision-qualified continuation from the previous inventory page.
    /// @return A bounded page whose continuation pins target and machine-data revisions.
    /// @errors Returns invalid_argument for malformed cursor/page inputs and conflict for a changed snapshot.
    [[nodiscard]] Result<GlobalDfgFunctionInventoryPage> get_function_inventory_page(
        const GlobalDfgFunctionInventoryPageRequest& request = {}) const override {
        telemetry::Span span{"global_dfg.service.function_inventory_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        if (request.limit == 0U || request.limit > global_dfg_max_function_inventory_page_size) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Function inventory page size is outside the supported range");
            span.fail(error, "invalid_page_size");
            return std::unexpected(error);
        }
        const auto& cursor = request.cursor;
        if ((!cursor.initialized && (cursor.service_instance != 0U || !cursor.after_function_key.empty() ||
                                     cursor.target_snapshot_version != 0U ||
                                     cursor.machine_data_snapshot_version != 0U)) ||
            (cursor.initialized && (cursor.service_instance == 0U || cursor.after_function_key.empty()))) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Function inventory cursor is malformed");
            span.fail(error, "invalid_cursor");
            return std::unexpected(error);
        }
        // Revision counters can coincide across independent services, so reject a foreign owner before comparing them.
        if (cursor.initialized && cursor.service_instance != cursor_service_identity_) {
            span.attribute("recode.global_dfg.inventory_cursor_foreign_service", true);
            const auto error = Error::make(
                DiagnosticCode::conflict, "Function inventory cursor belongs to another service instance",
                "Restart the inventory against the service that created the cursor.");
            span.fail(error, "foreign_inventory_cursor");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg",
                                      "reject_foreign_function_inventory_cursor", error);
            return std::unexpected(error);
        }

        std::shared_lock lock{mutex_};
        if (cursor.initialized &&
            (cursor.target_snapshot_version != target_snapshot_version_ ||
             cursor.machine_data_snapshot_version != machine_data_snapshot_version_)) {
            const auto error = Error::make(DiagnosticCode::conflict,
                                           "Global DFG revisions changed while paging the function inventory");
            span.fail(error, "inventory_revision_changed");
            return std::unexpected(error);
        }
        auto position = functions_.begin();
        if (cursor.initialized) {
            const auto previous = functions_.find(cursor.after_function_key);
            if (previous == functions_.end()) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Function inventory cursor no longer names an installed function");
                span.fail(error, "cursor_key_not_found");
                return std::unexpected(error);
            }
            position = std::next(previous);
        }

        GlobalDfgFunctionInventoryPage page;
        page.total_function_count = functions_.size();
        page.target_snapshot_version = target_snapshot_version_;
        page.machine_data_snapshot_version = machine_data_snapshot_version_;
        page.functions.reserve(request.limit);
        std::string last_key;
        while (position != functions_.end() && page.functions.size() < request.limit) {
            const auto& [key, graph] = *position;
            page.functions.push_back(GlobalDfgFunctionInventoryEntry{
                graph->function, graph->graph_version, graph->operations.size(), graph->values.size(),
                graph->memory_accesses.size(), graph->call_boundaries.size(), key});
            last_key = key;
            ++position;
        }
        if (position != functions_.end()) {
            page.next_cursor = GlobalDfgFunctionInventoryCursor{
                true, cursor_service_identity_, std::move(last_key), target_snapshot_version_,
                machine_data_snapshot_version_};
        }
        if (cursor.initialized)
            span.attribute("recode.global_dfg.inventory_cursor_foreign_service", false);
        span.attribute("recode.global_dfg.inventory_page_limit", static_cast<std::int64_t>(request.limit));
        span.attribute("recode.global_dfg.inventory_page_count",
                       static_cast<std::int64_t>(page.functions.size()));
        span.attribute("recode.global_dfg.inventory_total_count",
                       static_cast<std::int64_t>(page.total_function_count));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(page.target_snapshot_version));
        span.result("ok");
        return page;
    }

    /// Publishes one validated image view so analyses can inspect static tables without opening loader internals.
    /// @param regions Non-overlapping address-space ranges carrying exact mapped image bytes and permissions.
    /// @param relocations Non-overlapping loader expressions wholly contained in the published ranges.
    /// @return Monotonic image revision observed by future checked reads.
    /// @errors Returns invalid_argument for empty/overflowing/overlapping regions or unsupported relocation spans.
    [[nodiscard]] Result<std::uint64_t> replace_machine_data(
        std::vector<GlobalDfgMachineDataRegion> regions,
        std::vector<GlobalDfgMachineDataRelocation> relocations = {}) override {
        std::unique_lock publication_lock{publication_mutex_};
        telemetry::Span span{"global_dfg.service.replace_machine_data", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::ranges::sort(regions, [](const auto& left, const auto& right) {
            return std::tie(left.start.space, left.start.offset) < std::tie(right.start.space, right.start.offset);
        });
        std::map<std::string, std::vector<GlobalDfgMachineDataRegion>, std::less<>> regions_by_space;
        for (auto& region : regions) {
            if (region.start.space.name().empty() || region.bytes.empty() ||
                region.bytes.size() > std::numeric_limits<std::uint64_t>::max() - region.start.offset) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Machine-data region has an empty space, empty body, or overflowing range",
                                               "Publish only mapped image ranges with representable address extents.");
                span.fail(error, "validate_region");
                return std::unexpected(error);
            }
            auto& same_space = regions_by_space[region.start.space.name()];
            if (!same_space.empty()) {
                const auto& previous = same_space.back();
                const auto previous_end = previous.start.offset + previous.bytes.size();
                if (region.start.offset < previous_end) {
                    const auto error = Error::make(DiagnosticCode::invalid_argument,
                                                   "Machine-data regions overlap",
                                                   "Merge overlapping mapped bytes before publishing the image view.");
                    span.fail(error, "validate_region_overlap");
                    return std::unexpected(error);
                }
            }
            same_space.push_back(std::move(region));
        }

        std::ranges::sort(relocations, [](const auto& left, const auto& right) {
            return std::tie(left.place.space, left.place.offset) < std::tie(right.place.space, right.place.offset);
        });
        std::map<std::string, std::vector<GlobalDfgMachineDataRelocation>, std::less<>> relocations_by_space;
        std::map<std::string, std::uint64_t, std::less<>> previous_relocation_end;
        for (auto& relocation : relocations) {
            const auto region_group = regions_by_space.find(relocation.place.space.name());
            const bool valid_width = relocation.width_bytes != 0U && relocation.width_bytes <= 16U;
            const auto relocation_end = relocation.place.offset + relocation.width_bytes;
            const bool overflow = relocation_end < relocation.place.offset;
            const bool has_region = region_group != regions_by_space.end() &&
                std::ranges::any_of(region_group->second, [&](const auto& region) {
                    const auto region_end = region.start.offset + region.bytes.size();
                    return relocation.place.offset >= region.start.offset && !overflow && relocation_end <= region_end;
                });
            const auto previous = previous_relocation_end.find(relocation.place.space.name());
            const bool overlaps_previous = previous != previous_relocation_end.end() &&
                                           relocation.place.offset < previous->second;
            if (!valid_width || overflow || !has_region || overlaps_previous ||
                (relocation.kind != GlobalDfgRelocationKind::unknown && !relocation.target)) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Machine-data relocation is invalid or not backed by mapped bytes",
                                               "Use a 1-to-16-byte relocation wholly inside one mapped region, with a target for known formulas.");
                span.fail(error, "validate_relocation");
                return std::unexpected(error);
            }
            previous_relocation_end.insert_or_assign(relocation.place.space.name(), relocation_end);
            relocations_by_space[relocation.place.space.name()].push_back(std::move(relocation));
        }

        std::uint64_t mapped_byte_count{};
        for (const auto& [space_name, space_regions] : regions_by_space) {
            static_cast<void>(space_name);
            for (const auto& region : space_regions) {
                const auto size_bytes = static_cast<std::uint64_t>(region.bytes.size());
                if (size_bytes > std::numeric_limits<std::uint64_t>::max() - mapped_byte_count) {
                    const auto error = Error::make(
                        DiagnosticCode::invalid_argument,
                        "Machine-data inventory byte count overflows its portable size field",
                        "Publish a representable image-data inventory or split it across independent services.");
                    span.fail(error, "validate_inventory_size");
                    return std::unexpected(error);
                }
                mapped_byte_count += size_bytes;
            }
        }
        auto machine_data_manifest = make_machine_data_manifest(regions_by_space, relocations_by_space);
        if (machine_data_manifest.mapped_byte_count != mapped_byte_count) {
            const auto error = Error::make(DiagnosticCode::conflict,
                                           "Machine-data inventory identity has an inconsistent byte total");
            span.fail(error, "build_inventory_identity");
            return std::unexpected(error);
        }

        {
            std::unique_lock lock{mutex_};
            machine_data_regions_by_space_.swap(regions_by_space);
            machine_data_relocations_by_space_.swap(relocations_by_space);
            machine_data_manifest_ = std::move(machine_data_manifest);
            ++machine_data_snapshot_version_;
            machine_data_manifest_.snapshot_version = machine_data_snapshot_version_;
            // A semantic build pins this shared revision so it cannot mix old graphs with new image facts.
            ++target_snapshot_version_;
        }
        span.attribute("recode.global_dfg.machine_data_region_count", static_cast<std::int64_t>(regions.size()));
        span.attribute("recode.global_dfg.machine_data_relocation_count",
                       static_cast<std::int64_t>(relocations.size()));
        span.attribute("recode.global_dfg.machine_data_snapshot_version",
                       static_cast<std::int64_t>(machine_data_snapshot_version_));
        span.attribute("recode.global_dfg.machine_data.mapped_byte_count",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(mapped_byte_count,
                           static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "global_dfg", "Machine-data image view replaced",
                       std::array{telemetry::Field{"recode.global_dfg.machine_data_region_count",
                                                   static_cast<std::int64_t>(regions.size())},
                                  telemetry::Field{"recode.global_dfg.machine_data_relocation_count",
                                                   static_cast<std::int64_t>(relocations.size())},
                                  telemetry::Field{"recode.global_dfg.machine_data.mapped_byte_count",
                                                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                       mapped_byte_count, static_cast<std::uint64_t>(
                                                           std::numeric_limits<std::int64_t>::max())))}});
        return machine_data_snapshot_version_;
    }

    /// Returns the complete published image-data inventory without returning or duplicating its raw bytes.
    /// @param expected_snapshot_version Optional service revision captured before semantic analysis began.
    /// @return Digest-only ranges, exact relocations, aggregate content identity, and coherent snapshot revision.
    /// @errors Returns conflict when the machine-data revision changed after the caller captured its pin.
    [[nodiscard]] Result<GlobalDfgMachineDataManifest> get_machine_data_manifest(
        std::optional<std::uint64_t> expected_snapshot_version = {}) const override {
        telemetry::Span span{"global_dfg.query.get_machine_data_manifest", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        if (expected_snapshot_version && *expected_snapshot_version != machine_data_snapshot_version_) {
            const auto error = stale_revision_error("machine-data", *expected_snapshot_version,
                                                     machine_data_snapshot_version_);
            span.fail(error, "stale_image_revision");
            return std::unexpected(error);
        }
        auto manifest = machine_data_manifest_;
        manifest.snapshot_version = machine_data_snapshot_version_;
        span.attribute("recode.global_dfg.machine_data_snapshot_version",
                       static_cast<std::int64_t>(manifest.snapshot_version));
        span.attribute("recode.global_dfg.machine_data_region_count",
                       static_cast<std::int64_t>(manifest.regions.size()));
        span.attribute("recode.global_dfg.machine_data_relocation_count",
                       static_cast<std::int64_t>(manifest.relocations.size()));
        span.attribute("recode.global_dfg.machine_data.mapped_byte_count",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(manifest.mapped_byte_count,
                           static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        span.result("ok");
        return manifest;
    }

    /// Reads mapped bytes by address interval while preserving unmapped gaps and loader relocations.
    /// @param start First byte requested in one address space.
    /// @param size Nonzero byte count bounded by the caller's policy and a service hard limit.
    /// @param policy Optional snapshot pin and client allocation bound.
    /// @return Ordered mapped chunks plus relocation records; complete is true only for total coverage.
    /// @errors Returns invalid_argument for invalid bounds and conflict for a stale pinned image revision.
    [[nodiscard]] Result<GlobalDfgMachineDataReadResult> read_machine_data(
        const Address& start, std::uint32_t size, GlobalDfgMachineDataReadPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.read_machine_data", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        constexpr std::uint32_t maximum_service_read_bytes = 1U << 20U;
        if (start.space.name().empty() || size == 0U || policy.maximum_bytes == 0U ||
            size > policy.maximum_bytes || size > maximum_service_read_bytes ||
            size > std::numeric_limits<std::uint64_t>::max() - start.offset) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Machine-data read has invalid or excessive bounds",
                                           "Request a non-empty mapped range no larger than the configured and service limits.");
            span.fail(error, "validate_read");
            return std::unexpected(error);
        }
        std::shared_lock lock{mutex_};
        if (policy.expected_snapshot_version && *policy.expected_snapshot_version != machine_data_snapshot_version_) {
            auto error = stale_revision_error("machine-data", *policy.expected_snapshot_version,
                                              machine_data_snapshot_version_);
            span.fail(error, "stale_image_revision");
            return std::unexpected(error);
        }
        GlobalDfgMachineDataReadResult result;
        result.start = start;
        result.requested_size = size;
        result.snapshot_version = machine_data_snapshot_version_;
        const auto request_end = start.offset + size;
        const auto regions = machine_data_regions_by_space_.find(start.space.name());
        if (regions != machine_data_regions_by_space_.end()) {
            auto candidate = std::lower_bound(regions->second.begin(), regions->second.end(), start.offset,
                                              [](const auto& region, std::uint64_t offset) {
                                                  return region.start.offset < offset;
                                              });
            if (candidate != regions->second.begin())
                --candidate;
            for (; candidate != regions->second.end() && candidate->start.offset < request_end; ++candidate) {
                const auto region_end = candidate->start.offset + candidate->bytes.size();
                const auto chunk_start = std::max(start.offset, candidate->start.offset);
                const auto chunk_end = std::min(request_end, region_end);
                if (chunk_start >= chunk_end)
                    continue;
                const auto source_offset = static_cast<std::size_t>(chunk_start - candidate->start.offset);
                const auto chunk_size = static_cast<std::size_t>(chunk_end - chunk_start);
                GlobalDfgMachineDataChunk chunk;
                chunk.request_offset = static_cast<std::uint32_t>(chunk_start - start.offset);
                chunk.bytes.assign(candidate->bytes.begin() + static_cast<std::ptrdiff_t>(source_offset),
                                   candidate->bytes.begin() + static_cast<std::ptrdiff_t>(source_offset + chunk_size));
                chunk.read_only = candidate->read_only;
                chunk.executable = candidate->executable;
                chunk.memory_big_endian = candidate->memory_big_endian;
                result.chunks.push_back(std::move(chunk));
                result.mapped_byte_count += static_cast<std::uint32_t>(chunk_size);
            }
        }
        const auto relocations = machine_data_relocations_by_space_.find(start.space.name());
        if (relocations != machine_data_relocations_by_space_.end()) {
            for (const auto& relocation : relocations->second) {
                const auto relocation_end = relocation.place.offset + relocation.width_bytes;
                if (relocation.place.offset >= request_end)
                    break;
                if (relocation_end > start.offset)
                    result.relocations.push_back(relocation);
            }
        }
        result.complete = result.mapped_byte_count == size;
        span.attribute("recode.global_dfg.machine_data_snapshot_version",
                       static_cast<std::int64_t>(result.snapshot_version));
        span.attribute("recode.global_dfg.machine_data.requested_bytes", static_cast<std::int64_t>(size));
        span.attribute("recode.global_dfg.machine_data.mapped_bytes",
                       static_cast<std::int64_t>(result.mapped_byte_count));
        span.attribute("recode.global_dfg.machine_data.relocation_count",
                       static_cast<std::int64_t>(result.relocations.size()));
        span.result(result.complete ? "complete" : (result.mapped_byte_count == 0U ? "unmapped" : "partial"));
        return result;
    }

    /// Publishes a candidate set for one call without rebuilding its owning local graph.
    /// @param call_site Stable call-boundary identity returned by the local graph.
    /// @param candidates Candidate target functions, retained as one coherent target-set revision.
    /// @param residual_unknown_target True unless the supplied target set is proven exhaustive.
    /// @param source_change_sequence Optional producer sequence that rejects delayed updates and makes exact replay a no-op.
    /// @return New call-specific target-set revision, or the current revision for an idempotent replay.
    /// @errors Returns resource_unavailable when the call site is not installed, or conflict for stale or reused
    ///         sequences with different target facts.
    [[nodiscard]] Result<std::uint64_t>
    update_call_targets(std::string_view call_site, std::vector<FunctionKey> candidates,
                        bool residual_unknown_target,
                        std::optional<std::uint64_t> source_change_sequence = {}) override {
        std::unique_lock publication_lock{publication_mutex_};
        telemetry::Span span{"global_dfg.service.update_call_targets", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::unique_lock lock{mutex_};
        const auto owner = call_site_owners_.find(std::string{call_site});
        if (owner == call_site_owners_.end()) {
            auto error = Error::make(DiagnosticCode::resource_unavailable,
                                     "Global DFG call boundary is not installed",
                                     "Use a call-site ID from a currently installed local function graph.");
            span.fail(error, "update_call_targets");
            return std::unexpected(std::move(error));
        }
        std::set<std::string> unique_keys;
        std::vector<FunctionKey> unique_candidates;
        for (auto& candidate : candidates) {
            const auto key = function_key(candidate);
            if (unique_keys.insert(key).second)
                unique_candidates.push_back(std::move(candidate));
        }
        const auto sequence_check = inspect_target_sequence_locked(
            call_site, unique_candidates, {}, residual_unknown_target, source_change_sequence);
        if (!sequence_check) {
            span.attribute("recode.global_dfg.source_sequence_action", "rejected");
            span.fail(sequence_check.error(), "producer_sequence_validation");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg",
                                      "call_target_sequence_validation", sequence_check.error());
            return std::unexpected(sequence_check.error());
        }
        // A no-op keeps semantic consumers valid because target membership and completeness did not change.
        if (sequence_check->has_value()) {
            span.attribute("recode.global_dfg.source_sequence_action",
                           "idempotent_or_content_unchanged");
            span.attribute("recode.global_dfg.target_set_version",
                           static_cast<std::int64_t>(sequence_check->value()));
            span.result("unchanged");
            telemetry::log(telemetry::Severity::info, "global_dfg",
                           "Call target producer replay left the published target row unchanged",
                           std::array{telemetry::Field{"recode.global_dfg.source_sequence_action",
                                                       "idempotent_or_content_unchanged"},
                                      telemetry::Field{"recode.global_dfg.target_set_version",
                                                      static_cast<std::int64_t>(sequence_check->value())}});
            return sequence_check->value();
        }
        const auto [target_set_version, reverse_link_delta] = publish_call_target_set_locked(
            call_site, std::move(unique_candidates), {}, residual_unknown_target, source_change_sequence);
        span.attribute("recode.global_dfg.source_sequence_action",
                       source_change_sequence ? "published" : "unordered_override");
        span.attribute("recode.global_dfg.candidate_count",
                       static_cast<std::int64_t>(unique_keys.size()));
        span.attribute("recode.global_dfg.residual_unknown_target", residual_unknown_target);
        span.attribute("recode.global_dfg.target_set_version", static_cast<std::int64_t>(target_set_version));
        span.attribute("recode.global_dfg.reverse_call_link_delta",
                       static_cast<std::int64_t>(reverse_link_delta));
        span.event("global_dfg.call_targets_published");
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "global_dfg", "Call target relation was published",
                       std::array{telemetry::Field{"recode.global_dfg.candidate_count",
                                                   static_cast<std::int64_t>(unique_keys.size())},
                                  telemetry::Field{"recode.global_dfg.residual_unknown_target",
                                                   residual_unknown_target},
                                  telemetry::Field{"recode.global_dfg.target_set_version",
                                                   static_cast<std::int64_t>(target_set_version)},
                                  telemetry::Field{"recode.global_dfg.reverse_call_link_delta",
                                                   static_cast<std::int64_t>(reverse_link_delta)}});
        return target_set_version;
    }

    /// Atomically replaces one analysis producer's complete derived target set and refreshes only affected call links.
    /// @param producer_id Stable nonempty producer identity used to replace or retract its previous rows.
    /// @param facts Complete current output; no row from this producer survives an omitted call site.
    /// @return Service-wide target snapshot revision, unchanged for an exact replay.
    /// @errors Returns invalid_argument for malformed producer output and resource_unavailable for missing sites;
    ///         validation occurs before any old producer row is removed.
    [[nodiscard]] Result<std::uint64_t> replace_analysis_call_targets(
        std::string producer_id, std::vector<GlobalDfgAnalysisCallTargetFact> facts) override {
        std::unique_lock publication_lock{publication_mutex_};
        telemetry::Span span{"global_dfg.service.replace_analysis_call_targets", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        if (producer_id.empty()) {
            const auto error = Error::make(DiagnosticCode::invalid_argument,
                                           "Analysis call-target producer identity is empty",
                                           "Use one stable, nonempty owner name for each derived target analysis.");
            span.fail(error, "empty_producer");
            return std::unexpected(error);
        }

        std::unique_lock lock{mutex_};
        std::unordered_map<std::string, AnalysisCallTargetRow> replacement_rows;
        replacement_rows.reserve(facts.size());
        for (auto& fact : facts) {
            if (fact.call_site.empty()) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Analysis call-target fact has no call-site identity",
                                               "Use a currently installed Global DFG call boundary for every fact.");
                span.fail(error, "empty_call_site");
                return std::unexpected(error);
            }
            if (!call_site_owners_.contains(fact.call_site)) {
                const auto error = Error::make(DiagnosticCode::resource_unavailable,
                                               "Analysis call-target fact names an uninstalled call boundary",
                                               "Refresh the producer's inventory and rebuild facts against current call-site IDs.");
                span.fail(error, "missing_call_site");
                return std::unexpected(error);
            }
            std::ranges::sort(fact.candidates, [](const FunctionKey& left, const FunctionKey& right) {
                return function_key(left) < function_key(right);
            });
            fact.candidates.erase(std::unique(fact.candidates.begin(), fact.candidates.end(),
                                              [](const FunctionKey& left, const FunctionKey& right) {
                                                  return function_key(left) == function_key(right);
                                              }),
                                  fact.candidates.end());
            std::ranges::sort(fact.candidate_entries);
            fact.candidate_entries.erase(std::unique(fact.candidate_entries.begin(), fact.candidate_entries.end()),
                                         fact.candidate_entries.end());
            AnalysisCallTargetRow row{std::move(fact.candidates), std::move(fact.candidate_entries),
                                      fact.residual_unknown};
            if (!replacement_rows.emplace(std::move(fact.call_site), std::move(row)).second) {
                const auto error = Error::make(DiagnosticCode::invalid_argument,
                                               "Analysis producer supplied duplicate call-site rows",
                                               "Merge candidate addresses into one row before publishing the producer snapshot.");
                span.fail(error, "duplicate_call_site");
                return std::unexpected(error);
            }
        }

        const auto current_source = analysis_target_sources_.find(producer_id);
        if (current_source != analysis_target_sources_.end() &&
            same_analysis_target_rows(current_source->second.rows, replacement_rows)) {
            span.attribute("recode.global_dfg.analysis_target_action", "unchanged");
            span.attribute("recode.global_dfg.analysis_target_row_count",
                           static_cast<std::int64_t>(replacement_rows.size()));
            span.result("unchanged");
            return target_snapshot_version_;
        }
        if (current_source == analysis_target_sources_.end() && replacement_rows.empty()) {
            span.attribute("recode.global_dfg.analysis_target_action", "unchanged_empty");
            span.attribute("recode.global_dfg.analysis_target_row_count", std::int64_t{0});
            span.result("unchanged");
            return target_snapshot_version_;
        }

        std::set<std::string> affected_sites;
        if (current_source != analysis_target_sources_.end()) {
            for (const auto& [site, row] : current_source->second.rows) {
                static_cast<void>(row);
                affected_sites.insert(site);
            }
        }
        for (const auto& [site, row] : replacement_rows) {
            static_cast<void>(row);
            affected_sites.insert(site);
        }

        if (current_source != analysis_target_sources_.end()) {
            for (const auto& [site, row] : current_source->second.rows) {
                static_cast<void>(row);
                const auto by_site = analysis_target_sets_by_site_.find(site);
                if (by_site == analysis_target_sets_by_site_.end())
                    continue;
                by_site->second.erase(producer_id);
                if (by_site->second.empty())
                    analysis_target_sets_by_site_.erase(by_site);
            }
            analysis_target_sources_.erase(current_source);
        }

        std::uint64_t producer_version{};
        if (!replacement_rows.empty()) {
            producer_version = ++next_target_revision_;
            for (const auto& [site, row] : replacement_rows)
                analysis_target_sets_by_site_[site].insert_or_assign(producer_id, row);
            analysis_target_sources_.emplace(
                producer_id, AnalysisCallTargetSource{producer_version, std::move(replacement_rows)});
        }

        ++target_snapshot_version_;
        std::size_t reverse_link_delta{};
        for (const auto& site : affected_sites)
            reverse_link_delta += refresh_incoming_site_locked(site);
        span.attribute("recode.global_dfg.analysis_target_producer", bounded_telemetry_label(producer_id));
        span.attribute("recode.global_dfg.analysis_target_action",
                       producer_version == 0U ? "retracted" : "replaced");
        span.attribute("recode.global_dfg.analysis_target_row_count",
                       static_cast<std::int64_t>(producer_version == 0U ? 0U
                                                                       : analysis_target_sources_.at(producer_id).rows.size()));
        span.attribute("recode.global_dfg.reverse_call_link_delta",
                       static_cast<std::int64_t>(reverse_link_delta));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(target_snapshot_version_));
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "global_dfg",
                       "Analysis-owned call-target facts were atomically replaced",
                       std::array{telemetry::Field{"recode.global_dfg.analysis_target_action",
                                                   producer_version == 0U ? "retracted" : "replaced"},
                                  telemetry::Field{"recode.global_dfg.analysis_target_row_count",
                                                   static_cast<std::int64_t>(producer_version == 0U
                                                                                ? 0U
                                                                                : analysis_target_sources_.at(producer_id).rows.size())},
                                  telemetry::Field{"recode.global_dfg.reverse_call_link_delta",
                                                   static_cast<std::int64_t>(reverse_link_delta)}});
        return target_snapshot_version_;
    }

    /// Publishes function entry addresses for a transfer identified by its owning function and machine address.
    /// The address list remains authoritative while function bodies are added or rebuilt in the service.
    /// @param caller Function whose installed local graph contains the transfer instruction.
    /// @param call_instruction Exact instruction address owning the CALL, CALLIND, or tail JMP.
    /// @param candidate_entries Possible target function entry addresses supplied by external analysis.
    /// @param residual_unknown_target True while an unlisted target or effect remains possible.
    /// @param source_change_sequence Optional ordered producer token used to reject delayed address-target updates.
    /// @return Monotonic target-set revision after reverse caller links have been refreshed, or the unchanged current
    ///         revision when this is an idempotent replay.
    /// @errors Returns a typed diagnostic when the caller or transfer is unavailable, when transfer identity is
    ///         ambiguous, or when the producer sequence is stale or conflicts with an accepted payload.
    [[nodiscard]] Result<std::uint64_t> update_call_targets_at(
        const FunctionKey& caller, const Address& call_instruction, std::vector<Address> candidate_entries,
        bool residual_unknown_target, std::optional<std::uint64_t> source_change_sequence = {}) override {
        std::unique_lock publication_lock{publication_mutex_};
        telemetry::Span span{"global_dfg.service.update_call_targets_at", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, caller);
        std::unique_lock lock{mutex_};
        const auto graph = functions_.find(function_key(caller));
        if (graph == functions_.end()) {
            auto error = Error::make(DiagnosticCode::resource_unavailable,
                                     "Global DFG caller graph is not installed",
                                     "Build the caller from its Low P-code snapshot before attaching external targets.");
            span.fail(error, "update_call_targets_at");
            return std::unexpected(std::move(error));
        }

        const GlobalDfgCallBoundary* matching_boundary = nullptr;
        for (const auto& boundary : graph->second->call_boundaries) {
            const auto operation = find_operation(*graph->second, boundary.operation);
            if (operation == graph->second->operations.end() || operation->instruction_address != call_instruction)
                continue;
            if (matching_boundary) {
                auto error = Error::make(DiagnosticCode::invalid_argument,
                                         "More than one Global DFG transfer matches the instruction address",
                                         "Use a decoded instruction containing only one call-shaped P-code operation.");
                span.fail(error, "update_call_targets_at_ambiguous_site");
                return std::unexpected(std::move(error));
            }
            matching_boundary = &boundary;
        }
        if (!matching_boundary) {
            auto error = Error::make(DiagnosticCode::resource_unavailable,
                                     "Global DFG transfer is not installed at the requested instruction",
                                     "Use the address of a CALL, CALLIND, or modeled tail JMP in the caller graph.");
            span.fail(error, "update_call_targets_at_missing_site");
            return std::unexpected(std::move(error));
        }

        std::set<std::string> unique_entry_keys;
        std::vector<Address> unique_entries;
        unique_entries.reserve(candidate_entries.size());
        for (auto& entry : candidate_entries) {
            const auto key = function_entry_key(entry.space.name(), entry.offset);
            if (unique_entry_keys.insert(key).second)
                unique_entries.push_back(std::move(entry));
        }
        std::ranges::sort(unique_entries);
        const auto sequence_check = inspect_target_sequence_locked(
            matching_boundary->id, {}, unique_entries, residual_unknown_target, source_change_sequence);
        if (!sequence_check) {
            span.attribute("recode.global_dfg.source_sequence_action", "rejected");
            span.fail(sequence_check.error(), "producer_sequence_validation");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg",
                                      "call_target_sequence_validation", sequence_check.error());
            return std::unexpected(sequence_check.error());
        }
        // A no-op keeps semantic consumers valid because target membership and completeness did not change.
        if (sequence_check->has_value()) {
            span.attribute("recode.global_dfg.source_sequence_action",
                           "idempotent_or_content_unchanged");
            span.attribute("recode.global_dfg.target_set_version",
                           static_cast<std::int64_t>(sequence_check->value()));
            span.result("unchanged");
            telemetry::log(telemetry::Severity::info, "global_dfg",
                           "Address-based call target producer replay left the published target row unchanged",
                           std::array{telemetry::Field{"recode.global_dfg.source_sequence_action",
                                                       "idempotent_or_content_unchanged"},
                                      telemetry::Field{"recode.global_dfg.target_set_version",
                                                      static_cast<std::int64_t>(sequence_check->value())}});
            return sequence_check->value();
        }
        const auto [target_set_version, reverse_link_delta] = publish_call_target_set_locked(
            matching_boundary->id, {}, std::move(unique_entries), residual_unknown_target, source_change_sequence);
        span.attribute("recode.global_dfg.source_sequence_action",
                       source_change_sequence ? "published" : "unordered_override");
        const auto [resolved_targets, residual, published_revision] =
            target_keys_locked(matching_boundary->id, *matching_boundary);
        static_cast<void>(published_revision);
        span.attribute("recode.global_dfg.candidate_entry_count",
                       static_cast<std::int64_t>(unique_entry_keys.size()));
        span.attribute("recode.global_dfg.resolved_function_count",
                       static_cast<std::int64_t>(resolved_targets.size()));
        span.attribute("recode.global_dfg.residual_unknown_target", residual);
        span.attribute("recode.global_dfg.target_set_version", static_cast<std::int64_t>(target_set_version));
        span.attribute("recode.global_dfg.reverse_call_link_delta",
                       static_cast<std::int64_t>(reverse_link_delta));
        span.event("global_dfg.address_targets_published");
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "global_dfg", "Address-based call target relation was published",
                       std::array{telemetry::Field{"recode.global_dfg.candidate_entry_count",
                                                   static_cast<std::int64_t>(unique_entry_keys.size())},
                                  telemetry::Field{"recode.global_dfg.resolved_function_count",
                                                   static_cast<std::int64_t>(resolved_targets.size())},
                                  telemetry::Field{"recode.global_dfg.residual_unknown_target", residual},
                                  telemetry::Field{"recode.global_dfg.target_set_version",
                                                   static_cast<std::int64_t>(target_set_version)},
                                  telemetry::Field{"recode.global_dfg.reverse_call_link_delta",
                                                   static_cast<std::int64_t>(reverse_link_delta)}});
        return target_set_version;
    }

    /// Reads candidate targets and completeness under one shared graph-state lock.
    /// @param call_site Stable call-boundary identity returned by an immutable local graph.
    /// @return Coherent target snapshot with graph identities, retained addresses, and revision metadata.
    /// @errors Returns resource_unavailable when the call boundary is not installed.
    [[nodiscard]] Result<GlobalDfgCallTargetSnapshot> get_call_targets(
        std::string_view call_site, GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.service.get_call_targets", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        const auto call = locate_call_locked(call_site);
        if (!call.boundary || !call.graph) {
            auto error = Error::make(DiagnosticCode::resource_unavailable,
                                     "Global DFG call boundary is not installed",
                                     "Use a call-site ID from a currently installed local function graph.");
            span.fail(error, "get_call_targets");
            return std::unexpected(std::move(error));
        }
        if (const auto error = query_overlay_validation_error_locked(policy)) {
            span.fail(*error, "analysis_target_overlay");
            return std::unexpected(*error);
        }
        annotate_query_identity(span, call.graph->function);

        const auto [target_keys, residual, revision] = target_keys_locked(call_site, *call.boundary, &policy);
        GlobalDfgCallTargetSnapshot snapshot;
        const auto site_key = std::string{call_site};
        snapshot.explicit_overlay = target_sets_.contains(site_key) ||
            (!policy.analysis_target_overlay && analysis_target_sets_by_site_.contains(site_key)) ||
            (policy.analysis_target_overlay &&
             policy.analysis_target_overlay->facts_by_call_site.contains(site_key));
        snapshot.residual_unknown = residual;
        snapshot.version = revision;
        for (const auto& key : target_keys) {
            const auto graph = functions_.find(key);
            if (graph != functions_.end())
                snapshot.functions.push_back(graph->second->function);
        }
        if (const auto overlay = target_sets_.find(site_key); overlay != target_sets_.end()) {
            snapshot.source_change_sequence = overlay->second.source_change_sequence;
            snapshot.entries.insert(snapshot.entries.end(), overlay->second.candidate_entries.begin(),
                                    overlay->second.candidate_entries.end());
            for (const auto& target : overlay->second.candidates)
                snapshot.entries.push_back(target.entry);
        } else if (call.boundary->direct_target) {
            snapshot.entries.push_back(Address{call.graph->function.entry.space, *call.boundary->direct_target});
        }
        if (policy.analysis_target_overlay) {
            if (const auto row = policy.analysis_target_overlay->facts_by_call_site.find(site_key);
                row != policy.analysis_target_overlay->facts_by_call_site.end()) {
                snapshot.entries.insert(snapshot.entries.end(), row->second.candidate_entries.begin(),
                                        row->second.candidate_entries.end());
                for (const auto& target : row->second.candidates)
                    snapshot.entries.push_back(target.entry);
            }
        } else if (const auto analysis_rows = analysis_target_sets_by_site_.find(site_key);
                   analysis_rows != analysis_target_sets_by_site_.end()) {
            for (const auto& [producer, row] : analysis_rows->second) {
                static_cast<void>(producer);
                snapshot.entries.insert(snapshot.entries.end(), row.candidate_entries.begin(),
                                        row.candidate_entries.end());
                for (const auto& target : row.candidates)
                    snapshot.entries.push_back(target.entry);
            }
        }
        for (const auto& target : snapshot.functions)
            snapshot.entries.push_back(target.entry);
        std::ranges::sort(snapshot.functions, [](const FunctionKey& left, const FunctionKey& right) {
            return function_key(left) < function_key(right);
        });
        snapshot.functions.erase(std::unique(snapshot.functions.begin(), snapshot.functions.end()),
                                 snapshot.functions.end());
        std::ranges::sort(snapshot.entries);
        snapshot.entries.erase(std::unique(snapshot.entries.begin(), snapshot.entries.end()),
                               snapshot.entries.end());

        span.attribute("recode.global_dfg.candidate_function_count",
                       static_cast<std::int64_t>(snapshot.functions.size()));
        span.attribute("recode.global_dfg.candidate_entry_count",
                       static_cast<std::int64_t>(snapshot.entries.size()));
        span.attribute("recode.global_dfg.explicit_target_overlay", snapshot.explicit_overlay);
        span.attribute("recode.global_dfg.residual_unknown_target", snapshot.residual_unknown);
        span.attribute("recode.global_dfg.target_set_version", static_cast<std::int64_t>(snapshot.version));
        span.result("ok");
        return snapshot;
    }

    /// Captures exact call-site ownership and target provenance through the service's indexed reverse lookup.
    /// @param call_site Stable call-boundary identity returned by the owning graph.
    /// @return Caller operation, caller graph revision, local target row, and global target revision from one lock.
    /// @errors Returns resource_unavailable when the call boundary is no longer installed.
    [[nodiscard]] Result<GlobalDfgCallSiteSnapshot> get_call_site_snapshot(
        std::string_view call_site, GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.service.get_call_site_snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        const auto call = locate_call_locked(call_site);
        if (!call.boundary || !call.graph) {
            auto error = Error::make(DiagnosticCode::resource_unavailable,
                                     "Global DFG call boundary is not installed",
                                     "Use a call-site ID from a currently installed local function graph.");
            span.fail(error, "get_call_site_snapshot");
            return std::unexpected(std::move(error));
        }
        if (const auto error = query_overlay_validation_error_locked(policy)) {
            span.fail(*error, "analysis_target_overlay");
            return std::unexpected(*error);
        }
        annotate_query_identity(span, call.graph->function);

        const auto [target_keys, residual, revision] = target_keys_locked(call_site, *call.boundary, &policy);
        GlobalDfgCallTargetSnapshot targets;
        const auto site_key = std::string{call_site};
        targets.explicit_overlay = target_sets_.contains(site_key) ||
            (!policy.analysis_target_overlay && analysis_target_sets_by_site_.contains(site_key)) ||
            (policy.analysis_target_overlay &&
             policy.analysis_target_overlay->facts_by_call_site.contains(site_key));
        targets.residual_unknown = residual;
        targets.version = revision;
        for (const auto& key : target_keys) {
            const auto graph = functions_.find(key);
            if (graph != functions_.end())
                targets.functions.push_back(graph->second->function);
        }
        if (const auto overlay = target_sets_.find(site_key); overlay != target_sets_.end()) {
            targets.source_change_sequence = overlay->second.source_change_sequence;
            targets.entries.insert(targets.entries.end(), overlay->second.candidate_entries.begin(),
                                   overlay->second.candidate_entries.end());
            for (const auto& target : overlay->second.candidates)
                targets.entries.push_back(target.entry);
        } else if (call.boundary->direct_target) {
            targets.entries.push_back(Address{call.graph->function.entry.space, *call.boundary->direct_target});
        }
        if (policy.analysis_target_overlay) {
            if (const auto row = policy.analysis_target_overlay->facts_by_call_site.find(site_key);
                row != policy.analysis_target_overlay->facts_by_call_site.end()) {
                targets.entries.insert(targets.entries.end(), row->second.candidate_entries.begin(),
                                      row->second.candidate_entries.end());
                for (const auto& target : row->second.candidates)
                    targets.entries.push_back(target.entry);
            }
        } else if (const auto analysis_rows = analysis_target_sets_by_site_.find(site_key);
                   analysis_rows != analysis_target_sets_by_site_.end()) {
            for (const auto& [producer, row] : analysis_rows->second) {
                static_cast<void>(producer);
                targets.entries.insert(targets.entries.end(), row.candidate_entries.begin(),
                                       row.candidate_entries.end());
                for (const auto& target : row.candidates)
                    targets.entries.push_back(target.entry);
            }
        }
        for (const auto& target : targets.functions)
            targets.entries.push_back(target.entry);
        std::ranges::sort(targets.functions, [](const FunctionKey& left, const FunctionKey& right) {
            return function_key(left) < function_key(right);
        });
        targets.functions.erase(std::unique(targets.functions.begin(), targets.functions.end()), targets.functions.end());
        std::ranges::sort(targets.entries);
        targets.entries.erase(std::unique(targets.entries.begin(), targets.entries.end()), targets.entries.end());

        GlobalDfgCallSiteSnapshot snapshot;
        snapshot.call_site = std::string{call_site};
        snapshot.caller = call.graph->function;
        snapshot.caller_graph_version = call.graph->graph_version;
        snapshot.boundary = *call.boundary;
        snapshot.targets = std::move(targets);
        snapshot.target_snapshot_version = target_snapshot_version_;
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(snapshot.caller_graph_version));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(snapshot.target_snapshot_version));
        span.attribute("recode.global_dfg.candidate_function_count",
                       static_cast<std::int64_t>(snapshot.targets.functions.size()));
        span.attribute("recode.global_dfg.residual_unknown_target", snapshot.targets.residual_unknown);
        span.result("ok");
        return snapshot;
    }

    /// Saves rebuildable Low P-code inputs and explicit target overlays as portable JSON.
    /// @return Versioned deterministic snapshot text containing no native pointers or graph handles.
    /// @errors Returns an invalid-argument diagnostic if the current inputs or source-body provenance are invalid.
    [[nodiscard]] Result<std::string> save_portable_snapshot() const override {
        telemetry::Span span{"global_dfg.service.save_portable_snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        GlobalDfgPortableSnapshot snapshot;
        {
            std::shared_lock lock{mutex_};
            snapshot.default_calling_convention_profile = options_.default_calling_convention_profile;
            snapshot.functions.reserve(source_inputs_.size());
            for (const auto& [key, input] : source_inputs_) {
                const auto graph = functions_.find(key);
                if (graph == functions_.end() || !graph->second) {
                    const auto error = Error::make(
                        DiagnosticCode::invalid_argument,
                        "Global DFG source input has no published function graph",
                        "Rebuild the affected function before saving a portable graph snapshot.");
                    span.fail(error, "snapshot_source_graph_missing");
                    return std::unexpected(error);
                }
                auto portable_input = input;
                // Decoded instruction bytes are deliberately omitted from the portable input; preserve their
                // digest-only summary on the same function record so a reload can keep stable semantic anchors.
                portable_input.source_body_manifest = graph->second->source_body_manifest;
                snapshot.functions.push_back(std::move(portable_input));
            }
            snapshot.call_targets.reserve(target_sets_.size());
            for (const auto& [call_site, target_set] : target_sets_) {
                const auto call = locate_call_locked(call_site);
                if (!call.boundary || !call.graph)
                    continue;
                const auto operation = find_operation(*call.graph, call.boundary->operation);
                if (operation == call.graph->operations.end())
                    continue;
                GlobalDfgPortableCallTargetSet portable_target;
                portable_target.caller = call.graph->function;
                portable_target.call_instruction = operation->instruction_address;
                portable_target.pcode_ordinal = operation->pcode_ordinal;
                portable_target.candidates = target_set.candidates;
                portable_target.candidate_entries = target_set.candidate_entries;
                portable_target.residual_unknown = target_set.residual_unknown;
                portable_target.source_change_sequence = target_set.source_change_sequence;
                snapshot.call_targets.push_back(std::move(portable_target));
            }
            for (const auto& [space, regions] : machine_data_regions_by_space_) {
                static_cast<void>(space);
                snapshot.machine_data_regions.insert(snapshot.machine_data_regions.end(),
                                                     regions.begin(), regions.end());
            }
            for (const auto& [space, relocations] : machine_data_relocations_by_space_) {
                static_cast<void>(space);
                snapshot.machine_data_relocations.insert(snapshot.machine_data_relocations.end(),
                                                         relocations.begin(), relocations.end());
            }
        }
        auto encoded = encode_global_dfg_snapshot(snapshot);
        if (!encoded) {
            span.fail(encoded.error(), "snapshot_encode");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg", "snapshot_encode", encoded.error());
            return std::unexpected(encoded.error());
        }
        span.attribute("recode.global_dfg.function_count", static_cast<std::int64_t>(snapshot.functions.size()));
        span.attribute("recode.global_dfg.target_overlay_count",
                       static_cast<std::int64_t>(snapshot.call_targets.size()));
        span.attribute("recode.global_dfg.machine_data_region_count",
                       static_cast<std::int64_t>(snapshot.machine_data_regions.size()));
        span.attribute("recode.global_dfg.snapshot_byte_count", static_cast<std::int64_t>(encoded->size()));
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "global_dfg", "Portable service snapshot encoded",
                       std::array{telemetry::Field{"recode.global_dfg.function_count",
                                                   static_cast<std::int64_t>(snapshot.functions.size())},
                                  telemetry::Field{"recode.global_dfg.target_overlay_count",
                                                   static_cast<std::int64_t>(snapshot.call_targets.size())},
                                  telemetry::Field{"recode.global_dfg.snapshot_byte_count",
                                                   static_cast<std::int64_t>(encoded->size())}});
        return encoded;
    }

    /// Rebuilds a complete replacement service state before publishing any part of a portable snapshot.
    /// @param encoded_snapshot Versioned JSON returned by save_portable_snapshot.
    /// @return Success after local graphs and target overlays are atomically replaced.
    /// @errors Returns a decode/build diagnostic while preserving the previously published graph set on failure.
    [[nodiscard]] Result<void> load_portable_snapshot(std::string_view encoded_snapshot) override {
        std::unique_lock publication_lock{publication_mutex_};
        telemetry::Span span{"global_dfg.service.load_portable_snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        const auto snapshot = decode_global_dfg_snapshot(encoded_snapshot);
        if (!snapshot) {
            span.fail(snapshot.error(), "snapshot_decode");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg", "snapshot_decode",
                                      snapshot.error());
            return std::unexpected(snapshot.error());
        }
        std::uint64_t first_graph_revision = next_graph_version_.load(std::memory_order_relaxed);
        std::uint64_t previous_target_snapshot = 0U;
        {
            std::shared_lock lock{mutex_};
            previous_target_snapshot = target_snapshot_version_;
        }
        GlobalDataFlowService staged{GlobalDfgServiceOptions{snapshot->default_calling_convention_profile}};
        staged.next_graph_version_.store(first_graph_revision, std::memory_order_relaxed);
        const auto rebuilt_graphs = staged.build_functions(snapshot->functions);
        if (!rebuilt_graphs) {
            span.fail(rebuilt_graphs.error(), "snapshot_graph_rebuild");
            return std::unexpected(rebuilt_graphs.error());
        }

        if (!snapshot->machine_data_regions.empty() || !snapshot->machine_data_relocations.empty()) {
            const auto image_published = staged.replace_machine_data(snapshot->machine_data_regions,
                                                                      snapshot->machine_data_relocations);
            if (!image_published) {
                span.fail(image_published.error(), "snapshot_machine_data");
                return std::unexpected(image_published.error());
            }
        }

        for (const auto& portable_target : snapshot->call_targets) {
            const auto graph = staged.get_local_graph(portable_target.caller);
            if (!graph) {
                span.fail(graph.error(), "snapshot_target_owner");
                return std::unexpected(graph.error());
            }
            const auto operation = std::ranges::find_if((*graph)->operations, [&](const auto& candidate) {
                return candidate.instruction_address == portable_target.call_instruction &&
                       candidate.pcode_ordinal == portable_target.pcode_ordinal;
            });
            if (operation == (*graph)->operations.end()) {
                auto error = Error::make(DiagnosticCode::invalid_argument,
                                         "Portable call target no longer matches a Low P-code operation",
                                         "Rebuild the snapshot from the same caller body revision before loading it.");
                span.fail(error, "snapshot_target_boundary");
                return std::unexpected(std::move(error));
            }
            const auto boundary = std::ranges::find((*graph)->call_boundaries, operation->id,
                                                    &GlobalDfgCallBoundary::operation);
            if (boundary == (*graph)->call_boundaries.end()) {
                auto error = Error::make(DiagnosticCode::invalid_argument,
                                         "Portable target overlay does not name a call boundary",
                                         "Persist targets for Low P-code CALL, CALLIND, or modeled tail JMP boundaries.");
                span.fail(error, "snapshot_target_boundary");
                return std::unexpected(std::move(error));
            }
            const auto updated = portable_target.candidate_entries.empty()
                                     ? staged.update_call_targets(boundary->id, portable_target.candidates,
                                                                 portable_target.residual_unknown,
                                                                 portable_target.source_change_sequence)
                                     : staged.update_call_targets_at(portable_target.caller,
                                                                     portable_target.call_instruction,
                                                                     portable_target.candidate_entries,
                                                                     portable_target.residual_unknown,
                                                                     portable_target.source_change_sequence);
            if (!updated) {
                span.fail(updated.error(), "snapshot_target_publish");
                return std::unexpected(updated.error());
            }
        }

        std::unique_lock lock{mutex_};
        const auto previous_machine_data_version = machine_data_snapshot_version_;
        functions_.swap(staged.functions_);
        source_inputs_.swap(staged.source_inputs_);
        no_return_entry_summaries_.swap(staged.no_return_entry_summaries_);
        known_no_return_entry_keys_.swap(staged.known_no_return_entry_keys_);
        target_sets_.swap(staged.target_sets_);
        // Analysis-owned rows are derived from the current graphs and source image, so portable reload must
        // discard them and let their owning analyzer recompute a fresh complete producer snapshot.
        analysis_target_sources_.clear();
        analysis_target_sets_by_site_.clear();
        functions_by_entry_.swap(staged.functions_by_entry_);
        direct_callers_by_entry_.swap(staged.direct_callers_by_entry_);
        call_site_owners_.swap(staged.call_site_owners_);
        incoming_calls_.swap(staged.incoming_calls_);
        incoming_targets_by_site_.swap(staged.incoming_targets_by_site_);
        global_memory_accesses_by_space_.swap(staged.global_memory_accesses_by_space_);
        machine_data_regions_by_space_.swap(staged.machine_data_regions_by_space_);
        machine_data_relocations_by_space_.swap(staged.machine_data_relocations_by_space_);
        std::swap(machine_data_manifest_, staged.machine_data_manifest_);
        options_ = std::move(staged.options_);
        next_graph_version_.store(staged.next_graph_version_.load(std::memory_order_relaxed),
                                  std::memory_order_relaxed);
        next_target_revision_ = 0U;
        std::vector<std::string> target_sites;
        target_sites.reserve(target_sets_.size());
        for (const auto& [site, target] : target_sets_) {
            static_cast<void>(target);
            target_sites.push_back(site);
        }
        std::ranges::sort(target_sites);
        for (const auto& site : target_sites)
            target_sets_.at(site).version = ++next_target_revision_;
        target_snapshot_version_ = previous_target_snapshot + 1U;
        machine_data_snapshot_version_ = previous_machine_data_version + 1U;
        machine_data_manifest_.snapshot_version = machine_data_snapshot_version_;
        {
            std::lock_guard cache_lock{resolution_cache_mutex_};
            resolution_cache_.clear();
            resolution_cache_order_.clear();
        }
        span.attribute("recode.global_dfg.function_count", static_cast<std::int64_t>(functions_.size()));
        span.attribute("recode.global_dfg.target_overlay_count", static_cast<std::int64_t>(target_sets_.size()));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(target_snapshot_version_));
        span.attribute("recode.global_dfg.machine_data_snapshot_version",
                       static_cast<std::int64_t>(machine_data_snapshot_version_));
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "global_dfg", "Portable service snapshot published",
                       std::array{telemetry::Field{"recode.global_dfg.function_count",
                                                   static_cast<std::int64_t>(functions_.size())},
                                  telemetry::Field{"recode.global_dfg.target_overlay_count",
                                                   static_cast<std::int64_t>(target_sets_.size())},
                                  telemetry::Field{"recode.global_dfg.target_snapshot_version",
                                                   static_cast<std::int64_t>(target_snapshot_version_)},
                                  telemetry::Field{"recode.global_dfg.machine_data_snapshot_version",
                                                   static_cast<std::int64_t>(machine_data_snapshot_version_)}});
        return {};
    }

    /// Resolves one storage or memory value at an exact local machine point.
    /// @param function Graph identity that owns the selected operation.
    /// @param point Operation and before/after position surrounding the query.
    /// @param location Register, stack, or memory-content location requested lazily.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Guarded reaching alternatives with an explicit unknown remainder when needed.
    [[nodiscard]] Result<GlobalDfgResolutionResult>
    resolve_value_at(const FunctionKey& function, GlobalDfgProgramPoint point, GlobalDfgLocation location,
                     GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.resolve_value_at", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, function);
        span.attribute("recode.global_dfg.query.operation_id", static_cast<std::int64_t>(point.operation));
        span.attribute("recode.global_dfg.query.position",
                       point.position == GlobalDfgPointPosition::before ? "before" : "after");
        span.attribute("recode.global_dfg.query.memory_contents", location.memory_contents);
        std::shared_lock lock{mutex_};
        const auto found = functions_.find(function_key(function));
        if (found == functions_.end()) {
            auto error = missing_function_error();
            span.fail(error, "resolve_value_at");
            return std::unexpected(std::move(error));
        }
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(found->second->graph_version));
        // Revision preconditions are checked while the same service snapshot lock protects both the root graph and
        // target relations, so a caller cannot accidentally combine identities from two published snapshots.
        if (policy.expected_graph_version && *policy.expected_graph_version != found->second->graph_version) {
            auto error = stale_revision_error("graph", *policy.expected_graph_version,
                                              found->second->graph_version);
            span.fail(error, "resolve_value_at");
            return std::unexpected(std::move(error));
        }
        if (point.graph_version && *point.graph_version != found->second->graph_version) {
            auto error = stale_revision_error("graph", *point.graph_version, found->second->graph_version);
            span.fail(error, "resolve_value_at");
            return std::unexpected(std::move(error));
        }
        if (const auto error = query_overlay_validation_error_locked(policy)) {
            span.fail(*error, "analysis_target_overlay");
            return std::unexpected(*error);
        }
        if (policy.expected_target_snapshot_version &&
            *policy.expected_target_snapshot_version != target_snapshot_version_) {
            auto error = stale_revision_error("target snapshot", *policy.expected_target_snapshot_version,
                                              target_snapshot_version_);
            span.fail(error, "resolve_value_at");
            return std::unexpected(std::move(error));
        }
        const auto dependencies = target_dependency_signature_locked(*found->second, policy);
        const auto cache_key = resolution_cache_key(*found->second, point, location, policy, dependencies);
        std::optional<GlobalDfgResolutionResult> cached;
        {
            std::lock_guard cache_lock{resolution_cache_mutex_};
            const auto entry = resolution_cache_.find(cache_key);
            if (entry != resolution_cache_.end())
                cached = entry->second;
        }
        const bool cache_hit = cached.has_value();
        Result<GlobalDfgResolutionResult> result;
        if (cached) {
            result = std::move(*cached);
        } else {
            std::set<std::string> active_calls;
            result = resolve_local_locked(*found->second, point, location, policy, active_calls, 0U);
            if (result)
                cache_resolution(cache_key, *result);
        }
        if (!result) {
            span.fail(result.error(), "resolve_value_at");
            telemetry::log_required(
                telemetry::Severity::warning, "global_dfg", "Global DFG value query could not resolve its reference",
                std::array{telemetry::Field{"recode.global_dfg.function_identity", function_key(function)},
                           telemetry::Field{"recode.global_dfg.graph_version",
                                            static_cast<std::int64_t>(found->second->graph_version)},
                           telemetry::Field{"recode.global_dfg.failure_reason", result.error().message},
                           telemetry::Field{"recode.global_dfg.operation_id",
                                            telemetry::current_operation_id().value()}});
            return std::unexpected(result.error());
        }
        apply_unknown_remainder_policy(*result, policy);
        result->graph_version = found->second->graph_version;
        result->target_snapshot_version = target_snapshot_version_;
        // Report bounded composition shape without emitting storage coordinates or source byte contents.
        std::size_t memory_fragment_count = 0U;
        for (const auto& alternative : result->alternatives)
            memory_fragment_count += alternative.value.memory_components.size();
        span.attribute("recode.global_dfg.memory_fragment_count",
                       static_cast<std::int64_t>(memory_fragment_count));
        span.attribute("recode.global_dfg.memory_composition_applied", memory_fragment_count != 0U);
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(found->second->graph_version));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(target_snapshot_version_));
        span.attribute("recode.global_dfg.query_cache_hit", cache_hit);
        span.attribute("recode.global_dfg.alternative_count",
                       static_cast<std::int64_t>(result->alternatives.size()));
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(result->visited_states));
        span.attribute("recode.global_dfg.summary_cache_hits",
                       static_cast<std::int64_t>(result->summary_cache_hits));
        span.attribute("recode.global_dfg.incomplete_reason", result->incomplete_reason);
        span.attribute("recode.global_dfg.unresolved", result->has_unresolved_remainder);
        span.result(result->has_unresolved_remainder ? "partial" : "ok");
        return result;
    }

    /// Resolves the machine state that reaches one call-site boundary.
    /// @param call_site Stable call boundary being queried.
    /// @param callee_location Storage slice requested at callee entry.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Caller-side reaching alternatives, retaining untouched caller entries symbolically.
    [[nodiscard]] Result<GlobalDfgResolutionResult>
    resolve_call_input(std::string_view call_site, GlobalDfgLocation callee_location,
                       GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.resolve_call_input", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        span.attribute("recode.global_dfg.query.memory_contents", callee_location.memory_contents);
        span.attribute("recode.global_dfg.query.storage_space", callee_location.storage.space.name());
        span.attribute("recode.global_dfg.query.storage_size", static_cast<std::int64_t>(callee_location.storage.size));
        std::shared_lock lock{mutex_};
        const auto call = locate_call_locked(call_site);
        if (!call.boundary) {
            auto error = missing_call_error();
            span.fail(error, "resolve_call_input");
            return std::unexpected(std::move(error));
        }
        if (policy.expected_graph_version && *policy.expected_graph_version != call.graph->graph_version) {
            auto error = stale_revision_error("graph", *policy.expected_graph_version, call.graph->graph_version);
            span.fail(error, "resolve_call_input");
            return std::unexpected(std::move(error));
        }
        if (const auto error = query_overlay_validation_error_locked(policy)) {
            span.fail(*error, "analysis_target_overlay");
            return std::unexpected(*error);
        }
        std::set<std::string> active_calls;
        auto result = resolve_call_input_locked(call, callee_location, policy, active_calls, 0U);
        if (!result) {
            span.fail(result.error(), "resolve_call_input");
            return std::unexpected(result.error());
        }
        if (policy.expected_target_snapshot_version &&
            *policy.expected_target_snapshot_version != target_snapshot_version_) {
            auto error = stale_revision_error("target snapshot", *policy.expected_target_snapshot_version,
                                              target_snapshot_version_);
            span.fail(error, "resolve_call_input");
            return std::unexpected(std::move(error));
        }
        apply_unknown_remainder_policy(*result, policy);
        result->graph_version = call.graph->graph_version;
        result->target_snapshot_version = target_snapshot_version_;
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(result->graph_version));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(result->target_snapshot_version));
        span.attribute("recode.global_dfg.alternative_count",
                       static_cast<std::int64_t>(result->alternatives.size()));
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(result->visited_states));
        span.attribute("recode.global_dfg.summary_cache_hits",
                       static_cast<std::int64_t>(result->summary_cache_hits));
        span.attribute("recode.global_dfg.incomplete_reason", result->incomplete_reason);
        span.attribute("recode.global_dfg.unresolved", result->has_unresolved_remainder);
        const bool convention_filtered =
            result->incomplete_reason == "storage_not_an_argument_for_calling_convention";
        span.attribute("recode.global_dfg.calling_convention.filter_applied", convention_filtered);
        span.result(result->has_unresolved_remainder ? "partial" : "ok");
        if (convention_filtered) {
            telemetry::log(telemetry::Severity::debug, "global_dfg",
                           "Calling convention excluded a requested callee-entry storage from argument binding",
                           std::array{telemetry::Field{"recode.global_dfg.storage_space",
                                                       callee_location.storage.space.name()},
                                      telemetry::Field{"recode.global_dfg.storage_size",
                                                       static_cast<std::int64_t>(callee_location.storage.size)},
                                      telemetry::Field{"recode.global_dfg.result_category",
                                                       result->incomplete_reason}});
        }
        return result;
    }

    /// Resolves the machine state after a call with candidate-specific effects and residual uncertainty.
    /// @param call_site Stable call boundary whose effects are queried.
    /// @param caller_location Storage slice requested after the call.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Preserved, target-summary, call-effect, or unknown alternatives.
    [[nodiscard]] Result<GlobalDfgResolutionResult>
    resolve_call_output(std::string_view call_site, GlobalDfgLocation caller_location,
                        GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.resolve_call_output", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        span.attribute("recode.global_dfg.query.memory_contents", caller_location.memory_contents);
        span.attribute("recode.global_dfg.query.storage_space", caller_location.storage.space.name());
        span.attribute("recode.global_dfg.query.storage_size", static_cast<std::int64_t>(caller_location.storage.size));
        std::shared_lock lock{mutex_};
        const auto call = locate_call_locked(call_site);
        if (!call.boundary) {
            auto error = missing_call_error();
            span.fail(error, "resolve_call_output");
            return std::unexpected(std::move(error));
        }
        if (policy.expected_graph_version && *policy.expected_graph_version != call.graph->graph_version) {
            auto error = stale_revision_error("graph", *policy.expected_graph_version, call.graph->graph_version);
            span.fail(error, "resolve_call_output");
            return std::unexpected(std::move(error));
        }
        if (const auto error = query_overlay_validation_error_locked(policy)) {
            span.fail(*error, "analysis_target_overlay");
            return std::unexpected(*error);
        }
        if (policy.expected_target_snapshot_version &&
            *policy.expected_target_snapshot_version != target_snapshot_version_) {
            auto error = stale_revision_error("target snapshot", *policy.expected_target_snapshot_version,
                                              target_snapshot_version_);
            span.fail(error, "resolve_call_output");
            return std::unexpected(std::move(error));
        }
        std::set<std::string> active_calls;
        auto result = resolve_call_output_locked(call, caller_location, policy, active_calls, 0U);
        apply_unknown_remainder_policy(result, policy);
        result.graph_version = call.graph->graph_version;
        result.target_snapshot_version = target_snapshot_version_;
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(result.graph_version));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(result.target_snapshot_version));
        span.attribute("recode.global_dfg.alternative_count",
                       static_cast<std::int64_t>(result.alternatives.size()));
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(result.visited_states));
        span.attribute("recode.global_dfg.summary_cache_hits",
                       static_cast<std::int64_t>(result.summary_cache_hits));
        span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
        span.attribute("recode.global_dfg.unresolved", result.has_unresolved_remainder);
        const bool convention_filtered = result.incomplete_reason == "storage_is_not_a_return_register";
        span.attribute("recode.global_dfg.calling_convention.filter_applied", convention_filtered);
        span.result(result.has_unresolved_remainder ? "partial" : "ok");
        if (convention_filtered) {
            telemetry::log(telemetry::Severity::debug, "global_dfg",
                           "Calling convention excluded a requested caller register from callee return resolution",
                           std::array{telemetry::Field{"recode.global_dfg.storage_space",
                                                       caller_location.storage.space.name()},
                                      telemetry::Field{"recode.global_dfg.storage_size",
                                                       static_cast<std::int64_t>(caller_location.storage.size)},
                                      telemetry::Field{"recode.global_dfg.result_category",
                                                       result.incomplete_reason}});
        }
        return result;
    }

    /// Queries whether raw local operations consume a function's incoming storage bits.
    /// @param function Function whose local input behavior is summarized.
    /// @param storage Exact storage slice being classified.
    /// @return Conservative local May/Must/Unknown classification independent of call targets.
    [[nodiscard]] Result<GlobalDfgInputSummaryResult>
    local_may_read_input(const FunctionKey& function, StorageLocation storage,
                         std::optional<std::uint64_t> expected_graph_version = {}) const override {
        telemetry::Span span{"global_dfg.query.local_input_summary", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, function);
        std::shared_lock lock{mutex_};
        const auto found = functions_.find(function_key(function));
        if (found == functions_.end()) {
            auto error = missing_function_error();
            span.fail(error, "local_input_summary");
            return std::unexpected(std::move(error));
        }
        if (expected_graph_version && *expected_graph_version != found->second->graph_version) {
            auto error = stale_revision_error("graph", *expected_graph_version, found->second->graph_version);
            span.fail(error, "local_input_summary");
            return std::unexpected(std::move(error));
        }
        GlobalDfgInputSummaryResult result;
        result.state = local_input_state(*found->second, storage);
        result.graph_version = found->second->graph_version;
        result.visited_states = 1U;
        result.exit_policy = GlobalDfgExitPolicy::all_reachable_paths_including_divergence;
        if (result.state == GlobalDfgProofState::unknown)
            result.incomplete_reason = "local_input_summary_unknown";
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(result.graph_version));
        span.attribute("recode.global_dfg.input_proof", proof_name(result.state));
        span.result("ok");
        return result;
    }

    /// Queries local and transit consumers through the current call-target snapshot.
    /// @param function Function whose effective input behavior is summarized.
    /// @param storage Exact storage slice being classified.
    /// @param policy Explicit call-depth and state budgets.
    /// @return May, proven-no, or unknown without creating transit-only local entries.
    [[nodiscard]] Result<GlobalDfgInputSummaryResult>
    effective_may_read_input(const FunctionKey& function, StorageLocation storage,
                             GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.effective_input_summary", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, function);
        std::shared_lock lock{mutex_};
        const auto root = functions_.find(function_key(function));
        if (root == functions_.end()) {
            auto error = missing_function_error();
            span.fail(error, "effective_input_summary");
            return std::unexpected(std::move(error));
        }
        if (policy.expected_graph_version && *policy.expected_graph_version != root->second->graph_version) {
            auto error = stale_revision_error("graph", *policy.expected_graph_version, root->second->graph_version);
            span.fail(error, "effective_input_summary");
            return std::unexpected(std::move(error));
        }
        if (policy.expected_target_snapshot_version &&
            *policy.expected_target_snapshot_version != target_snapshot_version_) {
            auto error = stale_revision_error("target snapshot", *policy.expected_target_snapshot_version,
                                              target_snapshot_version_);
            span.fail(error, "effective_input_summary");
            return std::unexpected(std::move(error));
        }
        if (const auto error = query_overlay_validation_error_locked(policy)) {
            span.fail(*error, "analysis_target_overlay");
            return std::unexpected(*error);
        }
        auto result = effective_input_locked(function, storage, policy);
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(result.graph_version));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(result.target_snapshot_version));
        span.attribute("recode.global_dfg.input_proof", proof_name(result.state));
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(result.visited_states));
        span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
        span.result(result.state == GlobalDfgProofState::unknown ? "partial" : "ok");
        return result;
    }

    /// Returns the local CFG condition for one machine operation.
    /// @param function Function graph containing the operation.
    /// @param operation Stable local operation identity.
    /// @return Local guard kept separate from every caller-specific path condition.
    [[nodiscard]] Result<GlobalDfgGuardResult>
    get_local_guard(const FunctionKey& function, GlobalDfgId operation,
                    std::optional<std::uint64_t> expected_graph_version = {}) const override {
        telemetry::Span span{"global_dfg.query.local_guard", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, function);
        std::shared_lock lock{mutex_};
        const auto found = functions_.find(function_key(function));
        if (found == functions_.end()) {
            auto error = missing_function_error();
            span.fail(error, "local_guard");
            return std::unexpected(std::move(error));
        }
        if (expected_graph_version && *expected_graph_version != found->second->graph_version) {
            auto error = stale_revision_error("graph", *expected_graph_version, found->second->graph_version);
            span.fail(error, "local_guard");
            return std::unexpected(std::move(error));
        }
        const auto guard = found->second->operation_guards.find(operation);
        if (guard == found->second->operation_guards.end()) {
            auto error = missing_operation_error();
            span.fail(error, "local_guard");
            return std::unexpected(std::move(error));
        }
        span.attribute("recode.global_dfg.guard_precision",
                       static_cast<std::int64_t>(guard->second.precision));
        span.attribute("recode.global_dfg.guard.typed_alternative_count",
                       static_cast<std::int64_t>(guard->second.typed_alternatives
                                                     ? guard->second.typed_alternatives->size()
                                                     : 0U));
        span.attribute("recode.global_dfg.guard.typed_alternatives_complete",
                       guard->second.typed_alternatives_complete);
        std::size_t typed_atom_count{};
        if (guard->second.typed_alternatives)
            for (const auto& alternative : *guard->second.typed_alternatives)
                typed_atom_count += alternative.atoms.size();
        span.attribute("recode.global_dfg.guard.typed_atom_count",
                       static_cast<std::int64_t>(typed_atom_count));
        span.result(guard->second.complete ? "ok" : "partial");
        return guard->second;
    }

    /// Traverses local definitions, matched calls, and shared absolute-memory vertices from either local or global roots.
    /// @param origin Local node or shared global-memory range from which dependency origins are requested.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Matched-context nodes with a truncation marker when the query budget is exhausted.
    [[nodiscard]] GlobalDfgSliceResult
    backward_slice(GlobalDfgSliceOrigin origin, GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.backward_slice", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        if (const auto error = query_overlay_validation_error_locked(policy)) {
            GlobalDfgSliceResult result;
            result.incomplete = true;
            result.incomplete_reason = query_overlay_incomplete_reason(*error);
            result.target_snapshot_version = target_snapshot_version_;
            append_frontier(result.frontiers, result.frontiers_truncated,
                            GlobalDfgTraversalFrontier{{}, {}, result.incomplete_reason, "unknown", {},
                                                      GlobalDfgProofState::unknown});
            span.attribute("recode.global_dfg.slice.frontier_count", std::int64_t{1});
            span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
            span.fail(*error, "analysis_target_overlay");
            return result;
        }
        auto result = slice_locked(std::move(origin), policy, false);
        const auto global_memory_edge_count = static_cast<std::size_t>(std::ranges::count(
            result.edges, GlobalDfgEdgeKind::global_memory_content, &GlobalDfgSliceEdge::kind));
        const auto global_memory_node_count = static_cast<std::size_t>(std::ranges::count_if(
            result.nodes, [](const GlobalDfgNodeRef& node) { return node.global_memory_location.has_value(); }));
        span.attribute("recode.global_dfg.slice_node_count", static_cast<std::int64_t>(result.nodes.size()));
        span.attribute("recode.global_dfg.slice_edge_count", static_cast<std::int64_t>(result.edges.size()));
        span.attribute("recode.global_dfg.slice.call_context_count",
                       static_cast<std::int64_t>(result.call_contexts.size()));
        span.attribute("recode.global_dfg.slice.truncated_route_record_count",
                       static_cast<std::int64_t>(truncated_slice_route_record_count(result)));
        span.attribute("recode.global_dfg.slice.frontier_count", static_cast<std::int64_t>(result.frontiers.size()));
        span.attribute("recode.global_dfg.slice.frontiers_truncated", result.frontiers_truncated);
        span.attribute("recode.global_dfg.global_memory_edge_count",
                       static_cast<std::int64_t>(global_memory_edge_count));
        span.attribute("recode.global_dfg.global_memory_node_count",
                       static_cast<std::int64_t>(global_memory_node_count));
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(result.visited_states));
        span.attribute("recode.global_dfg.summary_cache_hits",
                       static_cast<std::int64_t>(result.summary_cache_hits));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(result.target_snapshot_version));
        span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
        span.attribute("recode.global_dfg.incomplete", result.incomplete);
        span.result(result.incomplete ? "partial" : "ok");
        if (global_memory_edge_count != 0U)
            telemetry::log(telemetry::Severity::debug, "global_dfg",
                           "Backward slice traversed cross-function global memory",
                           std::array{telemetry::Field{"recode.global_dfg.global_memory_edge_count",
                                                       static_cast<std::int64_t>(global_memory_edge_count)},
                                      telemetry::Field{"recode.global_dfg.global_memory_node_count",
                                                       static_cast<std::int64_t>(global_memory_node_count)},
                                      telemetry::Field{"recode.global_dfg.incomplete_reason",
                                                       result.incomplete_reason}});
        if (result.incomplete)
            log_slice_frontier("backward", 1U, result);
        return result;
    }

    /// Traverses local SSA uses, known call targets, and shared global-memory vertices to possible consumers.
    /// @param origin Local node or shared global-memory range from which dependent consumers are requested.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Matched-context nodes with a truncation marker when the query budget is exhausted.
    [[nodiscard]] GlobalDfgSliceResult
    forward_slice(GlobalDfgSliceOrigin origin, GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.forward_slice", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::shared_lock lock{mutex_};
        if (const auto error = query_overlay_validation_error_locked(policy)) {
            GlobalDfgSliceResult result;
            result.incomplete = true;
            result.incomplete_reason = query_overlay_incomplete_reason(*error);
            result.target_snapshot_version = target_snapshot_version_;
            append_frontier(result.frontiers, result.frontiers_truncated,
                            GlobalDfgTraversalFrontier{{}, {}, result.incomplete_reason, "unknown", {},
                                                      GlobalDfgProofState::unknown});
            span.attribute("recode.global_dfg.slice.frontier_count", std::int64_t{1});
            span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
            span.fail(*error, "analysis_target_overlay");
            return result;
        }
        auto result = slice_locked(std::move(origin), policy, true);
        const auto global_memory_edge_count = static_cast<std::size_t>(std::ranges::count(
            result.edges, GlobalDfgEdgeKind::global_memory_content, &GlobalDfgSliceEdge::kind));
        const auto global_memory_node_count = static_cast<std::size_t>(std::ranges::count_if(
            result.nodes, [](const GlobalDfgNodeRef& node) { return node.global_memory_location.has_value(); }));
        span.attribute("recode.global_dfg.slice_node_count", static_cast<std::int64_t>(result.nodes.size()));
        span.attribute("recode.global_dfg.slice_edge_count", static_cast<std::int64_t>(result.edges.size()));
        span.attribute("recode.global_dfg.slice.call_context_count",
                       static_cast<std::int64_t>(result.call_contexts.size()));
        span.attribute("recode.global_dfg.slice.truncated_route_record_count",
                       static_cast<std::int64_t>(truncated_slice_route_record_count(result)));
        span.attribute("recode.global_dfg.slice.frontier_count", static_cast<std::int64_t>(result.frontiers.size()));
        span.attribute("recode.global_dfg.slice.frontiers_truncated", result.frontiers_truncated);
        span.attribute("recode.global_dfg.global_memory_edge_count",
                       static_cast<std::int64_t>(global_memory_edge_count));
        span.attribute("recode.global_dfg.global_memory_node_count",
                       static_cast<std::int64_t>(global_memory_node_count));
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(result.visited_states));
        span.attribute("recode.global_dfg.summary_cache_hits",
                       static_cast<std::int64_t>(result.summary_cache_hits));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(result.target_snapshot_version));
        span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
        span.attribute("recode.global_dfg.incomplete", result.incomplete);
        span.result(result.incomplete ? "partial" : "ok");
        if (global_memory_edge_count != 0U)
            telemetry::log(telemetry::Severity::debug, "global_dfg",
                           "Forward slice traversed cross-function global memory",
                           std::array{telemetry::Field{"recode.global_dfg.global_memory_edge_count",
                                                       static_cast<std::int64_t>(global_memory_edge_count)},
                                      telemetry::Field{"recode.global_dfg.global_memory_node_count",
                                                       static_cast<std::int64_t>(global_memory_node_count)},
                                      telemetry::Field{"recode.global_dfg.incomplete_reason",
                                                       result.incomplete_reason}});
        if (result.incomplete)
            log_slice_frontier("forward", 1U, result);
        return result;
    }

    /// Runs one shared backward worklist for all supplied roots so common dependency cones are not rescanned.
    /// @param origins Local or global-memory roots included in the union query.
    /// @param policy Shared state/call budgets and optional graph/target revision preconditions.
    /// @return Matched-context union with one visited-state count and an explicit incomplete reason.
    [[nodiscard]] GlobalDfgSliceResult backward_slice_many(
        std::span<const GlobalDfgSliceOrigin> origins, GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.backward_slice_many", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        span.attribute("recode.global_dfg.slice.origin_count", static_cast<std::int64_t>(origins.size()));
        std::shared_lock lock{mutex_};
        if (const auto error = query_overlay_validation_error_locked(policy)) {
            GlobalDfgSliceResult result;
            result.incomplete = true;
            result.incomplete_reason = query_overlay_incomplete_reason(*error);
            result.target_snapshot_version = target_snapshot_version_;
            append_frontier(result.frontiers, result.frontiers_truncated,
                            GlobalDfgTraversalFrontier{{}, {}, result.incomplete_reason, "unknown", {},
                                                      GlobalDfgProofState::unknown});
            span.attribute("recode.global_dfg.slice.frontier_count", std::int64_t{1});
            span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
            span.fail(*error, "analysis_target_overlay");
            return result;
        }
        auto result = slice_locked(origins, policy, false);
        span.attribute("recode.global_dfg.slice.node_count", static_cast<std::int64_t>(result.nodes.size()));
        span.attribute("recode.global_dfg.slice.edge_count", static_cast<std::int64_t>(result.edges.size()));
        span.attribute("recode.global_dfg.slice.call_context_count",
                       static_cast<std::int64_t>(result.call_contexts.size()));
        span.attribute("recode.global_dfg.slice.truncated_route_record_count",
                       static_cast<std::int64_t>(truncated_slice_route_record_count(result)));
        span.attribute("recode.global_dfg.slice.frontier_count", static_cast<std::int64_t>(result.frontiers.size()));
        span.attribute("recode.global_dfg.slice.frontiers_truncated", result.frontiers_truncated);
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(result.visited_states));
        span.attribute("recode.global_dfg.summary_cache_hits",
                       static_cast<std::int64_t>(result.summary_cache_hits));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(result.target_snapshot_version));
        span.attribute("recode.global_dfg.incomplete", result.incomplete);
        span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
        span.result(result.incomplete ? "partial" : "ok");
        if (result.incomplete)
            log_slice_frontier("backward", origins.size(), result);
        return result;
    }

    /// Runs one shared forward worklist for all supplied roots so common consumer cones are not rescanned.
    /// @param origins Local or global-memory roots included in the union query.
    /// @param policy Shared state/call budgets and optional graph/target revision preconditions.
    /// @return Matched-context union with one visited-state count and an explicit incomplete reason.
    [[nodiscard]] GlobalDfgSliceResult forward_slice_many(
        std::span<const GlobalDfgSliceOrigin> origins, GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.forward_slice_many", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        span.attribute("recode.global_dfg.slice.origin_count", static_cast<std::int64_t>(origins.size()));
        std::shared_lock lock{mutex_};
        if (const auto error = query_overlay_validation_error_locked(policy)) {
            GlobalDfgSliceResult result;
            result.incomplete = true;
            result.incomplete_reason = query_overlay_incomplete_reason(*error);
            result.target_snapshot_version = target_snapshot_version_;
            append_frontier(result.frontiers, result.frontiers_truncated,
                            GlobalDfgTraversalFrontier{{}, {}, result.incomplete_reason, "unknown", {},
                                                      GlobalDfgProofState::unknown});
            span.attribute("recode.global_dfg.slice.frontier_count", std::int64_t{1});
            span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
            span.fail(*error, "analysis_target_overlay");
            return result;
        }
        auto result = slice_locked(origins, policy, true);
        span.attribute("recode.global_dfg.slice.node_count", static_cast<std::int64_t>(result.nodes.size()));
        span.attribute("recode.global_dfg.slice.edge_count", static_cast<std::int64_t>(result.edges.size()));
        span.attribute("recode.global_dfg.slice.call_context_count",
                       static_cast<std::int64_t>(result.call_contexts.size()));
        span.attribute("recode.global_dfg.slice.truncated_route_record_count",
                       static_cast<std::int64_t>(truncated_slice_route_record_count(result)));
        span.attribute("recode.global_dfg.slice.frontier_count", static_cast<std::int64_t>(result.frontiers.size()));
        span.attribute("recode.global_dfg.slice.frontiers_truncated", result.frontiers_truncated);
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(result.visited_states));
        span.attribute("recode.global_dfg.summary_cache_hits",
                       static_cast<std::int64_t>(result.summary_cache_hits));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(result.target_snapshot_version));
        span.attribute("recode.global_dfg.incomplete", result.incomplete);
        span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
        span.result(result.incomplete ? "partial" : "ok");
        if (result.incomplete)
            log_slice_frontier("forward", origins.size(), result);
        return result;
    }

    /// Starts or resumes a bounded slice worklist and emits only records discovered by this page.
    /// @param request Exactly one root or service-local cursor, a fixed direction, policy, and page work budget.
    /// @return One page with cumulative completeness metadata and a continuation while exact work remains.
    /// @errors Returns invalid_argument for malformed page limits, resource_unavailable for an evicted session, and
    ///         conflict for a foreign, replayed, direction-mismatched, or stale-snapshot cursor.
    [[nodiscard]] Result<GlobalDfgSlicePage> slice_page(
        const GlobalDfgSlicePageRequest& request) const override {
        telemetry::Span span{"global_dfg.query.slice_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        span.attribute("recode.global_dfg.slice.page.continuation", request.cursor.has_value());
        span.attribute("recode.global_dfg.slice.page.forward", request.forward);
        span.attribute("recode.global_dfg.slice.page.work_limit", static_cast<std::int64_t>(request.work_items));
        if (request.work_items == 0U || request.work_items > global_dfg_max_slice_page_work_items ||
            request.origin.has_value() == request.cursor.has_value()) {
            auto error = Error::make(
                DiagnosticCode::invalid_argument, "Global DFG slice page request is malformed",
                "Set a work limit within the documented range and provide exactly one origin or cursor.");
            span.fail(error, "invalid_page_request");
            return std::unexpected(std::move(error));
        }

        Result<GlobalDfgSlicePage> page = request.cursor
            ? continue_slice_page(*request.cursor, request.forward, request.work_items)
            : begin_slice_page(*request.origin, request.policy, request.forward, request.work_items);
        if (!page) {
            span.fail(page.error(), "cursor_or_query");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg", "slice_page", page.error());
            return std::unexpected(page.error());
        }

        span.attribute("recode.global_dfg.slice.page.node_count",
                       static_cast<std::int64_t>(page->result.nodes.size()));
        span.attribute("recode.global_dfg.slice.page.edge_count",
                       static_cast<std::int64_t>(page->result.edges.size()));
        span.attribute("recode.global_dfg.slice.page.frontier_count",
                       static_cast<std::int64_t>(page->result.frontiers.size()));
        span.attribute("recode.global_dfg.slice.page.call_context_delta",
                       static_cast<std::int64_t>(page->result.call_contexts.size()));
        span.attribute("recode.global_dfg.slice.page.work_items_processed",
                       static_cast<std::int64_t>(page->work_items_processed));
        span.attribute("recode.global_dfg.slice.page.pending_states", page->has_more);
        span.attribute("recode.global_dfg.slice.page.has_next", page->next_cursor.has_value());
        span.attribute("recode.global_dfg.slice.page.visited_states",
                       static_cast<std::int64_t>(page->result.visited_states));
        span.attribute("recode.global_dfg.slice.page.summary_cache_hits",
                       static_cast<std::int64_t>(page->result.summary_cache_hits));
        span.attribute("recode.global_dfg.slice.page.target_snapshot_version",
                       static_cast<std::int64_t>(page->result.target_snapshot_version));
        span.attribute("recode.global_dfg.slice.page.incomplete", page->result.incomplete);
        span.attribute("recode.global_dfg.slice.page.incomplete_reason", page->result.incomplete_reason);
        span.attribute("recode.global_dfg.slice.page.continuation_unavailable_reason",
                       page->continuation_unavailable_reason);
        span.result(page->result.incomplete ? "partial" : "ok");
        if (!page->continuation_unavailable_reason.empty())
            telemetry::log(telemetry::Severity::warning, "global_dfg",
                           "Slice traversal stopped because its exact continuation could not be retained",
                           std::array{telemetry::Field{"recode.global_dfg.slice.page.reason",
                                                       page->continuation_unavailable_reason},
                                      telemetry::Field{"recode.global_dfg.slice.page.pending_states",
                                                       static_cast<std::int64_t>(page->has_more)},
                                      telemetry::Field{"recode.global_dfg.slice.page.work_items_processed",
                                                       static_cast<std::int64_t>(page->work_items_processed)}});
        return page;
    }

    /// Drops one retained slice worklist before the client has consumed its final page.
    /// @param cursor Any cursor issued by this service instance for the session to release.
    /// @return Success when the retained session is removed or was already expired.
    /// @errors Returns conflict when the cursor belongs to another service instance.
    [[nodiscard]] Result<void> release_slice_cursor(const GlobalDfgSliceCursor& cursor) const override {
        telemetry::Span span{"global_dfg.query.release_slice_cursor", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        if (cursor.service_instance != cursor_service_identity_) {
            auto error = Error::make(DiagnosticCode::conflict,
                                     "Global DFG slice cursor belongs to another service instance",
                                     "Release the cursor through the service that created it.");
            span.fail(error, "cursor_service_mismatch");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg",
                                      "release_slice_cursor", error);
            return std::unexpected(std::move(error));
        }
        std::lock_guard lock{slice_cursor_mutex_};
        const auto found = slice_cursor_sessions_.find(cursor.session_identity);
        if (found != slice_cursor_sessions_.end()) {
            slice_cursor_bytes_ -= found->second.estimated_bytes;
            slice_cursor_sessions_.erase(found);
            span.attribute("recode.global_dfg.slice.cursor.released", true);
        } else {
            span.attribute("recode.global_dfg.slice.cursor.released", false);
            span.attribute("recode.global_dfg.slice.cursor.already_expired", true);
        }
        span.result("ok");
        return {};
    }

    /// Traverses source ranges backward through local P-code semantics and matched interprocedural slice edges.
    /// @param origin Function-owned SSA value and selected value-bit ranges.
    /// @param policy State limits and optional address, selector, or control dependencies.
    /// @return Data-only transitions with operation witnesses and explicit mapping precision.
    /// @errors Missing, stale, or out-of-width values return an incomplete result with a stable reason.
    [[nodiscard]] GlobalDfgValueFlowResult backward_value_flow(
        GlobalDfgValueFlowOrigin origin, GlobalDfgValueFlowPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.backward_value_flow", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, origin.function);
        span.attribute("recode.global_dfg.value_flow.range_count",
                       static_cast<std::int64_t>(origin.ranges.size()));
        std::shared_lock lock{mutex_};
        if (const auto error = query_overlay_validation_error_locked(policy.query)) {
            GlobalDfgValueFlowResult result;
            result.incomplete = true;
            result.incomplete_reason = query_overlay_incomplete_reason(*error);
            result.target_snapshot_version = target_snapshot_version_;
            append_frontier(result.frontiers, result.frontiers_truncated,
                            GlobalDfgTraversalFrontier{{}, origin.ranges, result.incomplete_reason, "unknown", {},
                                                      GlobalDfgProofState::unknown});
            annotate_value_flow_result(span, result);
            span.fail(*error, "analysis_target_overlay");
            log_value_flow_frontier("backward", result);
            return result;
        }
        auto result = value_flow_locked(std::move(origin), policy, false);
        annotate_value_flow_result(span, result);
        if (result.incomplete)
            log_value_flow_frontier("backward", result);
        return result;
    }

    /// Traverses selected source ranges forward through local P-code semantics and matched interprocedural edges.
    /// @param origin Function-owned SSA value and selected value-bit ranges.
    /// @param policy State limits and optional address, selector, or control dependencies.
    /// @return Data-only transitions with operation witnesses and explicit mapping precision.
    /// @errors Missing, stale, or out-of-width values return an incomplete result with a stable reason.
    [[nodiscard]] GlobalDfgValueFlowResult forward_value_flow(
        GlobalDfgValueFlowOrigin origin, GlobalDfgValueFlowPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.forward_value_flow", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, origin.function);
        span.attribute("recode.global_dfg.value_flow.range_count",
                       static_cast<std::int64_t>(origin.ranges.size()));
        std::shared_lock lock{mutex_};
        if (const auto error = query_overlay_validation_error_locked(policy.query)) {
            GlobalDfgValueFlowResult result;
            result.incomplete = true;
            result.incomplete_reason = query_overlay_incomplete_reason(*error);
            result.target_snapshot_version = target_snapshot_version_;
            append_frontier(result.frontiers, result.frontiers_truncated,
                            GlobalDfgTraversalFrontier{{}, origin.ranges, result.incomplete_reason, "unknown", {},
                                                      GlobalDfgProofState::unknown});
            annotate_value_flow_result(span, result);
            span.fail(*error, "analysis_target_overlay");
            log_value_flow_frontier("forward", result);
            return result;
        }
        auto result = value_flow_locked(std::move(origin), policy, true);
        annotate_value_flow_result(span, result);
        if (result.incomplete)
            log_value_flow_frontier("forward", result);
        return result;
    }

    /// Returns one bounded page while retaining the exact contextual transition records between requests.
    /// @param request Initial value-flow origin or a cursor from the preceding page.
    /// @return Page with canonical ranges, guards, witnesses, confidence, and call-site routes intact.
    /// @errors Invalid page shape returns invalid_argument; evicted cursors return resource_unavailable; cursors from
    ///         another service or with altered context return conflict.
    [[nodiscard]] Result<GlobalDfgValueFlowPage> value_flow_page(
        const GlobalDfgValueFlowPageRequest& request) const override {
        telemetry::Span span{"global_dfg.query.value_flow_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        span.attribute("recode.global_dfg.value_flow.page.direction", request.forward ? "forward" : "backward");
        span.attribute("recode.global_dfg.value_flow.page.limit", static_cast<std::int64_t>(request.limit));
        span.attribute("recode.global_dfg.value_flow.page.work_items", static_cast<std::int64_t>(request.work_items));
        span.attribute("recode.global_dfg.value_flow.page.continuation", request.cursor.has_value());
        if (request.limit == 0U || request.limit > global_dfg_max_value_flow_page_size ||
            request.work_items == 0U || request.work_items > global_dfg_max_value_flow_page_work_items ||
            request.origin.has_value() == request.cursor.has_value()) {
            auto error = Error::make(DiagnosticCode::invalid_argument,
                                     "Global DFG value-flow page request is malformed",
                                     "Set output and work limits within their documented ranges and provide exactly one origin or cursor.");
            span.fail(error, "invalid_page_request");
            return std::unexpected(std::move(error));
        }

        if (request.cursor) {
            const auto& cursor = *request.cursor;
            if (cursor.service_instance != cursor_service_identity_) {
                auto error = Error::make(DiagnosticCode::conflict,
                                         "Global DFG value-flow cursor belongs to another service instance",
                                         "Restart the traversal against the service that created the cursor.");
                span.fail(error, "cursor_service_mismatch");
                telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg",
                                          "value_flow_page_cursor", error);
                return std::unexpected(std::move(error));
            }
            if (cursor.forward != request.forward) {
                auto error = Error::make(DiagnosticCode::conflict,
                                         "Global DFG value-flow cursor direction was changed",
                                         "Continue with the same traversal direction used for the first page.");
                span.fail(error, "cursor_direction_mismatch");
                telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg",
                                          "value_flow_page_cursor", error);
                return std::unexpected(std::move(error));
            }
            auto page = continue_value_flow_page(cursor, request.limit, request.work_items);
            if (!page) {
                span.fail(page.error(), "cursor_lookup");
                telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg",
                                          "value_flow_page_cursor", page.error());
                return std::unexpected(page.error());
            }
            annotate_value_flow_page(span, *page);
            return page;
        }

        const auto& origin = *request.origin;
        annotate_query_identity(span, origin.function);
        std::shared_lock graph_lock{mutex_};
        ValueFlowTraversalCheckpoint checkpoint;
        checkpoint.origin = origin;
        checkpoint.policy = request.policy;
        checkpoint.forward = request.forward;
        if (const auto error = query_overlay_validation_error_locked(request.policy.query)) {
            checkpoint.result.incomplete = true;
            checkpoint.result.incomplete_reason = query_overlay_incomplete_reason(*error);
            checkpoint.result.target_snapshot_version = target_snapshot_version_;
            append_frontier(checkpoint.result.frontiers, checkpoint.result.frontiers_truncated,
                            GlobalDfgTraversalFrontier{{}, origin.ranges, checkpoint.result.incomplete_reason,
                                                      "unknown", {}, GlobalDfgProofState::unknown});
            span.fail(*error, "analysis_target_overlay");
        } else {
            static_cast<void>(value_flow_locked(origin, request.policy, request.forward,
                                                &checkpoint, request.work_items));
        }
        auto page = begin_value_flow_page(std::move(checkpoint), request.limit);
        annotate_value_flow_page(span, page);
        if (!page.continuation_unavailable_reason.empty()) {
            span.attribute("recode.global_dfg.value_flow.page.continuation_unavailable_reason",
                           page.continuation_unavailable_reason);
            telemetry::log(telemetry::Severity::warning, "global_dfg",
                           "Value-flow result exceeded the bounded page-cursor cache",
                           std::array{telemetry::Field{"recode.global_dfg.value_flow.direction",
                                                       std::string{request.forward ? "forward" : "backward"}},
                                      telemetry::Field{"recode.global_dfg.value_flow.page.total_transitions",
                                                       static_cast<std::int64_t>(page.total_transition_count)},
                                      telemetry::Field{"recode.global_dfg.value_flow.page.reason",
                                                       page.continuation_unavailable_reason}});
        }
        return page;
    }

    /// Releases retained page-result memory when a client stops before consuming the final page.
    /// @param cursor Any page cursor issued for the session by this service instance.
    /// @return Success when the session is absent or has been removed from the bounded cache.
    /// @errors Returns conflict for a cursor from a different service instance.
    [[nodiscard]] Result<void> release_value_flow_cursor(
        const GlobalDfgValueFlowCursor& cursor) const override {
        telemetry::Span span{"global_dfg.query.release_value_flow_cursor", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        if (cursor.service_instance != cursor_service_identity_) {
            auto error = Error::make(DiagnosticCode::conflict,
                                     "Global DFG value-flow cursor belongs to another service instance",
                                     "Release the cursor through the service that created it.");
            span.fail(error, "cursor_service_mismatch");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg",
                                      "release_value_flow_cursor", error);
            return std::unexpected(std::move(error));
        }
        std::lock_guard lock{value_flow_cursor_mutex_};
        const auto found = value_flow_cursor_sessions_.find(cursor.session_identity);
        if (found != value_flow_cursor_sessions_.end()) {
            value_flow_cursor_bytes_ -= found->second.estimated_bytes;
            value_flow_cursor_sessions_.erase(found);
            span.attribute("recode.global_dfg.value_flow.cursor.released", true);
        } else {
            span.attribute("recode.global_dfg.value_flow.cursor.released", false);
            span.attribute("recode.global_dfg.value_flow.cursor.already_expired", true);
        }
        span.result("ok");
        return {};
    }

    /// Finds reverse-indexed caller contexts while retaining the callee's local guard.
    /// @param function Function containing the queried access.
    /// @param memory_access Stable local memory access identity.
    /// @param policy Context count and call traversal budgets.
    /// @return Context-specific caller predicates and conservative object-binding status.
    [[nodiscard]] Result<GlobalDfgContextSearchResult>
    find_contexts_of_access(const FunctionKey& function, GlobalDfgId memory_access,
                            GlobalDfgContextSearchPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.contextual_access", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, function);
        std::shared_lock lock{mutex_};
        const auto found = functions_.find(function_key(function));
        if (found == functions_.end()) {
            auto error = missing_function_error();
            span.fail(error, "contextual_access");
            return std::unexpected(std::move(error));
        }
        if (policy.query.expected_graph_version &&
            *policy.query.expected_graph_version != found->second->graph_version) {
            auto error = stale_revision_error("graph", *policy.query.expected_graph_version,
                                              found->second->graph_version);
            span.fail(error, "contextual_access");
            return std::unexpected(std::move(error));
        }
        if (policy.query.expected_target_snapshot_version &&
            *policy.query.expected_target_snapshot_version != target_snapshot_version_) {
            auto error = stale_revision_error("target snapshot", *policy.query.expected_target_snapshot_version,
                                              target_snapshot_version_);
            span.fail(error, "contextual_access");
            return std::unexpected(std::move(error));
        }
        if (const auto error = query_overlay_validation_error_locked(policy.query)) {
            span.fail(*error, "analysis_target_overlay");
            return std::unexpected(*error);
        }
        const auto access = std::ranges::find(found->second->memory_accesses, memory_access,
                                              &GlobalDfgMemoryAccess::id);
        if (access == found->second->memory_accesses.end()) {
            auto error = missing_access_error();
            span.fail(error, "contextual_access");
            return std::unexpected(std::move(error));
        }
        if (policy.root_call_site) {
            // Validate the selected first hop before traversing so a misspelled or unrelated callsite cannot turn a
            // specific-invocation query into an apparently complete empty context set.
            const auto selected = locate_call_locked(*policy.root_call_site);
            if (!selected.boundary || !selected.graph) {
                auto error = missing_call_error();
                span.fail(error, "root_callsite_lookup");
                telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg",
                                          "context_root_callsite_missing", error);
                return std::unexpected(std::move(error));
            }
            const auto [selected_targets, selected_residual, selected_revision] =
                target_keys_locked(*policy.root_call_site, *selected.boundary, &policy.query);
            static_cast<void>(selected_residual);
            static_cast<void>(selected_revision);
            if (std::ranges::find(selected_targets, function_key(function)) == selected_targets.end()) {
                auto error = Error::make(DiagnosticCode::invalid_argument,
                                         "The selected context call site does not target the observed function",
                                         "Select a current call site whose target set contains this access's function.");
                span.fail(error, "root_callsite_target_mismatch");
                telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg",
                                          "context_root_callsite_target_mismatch", error);
                return std::unexpected(std::move(error));
            }
            span.attribute("recode.global_dfg.context.root_callsite_selected", true);
        } else {
            span.attribute("recode.global_dfg.context.root_callsite_selected", false);
        }
        const auto local_guard = found->second->operation_guards.find(access->operation);
        GlobalDfgContextSearchResult result;
        result.target_snapshot_version = target_snapshot_version_;
        /// Carries the mapped object and predicate evidence through each caller edge without changing local guards.
        struct PendingContextState final {
            /// Function whose callers are explored at this worklist step.
            std::string function_key;
            /// Ordered call sites from the original access outward through already visited callers.
            std::vector<GlobalDfgCallSiteId> call_chain;
            /// Caller predicates accumulated along the current context path.
            std::string accumulated_guard{"true"};
            /// Storage slice in function_key that carries the original queried object, when known.
            std::optional<StorageLocation> object_storage;
            /// True when every guard edge in the accumulated path is modeled.
            bool guard_complete{true};
            /// True when some caller in the path checks a tag on the same mapped object.
            bool object_binding_proven{};
            /// True when some target, alias, guard, or object mapping remains unresolved.
            bool binding_unresolved{};
            /// Compatibility already established between the original local guard and inner callers.
            GlobalDfgContextCompatibility compatibility{GlobalDfgContextCompatibility::unknown};
        };
        std::vector<PendingContextState> pending{{function_key(function), {}, "true", access->normalized_base,
                                                  true, false, false,
                                                  GlobalDfgContextCompatibility::unknown}};
        std::set<std::string> visited;
        const auto mark_incomplete = [&](std::string reason) {
            result.incomplete = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = std::move(reason);
        };
        /// Determines whether one caller call block is reached by the installed function's known local CFG.
        /// @param graph Immutable caller graph whose synthetic entry edges and exact CFG edges are traversed.
        /// @param target_block Call block whose reachability controls whether its caller support is live.
        /// @return True or false when CFG edges establish the answer; no value when unresolved control flow can hide a path.
        const auto caller_block_reachability = [](const GlobalDfgLocalGraph& graph,
                                                  const GlobalDfgId target_block) -> std::optional<bool> {
            std::vector<GlobalDfgId> pending;
            std::unordered_set<GlobalDfgId> reached;
            for (const auto& edge : graph.cfg_edges) {
                if (edge.source != 0U)
                    continue;
                if (edge.destination)
                    pending.push_back(*edge.destination);
            }
            while (!pending.empty()) {
                const auto block = pending.back();
                pending.pop_back();
                if (!reached.insert(block).second)
                    continue;
                if (block == target_block)
                    return true;
                for (const auto& edge : graph.cfg_edges)
                    if (edge.source == block && edge.destination)
                        pending.push_back(*edge.destination);
            }
            if (graph.cfg_incomplete || graph.has_unmodeled_control_flow)
                return std::nullopt;
            return false;
        };
        /// Combines context predicates with a fixed rendering limit to prevent recursive formula growth.
        /// @param existing Guard facts accumulated from closer callers.
        /// @param added Guard fact from the newly discovered caller.
        /// @return Bounded conjunction or an explicit unknown when the rendering budget is exceeded.
        const auto combine_context_guards = [](std::string_view existing, std::string_view added) {
            if (existing.starts_with("unknown"))
                return std::string{existing};
            if (added.starts_with("unknown"))
                return std::string{added};
            return conjoin_guard_expressions(
                std::string{existing} + " && " + std::string{added});
        };
        /// Merges compatibility facts from each matched object-binding edge in a nested caller chain.
        /// @param previous Compatibility established by inner caller contexts.
        /// @param current Compatibility established by this caller edge.
        /// @return Definite contradiction if either level conflicts, compatible if both support the path, otherwise
        ///         unknown when neither establishes a same-field tag comparison.
        const auto merge_compatibility = [](GlobalDfgContextCompatibility previous,
                                            GlobalDfgContextCompatibility current) {
            if (previous == GlobalDfgContextCompatibility::incompatible ||
                current == GlobalDfgContextCompatibility::incompatible)
                return GlobalDfgContextCompatibility::incompatible;
            if (previous == GlobalDfgContextCompatibility::compatible &&
                current == GlobalDfgContextCompatibility::compatible)
                return GlobalDfgContextCompatibility::compatible;
            return GlobalDfgContextCompatibility::unknown;
        };
        while (!pending.empty()) {
            if (result.visited_states >= policy.query.maximum_visited_states) {
                mark_incomplete("context_visited_state_budget");
                break;
            }
            auto current = std::move(pending.back());
            pending.pop_back();
            ++result.visited_states;
            if (current.call_chain.size() >= policy.query.maximum_call_depth) {
                if (incoming_calls_.contains(current.function_key))
                    mark_incomplete("context_call_depth_budget");
                continue;
            }
            const auto incoming = incoming_calls_.find(current.function_key);
            if (incoming == incoming_calls_.end())
                continue;
            for (const auto& site : incoming->second) {
                // A specific invocation filters only the first edge leaving the observed function; once that caller
                // is selected, its own ancestors remain available as provenance for the same invocation.
                if (current.call_chain.empty() && policy.root_call_site && site != *policy.root_call_site)
                    continue;
                if (result.visited_states >= policy.query.maximum_visited_states) {
                    mark_incomplete("context_visited_state_budget");
                    break;
                }
                ++result.visited_states;
                const auto owner = locate_call_locked(site);
                if (!owner.boundary) {
                    mark_incomplete("context_callsite_disappeared");
                    continue;
                }
                const auto [candidate_targets, residual_target, target_revision] =
                    target_keys_locked(site, *owner.boundary, &policy.query);
                static_cast<void>(target_revision);
                if (residual_target)
                    mark_incomplete("context_residual_target");
                if (std::ranges::find(candidate_targets, current.function_key) == candidate_targets.end())
                    continue;
                const auto call_block_reachable = caller_block_reachability(*owner.graph, owner.boundary->block);
                if (call_block_reachable == std::optional<bool>{false})
                    continue;
                const bool call_reachability_unknown = !call_block_reachable.has_value();
                if (call_reachability_unknown)
                    mark_incomplete("caller_callsite_reachability_unknown");
                if (std::ranges::find(current.call_chain, site) != current.call_chain.end()) {
                    // Repeating a call site would produce infinitely many unrolled context chains; report the
                    // widening so callers cannot mistake the retained finite prefix for an exhaustive result.
                    ++result.cycle_edges_widened;
                    mark_incomplete("context_cycle_widened");
                    continue;
                }
                auto context_chain = current.call_chain;
                context_chain.push_back(site);
                const auto guard = owner.graph->operation_guards.find(owner.boundary->operation);
                const auto edge_guard = guard == owner.graph->operation_guards.end()
                                            ? std::string{"unknown"}
                                            : guard->second.expression;
                const auto caller_guard_result = guard == owner.graph->operation_guards.end()
                                                     ? GlobalDfgGuardResult{}
                                                     : guard->second;
                const auto caller_guard = combine_context_guards(current.accumulated_guard, edge_guard);
                const bool edge_guard_complete = guard != owner.graph->operation_guards.end() &&
                                                 guard->second.complete &&
                                                 guard->second.typed_alternatives_complete &&
                                                 !call_reachability_unknown &&
                                                 !edge_guard.starts_with("unknown") &&
                                                 !caller_guard.starts_with("unknown");
                const bool caller_route_coverage_available = guard != owner.graph->operation_guards.end() &&
                                                             guard->second.complete &&
                                                             !call_reachability_unknown &&
                                                             !residual_target &&
                                                             !edge_guard.starts_with("unknown");
                const bool binding_unresolved = current.binding_unresolved || residual_target ||
                                                call_reachability_unknown ||
                                                guard == owner.graph->operation_guards.end() ||
                                                !edge_guard_complete;
                std::vector<std::optional<StorageLocation>> mapped_bases;
                bool object_mapping_incomplete = false;
                if (current.object_storage) {
                    std::set<std::string> active_calls;
                    auto nested_policy = policy.query;
                    nested_policy.maximum_visited_states = policy.query.maximum_visited_states - result.visited_states;
                    const auto mapped_base = resolve_call_input_locked(
                        owner, GlobalDfgLocation{*current.object_storage, false, {}}, nested_policy, active_calls,
                        context_chain.size());
                    if (!mapped_base) {
                        object_mapping_incomplete = true;
                        mark_incomplete("context_object_binding_failed");
                        mapped_bases.push_back(std::nullopt);
                    } else {
                        const auto remaining_states = policy.query.maximum_visited_states -
                            std::min(result.visited_states, policy.query.maximum_visited_states);
                        if (mapped_base->visited_states > remaining_states) {
                            result.visited_states = policy.query.maximum_visited_states;
                            object_mapping_incomplete = true;
                            mark_incomplete("context_visited_state_budget");
                        } else {
                            result.visited_states += mapped_base->visited_states;
                        }
                        object_mapping_incomplete = object_mapping_incomplete ||
                                                    mapped_base->has_unresolved_remainder;
                        if (mapped_base->has_unresolved_remainder)
                            mark_incomplete(mapped_base->incomplete_reason.empty()
                                                ? "context_object_binding_incomplete"
                                                : mapped_base->incomplete_reason);
                        for (const auto& alternative : mapped_base->alternatives) {
                            if (!alternative.value.storage) {
                                mapped_bases.push_back(std::nullopt);
                                continue;
                            }
                            mapped_bases.push_back(*alternative.value.storage);
                        }
                        if (mapped_bases.empty())
                            mapped_bases.push_back(std::nullopt);
                    }
                } else {
                    mapped_bases.push_back(std::nullopt);
                }

                std::set<std::string> unique_mapped_bases;
                bool saw_missing_mapped_base = false;
                for (const auto& mapped_base : mapped_bases) {
                    if (!mapped_base) {
                        if (saw_missing_mapped_base)
                            continue;
                        saw_missing_mapped_base = true;
                    }
                    if (mapped_base && !unique_mapped_bases.insert(storage_key(*mapped_base)).second)
                        continue;
                    std::string state_key = current.function_key + "/" + site + "/" + caller_guard + "/" +
                                            (mapped_base ? storage_key(*mapped_base) : "no-object");
                    if (!visited.insert(state_key).second)
                        continue;
                    bool edge_object_tag_proven = false;
                    bool edge_binding_unresolved = binding_unresolved || object_mapping_incomplete || !mapped_base;
                    if (mapped_base && edge_guard_complete) {
                        for (const auto& candidate_access : owner.graph->memory_accesses) {
                            if (candidate_access.is_write || candidate_access.normalized_base != mapped_base ||
                                !candidate_access.content_value)
                                continue;
                            const auto loaded_value = find_value(*owner.graph, *candidate_access.content_value);
                            if (loaded_value == owner.graph->values.end() ||
                                !guard_references_value(caller_guard_result, loaded_value->id))
                                continue;
                            edge_object_tag_proven = true;
                            edge_binding_unresolved = edge_binding_unresolved ||
                                memory_observation_may_be_stale(*owner.graph, candidate_access,
                                                                owner.boundary->operation);
                        }
                    }
                    const bool object_binding_proven = current.object_binding_proven || edge_object_tag_proven;
                    const auto local_guard_result = local_guard == found->second->operation_guards.end()
                                                        ? GlobalDfgGuardResult{}
                                                        : local_guard->second;
                    auto edge_compatibility = GlobalDfgContextCompatibility::unknown;
                    if (access->normalized_base && mapped_base)
                        edge_compatibility = compare_context_guards(
                            *found->second, *access->normalized_base, local_guard_result, *owner.graph,
                            *mapped_base, caller_guard_result, caller_route_coverage_available);
                    // The root query has no prior call frame, so its first proven edge becomes the accumulated
                    // state; later frames combine with it and cannot erase an earlier Unknown result.
                    const auto compatibility = current.call_chain.empty()
                                                   ? edge_compatibility
                                                   : merge_compatibility(current.compatibility, edge_compatibility);
                    if (compatibility == GlobalDfgContextCompatibility::incompatible) {
                        ++result.filtered_incompatible_contexts;
                        continue;
                    }
                    if (result.contexts.size() >= policy.maximum_contexts) {
                        mark_incomplete("context_count_budget");
                        break;
                    }
                    GlobalDfgContextualAccess context;
                    context.function = function;
                    context.memory_access = memory_access;
                    context.call_chain = context_chain;
                    context.caller_guard = caller_guard;
                    context.local_guard = local_guard_result;
                    context.compatibility = compatibility;
                    context.object_binding_proven = object_binding_proven;
                    context.unresolved_context = edge_binding_unresolved;
                    context.graph_version = found->second->graph_version;
                    context.target_snapshot_version = target_snapshot_version_;
                    result.contexts.push_back(std::move(context));
                    pending.push_back(PendingContextState{
                        function_key(owner.graph->function), std::move(context_chain), caller_guard, mapped_base,
                        current.guard_complete && edge_guard_complete, object_binding_proven,
                        edge_binding_unresolved, compatibility});
                }
            }
            if (result.incomplete && result.visited_states >= policy.query.maximum_visited_states)
                break;
        }
        if (!pending.empty())
            mark_incomplete("context_traversal_truncated");
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(found->second->graph_version));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(result.target_snapshot_version));
        span.attribute("recode.global_dfg.context_count", static_cast<std::int64_t>(result.contexts.size()));
        span.attribute("recode.global_dfg.filtered_incompatible_context_count",
                       static_cast<std::int64_t>(result.filtered_incompatible_contexts));
        span.attribute("recode.global_dfg.context_cycle_edges_widened",
                       static_cast<std::int64_t>(result.cycle_edges_widened));
        span.attribute("recode.global_dfg.context_visited_states", static_cast<std::int64_t>(result.visited_states));
        span.attribute("recode.global_dfg.context_budget_hit", result.incomplete);
        span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
        span.result(result.incomplete ? "partial" : "ok");
        return result;
    }

    /// Finds local tag comparisons that guard field accesses through the same machine-derived base expression.
    /// @param candidate Base storage and byte range defining the object-family search.
    /// @param policy Explicit state, context, and alias budgets.
    /// @return Evidence with operation provenance; shared field layout remains a hypothesis only.
    [[nodiscard]] GlobalDfgDiscriminatorEvidenceResult
    analyze_discriminator(GlobalDfgObjectFamilyCandidate candidate, GlobalDfgQueryPolicy policy = {}) const override {
        telemetry::Span span{"global_dfg.query.analyze_discriminator", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        annotate_query_identity(span, candidate.function);
        std::shared_lock lock{mutex_};
        GlobalDfgDiscriminatorEvidenceResult result;
        result.target_snapshot_version = target_snapshot_version_;
        const auto found = functions_.find(function_key(candidate.function));
        if (found == functions_.end() || candidate.end_field_offset <= candidate.first_field_offset) {
            result.incomplete = true;
            result.incomplete_reason = found == functions_.end() ? "candidate_graph_unavailable"
                                                                  : "invalid_field_range";
            span.result("partial");
            return result;
        }
        result.graph_version = found->second->graph_version;
        if (const auto error = query_overlay_validation_error_locked(policy)) {
            result.incomplete = true;
            result.incomplete_reason = query_overlay_incomplete_reason(*error);
            span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(result.graph_version));
            span.attribute("recode.global_dfg.target_snapshot_version",
                           static_cast<std::int64_t>(result.target_snapshot_version));
            span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
            span.fail(*error, "analysis_target_overlay");
            return result;
        }
        if ((candidate.graph_version && *candidate.graph_version != result.graph_version) ||
            (policy.expected_graph_version && *policy.expected_graph_version != result.graph_version) ||
            (policy.expected_target_snapshot_version &&
             *policy.expected_target_snapshot_version != result.target_snapshot_version)) {
            result.incomplete = true;
            result.incomplete_reason = "stale_query_revision";
            span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(result.graph_version));
            span.attribute("recode.global_dfg.target_snapshot_version",
                           static_cast<std::int64_t>(result.target_snapshot_version));
            span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
            span.result("partial");
            return result;
        }
        const auto& graph = *found->second;
        std::size_t examined = 0U;
        std::size_t infeasible_guarded_accesses = 0U;
        for (const auto& field_access : graph.memory_accesses) {
            if (examined++ >= policy.maximum_visited_states) {
                result.incomplete = true;
                result.incomplete_reason = "discriminator_visited_state_budget";
                break;
            }
            if (!field_access.normalized_base || *field_access.normalized_base != candidate.base_storage ||
                !field_access.normalized_offset || *field_access.normalized_offset < candidate.first_field_offset ||
                *field_access.normalized_offset >= candidate.end_field_offset)
                continue;
            const auto field_guard = graph.operation_guards.find(field_access.operation);
            if (field_guard == graph.operation_guards.end())
                continue;
            // A condition printed inside a widened loop predicate is one observed route, not a condition that
            // holds for every execution reaching this access. Only complete typed paths may establish a specific
            // discriminator value; presentation text is never reparsed as machine evidence.
            const bool exact_local_guard = field_guard->second.complete &&
                                           field_guard->second.precision == GlobalDfgGuardPrecision::exact_under_cfg &&
                                           field_guard->second.typed_alternatives_complete;
            const auto local_constraints = exact_local_guard
                                               ? guard_tag_constraints(graph, candidate.base_storage,
                                                                       field_guard->second)
                                               : std::vector<GuardTagConstraint>{};
            const auto& local_routes = field_guard->second.typed_alternatives;
            const bool every_local_route_infeasible = exact_local_guard && local_routes && !local_routes->empty() &&
                std::ranges::all_of(std::views::iota(std::size_t{0U}, local_routes->size()),
                    [&](std::size_t route_index) {
                        return (*local_routes)[route_index].complete &&
                               guard_route_is_infeasible(local_constraints, route_index);
                    });
            if (every_local_route_infeasible) {
                // The instruction remains in the canonical CFG for provenance, but an exact conjunction over the
                // same loaded discriminator value has no satisfying machine value and cannot prove a variant field.
                ++infeasible_guarded_accesses;
                continue;
            }
            // A tag read mentioned by any typed path must be retained, even when it occurs only in one disjunct.
            // If typed path coverage is incomplete, conservatively keep a frontier when a prior tag read could be
            // relevant instead of inferring that the access is unconditional.
            const bool candidate_tag_in_guard = std::ranges::any_of(graph.memory_accesses, [&](const auto& access) {
                if (access.is_write || access.operation >= field_access.operation ||
                    access.normalized_base != candidate.base_storage || !access.content_value)
                    return false;
                return guard_references_value(field_guard->second, *access.content_value) ||
                       !field_guard->second.typed_alternatives_complete;
            });
            bool local_discriminator_evidence_added = false;
            std::set<std::pair<std::int64_t, std::uint64_t>> emitted_local_tags;
            for (const auto& constraint : local_constraints) {
                // A positive exact equality identifies a variant. Inequalities and ranges remain useful CFG facts,
                // but they cannot name one concrete class discriminator value without solving their path context.
                if (!constraint.equality || !constraint.full_value_comparison ||
                    !constraint.comparison_operation ||
                    !emitted_local_tags.emplace(constraint.field_offset, constraint.value).second)
                    continue;
                const auto tag_access = std::ranges::find_if(graph.memory_accesses, [&](const auto& access) {
                    return !access.is_write && access.normalized_base == candidate.base_storage &&
                           access.normalized_offset == constraint.field_offset &&
                           access.content_value == constraint.tag_value;
                });
                if (tag_access == graph.memory_accesses.end())
                    continue;
                const auto tag_value = find_value(graph, *tag_access->content_value);
                const auto tag_load = find_operation(graph, tag_access->operation);
                if (tag_value == graph.values.end() || !tag_value->storage || tag_load == graph.operations.end())
                    continue;
                const auto comparison = find_operation(graph, *constraint.comparison_operation);
                if (comparison == graph.operations.end())
                    continue;
                if (memory_observation_may_be_stale(graph, *tag_access, field_access.operation)) {
                    // A STORE can invalidate the old LOAD as a current-state proof without invalidating the
                    // historical branch route. Ask the same bounded memory resolver used by client queries whether
                    // one closed set of exact stores establishes the discriminator's value at this field access.
                    // Reassigned bases and opaque calls remain frontiers because a normalized register slice alone
                    // cannot prove that the old and new pointers designate the same object.
                    bool current_store_state_proven = tag_access->normalized_base.has_value() &&
                                                      tag_access->normalized_offset.has_value() &&
                                                      tag_access->memory_space.has_value() &&
                                                      tag_access->size_bytes > 0U &&
                                                      tag_access->size_bytes <= sizeof(std::uint64_t) &&
                        !std::ranges::any_of(graph.operations, [&](const GlobalDfgOperation& intervening) {
                            return intervening.id > tag_access->operation &&
                                   intervening.id < field_access.operation && intervening.low_pcode.output &&
                                   storage_overlaps(*intervening.low_pcode.output,
                                                    *tag_access->normalized_base);
                        }) &&
                        !std::ranges::any_of(graph.call_boundaries, [&](const GlobalDfgCallBoundary& boundary) {
                            if (boundary.operation <= tag_access->operation ||
                                boundary.operation >= field_access.operation)
                                return false;
                            // Call-effect nodes are demand placeholders even for ABI-preserved registers. The
                            // established machine effect profile, rather than placeholder presence, determines
                            // whether this exact base remains the same object across the boundary.
                            if (!graph.effect_profile || !graph.effect_profile->convention_is_established ||
                                !std::ranges::any_of(graph.effect_profile->preserved_storage,
                                    [&](const StorageLocation& preserved) {
                                        return storage_covers(preserved, *tag_access->normalized_base);
                                    }))
                                return true;
                            return std::ranges::any_of(graph.effect_profile->volatile_storage,
                                [&](const StorageLocation& volatile_slice) {
                                    return storage_overlaps(volatile_slice, *tag_access->normalized_base);
                                });
                        });
                    std::vector<std::tuple<GlobalDfgNodeRef, std::string, GlobalDfgProofState, std::uint64_t>>
                        reaching_store_alternatives;
                    if (current_store_state_proven) {
                        const auto point = operation_position(graph, field_access.operation);
                        if (!point) {
                            current_store_state_proven = false;
                        } else {
                            GlobalDfgLocation state_location{
                                StorageLocation{"unique", 0U, tag_access->size_bytes}, true,
                                tag_access->memory_space};
                            state_location.memory_base = tag_access->normalized_base;
                            state_location.memory_offset = tag_access->normalized_offset;
                            std::set<std::string> active_calls;
                            const auto state = resolve_memory_locked(graph, *point, state_location, policy, false,
                                                                     active_calls, 0U, 0U);
                            current_store_state_proven = state && !state->has_unresolved_remainder &&
                                                         !state->alternatives.empty();
                            if (current_store_state_proven) {
                                const auto width_bits = tag_access->size_bytes * 8U;
                                const auto width_mask = width_bits >= 64U
                                                            ? std::numeric_limits<std::uint64_t>::max()
                                                            : (std::uint64_t{1U} << width_bits) - 1U;
                                for (const auto& alternative : state->alternatives) {
                                    if (!alternative.value.constant_value) {
                                        current_store_state_proven = false;
                                        break;
                                    }
                                    const auto path_value = *alternative.value.constant_value & width_mask;
                                    std::optional<GlobalDfgNodeRef> reaching_store;
                                    for (const auto& reference : alternative.provenance) {
                                        if (!reference.is_operation)
                                            continue;
                                        const GlobalDfgLocalGraph* store_graph = nullptr;
                                        if (reference.function == graph.function &&
                                            reference.graph_version == graph.graph_version) {
                                            store_graph = &graph;
                                        } else {
                                            const auto installed_store_graph =
                                                functions_.find(function_key(reference.function));
                                            if (installed_store_graph == functions_.end() ||
                                                installed_store_graph->second->graph_version != reference.graph_version)
                                                continue;
                                            // A cross-function STORE is current only when this caller's exact call
                                            // boundary selected that installed callee in the same target overlay.
                                            const auto boundary = std::ranges::find_if(
                                                graph.call_boundaries, [&](const GlobalDfgCallBoundary& candidate_call) {
                                                    if (candidate_call.operation <= tag_access->operation ||
                                                        candidate_call.operation >= field_access.operation ||
                                                        !std::ranges::any_of(alternative.provenance,
                                                            [&](const GlobalDfgNodeRef& call_reference) {
                                                                return call_reference.function == graph.function &&
                                                                       call_reference.graph_version == graph.graph_version &&
                                                                       call_reference.is_operation &&
                                                                       call_reference.id == candidate_call.operation;
                                                            }))
                                                        return false;
                                                    const auto [targets, residual, revision] = target_keys_locked(
                                                        candidate_call.id, candidate_call, &policy);
                                                    static_cast<void>(residual);
                                                    static_cast<void>(revision);
                                                    return std::ranges::find(
                                                        targets, function_key(reference.function)) != targets.end();
                                                });
                                            if (boundary == graph.call_boundaries.end())
                                                continue;
                                            store_graph = installed_store_graph->second.get();
                                        }
                                        const auto operation = find_operation(*store_graph, reference.id);
                                        if (operation == store_graph->operations.end() ||
                                            operation->low_pcode.opcode != PcodeOpcode::store ||
                                            !operation->memory_access)
                                            continue;
                                        const auto access = std::ranges::find(
                                            store_graph->memory_accesses, *operation->memory_access,
                                            &GlobalDfgMemoryAccess::id);
                                        if (access == store_graph->memory_accesses.end() || !access->is_write ||
                                            access->memory_space != tag_access->memory_space ||
                                            access->normalized_offset != tag_access->normalized_offset ||
                                            access->size_bytes != tag_access->size_bytes)
                                            continue;
                                        reaching_store = reference;
                                        break;
                                    }
                                    if (!reaching_store) {
                                        current_store_state_proven = false;
                                        break;
                                    }
                                    // A complete path set may carry different exact tags. Preserve each
                                    // store/value route independently; only unknown or untraced alternatives
                                    // invalidate the state proof.
                                    const auto route = std::tuple{*reaching_store, alternative.guard,
                                                                  alternative.certainty, path_value};
                                    if (std::ranges::find(reaching_store_alternatives, route) ==
                                        reaching_store_alternatives.end())
                                        reaching_store_alternatives.push_back(route);
                                }
                            }
                        }
                    }
                    if (current_store_state_proven && !reaching_store_alternatives.empty()) {
                        for (const auto& [store_reference, state_guard, state_certainty, state_value] :
                             reaching_store_alternatives) {
                            const auto store_graph = store_reference.function == graph.function
                                ? std::shared_ptr<const GlobalDfgLocalGraph>{found->second}
                                : functions_.at(function_key(store_reference.function));
                            if (!store_graph || store_graph->graph_version != store_reference.graph_version)
                                continue;
                            const auto store_operation = find_operation(*store_graph, store_reference.id);
                            if (store_operation == store_graph->operations.end() || !store_operation->memory_access)
                                continue;
                            const auto store_access = std::ranges::find(
                                store_graph->memory_accesses, *store_operation->memory_access,
                                &GlobalDfgMemoryAccess::id);
                            if (store_access == store_graph->memory_accesses.end())
                                continue;
                            GlobalDfgDiscriminatorEvidence evidence;
                            evidence.function = graph.function;
                            evidence.field_access = field_access.id;
                            evidence.discriminator_access = store_access->id;
                            evidence.discriminator_function = store_graph->function;
                            evidence.discriminator_value = state_value;
                            evidence.discriminator_offset = constraint.field_offset;
                            evidence.guard = field_guard->second.expression;
                            evidence.same_object_proven = true;
                            evidence.contextual = false;
                            evidence.kind = GlobalDfgDiscriminatorEvidenceKind::exact_reaching_store;
                            evidence.state_certainty = GlobalDfgProofState::must;
                            evidence.state_alternative_certainty = state_certainty;
                            evidence.state_guard = state_guard;
                            evidence.state_alternatives_complete = true;
                            evidence.provenance.push_back(store_reference);
                            evidence.provenance.push_back(GlobalDfgNodeRef{
                                graph.function, graph.graph_version, field_access.operation, true});
                            result.evidence.push_back(std::move(evidence));
                        }
                        local_discriminator_evidence_added = true;
                        continue;
                    }
                    // The old typed comparison remains part of path history, but no current tag fact is inferred
                    // from it when memory resolution has an alias, call, base-change, or path frontier.
                    result.incomplete = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "stale_local_discriminator_evidence";
                    continue;
                }
                GlobalDfgDiscriminatorEvidence evidence;
                evidence.function = graph.function;
                evidence.field_access = field_access.id;
                evidence.discriminator_access = tag_access->id;
                evidence.discriminator_function = graph.function;
                evidence.discriminator_value = constraint.value;
                evidence.discriminator_offset = constraint.field_offset;
                evidence.guard = field_guard->second.expression;
                evidence.same_object_proven = true;
                evidence.contextual = false;
                evidence.provenance.push_back(GlobalDfgNodeRef{graph.function, graph.graph_version,
                                                               tag_load->id, true});
                evidence.provenance.push_back(GlobalDfgNodeRef{graph.function, graph.graph_version,
                                                               comparison->id, true});
                evidence.provenance.push_back(GlobalDfgNodeRef{graph.function, graph.graph_version,
                                                               field_access.operation, true});
                evidence.context_call_chain.clear();
                result.evidence.push_back(std::move(evidence));
                local_discriminator_evidence_added = true;
            }
            if (candidate_tag_in_guard && !local_discriminator_evidence_added) {
                result.incomplete = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "unclassified_local_discriminator_guard";
            }

            // A locally unconditional access may still have caller-specific tag evidence. Translate only when the
            // callee's base register resolves to the exact caller storage that its guarded tag LOAD used.
            if (field_access.normalized_base) {
                const auto callers = incoming_calls_.find(function_key(graph.function));
                if (callers != incoming_calls_.end()) {
                    for (const auto& site : callers->second) {
                        if (examined++ >= policy.maximum_visited_states) {
                            result.incomplete = true;
                            result.incomplete_reason = "discriminator_visited_state_budget";
                            break;
                        }
                        const auto call = locate_call_locked(site);
                        if (!call.boundary || !call.graph)
                            continue;
                        const auto [targets, residual, target_revision] =
                            target_keys_locked(site, *call.boundary, &policy);
                        static_cast<void>(target_revision);
                        if (std::ranges::find(targets, function_key(graph.function)) == targets.end())
                            continue;
                        const auto call_guard = call.graph->operation_guards.find(call.boundary->operation);
                        if (call_guard == call.graph->operation_guards.end() ||
                            !guard_has_typed_predicate(call_guard->second))
                            continue;
                        if (!call_guard->second.complete || !call_guard->second.typed_alternatives_complete ||
                            residual)
                            result.incomplete = true;

                        std::set<std::string> active_calls;
                        const auto mapped_base = resolve_call_input_locked(
                            call, GlobalDfgLocation{*field_access.normalized_base, false, {}}, policy, active_calls, 0U);
                        if (!mapped_base || mapped_base->has_unresolved_remainder) {
                            result.incomplete = true;
                            continue;
                        }
                        for (const auto& binding : mapped_base->alternatives) {
                            if (!binding.value.storage)
                                continue;
                            const auto& caller_base = *binding.value.storage;
                            for (const auto& tag_access : call.graph->memory_accesses) {
                                if (tag_access.is_write || !tag_access.normalized_base ||
                                    *tag_access.normalized_base != caller_base || !tag_access.content_value)
                                    continue;
                                const auto tag_value = std::ranges::find(call.graph->values, *tag_access.content_value,
                                                                        &GlobalDfgValue::id);
                                if (tag_value == call.graph->values.end() ||
                                    !guard_references_value(call_guard->second, tag_value->id))
                                    continue;
                                const auto tag_load = std::ranges::find(call.graph->operations, tag_access.operation,
                                                                        &GlobalDfgOperation::id);
                                if (tag_load == call.graph->operations.end() ||
                                    tag_load->id >= call.boundary->operation)
                                    continue;
                                if (caller_base != *field_access.normalized_base)
                                    continue;
                                const auto guard_compatibility = compare_context_guards(
                                    graph, *field_access.normalized_base, field_guard->second, *call.graph, caller_base,
                                    call_guard->second, call_guard->second.complete &&
                                                           !residual);
                                if (guard_compatibility == GlobalDfgContextCompatibility::incompatible) {
                                    // A caller's exact tag cannot reach a field block requiring a contradictory value.
                                    continue;
                                }
                                if (guard_compatibility == GlobalDfgContextCompatibility::unknown &&
                                    (!field_guard->second.complete || !call_guard->second.complete || residual ||
                                     !field_guard->second.typed_alternatives_complete ||
                                     !call_guard->second.typed_alternatives_complete)) {
                                    result.incomplete = true;
                                    continue;
                                }
                                if (memory_observation_may_be_stale(*call.graph, tag_access,
                                                                    call.boundary->operation)) {
                                    result.incomplete = true;
                                    continue;
                                }
                                if (contextual_memory_observation_may_be_stale(tag_access, graph, field_access)) {
                                    result.incomplete = true;
                                    continue;
                                }
                                for (const auto& comparison : call.graph->operations) {
                                    const auto opcode = comparison.low_pcode.opcode;
                                    if (opcode != PcodeOpcode::int_equal && opcode != PcodeOpcode::int_not_equal &&
                                        opcode != PcodeOpcode::int_sless && opcode != PcodeOpcode::int_less)
                                        continue;
                                    const auto& inputs = comparison.low_pcode.inputs;
                                    if (inputs.size() < 2U)
                                        continue;
                                    const bool reads_tag = comparison.inputs.size() >= 2U &&
                                                           (comparison.inputs[0] == tag_value->id ||
                                                            comparison.inputs[1] == tag_value->id);
                                    const auto constant_input = inputs[0].space.name() == "const"
                                                                    ? std::optional<StorageLocation>{inputs[0]}
                                                                    : inputs[1].space.name() == "const"
                                                                          ? std::optional<StorageLocation>{inputs[1]}
                                                                          : std::nullopt;
                                    if (!reads_tag || !constant_input ||
                                        comparison.id >= call.boundary->operation)
                                        continue;
                                    if (!guard_has_effective_comparison(call_guard->second, comparison.id,
                                                                        GlobalDfgPredicateOperator::equal))
                                        continue;

                                    GlobalDfgDiscriminatorEvidence evidence;
                                    evidence.function = graph.function;
                                    evidence.field_access = field_access.id;
                                    evidence.discriminator_access = tag_access.id;
                                    evidence.discriminator_function = call.graph->function;
                                    evidence.discriminator_value = constant_input->offset;
                                    evidence.discriminator_offset = tag_access.normalized_offset;
                                    evidence.guard = call_guard->second.expression;
                                    evidence.same_object_proven = caller_base == *field_access.normalized_base;
                                    evidence.contextual = true;
                                    evidence.context_call_chain.push_back(site);
                                    evidence.provenance.push_back(GlobalDfgNodeRef{call.graph->function,
                                                                                   call.graph->graph_version,
                                                                                   tag_load->id, true});
                                    evidence.provenance.push_back(GlobalDfgNodeRef{call.graph->function,
                                                                                   call.graph->graph_version,
                                                                                   comparison.id, true});
                                    evidence.provenance.push_back(GlobalDfgNodeRef{call.graph->function,
                                                                                   call.graph->graph_version,
                                                                                   call.boundary->operation, true});
                                    evidence.provenance.push_back(GlobalDfgNodeRef{graph.function,
                                                                                   graph.graph_version,
                                                                                   field_access.operation, true});
                                    if (!evidence.same_object_proven)
                                        result.incomplete = true;
                                    result.evidence.push_back(std::move(evidence));
                                }
                            }
                        }
                    }
                }
            }
        }

        // Repeated access to the same byte range under distinct caller tag values is layout evidence only.
        std::map<std::int64_t, std::set<std::uint64_t>> contextual_tags_by_field;
        std::map<std::int64_t, std::vector<GlobalDfgNodeRef>> contextual_provenance_by_field;
        for (const auto& evidence : result.evidence) {
            if (!evidence.contextual || !evidence.same_object_proven || !evidence.discriminator_value)
                continue;
            const auto access = find_memory_access(graph, evidence.field_access);
            if (access == graph.memory_accesses.end() || !access->normalized_offset)
                continue;
            contextual_tags_by_field[*access->normalized_offset].insert(*evidence.discriminator_value);
            auto& provenance = contextual_provenance_by_field[*access->normalized_offset];
            provenance.insert(provenance.end(), evidence.provenance.begin(), evidence.provenance.end());
        }
        for (auto& [field_offset, tag_values] : contextual_tags_by_field) {
            if (tag_values.size() < 2U)
                continue;
            GlobalDfgSharedLayoutHypothesis hypothesis;
            hypothesis.function = graph.function;
            hypothesis.base_storage = candidate.base_storage;
            hypothesis.common_field_offsets.push_back(field_offset);
            hypothesis.discriminator_values.assign(tag_values.begin(), tag_values.end());
            hypothesis.provenance = std::move(contextual_provenance_by_field[field_offset]);
            hypothesis.proves_inheritance = false;
            result.shared_layout_hypotheses.push_back(std::move(hypothesis));
        }
        span.attribute("recode.global_dfg.discriminator_evidence_count",
                       static_cast<std::int64_t>(result.evidence.size()));
        span.attribute("recode.global_dfg.shared_layout_hypothesis_count",
                       static_cast<std::int64_t>(result.shared_layout_hypotheses.size()));
        span.attribute("recode.global_dfg.graph_version", static_cast<std::int64_t>(result.graph_version));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(result.target_snapshot_version));
        span.attribute("recode.global_dfg.visited_states", static_cast<std::int64_t>(examined));
        span.attribute("recode.global_dfg.infeasible_discriminator_accesses",
                       static_cast<std::int64_t>(infeasible_guarded_accesses));
        span.attribute("recode.global_dfg.incomplete_reason", result.incomplete_reason);
        span.attribute("recode.global_dfg.evidence_incomplete", result.incomplete);
        span.result(result.incomplete ? "partial" : "ok");
        return result;
    }

private:
    /// Moves only the records produced during the latest worklist call into a page response.
    /// @param checkpoint Persistent traversal state whose output buffers hold this page's records.
    /// @return Page values with cumulative status and only newly introduced call-context rows.
    [[nodiscard]] static GlobalDfgSlicePage make_slice_page(SliceTraversalCheckpoint& checkpoint) {
        GlobalDfgSlicePage page;
        auto& accumulated = checkpoint.result;
        page.result.nodes = std::move(accumulated.nodes);
        page.result.edges = std::move(accumulated.edges);
        page.result.alternatives = std::move(accumulated.alternatives);
        page.result.frontiers = std::move(accumulated.frontiers);
        // Free page-sized capacities at the boundary so the retained session is charged for continuation state,
        // not for records already transferred to the caller.
        std::vector<GlobalDfgNodeRef>{}.swap(accumulated.nodes);
        std::vector<GlobalDfgSliceEdge>{}.swap(accumulated.edges);
        std::vector<GlobalDfgResolutionAlternative>{}.swap(accumulated.alternatives);
        std::vector<GlobalDfgTraversalFrontier>{}.swap(accumulated.frontiers);
        if (checkpoint.emitted_call_context_count <= accumulated.call_contexts.size()) {
            const auto first_new = accumulated.call_contexts.begin() +
                                   static_cast<std::ptrdiff_t>(checkpoint.emitted_call_context_count);
            page.result.call_contexts.assign(first_new, accumulated.call_contexts.end());
            checkpoint.emitted_call_context_count = accumulated.call_contexts.size();
        }
        page.result.frontiers_truncated = accumulated.frontiers_truncated;
        page.result.incomplete = accumulated.incomplete;
        page.result.incomplete_reason = accumulated.incomplete_reason;
        page.result.visited_states = accumulated.visited_states;
        page.result.summary_cache_hits = accumulated.summary_cache_hits;
        page.result.target_snapshot_version = accumulated.target_snapshot_version;
        page.work_items_processed = checkpoint.last_page_work_items;
        page.has_more = checkpoint.paused_for_page && !checkpoint.pending.empty();
        return page;
    }

    /// Estimates the full retained worklist and its non-graph context without counting page output already moved out.
    /// @param checkpoint Traversal checkpoint held by one page session.
    /// @return Saturating byte estimate used to enforce the service's continuation memory budget.
    [[nodiscard]] static std::size_t estimate_slice_checkpoint_bytes(
        const SliceTraversalCheckpoint& checkpoint) {
        std::size_t total = sizeof(SliceTraversalCheckpoint);
        const auto add = [&](std::size_t amount) {
            if (amount > std::numeric_limits<std::size_t>::max() - total)
                total = std::numeric_limits<std::size_t>::max();
            else
                total += amount;
        };
        const auto add_function = [&](const FunctionKey& function) {
            add(sizeof(FunctionKey));
            add(function.entity.value().size());
            add(function.entry.space.name().size());
        };
        const auto add_node = [&](const GlobalDfgNodeRef& node) {
            add(sizeof(GlobalDfgNodeRef));
            add_function(node.function);
            if (node.global_memory_location) {
                add(sizeof(GlobalDfgGlobalMemoryLocation));
                add(node.global_memory_location->memory_space.size());
            }
        };
        add(checkpoint.result.incomplete_reason.capacity());
        add(checkpoint.result.call_contexts.capacity() * sizeof(GlobalDfgSliceCallContext));
        for (const auto& context : checkpoint.result.call_contexts) {
            add(context.call_site.capacity());
            add_function(context.callee);
        }
        add(checkpoint.pending.capacity() * sizeof(SliceState));
        for (const auto& state : checkpoint.pending) {
            add_function(state.function);
            add(state.guard.capacity());
            if (state.storage)
                add(storage_key(*state.storage).capacity());
            if (state.linkage_anchor)
                add_node(*state.linkage_anchor);
            if (state.global_memory_location) {
                add(sizeof(GlobalDfgGlobalMemoryLocation));
                add(state.global_memory_location->memory_space.capacity());
            }
            if (state.global_memory_excluded_function)
                add(state.global_memory_excluded_function->capacity());
        }
        add(checkpoint.visited.size() * sizeof(std::string));
        for (const auto& key : checkpoint.visited)
            add(key.capacity());
        add(checkpoint.positive_input_summaries.size() *
            (sizeof(std::pair<const std::string, GlobalDfgInputSummaryResult>) + sizeof(void*) * 3U));
        for (const auto& [key, summary] : checkpoint.positive_input_summaries) {
            add(key.capacity());
            add(summary.incomplete_reason.capacity());
        }
        add(checkpoint.interned_call_contexts.size() *
            (sizeof(std::tuple<std::uint32_t, std::string, std::string>) +
             sizeof(std::shared_ptr<const SliceCallContextNode>)));
        for (const auto& [key, context] : checkpoint.interned_call_contexts) {
            add(std::get<1>(key).capacity());
            add(std::get<2>(key).capacity());
            if (context)
                add(context->frame.call_site.capacity() + context->frame.callee_key.capacity());
        }
        if (checkpoint.policy.analysis_target_overlay) {
            const auto& overlay = *checkpoint.policy.analysis_target_overlay;
            add(sizeof(GlobalDfgQueryAnalysisTargetOverlay));
            add(overlay.session_identity.capacity());
            for (const auto& [site, fact] : overlay.facts_by_call_site) {
                add(sizeof(decltype(overlay.facts_by_call_site)::value_type));
                add(site.capacity() + fact.call_site.capacity());
                add(fact.candidates.capacity() * sizeof(FunctionKey));
                for (const auto& candidate : fact.candidates)
                    add_function(candidate);
                add(fact.candidate_entries.capacity() * sizeof(Address));
                for (const auto& address : fact.candidate_entries)
                    add(address.space.name().capacity());
            }
        }
        return total;
    }

    /// Adds an explicit stopping point when bounded retention cannot preserve the remaining exact worklist.
    /// @param checkpoint Worklist whose next state will be omitted from this service instance.
    /// @param page_result Mutable result returned to the client for the current page.
    /// @param reason Stable bounded-cache failure category.
    /// @return No value; marks the result partial and exposes the closest resumable state as a frontier.
    void mark_slice_cursor_unavailable(const SliceTraversalCheckpoint& checkpoint,
                                       GlobalDfgSliceResult& page_result, std::string reason) const {
        page_result.incomplete = true;
        if (page_result.incomplete_reason.empty())
            page_result.incomplete_reason = reason;
        if (checkpoint.pending.empty())
            return;

        const auto& state = checkpoint.pending.back();
        GlobalDfgTraversalFrontier frontier;
        frontier.reason = std::move(reason);
        frontier.guard = state.guard;
        frontier.certainty = GlobalDfgProofState::unknown;
        frontier.call_context_id = state.call_context.id();
        frontier.call_chain_truncated =
            state.call_context.size() > checkpoint.policy.maximum_materialized_call_chain_depth;
        if (!frontier.call_chain_truncated) {
            frontier.call_chain.reserve(state.call_context.size());
            for (auto frame = state.call_context.tail; frame; frame = frame->parent)
                frontier.call_chain.push_back(frame->frame.call_site);
            std::ranges::reverse(frontier.call_chain);
        }
        if (state.global_memory_location) {
            frontier.node = GlobalDfgNodeRef{FunctionKey{}, 0U, 0U, false, state.global_memory_location};
        } else if (state.linkage_anchor) {
            frontier.node = state.linkage_anchor;
        } else if (!state.implicit) {
            const auto owner = functions_.find(function_key(state.function));
            if (owner != functions_.end())
                frontier.node = GlobalDfgNodeRef{owner->second->function, owner->second->graph_version,
                                                 state.node, state.is_operation};
        } else if (state.storage) {
            const auto owner = functions_.find(function_key(state.function));
            if (owner != functions_.end()) {
                const auto entry = std::ranges::find_if(owner->second->values, [&](const auto& value) {
                    return value.kind == GlobalDfgValueKind::local_entry && value.storage == state.storage;
                });
                if (entry != owner->second->values.end())
                    frontier.node = GlobalDfgNodeRef{owner->second->function, owner->second->graph_version,
                                                     entry->id, false};
            }
        }
        append_frontier(page_result.frontiers, page_result.frontiers_truncated, std::move(frontier));
        std::ranges::stable_sort(page_result.frontiers, traversal_frontier_less);
    }

    /// Stores a first-page checkpoint after evicting older sessions within both configured budgets.
    /// @param checkpoint Initialized checkpoint after the first bounded traversal batch.
    /// @param page Mutable first-page response receiving its opaque continuation when retained.
    /// @return No value; either installs one bounded session or marks the remaining work explicitly unavailable.
    void retain_new_slice_cursor(SliceTraversalCheckpoint checkpoint, GlobalDfgSlicePage& page) const {
        const auto estimated_bytes = estimate_slice_checkpoint_bytes(checkpoint);
        std::lock_guard lock{slice_cursor_mutex_};
        if (maximum_slice_cursor_sessions_ == 0U || maximum_slice_cursor_bytes_ == 0U) {
            mark_slice_cursor_unavailable(checkpoint, page.result, "slice_cursor_cache_disabled");
            page.continuation_unavailable_reason = "slice_cursor_cache_disabled";
            return;
        }
        if (estimated_bytes > maximum_slice_cursor_bytes_) {
            mark_slice_cursor_unavailable(checkpoint, page.result, "slice_cursor_exceeds_retention_budget");
            page.continuation_unavailable_reason = "slice_cursor_exceeds_retention_budget";
            return;
        }
        while (!slice_cursor_sessions_.empty() &&
               (slice_cursor_sessions_.size() >= maximum_slice_cursor_sessions_ ||
                estimated_bytes > maximum_slice_cursor_bytes_ - slice_cursor_bytes_)) {
            const auto reason = slice_cursor_sessions_.size() >= maximum_slice_cursor_sessions_
                                    ? std::string{"session_limit"}
                                    : std::string{"byte_limit"};
            const auto oldest = std::ranges::min_element(slice_cursor_sessions_, {}, [](const auto& item) {
                return item.second.last_access_sequence;
            });
            if (oldest == slice_cursor_sessions_.end())
                break;
            const auto evicted_bytes = oldest->second.estimated_bytes;
            slice_cursor_bytes_ -= oldest->second.estimated_bytes;
            slice_cursor_sessions_.erase(oldest);
            telemetry::log(telemetry::Severity::debug, "global_dfg",
                           "Slice cursor session evicted to satisfy its bounded retention policy",
                           std::array{telemetry::Field{"recode.global_dfg.slice.cursor.eviction_reason", reason},
                                      telemetry::Field{"recode.global_dfg.slice.cursor.evicted_bytes",
                                                       static_cast<std::int64_t>(evicted_bytes)},
                                      telemetry::Field{"recode.global_dfg.slice.cursor.active_sessions",
                                                       static_cast<std::int64_t>(slice_cursor_sessions_.size())}});
        }
        if (slice_cursor_sessions_.size() >= maximum_slice_cursor_sessions_ ||
            estimated_bytes > maximum_slice_cursor_bytes_ - slice_cursor_bytes_ ||
            next_slice_cursor_session_ == 0U) {
            mark_slice_cursor_unavailable(checkpoint, page.result, "slice_cursor_retention_budget_exhausted");
            page.continuation_unavailable_reason = "slice_cursor_retention_budget_exhausted";
            return;
        }

        const auto identity = next_slice_cursor_session_++;
        SliceCursorSession session;
        session.checkpoint = std::move(checkpoint);
        session.estimated_bytes = estimated_bytes;
        session.last_access_sequence = ++slice_cursor_lru_sequence_;
        const auto snapshot = session.checkpoint.result.target_snapshot_version;
        const auto forward = session.checkpoint.forward;
        const auto sequence = session.next_page_sequence;
        slice_cursor_bytes_ += estimated_bytes;
        slice_cursor_sessions_.emplace(identity, std::move(session));
        page.next_cursor = GlobalDfgSliceCursor{cursor_service_identity_, identity, snapshot,
                                                forward, sequence};
    }

    /// Runs the first bounded page under one graph snapshot and optionally retains its continuation state.
    /// @param origin Local value/operation or shared-memory location that roots the direction-specific slice.
    /// @param policy Immutable call, alias, state, and overlay policy captured by this session.
    /// @param forward True to follow consumers; false to follow dependencies.
    /// @param work_items Maximum distinct top-level worklist states to expand before yielding.
    /// @return First page and either a cursor or an explicit continuation-unavailable frontier.
    [[nodiscard]] Result<GlobalDfgSlicePage> begin_slice_page(const GlobalDfgSliceOrigin& origin,
                                                              const GlobalDfgQueryPolicy& policy, bool forward,
                                                              std::size_t work_items) const {
        std::shared_lock graph_lock{mutex_};
        SliceTraversalCheckpoint checkpoint;
        if (const auto error = query_overlay_validation_error_locked(policy)) {
            checkpoint.initialized = true;
            checkpoint.forward = forward;
            checkpoint.policy = policy;
            checkpoint.result.incomplete = true;
            checkpoint.result.incomplete_reason = query_overlay_incomplete_reason(*error);
            checkpoint.result.target_snapshot_version = target_snapshot_version_;
            append_frontier(checkpoint.result.frontiers, checkpoint.result.frontiers_truncated,
                            GlobalDfgTraversalFrontier{{}, {}, checkpoint.result.incomplete_reason, "unknown", {},
                                                      GlobalDfgProofState::unknown});
        } else {
            const std::array origins{origin};
            static_cast<void>(slice_locked(origins, policy, forward, &checkpoint, work_items));
        }

        auto page = make_slice_page(checkpoint);
        if (page.has_more)
            retain_new_slice_cursor(std::move(checkpoint), page);
        return page;
    }

    /// Continues one exact cursor sequence while the graph snapshot and cursor state are jointly protected.
    /// @param cursor Opaque session identity, pinned target revision, direction, and expected page sequence.
    /// @param forward Requested direction, which must equal the session's fixed direction.
    /// @param work_items Maximum new worklist states expanded during this continuation.
    /// @return Newly discovered page records and a refreshed cursor while work remains.
    /// @errors Returns resource_unavailable for missing sessions and conflict for foreign, stale, replayed, or
    ///         direction-mismatched cursors.
    [[nodiscard]] Result<GlobalDfgSlicePage> continue_slice_page(const GlobalDfgSliceCursor& cursor, bool forward,
                                                                 std::size_t work_items) const {
        if (cursor.service_instance != cursor_service_identity_)
            return std::unexpected(Error::make(
                DiagnosticCode::conflict, "Global DFG slice cursor belongs to another service instance",
                "Restart the traversal against the service that created the cursor."));
        if (cursor.forward != forward)
            return std::unexpected(Error::make(
                DiagnosticCode::conflict, "Global DFG slice cursor direction was changed",
                "Continue with the same traversal direction used for the first page."));

        std::shared_lock graph_lock{mutex_};
        std::lock_guard cursor_lock{slice_cursor_mutex_};
        const auto found = slice_cursor_sessions_.find(cursor.session_identity);
        if (found == slice_cursor_sessions_.end())
            return std::unexpected(Error::make(
                DiagnosticCode::resource_unavailable, "Global DFG slice cursor has expired",
                "Restart the traversal; its bounded worklist was evicted, released, or exhausted."));
        auto& session = found->second;
        const auto snapshot = session.checkpoint.result.target_snapshot_version;
        if (cursor.target_snapshot_version != snapshot || snapshot != target_snapshot_version_) {
            slice_cursor_bytes_ -= session.estimated_bytes;
            slice_cursor_sessions_.erase(found);
            return std::unexpected(Error::make(
                DiagnosticCode::conflict, "Global DFG slice cursor snapshot is stale",
                "Restart the traversal against the current graph and call-target snapshot."));
        }
        if (cursor.page_sequence != session.next_page_sequence)
            return std::unexpected(Error::make(
                DiagnosticCode::conflict, "Global DFG slice cursor was altered or replayed",
                "Continue with the exact cursor returned by the immediately preceding page."));
        if (const auto error = query_overlay_validation_error_locked(session.checkpoint.policy)) {
            slice_cursor_bytes_ -= session.estimated_bytes;
            slice_cursor_sessions_.erase(found);
            return std::unexpected(Error::make(
                DiagnosticCode::conflict, "Global DFG slice cursor analysis overlay is stale",
                error->remediation.empty() ? "Restart the traversal with a current analysis overlay."
                                           : error->remediation));
        }

        const std::span<const GlobalDfgSliceOrigin> no_origins{};
        static_cast<void>(slice_locked(no_origins, session.checkpoint.policy, forward,
                                       &session.checkpoint, work_items));
        auto page = make_slice_page(session.checkpoint);
        if (!page.has_more) {
            slice_cursor_bytes_ -= session.estimated_bytes;
            slice_cursor_sessions_.erase(found);
            return page;
        }

        const auto updated_bytes = estimate_slice_checkpoint_bytes(session.checkpoint);
        auto retained_without_current = slice_cursor_bytes_ - session.estimated_bytes;
        if (maximum_slice_cursor_bytes_ == 0U || updated_bytes > maximum_slice_cursor_bytes_) {
            mark_slice_cursor_unavailable(session.checkpoint, page.result, "slice_cursor_exceeds_retention_budget");
            page.continuation_unavailable_reason = "slice_cursor_exceeds_retention_budget";
            slice_cursor_bytes_ = retained_without_current;
            slice_cursor_sessions_.erase(found);
            return page;
        }
        while (slice_cursor_sessions_.size() > maximum_slice_cursor_sessions_ ||
               updated_bytes > maximum_slice_cursor_bytes_ - retained_without_current) {
            const auto reason = slice_cursor_sessions_.size() > maximum_slice_cursor_sessions_
                                    ? std::string{"session_limit"}
                                    : std::string{"byte_limit"};
            auto oldest = slice_cursor_sessions_.end();
            for (auto candidate = slice_cursor_sessions_.begin(); candidate != slice_cursor_sessions_.end();
                 ++candidate) {
                if (candidate->first == cursor.session_identity)
                    continue;
                if (oldest == slice_cursor_sessions_.end() ||
                    candidate->second.last_access_sequence < oldest->second.last_access_sequence)
                    oldest = candidate;
            }
            if (oldest == slice_cursor_sessions_.end())
                break;
            const auto evicted_bytes = oldest->second.estimated_bytes;
            retained_without_current -= oldest->second.estimated_bytes;
            slice_cursor_bytes_ -= oldest->second.estimated_bytes;
            slice_cursor_sessions_.erase(oldest);
            telemetry::log(telemetry::Severity::debug, "global_dfg",
                           "Slice cursor session evicted to retain the active continuation",
                           std::array{telemetry::Field{"recode.global_dfg.slice.cursor.eviction_reason", reason},
                                      telemetry::Field{"recode.global_dfg.slice.cursor.evicted_bytes",
                                                       static_cast<std::int64_t>(evicted_bytes)},
                                      telemetry::Field{"recode.global_dfg.slice.cursor.active_sessions",
                                                       static_cast<std::int64_t>(slice_cursor_sessions_.size())}});
        }
        if (slice_cursor_sessions_.size() > maximum_slice_cursor_sessions_ ||
            updated_bytes > maximum_slice_cursor_bytes_ - retained_without_current) {
            mark_slice_cursor_unavailable(session.checkpoint, page.result,
                                          "slice_cursor_retention_budget_exhausted");
            page.continuation_unavailable_reason = "slice_cursor_retention_budget_exhausted";
            slice_cursor_bytes_ = retained_without_current;
            slice_cursor_sessions_.erase(found);
            return page;
        }

        slice_cursor_bytes_ = retained_without_current + updated_bytes;
        session.estimated_bytes = updated_bytes;
        session.last_access_sequence = ++slice_cursor_lru_sequence_;
        ++session.next_page_sequence;
        page.next_cursor = GlobalDfgSliceCursor{cursor_service_identity_, cursor.session_identity, snapshot,
                                                forward, session.next_page_sequence};
        return page;
    }

    /// Estimates the retained heap cost of one result before it enters the bounded cursor cache.
    /// @param result Completed result whose vectors and explanatory strings remain resident during paging.
    /// @return Saturating approximate byte charge; estimates intentionally include variable transition payloads.
    [[nodiscard]] static std::size_t estimate_value_flow_result_bytes(const GlobalDfgValueFlowResult& result) {
        auto total = sizeof(GlobalDfgValueFlowResult);
        const auto add = [&](std::size_t amount) {
            if (amount > std::numeric_limits<std::size_t>::max() - total)
                total = std::numeric_limits<std::size_t>::max();
            else
                total += amount;
        };
        const auto add_node = [&](const GlobalDfgNodeRef& node) {
            add(sizeof(GlobalDfgNodeRef));
            add(node.function.entity.value().size());
            add(node.function.entry.space.name().size());
            if (node.global_memory_location) {
                add(node.global_memory_location->memory_space.size());
                add(sizeof(GlobalDfgGlobalMemoryLocation));
            }
        };
        for (const auto& node : result.nodes)
            add_node(node);
        for (const auto& transition : result.transitions) {
            add(sizeof(GlobalDfgValueFlowTransition));
            add(transition.guard.size());
            add(transition.detail.size());
            add(transition.source_ranges.size() * sizeof(GlobalDfgBitRange));
            add(transition.destination_ranges.size() * sizeof(GlobalDfgBitRange));
            add(transition.call_chain.size() * sizeof(GlobalDfgCallSiteId));
            add(transition.witnesses.size() * sizeof(GlobalDfgNodeRef));
            for (const auto& witness : transition.witnesses)
                add_node(witness);
            if (transition.source)
                add_node(*transition.source);
            add_node(transition.destination);
        }
        for (const auto& frontier : result.frontiers) {
            add(sizeof(GlobalDfgTraversalFrontier));
            add(frontier.reason.size());
            add(frontier.guard.size());
            add(frontier.ranges.size() * sizeof(GlobalDfgBitRange));
            add(frontier.call_chain.size() * sizeof(GlobalDfgCallSiteId));
            if (frontier.node)
                add_node(*frontier.node);
        }
        add(result.incomplete_reason.size());
        return total;
    }

    /// Copies a bounded interval from the currently accumulated traversal result into a transport page.
    /// @param result Contextual result containing records discovered through this work page.
    /// @param node_begin First canonical node position included in this page.
    /// @param transition_begin First semantic transition position included in this page.
    /// @param frontier_begin First frontier position included in this page.
    /// @param limit Maximum nodes, transitions, and frontiers copied independently.
    /// @param pending_work True when semantic states remain in the checkpoint worklist.
    /// @param work_items Number of unique states expanded by this page request.
    /// @return Page metadata and bounded vectors without mutating the accumulated result.
    [[nodiscard]] static GlobalDfgValueFlowPage make_value_flow_page(
        const GlobalDfgValueFlowResult& result, std::size_t node_begin, std::size_t transition_begin,
        std::size_t frontier_begin, std::size_t limit, bool pending_work = false,
        std::size_t work_items = 0U) {
        GlobalDfgValueFlowPage page;
        const auto node_end = node_begin + std::min(limit, result.nodes.size() - node_begin);
        const auto transition_end = transition_begin + std::min(limit, result.transitions.size() - transition_begin);
        const auto frontier_end = frontier_begin + std::min(limit, result.frontiers.size() - frontier_begin);
        page.nodes.assign(result.nodes.begin() + static_cast<std::ptrdiff_t>(node_begin),
                          result.nodes.begin() + static_cast<std::ptrdiff_t>(node_end));
        page.transitions.assign(result.transitions.begin() + static_cast<std::ptrdiff_t>(transition_begin),
                                result.transitions.begin() + static_cast<std::ptrdiff_t>(transition_end));
        page.frontiers.assign(result.frontiers.begin() + static_cast<std::ptrdiff_t>(frontier_begin),
                              result.frontiers.begin() + static_cast<std::ptrdiff_t>(frontier_end));
        page.frontiers_truncated = result.frontiers_truncated;
        page.total_node_count = static_cast<std::uint64_t>(result.nodes.size());
        page.total_transition_count = static_cast<std::uint64_t>(result.transitions.size());
        page.total_frontier_count = static_cast<std::uint64_t>(result.frontiers.size());
        page.incomplete = result.incomplete;
        page.incomplete_reason = result.incomplete_reason;
        page.visited_states = result.visited_states;
        page.target_snapshot_version = result.target_snapshot_version;
        page.has_more = pending_work || node_end < result.nodes.size() || transition_end < result.transitions.size() ||
                        frontier_end < result.frontiers.size();
        page.work_items_processed = work_items;
        return page;
    }

    /// Charges result and worklist memory to the bounded value-flow continuation cache.
    /// @param checkpoint Query state that must remain live between page requests.
    /// @return Saturating estimate covering result evidence, retained raw-slice routes, and queued states.
    [[nodiscard]] static std::size_t estimate_value_flow_checkpoint_bytes(
        const ValueFlowTraversalCheckpoint& checkpoint) {
        auto total = estimate_value_flow_result_bytes(checkpoint.result);
        const auto add = [&](std::size_t amount) {
            if (amount > std::numeric_limits<std::size_t>::max() - total)
                total = std::numeric_limits<std::size_t>::max();
            else
                total += amount;
        };
        for (const auto& [key, version] : checkpoint.referenced_graph_versions) {
            add(key.size());
            add(sizeof(version));
        }
        for (const auto& state : checkpoint.pending) {
            add(sizeof(state));
            add(state.guard.size());
            add(state.ranges.size() * sizeof(GlobalDfgBitRange));
            add(state.call_chain.size() * sizeof(GlobalDfgCallSiteId));
        }
        for (const auto& key : checkpoint.visited)
            add(key.size());
        for (const auto& load : checkpoint.memory_load_flows) {
            add(load.first.size());
            add(sizeof(load.second));
            add(load.second.routes.size() * sizeof(GlobalDfgSliceEdge));
            add(load.second.resolution.alternatives.size() * sizeof(GlobalDfgResolutionAlternative));
        }
        for (const auto& edge : checkpoint.raw_slice.edges) {
            add(sizeof(edge));
            add(edge.guard.size());
            add(edge.call_chain.size() * sizeof(GlobalDfgCallSiteId));
        }
        add(checkpoint.raw_slice.nodes.size() * sizeof(GlobalDfgNodeRef));
        return total;
    }

    /// Adds explicit frontier evidence when pending work cannot be retained for a later page.
    /// @param checkpoint Traversal whose exact worklist would otherwise be abandoned silently.
    /// @param reason Stable cache or size-limit reason exposed to the client.
    /// @return No value; every queued state is represented as an unresolved continuation frontier.
    static void mark_value_flow_cursor_unavailable(ValueFlowTraversalCheckpoint& checkpoint,
                                                   std::string_view reason) {
        const bool has_pending_state = !checkpoint.pending.empty();
        for (const auto& state : checkpoint.pending)
            append_frontier(checkpoint.result.frontiers, checkpoint.result.frontiers_truncated,
                            GlobalDfgTraversalFrontier{state.value, state.ranges, std::string{reason}, state.guard,
                                                      state.call_chain, state.certainty});
        if (!has_pending_state)
            append_frontier(checkpoint.result.frontiers, checkpoint.result.frontiers_truncated,
                            GlobalDfgTraversalFrontier{checkpoint.root_ref, checkpoint.initial_ranges,
                                                      std::string{reason}, "unknown", {},
                                                      GlobalDfgProofState::unknown});
        checkpoint.result.incomplete = true;
        if (checkpoint.result.incomplete_reason.empty())
            checkpoint.result.incomplete_reason = reason;
        checkpoint.pending.clear();
        checkpoint.work_complete = true;
        checkpoint.paused_for_page = false;
    }

    /// Installs a first semantic-work page within bounded session and byte budgets.
    /// @param checkpoint Initialized checkpoint after the requested amount of semantic work.
    /// @param limit Maximum records returned independently for nodes, transitions, and frontiers.
    /// @return First page, with exact pending-state evidence if continuation cannot be retained.
    [[nodiscard]] GlobalDfgValueFlowPage begin_value_flow_page(ValueFlowTraversalCheckpoint checkpoint,
                                                               std::size_t limit) const {
        auto page = make_value_flow_page(checkpoint.result, 0U, 0U, 0U, limit,
                                        !checkpoint.pending.empty(), checkpoint.last_page_work_items);
        ValueFlowCursorSession session;
        session.checkpoint = std::move(checkpoint);
        session.next_node_index = page.nodes.size();
        session.next_transition_index = page.transitions.size();
        session.next_frontier_index = page.frontiers.size();
        if (!page.has_more)
            return page;

        auto estimated_bytes = estimate_value_flow_checkpoint_bytes(session.checkpoint);
        const auto first_unavailable_frontier = session.checkpoint.result.frontiers.size();
        std::lock_guard lock{value_flow_cursor_mutex_};
        if (maximum_value_flow_cursor_sessions_ == 0U || maximum_value_flow_cursor_bytes_ == 0U) {
            mark_value_flow_cursor_unavailable(session.checkpoint, "cursor_cache_disabled");
            page.continuation_unavailable_reason = "cursor_cache_disabled";
        } else if (estimated_bytes > maximum_value_flow_cursor_bytes_) {
            mark_value_flow_cursor_unavailable(session.checkpoint, "cursor_checkpoint_exceeds_retention_budget");
            page.continuation_unavailable_reason = "cursor_checkpoint_exceeds_retention_budget";
        }
        if (!page.continuation_unavailable_reason.empty()) {
            const auto& result = session.checkpoint.result;
            auto frontier_index = first_unavailable_frontier;
            for (; frontier_index < result.frontiers.size() && page.frontiers.size() < limit; ++frontier_index)
                page.frontiers.push_back(result.frontiers[frontier_index]);
            page.frontiers_truncated = page.frontiers_truncated || frontier_index < result.frontiers.size();
            page.total_node_count = static_cast<std::uint64_t>(result.nodes.size());
            page.total_transition_count = static_cast<std::uint64_t>(result.transitions.size());
            page.total_frontier_count = static_cast<std::uint64_t>(result.frontiers.size());
            page.incomplete = result.incomplete;
            page.incomplete_reason = result.incomplete_reason;
            page.has_more = false;
            return page;
        }

        while (!value_flow_cursor_sessions_.empty() &&
               (value_flow_cursor_sessions_.size() >= maximum_value_flow_cursor_sessions_ ||
                estimated_bytes > maximum_value_flow_cursor_bytes_ - value_flow_cursor_bytes_)) {
            const auto oldest = std::ranges::min_element(value_flow_cursor_sessions_, {}, [](const auto& item) {
                return item.second.last_access_sequence;
            });
            if (oldest == value_flow_cursor_sessions_.end())
                break;
            const auto evicted_bytes = oldest->second.estimated_bytes;
            value_flow_cursor_bytes_ -= oldest->second.estimated_bytes;
            value_flow_cursor_sessions_.erase(oldest);
            telemetry::log(telemetry::Severity::debug, "global_dfg",
                           "Value-flow cursor session evicted to satisfy its bounded retention policy",
                           std::array{telemetry::Field{"recode.global_dfg.value_flow.cursor.eviction_reason",
                                                       std::string{"new_session_admission"}},
                                      telemetry::Field{"recode.global_dfg.value_flow.cursor.evicted_bytes",
                                                       static_cast<std::int64_t>(evicted_bytes)},
                                      telemetry::Field{"recode.global_dfg.value_flow.cursor.active_sessions",
                                                       static_cast<std::int64_t>(value_flow_cursor_sessions_.size())}});
        }
        if (value_flow_cursor_sessions_.size() >= maximum_value_flow_cursor_sessions_ ||
            estimated_bytes > maximum_value_flow_cursor_bytes_ - value_flow_cursor_bytes_ ||
            next_value_flow_cursor_session_ == 0U) {
            const auto first_unavailable_frontier = session.checkpoint.result.frontiers.size();
            mark_value_flow_cursor_unavailable(session.checkpoint, "cursor_retention_budget_exhausted");
            page.continuation_unavailable_reason = "cursor_retention_budget_exhausted";
            const auto& result = session.checkpoint.result;
            auto frontier_index = first_unavailable_frontier;
            for (; frontier_index < result.frontiers.size() && page.frontiers.size() < limit; ++frontier_index)
                page.frontiers.push_back(result.frontiers[frontier_index]);
            page.frontiers_truncated = page.frontiers_truncated || frontier_index < result.frontiers.size();
            page.total_node_count = static_cast<std::uint64_t>(result.nodes.size());
            page.total_transition_count = static_cast<std::uint64_t>(result.transitions.size());
            page.total_frontier_count = static_cast<std::uint64_t>(result.frontiers.size());
            page.incomplete = result.incomplete;
            page.incomplete_reason = result.incomplete_reason;
            page.has_more = false;
            return page;
        }

        const auto identity = next_value_flow_cursor_session_++;
        session.estimated_bytes = estimated_bytes;
        session.last_access_sequence = ++value_flow_cursor_lru_sequence_;
        const auto snapshot = session.checkpoint.result.target_snapshot_version;
        const auto forward = session.checkpoint.forward;
        value_flow_cursor_bytes_ += estimated_bytes;
        value_flow_cursor_sessions_.emplace(identity, std::move(session));
        page.next_cursor = GlobalDfgValueFlowCursor{
            cursor_service_identity_, identity, snapshot, forward,
            static_cast<std::uint64_t>(page.nodes.size()), static_cast<std::uint64_t>(page.transitions.size()),
            static_cast<std::uint64_t>(page.frontiers.size()), 1U};
        return page;
    }

    /// Continues one bounded semantic work page from a non-replayed service-local checkpoint.
    /// @param cursor Opaque identity, direction, snapshot, output offsets, and expected page sequence.
    /// @param limit Maximum nodes, transitions, and frontiers returned independently.
    /// @param work_items Maximum unique semantic states expanded in this continuation.
    /// @return Newly available records and a refreshed cursor, or a typed stale/expired-cursor error.
    [[nodiscard]] Result<GlobalDfgValueFlowPage> continue_value_flow_page(
        const GlobalDfgValueFlowCursor& cursor, std::size_t limit, std::size_t work_items) const {
        // Keep lock ordering identical to the first-page path: graph snapshot first, cursor cache second.
        std::shared_lock graph_lock{mutex_};
        std::lock_guard cursor_lock{value_flow_cursor_mutex_};
        const auto found = value_flow_cursor_sessions_.find(cursor.session_identity);
        if (found == value_flow_cursor_sessions_.end())
            return std::unexpected(Error::make(
                DiagnosticCode::resource_unavailable, "Global DFG value-flow cursor has expired",
                "Restart the traversal; its bounded semantic worklist was evicted or already exhausted."));
        auto& session = found->second;
        auto& checkpoint = session.checkpoint;
        if (cursor.target_snapshot_version != checkpoint.result.target_snapshot_version ||
            cursor.forward != checkpoint.forward || cursor.next_node_index != session.next_node_index ||
            cursor.next_transition_index != session.next_transition_index ||
            cursor.next_frontier_index != session.next_frontier_index ||
            cursor.page_sequence != session.next_page_sequence)
            return std::unexpected(Error::make(
                DiagnosticCode::conflict, "Global DFG value-flow cursor context was altered or replayed",
                "Continue with the exact cursor returned by the immediately preceding page."));

        for (const auto& [key, version] : checkpoint.referenced_graph_versions) {
            const auto graph = functions_.find(key);
            if (graph == functions_.end() || graph->second->graph_version != version)
                return std::unexpected(Error::make(
                    DiagnosticCode::conflict, "Global DFG value-flow cursor graph snapshot is stale",
                    "Restart the traversal after rebuilding a graph used by its original worklist."));
        }
        static_cast<void>(value_flow_locked(checkpoint.origin, checkpoint.policy, checkpoint.forward,
                                            &checkpoint, work_items));
        auto page = make_value_flow_page(checkpoint.result, session.next_node_index,
                                         session.next_transition_index, session.next_frontier_index, limit,
                                         !checkpoint.pending.empty(), checkpoint.last_page_work_items);
        session.next_node_index += page.nodes.size();
        session.next_transition_index += page.transitions.size();
        session.next_frontier_index += page.frontiers.size();
        if (page.has_more) {
            auto retained_without_current = value_flow_cursor_bytes_ - session.estimated_bytes;
            const auto updated_bytes = estimate_value_flow_checkpoint_bytes(checkpoint);
            while (updated_bytes <= maximum_value_flow_cursor_bytes_ &&
                   updated_bytes > maximum_value_flow_cursor_bytes_ - retained_without_current &&
                   value_flow_cursor_sessions_.size() > 1U) {
                auto oldest = value_flow_cursor_sessions_.end();
                for (auto candidate = value_flow_cursor_sessions_.begin();
                     candidate != value_flow_cursor_sessions_.end(); ++candidate) {
                    if (candidate == found)
                        continue;
                    if (oldest == value_flow_cursor_sessions_.end() ||
                        candidate->second.last_access_sequence < oldest->second.last_access_sequence)
                        oldest = candidate;
                }
                if (oldest == value_flow_cursor_sessions_.end())
                    break;
                const auto evicted_bytes = oldest->second.estimated_bytes;
                value_flow_cursor_bytes_ -= evicted_bytes;
                retained_without_current -= evicted_bytes;
                value_flow_cursor_sessions_.erase(oldest);
                telemetry::log(telemetry::Severity::debug, "global_dfg",
                               "Older value-flow cursor evicted to retain the active continuation",
                               std::array{telemetry::Field{"recode.global_dfg.value_flow.cursor.eviction_reason",
                                                           std::string{"active_checkpoint_growth"}},
                                          telemetry::Field{"recode.global_dfg.value_flow.cursor.evicted_bytes",
                                                           static_cast<std::int64_t>(evicted_bytes)},
                                          telemetry::Field{"recode.global_dfg.value_flow.cursor.active_sessions",
                                                           static_cast<std::int64_t>(value_flow_cursor_sessions_.size())}});
            }
            if (updated_bytes > maximum_value_flow_cursor_bytes_ - retained_without_current) {
                mark_value_flow_cursor_unavailable(checkpoint, "cursor_retention_budget_exhausted");
                page.continuation_unavailable_reason = "cursor_retention_budget_exhausted";
                page.has_more = false;
                // The new frontier can follow this page's original range, so append it before the final output copy.
                const auto unavailable = make_value_flow_page(
                    checkpoint.result, session.next_node_index, session.next_transition_index,
                    session.next_frontier_index, limit, false, 0U);
                page.frontiers.insert(page.frontiers.end(), unavailable.frontiers.begin(), unavailable.frontiers.end());
                page.total_frontier_count = unavailable.total_frontier_count;
                page.incomplete = unavailable.incomplete;
                page.incomplete_reason = unavailable.incomplete_reason;
                value_flow_cursor_bytes_ -= session.estimated_bytes;
                value_flow_cursor_sessions_.erase(found);
                return page;
            }
            value_flow_cursor_bytes_ = retained_without_current + updated_bytes;
            session.estimated_bytes = updated_bytes;
            session.last_access_sequence = ++value_flow_cursor_lru_sequence_;
            ++session.next_page_sequence;
            page.next_cursor = GlobalDfgValueFlowCursor{
                cursor_service_identity_, cursor.session_identity, checkpoint.result.target_snapshot_version,
                checkpoint.forward, static_cast<std::uint64_t>(session.next_node_index),
                static_cast<std::uint64_t>(session.next_transition_index),
                static_cast<std::uint64_t>(session.next_frontier_index), session.next_page_sequence};
        } else {
            value_flow_cursor_bytes_ -= session.estimated_bytes;
            value_flow_cursor_sessions_.erase(found);
        }
        return page;
    }

    /// Records bounded page and cursor outcome attributes without exporting full graph identities.
    /// @param span Active page-query span receiving aggregate lifecycle measurements.
    /// @param page Page whose stable counts and completeness are recorded.
    /// @return No value; only bounded counts, direction-neutral state, and reason categories are emitted.
    static void annotate_value_flow_page(telemetry::Span& span, const GlobalDfgValueFlowPage& page) {
        span.attribute("recode.global_dfg.value_flow.page.node_count",
                       static_cast<std::int64_t>(page.nodes.size()));
        span.attribute("recode.global_dfg.value_flow.page.transition_count",
                       static_cast<std::int64_t>(page.transitions.size()));
        span.attribute("recode.global_dfg.value_flow.page.frontier_count",
                       static_cast<std::int64_t>(page.frontiers.size()));
        span.attribute("recode.global_dfg.value_flow.page.total_node_count",
                       static_cast<std::int64_t>(page.total_node_count));
        span.attribute("recode.global_dfg.value_flow.page.total_transition_count",
                       static_cast<std::int64_t>(page.total_transition_count));
        span.attribute("recode.global_dfg.value_flow.page.total_frontier_count",
                       static_cast<std::int64_t>(page.total_frontier_count));
        span.attribute("recode.global_dfg.value_flow.page.frontiers_truncated", page.frontiers_truncated);
        span.attribute("recode.global_dfg.value_flow.page.visited_states",
                       static_cast<std::int64_t>(page.visited_states));
        span.attribute("recode.global_dfg.value_flow.page.work_items_processed",
                       static_cast<std::int64_t>(page.work_items_processed));
        span.attribute("recode.global_dfg.value_flow.page.has_more", page.has_more);
        span.attribute("recode.global_dfg.value_flow.page.has_next", page.next_cursor.has_value());
        span.attribute("recode.global_dfg.value_flow.page.more_data_without_cursor",
                       !page.continuation_unavailable_reason.empty());
        span.attribute("recode.global_dfg.value_flow.page.continuation_unavailable_reason",
                       page.continuation_unavailable_reason);
        span.attribute("recode.global_dfg.value_flow.page.incomplete", page.incomplete);
        span.attribute("recode.global_dfg.value_flow.page.incomplete_reason", page.incomplete_reason);
        span.result(page.incomplete || !page.continuation_unavailable_reason.empty() ? "partial" : "ok");
    }

    /// Resolves one bit-range query using canonical operations, existing slice context, and bounded value states.
    /// @param origin Persistent value and optional least-significant-bit selection.
    /// @param policy Shared query limits and non-payload dependency switches.
    /// @param forward Selects consumers when true and origins when false.
    /// @param checkpoint Optional resumable state; null preserves the materialized all-work behavior.
    /// @param maximum_work_items Maximum distinct semantic states for one page, or zero for no page limit.
    /// @return Semantic transitions with range mappings, guards, and canonical operation witnesses.
    [[nodiscard]] GlobalDfgValueFlowResult value_flow_locked(GlobalDfgValueFlowOrigin origin,
                                                             const GlobalDfgValueFlowPolicy& policy,
                                                             bool forward,
                                                             ValueFlowTraversalCheckpoint* checkpoint = nullptr,
                                                             std::size_t maximum_work_items = 0U) const;

    /// Replaces one target overlay and refreshes only the reverse edges owned by that transfer.
    /// @param call_site Stable boundary identity that owns the new target set.
    /// @param candidates Function identities supplied by an in-process caller.
    /// @param candidate_entries Function entry addresses supplied by external analysis.
    /// @param residual_unknown_target True when an unlisted target/effect can still occur.
    /// @param source_change_sequence Ordered producer watermark to retain, or empty for legacy unordered updates.
    /// @return New target-set revision and the number of reverse caller links changed.
    /// @pre The caller holds the graph-state mutex and has serialized publication.
    [[nodiscard]] std::pair<std::uint64_t, std::size_t> publish_call_target_set_locked(
        std::string_view call_site, std::vector<FunctionKey> candidates, std::vector<Address> candidate_entries,
        bool residual_unknown_target, std::optional<std::uint64_t> source_change_sequence = {}) {
        auto& target_set = target_sets_[std::string{call_site}];
        target_set.candidates = std::move(candidates);
        target_set.candidate_entries = std::move(candidate_entries);
        target_set.residual_unknown = residual_unknown_target;
        target_set.source_change_sequence = source_change_sequence;
        target_set.version = ++next_target_revision_;
        const auto reverse_link_delta = refresh_incoming_site_locked(call_site);
        ++target_snapshot_version_;
        return {target_set.version, reverse_link_delta};
    }

    /// Checks sequence ordering and exact-payload replay for one serialized target-row mutation.
    /// @param call_site Stable call boundary whose current target row is protected by the caller-held graph mutex.
    /// @param candidates Canonicalized in-process function targets requested by the producer.
    /// @param candidate_entries Address-only targets requested by the producer.
    /// @param residual_unknown_target Whether unlisted target effects remain possible.
    /// @param source_change_sequence Optional producer sequence; absent values preserve legacy overwrite semantics.
    /// @return Current row revision for an idempotent replay or unchanged higher-sequence payload; empty when publish
    ///         must proceed. A failed result identifies a stale or conflicting sequence without changing target facts.
    [[nodiscard]] Result<std::optional<std::uint64_t>> inspect_target_sequence_locked(
        std::string_view call_site, const std::vector<FunctionKey>& candidates,
        const std::vector<Address>& candidate_entries, bool residual_unknown_target,
        std::optional<std::uint64_t> source_change_sequence) {
        if (!source_change_sequence)
            return std::optional<std::uint64_t>{};
        const auto current = target_sets_.find(std::string{call_site});
        if (current == target_sets_.end() || !current->second.source_change_sequence)
            return std::optional<std::uint64_t>{};

        const auto previous_sequence = *current->second.source_change_sequence;
        const bool identical_payload = same_target_payload(current->second, candidates, candidate_entries,
                                                           residual_unknown_target);
        if (*source_change_sequence < previous_sequence ||
            (*source_change_sequence == previous_sequence && !identical_payload)) {
            return std::unexpected(Error::make(
                DiagnosticCode::conflict,
                "Call target producer sequence is stale or was reused for different target facts",
                "Read the current call-target snapshot and publish a changed target set with a larger producer sequence."));
        }
        if (*source_change_sequence == previous_sequence || identical_payload) {
            // A newer sequence may attest unchanged facts; advance only its watermark without invalidating semantic
            // consumers whose target membership and completeness did not change.
            current->second.source_change_sequence = source_change_sequence;
            return std::optional<std::uint64_t>{current->second.version};
        }
        return std::optional<std::uint64_t>{};
    }

    /// Compares target membership independent of producer vector ordering.
    /// @param current Previously published target row protected by the graph-state mutex.
    /// @param candidates Proposed function targets.
    /// @param candidate_entries Proposed address-only targets.
    /// @param residual_unknown_target Proposed residual-target completeness bit.
    /// @return True only when candidate identities, entry addresses, and residual state all match exactly as sets.
    [[nodiscard]] static bool same_target_payload(const CallTargetSet& current,
                                                  const std::vector<FunctionKey>& candidates,
                                                  const std::vector<Address>& candidate_entries,
                                                  bool residual_unknown_target) {
        if (current.residual_unknown != residual_unknown_target)
            return false;
        std::vector<std::string> current_keys;
        std::vector<std::string> proposed_keys;
        current_keys.reserve(current.candidates.size());
        proposed_keys.reserve(candidates.size());
        for (const auto& function : current.candidates)
            current_keys.push_back(function_key(function));
        for (const auto& function : candidates)
            proposed_keys.push_back(function_key(function));
        std::ranges::sort(current_keys);
        std::ranges::sort(proposed_keys);
        if (current_keys != proposed_keys)
            return false;
        auto current_entries = current.candidate_entries;
        auto proposed_entries = candidate_entries;
        std::ranges::sort(current_entries);
        std::ranges::sort(proposed_entries);
        return current_entries == proposed_entries;
    }

    /// Compares complete producer snapshots independent of fact and candidate ordering.
    /// @param current Previously published rows belonging to one producer.
    /// @param proposed Canonicalized replacement rows validated before publication.
    /// @return True when sites, function identities, addresses, and uncertainty match exactly.
    [[nodiscard]] static bool same_analysis_target_rows(
        const std::unordered_map<std::string, AnalysisCallTargetRow>& current,
        const std::unordered_map<std::string, AnalysisCallTargetRow>& proposed) {
        if (current.size() != proposed.size())
            return false;
        for (const auto& [site, current_row] : current) {
            const auto proposed_row = proposed.find(site);
            if (proposed_row == proposed.end() ||
                current_row.residual_unknown != proposed_row->second.residual_unknown ||
                current_row.candidate_entries != proposed_row->second.candidate_entries ||
                current_row.candidates.size() != proposed_row->second.candidates.size())
                return false;
            for (std::size_t index = 0; index < current_row.candidates.size(); ++index) {
                if (function_key(current_row.candidates[index]) !=
                    function_key(proposed_row->second.candidates[index]))
                    return false;
            }
        }
        return true;
    }

    /// Builds the service's address-qualified returnability catalog from the retained rebuildable inputs.
    /// @return One compact no-return fact per stable function identity; the caller must hold the graph-state lock.
    [[nodiscard]] std::map<std::string, FunctionReturnabilityFact, std::less<>>
    function_returnability_catalog_locked() const {
        std::map<std::string, FunctionReturnabilityFact, std::less<>> result;
        for (const auto& [identity, input] : source_inputs_)
            result.emplace(identity, FunctionReturnabilityFact{input.function.key.entry, input.function.no_return});
        return result;
    }

    /// Replaces the compact no-return proof contribution for one function identity.
    /// @param previous Previously installed returnability fact, or empty when this identity is new.
    /// @param replacement New fact, or empty when the identity is being removed.
    /// @sideeffects Updates the per-address alias counts and their O(1) eligible-entry lookup set.
    /// @pre The graph-state mutex is held exclusively and previous matches the published source input.
    void replace_returnability_summary_locked(const std::optional<FunctionReturnabilityFact>& previous,
                                              const std::optional<FunctionReturnabilityFact>& replacement) {
        const auto update = [&](const FunctionReturnabilityFact& fact, bool add) {
            const auto key = function_entry_key(fact.entry.space.name(), fact.entry.offset);
            auto summary = no_return_entry_summaries_.find(key);
            if (add) {
                if (summary == no_return_entry_summaries_.end()) {
                    summary = no_return_entry_summaries_
                                 .emplace(key, FunctionEntryReturnabilitySummary{0U, 0U})
                                 .first;
                }
                adjust_returnability_summary(summary->second, fact, true);
            } else if (summary != no_return_entry_summaries_.end()) {
                adjust_returnability_summary(summary->second, fact, false);
                if (summary->second.identity_count == 0U) {
                    no_return_entry_summaries_.erase(summary);
                    known_no_return_entry_keys_.erase(key);
                    return;
                }
            }
            const auto current = no_return_entry_summaries_.find(key);
            if (current != no_return_entry_summaries_.end() && proves_no_return(current->second))
                known_no_return_entry_keys_.insert(key);
            else
                known_no_return_entry_keys_.erase(key);
        };
        if (previous)
            update(*previous, false);
        if (replacement)
            update(*replacement, true);
    }

    /// Rebuilds the compact alias-safe no-return index after an atomic function batch.
    /// @return No value; every retained source input contributes once to its address summary.
    /// @sideeffects Replaces the summary map and eligible-entry set while the graph-state mutex is held exclusively.
    void rebuild_no_return_summary_index_locked() {
        no_return_entry_summaries_.clear();
        known_no_return_entry_keys_.clear();
        for (const auto& [identity, input] : source_inputs_) {
            const auto& entry = input.function.key.entry;
            const auto key = function_entry_key(entry.space.name(), entry.offset);
            auto& summary = no_return_entry_summaries_[key];
            static_cast<void>(identity);
            adjust_returnability_summary(summary, FunctionReturnabilityFact{entry, input.function.no_return}, true);
        }
        for (const auto& [key, summary] : no_return_entry_summaries_) {
            if (proves_no_return(summary))
                known_no_return_entry_keys_.insert(key);
        }
    }

    /// Reserves a globally unique graph revision no lower than the caller's source body revision.
    /// @param minimum_revision Minimum requested source revision.
    /// @return Unique revision used to scope IDs in the next built graph.
    std::uint64_t reserve_graph_version(std::uint64_t minimum_revision) {
        auto current = next_graph_version_.load(std::memory_order_relaxed);
        while (true) {
            auto selected = std::max(current, minimum_revision);
            if (next_graph_version_.compare_exchange_weak(current, selected + 1U, std::memory_order_relaxed))
                return selected;
        }
    }

    /// Returns a bounded typed diagnostic for a missing function graph.
    /// @return Resource diagnostic suitable for service and RPC error translation.
    [[nodiscard]] static Error missing_function_error() {
        return Error::make(DiagnosticCode::resource_unavailable,
                           "Global DFG function graph is not installed",
                           "Build the exact function from a Low P-code snapshot before querying it.");
    }

    /// Returns a bounded typed diagnostic for a missing call boundary.
    /// @return Resource diagnostic suitable for service and RPC error translation.
    [[nodiscard]] static Error missing_call_error() {
        return Error::make(DiagnosticCode::resource_unavailable,
                           "Global DFG call boundary is not installed",
                           "Use a call-site ID from an installed local function graph.");
    }

    /// Returns a bounded typed diagnostic for an absent operation identity.
    /// @return Input diagnostic suitable for service and RPC error translation.
    [[nodiscard]] static Error missing_operation_error() {
        return Error::make(DiagnosticCode::invalid_argument,
                           "Global DFG operation identity is not present in this graph",
                           "Use an operation ID from the exact graph revision returned by the service.");
    }

    /// Returns a bounded typed diagnostic for an absent memory-access identity.
    /// @return Input diagnostic suitable for service and RPC error translation.
    [[nodiscard]] static Error missing_access_error() {
        return Error::make(DiagnosticCode::invalid_argument,
                           "Global DFG memory access identity is not present in this graph",
                           "Use a memory access ID from the exact local graph returned by the service.");
    }

    /// Creates an actionable diagnostic when a caller's immutable graph or target handle is stale.
    /// @param revision_kind Stable revision category exposed by the query contract.
    /// @param expected Revision captured when the caller retained its node or snapshot handle.
    /// @param actual Current revision used by the service at query entry.
    /// @return Invalid-argument diagnostic that prevents silent reinterpretation of stale identities.
    [[nodiscard]] static Error stale_revision_error(std::string_view revision_kind, std::uint64_t expected,
                                                    std::uint64_t actual) {
        return Error::make(DiagnosticCode::invalid_argument,
                           "Global DFG query references a stale " + std::string{revision_kind} + " revision",
                           "Refresh the graph or call-target snapshot; expected revision " +
                               std::to_string(expected) + ", current revision is " + std::to_string(actual) + ".");
    }

    /// Computes the blocks executable from this graph's explicit synthetic entry edges.
    /// @param graph Immutable local CFG whose reachable block identities are requested.
    /// @return Stable block IDs reachable by following known in-function CFG edge destinations.
    /// @post Unknown and external destinations are not invented as local blocks; callers retain CFG uncertainty.
    [[nodiscard]] static std::unordered_set<GlobalDfgId> reachable_block_ids(
        const GlobalDfgLocalGraph& graph) {
        std::unordered_map<GlobalDfgId, std::vector<GlobalDfgId>> successors;
        std::deque<GlobalDfgId> pending;
        for (const auto& edge : graph.cfg_edges) {
            if (!edge.destination || *edge.destination == 0U || *edge.destination > graph.blocks.size())
                continue;
            if (edge.source == 0U)
                pending.push_back(*edge.destination);
            else if (edge.source <= graph.blocks.size())
                successors[edge.source].push_back(*edge.destination);
        }

        std::unordered_set<GlobalDfgId> reachable;
        while (!pending.empty()) {
            const auto block = pending.front();
            pending.pop_front();
            if (!reachable.insert(block).second)
                continue;
            if (const auto found = successors.find(block); found != successors.end())
                pending.insert(pending.end(), found->second.begin(), found->second.end());
        }
        return reachable;
    }

    /// Converts a proof category into its stable low-cardinality telemetry spelling.
    /// @param state Proof category selected by a local or effective input query.
    /// @return Stable category text safe for logs and spans.
    [[nodiscard]] static std::string_view proof_name(GlobalDfgProofState state) {
        switch (state) {
            case GlobalDfgProofState::proven_no:
                return "proven_no";
            case GlobalDfgProofState::may:
                return "may";
            case GlobalDfgProofState::must:
                return "must";
            case GlobalDfgProofState::unknown:
                return "unknown";
        }
        return "unknown";
    }

    /// Captures only call-target and callee-graph revisions reachable from one root graph.
    /// @param root Immutable function graph whose point query will be cached.
    /// @return Deterministic dependency signature; unrelated graph and target edits do not invalidate this query.
    [[nodiscard]] std::string target_dependency_signature_locked(
        const GlobalDfgLocalGraph& root, const GlobalDfgQueryPolicy& policy = {}) const {
        constexpr std::size_t maximum_dependency_functions = 16384U;
        std::set<std::string> visited;
        std::deque<std::string> pending{function_key(root.function)};
        std::string signature;
        const auto append = [&](std::string_view value) {
            signature.append(std::to_string(value.size()));
            signature.push_back(':');
            signature.append(value);
            signature.push_back(';');
        };
        if (policy.analysis_target_overlay) {
            append("analysis_overlay");
            append(policy.analysis_target_overlay->session_identity);
            append(std::to_string(policy.analysis_target_overlay->epoch));
        }

        while (!pending.empty()) {
            auto function = std::move(pending.front());
            pending.pop_front();
            if (!visited.insert(function).second)
                continue;
            if (visited.size() > maximum_dependency_functions) {
                // A pathological closure is still correct: the global revision becomes a conservative cache key.
                append("dependency_overflow");
                append(std::to_string(target_snapshot_version_));
                return signature;
            }
            const auto graph = functions_.find(function);
            if (graph == functions_.end()) {
                append("missing_function");
                append(function);
                continue;
            }

            append("function");
            append(function);
            append(std::to_string(graph->second->graph_version));
            for (const auto& boundary : graph->second->call_boundaries) {
                const auto [targets, residual, revision] = target_keys_locked(boundary.id, boundary, &policy);
                append("call");
                append(boundary.id);
                append(std::to_string(revision));
                append(residual ? "residual" : "exhaustive");
                for (const auto& target : targets) {
                    append(target);
                    pending.push_back(target);
                }
            }
        }
        return signature;
    }

    /// Builds a cache key that pins every query input and only its transitive call-target dependency closure.
    /// @param graph Immutable local graph whose operation/value IDs are queried.
    /// @param point Version-local operation and before/after position.
    /// @param location Exact storage or memory-content request.
    /// @param policy State, call-depth, alias, pointer, exit, and unknown-remainder options.
    /// @param target_dependencies Deterministic revision signature for reachable target links and callee graphs.
    /// @return Unambiguous value key; unrelated graph and target publications preserve reusable entries.
    [[nodiscard]] static std::string resolution_cache_key(
        const GlobalDfgLocalGraph& graph, const GlobalDfgProgramPoint& point,
        const GlobalDfgLocation& location, const GlobalDfgQueryPolicy& policy,
        std::string_view target_dependencies) {
        const auto memory_space = location.memory_space ? location.memory_space->name() : std::string{};
        return std::to_string(function_key(graph.function).size()) + ":" + function_key(graph.function) + "/" +
               std::to_string(graph.graph_version) + "/" + std::to_string(target_dependencies.size()) + ":" +
               std::string{target_dependencies} + "/" +
               std::to_string(point.operation) + "/" +
               std::to_string(static_cast<unsigned>(point.position)) + "/" + storage_key(location.storage) + "/" +
               std::to_string(location.memory_contents) + "/" + std::to_string(memory_space.size()) + ":" +
               memory_space + "/" + std::to_string(location.memory_base.has_value()) + "/" +
               (location.memory_base ? storage_key(*location.memory_base) : std::string{}) + "/" +
               std::to_string(location.memory_offset.value_or(0)) + "/" +
               std::to_string(policy.maximum_visited_states) + "/" +
               std::to_string(policy.maximum_call_depth) + "/" +
               std::to_string(policy.maximum_alias_candidates) + "/" +
               std::to_string(policy.maximum_pointer_dereference_depth) + "/" +
               std::to_string(static_cast<unsigned>(policy.exit_policy)) + "/" +
               std::to_string(policy.include_unknown_remainders) + "/" +
               std::to_string(policy.expected_graph_version.value_or(0U)) + "/" +
               std::to_string(policy.expected_target_snapshot_version.value_or(0U));
    }

    /// Identifies a reusable positive input-use proof inside one target-pinned traversal checkpoint.
    /// @param function Function whose input-use result may be reused.
    /// @param storage Exact machine-storage slice whose original bits are followed.
    /// @param policy Call-depth, alias, and exit interpretation retained by the owning traversal.
    /// @param target_snapshot_version Coherent target snapshot pinned by the owning traversal.
    /// @return Deterministic key that excludes the per-call work budget because a cached positive proof is complete.
    [[nodiscard]] static std::string effective_input_cache_key(
        const FunctionKey& function, const StorageLocation& storage, const GlobalDfgQueryPolicy& policy,
        std::uint64_t target_snapshot_version) {
        const auto key = function_key(function);
        return std::to_string(key.size()) + ":" + key + "/" + storage_key(storage) + "/" +
               std::to_string(target_snapshot_version) + "/" +
               std::to_string(policy.maximum_call_depth) + "/" +
               std::to_string(policy.maximum_alias_candidates) + "/" +
               std::to_string(policy.include_unknown_remainders) + "/" +
               std::to_string(static_cast<unsigned>(policy.exit_policy));
    }

    /// Inserts one completed result into a fixed-capacity FIFO cache for repeated point queries.
    /// @param key Fully versioned normalized query identity.
    /// @param result Completed value alternatives and their explicit incomplete status.
    /// @return No value; oldest cached point query is evicted when the fixed bound is reached.
    void cache_resolution(const std::string& key, const GlobalDfgResolutionResult& result) const {
        constexpr std::size_t maximum_cached_queries = 1024U;
        std::lock_guard cache_lock{resolution_cache_mutex_};
        if (resolution_cache_.contains(key))
            return;
        if (resolution_cache_order_.size() >= maximum_cached_queries) {
            resolution_cache_.erase(resolution_cache_order_.front());
            resolution_cache_order_.pop_front();
        }
        resolution_cache_order_.push_back(key);
        resolution_cache_.emplace(key, result);
    }

    /// Discards only call-target rows whose call sites disappeared with a replaced or removed graph.
    /// @return No value; target revisions for surviving call sites remain unchanged.
    void discard_orphaned_target_sets_locked() {
        std::set<std::string> live_sites;
        for (const auto& [key, graph] : functions_) {
            static_cast<void>(key);
            for (const auto& call : graph->call_boundaries)
                live_sites.insert(call.id);
        }
        std::erase_if(target_sets_, [&](const auto& entry) { return !live_sites.contains(entry.first); });
        std::erase_if(analysis_target_sets_by_site_,
                      [&](const auto& entry) { return !live_sites.contains(entry.first); });
        for (auto source = analysis_target_sources_.begin(); source != analysis_target_sources_.end();) {
            std::erase_if(source->second.rows,
                          [&](const auto& entry) { return !live_sites.contains(entry.first); });
            if (source->second.rows.empty())
                source = analysis_target_sources_.erase(source);
            else
                ++source;
        }
    }

    /// Removes producer rows owned by a caller before its old call-site IDs can be reused by a new body.
    /// @param owner_key Canonical identity of the function graph being replaced or removed.
    /// @return No value; the graph mutation's reverse-index rebuild observes only still-valid source facts.
    void invalidate_replaced_analysis_targets_locked(std::string_view owner_key) {
        const auto owner = functions_.find(std::string{owner_key});
        if (owner == functions_.end())
            return;
        std::set<std::string> retired_sites;
        for (const auto& call : owner->second->call_boundaries)
            retired_sites.insert(call.id);
        if (retired_sites.empty())
            return;
        for (auto source = analysis_target_sources_.begin(); source != analysis_target_sources_.end();) {
            for (const auto& site : retired_sites)
                source->second.rows.erase(site);
            if (source->second.rows.empty())
                source = analysis_target_sources_.erase(source);
            else
                ++source;
        }
        for (const auto& site : retired_sites)
            analysis_target_sets_by_site_.erase(site);
    }

    /// Invalidates explicit call-target facts owned by the graph whose body is about to be replaced.
    /// @param owner_key Canonical identity of the function being rebuilt.
    /// @return Number of call-site target overlays removed before publishing the replacement snapshot.
    [[nodiscard]] std::size_t invalidate_replaced_target_sets_locked(std::string_view owner_key) {
        const auto owner = functions_.find(std::string{owner_key});
        if (owner == functions_.end())
            return 0U;

        std::size_t invalidated = 0U;
        for (const auto& call : owner->second->call_boundaries)
            invalidated += target_sets_.erase(call.id);
        return invalidated;
    }

    /// Rejects stale or malformed immutable target views before any query consumes their rows.
    /// @param policy Query settings containing an optional analysis-owned target view.
    /// @return A diagnostic when the view has no identity/epoch or its base service revision is stale.
    [[nodiscard]] std::optional<Error> query_overlay_validation_error_locked(
        const GlobalDfgQueryPolicy& policy) const {
        const auto& overlay = policy.analysis_target_overlay;
        if (!overlay)
            return std::nullopt;
        if (overlay->session_identity.empty() || overlay->epoch == 0U)
            return Error::make(DiagnosticCode::invalid_argument,
                               "Analysis target overlay has no session identity or positive epoch",
                               "Create an immutable overlay with a stable session identity and a nonzero epoch.");
        if (overlay->source_target_snapshot_version != target_snapshot_version_)
            return Error::make(DiagnosticCode::conflict,
                               "Analysis target overlay was built from a stale Global DFG target snapshot",
                               "Refresh the pinned target snapshot and rebuild the overlay before querying.");
        return std::nullopt;
    }

    /// Converts a rejected overlay into a stable partial-result category for non-Result traversal APIs.
    /// @param error Validation diagnostic returned for a malformed or stale analysis-owned target view.
    /// @return Stable machine-readable reason that does not expose session IDs or diagnostic prose.
    [[nodiscard]] static std::string query_overlay_incomplete_reason(const Error& error) {
        return error.code == DiagnosticCode::conflict ? "stale_analysis_target_overlay"
                                                      : "invalid_analysis_target_overlay";
    }

    /// Computes candidate keys and residual status from explicit identity/address overlays or direct targets.
    /// @param site Stable call-site identity to resolve.
    /// @param boundary Raw call boundary whose constant target may identify a known function.
    /// @return Deduplicated candidate function keys, residual uncertainty, and target revision.
    [[nodiscard]] std::tuple<std::vector<std::string>, bool, std::uint64_t>
    target_keys_locked(std::string_view site, const GlobalDfgCallBoundary& boundary,
                       const GlobalDfgQueryPolicy* query_policy = nullptr) const {
        std::vector<std::string> keys;
        bool residual = true;
        std::uint64_t version = 0U;
        const auto external = target_sets_.find(std::string{site});
        if (external != target_sets_.end()) {
            residual = external->second.residual_unknown;
            version = external->second.version;
            for (const auto& target : external->second.candidates) {
                const auto key = function_key(target);
                keys.push_back(key);
                if (!functions_.contains(key))
                    residual = true;
            }
            for (const auto& entry : external->second.candidate_entries) {
                const auto indexed = functions_by_entry_.find(function_entry_key(entry.space.name(), entry.offset));
                if (indexed == functions_by_entry_.end()) {
                    // An externally discovered function may not have a decoded body yet; keep its effect unknown
                    // until graph publication makes this exact entry address resolvable.
                    residual = true;
                    continue;
                }
                keys.insert(keys.end(), indexed->second.begin(), indexed->second.end());
            }
        } else if (boundary.direct_target) {
            const auto target_space = boundary_target_space_locked(site);
            const auto indexed = functions_by_entry_.find(function_entry_key(target_space, *boundary.direct_target));
            if (indexed != functions_by_entry_.end())
                keys = indexed->second;
            residual = keys.empty();
        }

        // An immutable query overlay replaces service-wide derived-analysis rows for this query. The shared default
        // registry remains untouched, while caller-published target evidence above still participates as a base fact.
        const auto query_overlay = query_policy ? query_policy->analysis_target_overlay : nullptr;
        if (query_overlay) {
            if (query_overlay->source_target_snapshot_version != target_snapshot_version_ ||
                query_overlay->session_identity.empty() || query_overlay->epoch == 0U) {
                residual = true;
            } else if (const auto row = query_overlay->facts_by_call_site.find(std::string{site});
                       row != query_overlay->facts_by_call_site.end()) {
                // With no explicit/manual or direct base row, a complete session fact can resolve an otherwise
                // unknown indirect call. Existing external facts remain conservative alternatives under union.
                if (external == target_sets_.end() && !boundary.direct_target)
                    residual = row->second.residual_unknown;
                else
                    residual = residual || row->second.residual_unknown;
                version = std::max(version, query_overlay->epoch);
                for (const auto& target : row->second.candidates) {
                    const auto key = function_key(target);
                    keys.push_back(key);
                    if (!functions_.contains(key))
                        residual = true;
                }
                for (const auto& entry : row->second.candidate_entries) {
                    const auto indexed = functions_by_entry_.find(
                        function_entry_key(entry.space.name(), entry.offset));
                    if (indexed == functions_by_entry_.end()) {
                        residual = true;
                        continue;
                    }
                    keys.insert(keys.end(), indexed->second.begin(), indexed->second.end());
                }
            }
        } else if (const auto analysis_rows = analysis_target_sets_by_site_.find(std::string{site});
                   analysis_rows != analysis_target_sets_by_site_.end()) {
            // Default queries keep the legacy producer union. A query overlay intentionally avoids observing this
            // shared derived state, because another analysis session may have discovered different targets.
            // When no manual or direct target row exists, the producer rows are the only target evidence and their
            // completeness flags must determine residual uncertainty instead of inheriting the raw CALLIND default.
            if (external == target_sets_.end() && !boundary.direct_target)
                residual = false;
            for (const auto& [producer, row] : analysis_rows->second) {
                if (const auto source = analysis_target_sources_.find(producer);
                    source != analysis_target_sources_.end())
                    version = std::max(version, source->second.version);
                residual = residual || row.residual_unknown;
                for (const auto& target : row.candidates) {
                    const auto key = function_key(target);
                    keys.push_back(key);
                    if (!functions_.contains(key))
                        residual = true;
                }
                for (const auto& entry : row.candidate_entries) {
                    const auto indexed = functions_by_entry_.find(
                        function_entry_key(entry.space.name(), entry.offset));
                    if (indexed == functions_by_entry_.end()) {
                        residual = true;
                        continue;
                    }
                    keys.insert(keys.end(), indexed->second.begin(), indexed->second.end());
                }
            }
        }
        std::ranges::sort(keys);
        keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
        return {std::move(keys), residual, version};
    }

    /// Returns the code-space name of a raw direct target's owning call instruction.
    /// @param site Stable call-site identity whose graph supplies the address space.
    /// @return Code address-space name, or empty when the call owner cannot be located.
    [[nodiscard]] std::string boundary_target_space_locked(std::string_view site) const {
        const auto call = locate_call_locked(site);
        return call.boundary ? call.graph->function.entry.space.name() : std::string{};
    }

    /// Locates a call boundary through the stable inverse index while the service lock is held.
    /// @param site Stable call-site identity requested by a query or update.
    /// @return Owning immutable graph and its boundary pointer, or an empty location.
    [[nodiscard]] LocatedCall locate_call_locked(std::string_view site) const {
        const auto owner = call_site_owners_.find(std::string{site});
        if (owner == call_site_owners_.end())
            return {};
        const auto graph = functions_.find(owner->second);
        if (graph == functions_.end())
            return {};
        const auto index = graph->second->call_site_index.find(std::string{site});
        if (index == graph->second->call_site_index.end() || index->second >= graph->second->call_boundaries.size())
            return {};
        return LocatedCall{graph->second, &graph->second->call_boundaries[index->second]};
    }

    /// Indexes one absolute memory access so traversal can find overlapping locations without rescanning every graph.
    struct GlobalMemoryAccessIndexEntry final {
        /// Inclusive first byte of the constant-address memory interval.
        std::uint64_t first_byte{};
        /// Exclusive byte immediately after the interval.
        std::uint64_t end_byte{};
        /// Prefix maximum end used to skip ranges that cannot overlap a query's starting address.
        std::uint64_t prefix_max_end{};
        /// Canonical function-map key owning the immutable access record.
        std::string function_key;
        /// Stable ID of the graph-local LOAD or STORE operation.
        GlobalDfgId operation{};
        /// Stable access ID used to retrieve the access width and STORE content value.
        GlobalDfgId access_id{};
        /// True for a STORE, false for a LOAD.
        bool is_write{};
    };

    /// Rebuilds address, cross-function global-memory, and reverse-caller indexes after graph-set changes.
    /// @return No value; target-only updates use a bounded single-site delta instead of this full refresh.
    void rebuild_reverse_callers_locked() {
        functions_by_entry_.clear();
        direct_callers_by_entry_.clear();
        call_site_owners_.clear();
        incoming_calls_.clear();
        incoming_targets_by_site_.clear();
        global_memory_accesses_by_space_.clear();
        for (const auto& [caller_key, graph] : functions_) {
            functions_by_entry_[function_entry_key(graph->function.entry.space.name(),
                                                   graph->function.entry.offset)]
                .push_back(caller_key);
            const auto reachable_blocks = reachable_blocks_for_global_memory(*graph);
            for (const auto& access : graph->memory_accesses) {
                if (!access.memory_space)
                    continue;
                if (reachable_blocks) {
                    const auto operation_position = graph->operation_index.find(access.operation);
                    if (operation_position == graph->operation_index.end() ||
                        !reachable_blocks->contains(graph->operations[operation_position->second].parent_block))
                        continue;
                }
                const auto interval = absolute_memory_interval(access);
                if (!interval)
                    continue;
                global_memory_accesses_by_space_[access.memory_space->name()].push_back(
                    GlobalMemoryAccessIndexEntry{interval->first, interval->second, 0U, caller_key,
                                                  access.operation, access.id, access.is_write});
            }
        }
        for (auto& [space_name, entries] : global_memory_accesses_by_space_) {
            static_cast<void>(space_name);
            std::ranges::sort(entries, [](const auto& left, const auto& right) {
                return std::tie(left.first_byte, left.end_byte, left.function_key, left.operation) <
                       std::tie(right.first_byte, right.end_byte, right.function_key, right.operation);
            });
            std::uint64_t prefix_max_end = 0U;
            for (auto& entry : entries) {
                prefix_max_end = std::max(prefix_max_end, entry.end_byte);
                entry.prefix_max_end = prefix_max_end;
            }
        }
        for (auto& [entry, function_keys] : functions_by_entry_) {
            static_cast<void>(entry);
            std::ranges::sort(function_keys);
        }
        for (const auto& [caller_key, graph] : functions_) {
            static_cast<void>(caller_key);
            for (const auto& boundary : graph->call_boundaries) {
                call_site_owners_.insert_or_assign(boundary.id, function_key(graph->function));
                if (boundary.direct_target)
                    direct_callers_by_entry_[function_entry_key(graph->function.entry.space.name(),
                                                                 *boundary.direct_target)]
                        .push_back(function_key(graph->function));
                auto [targets, residual, version] = target_keys_locked(boundary.id, boundary);
                static_cast<void>(residual);
                static_cast<void>(version);
                for (const auto& target : targets) {
                    incoming_calls_[target].push_back(boundary.id);
                    incoming_targets_by_site_[boundary.id].push_back(target);
                }
            }
        }
        for (auto& [target, sites] : incoming_calls_) {
            static_cast<void>(target);
            std::ranges::sort(sites);
            sites.erase(std::unique(sites.begin(), sites.end()), sites.end());
        }
        for (auto& [entry, callers] : direct_callers_by_entry_) {
            static_cast<void>(entry);
            std::ranges::sort(callers);
            callers.erase(std::unique(callers.begin(), callers.end()), callers.end());
        }
    }

    /// Replaces reverse links for one updated target row and reports its bounded dependency delta.
    /// @param site Call boundary whose target set was just published.
    /// @return Number of caller-to-callee links added or removed for this one site.
    [[nodiscard]] std::size_t refresh_incoming_site_locked(std::string_view site) {
        const auto call = locate_call_locked(site);
        if (!call.boundary || !call.graph)
            return 0U;
        const auto [new_targets, residual, version] = target_keys_locked(site, *call.boundary);
        static_cast<void>(residual);
        static_cast<void>(version);
        const auto previous = incoming_targets_by_site_.find(std::string{site});
        const std::vector<std::string> empty;
        const auto& old_targets = previous == incoming_targets_by_site_.end() ? empty : previous->second;
        std::size_t changed = 0U;
        for (const auto& old_target : old_targets) {
            if (std::ranges::binary_search(new_targets, old_target))
                continue;
            const auto callers = incoming_calls_.find(old_target);
            if (callers == incoming_calls_.end())
                continue;
            std::erase(callers->second, std::string{site});
            if (callers->second.empty())
                incoming_calls_.erase(callers);
            ++changed;
        }
        for (const auto& new_target : new_targets) {
            if (std::ranges::binary_search(old_targets, new_target))
                continue;
            auto& callers = incoming_calls_[new_target];
            callers.push_back(std::string{site});
            std::ranges::sort(callers);
            callers.erase(std::unique(callers.begin(), callers.end()), callers.end());
            ++changed;
        }
        incoming_targets_by_site_.insert_or_assign(std::string{site}, new_targets);
        return changed;
    }

    /// Creates a portable symbolic value record for one persistent graph value.
    /// @param graph Immutable graph that owns the local value identity.
    /// @param value Persistent value record selected by the query.
    /// @return Symbolic result containing stable function, value, storage, and constant facts.
    [[nodiscard]] static GlobalDfgSymbolicValue symbolic_value(const GlobalDfgLocalGraph& graph,
                                                               const GlobalDfgValue& value) {
        GlobalDfgSymbolicValue symbolic;
        symbolic.kind = value.kind;
        symbolic.function = graph.function;
        symbolic.graph_version = graph.graph_version;
        symbolic.value_id = value.id;
        symbolic.storage = value.storage;
        symbolic.constant_value = value.constant_value;
        symbolic.detail = value.kind == GlobalDfgValueKind::local_entry ? "materialized local entry" : "local SSA value";
        if (value.kind == GlobalDfgValueKind::call_effect)
            symbolic.detail = "unresolved call effect";
        else if (value.kind == GlobalDfgValueKind::phi)
            symbolic.detail = "edge-indexed PHI";
        return symbolic;
    }

    /// Evaluates a finite constant-only SSA expression for safe concrete address substitution.
    /// @param graph Immutable graph that owns every visited SSA identity.
    /// @param value_id Value whose operation/PHI expression is checked.
    /// @param active_values Current recursion path used to reject cyclic PHIs.
    /// @return Exact unsigned bits for constants, copies, non-overflowing add/subtract, or equal constant PHIs.
    [[nodiscard]] static std::optional<std::uint64_t> evaluate_constant_value_locked(
        const GlobalDfgLocalGraph& graph, GlobalDfgId value_id, std::set<GlobalDfgId>& active_values) {
        if (!active_values.insert(value_id).second)
            return std::nullopt;
        const auto value = find_value(graph, value_id);
        if (value == graph.values.end()) {
            active_values.erase(value_id);
            return std::nullopt;
        }
        std::optional<std::uint64_t> result;
        if (value->kind == GlobalDfgValueKind::constant) {
            result = value->constant_value;
        } else if (value->kind == GlobalDfgValueKind::phi && !value->inputs.empty()) {
            bool equal_inputs = true;
            for (const auto input : value->inputs) {
                const auto input_value = evaluate_constant_value_locked(graph, input, active_values);
                if (!input_value || (result && result != input_value)) {
                    equal_inputs = false;
                    break;
                }
                result = input_value;
            }
            if (!equal_inputs)
                result.reset();
        } else if (value->kind == GlobalDfgValueKind::operation_output && value->defining_operation) {
            const auto operation = find_operation(graph, *value->defining_operation);
            if (operation != graph.operations.end() && operation->low_pcode.opcode == PcodeOpcode::copy &&
                operation->inputs.size() == 1U) {
                result = evaluate_constant_value_locked(graph, operation->inputs.front(), active_values);
            } else if (operation != graph.operations.end() && operation->inputs.size() == 2U &&
                       (operation->low_pcode.opcode == PcodeOpcode::int_add ||
                        operation->low_pcode.opcode == PcodeOpcode::int_sub)) {
                const auto left = evaluate_constant_value_locked(graph, operation->inputs[0], active_values);
                const auto right = evaluate_constant_value_locked(graph, operation->inputs[1], active_values);
                if (left && right) {
                    if (operation->low_pcode.opcode == PcodeOpcode::int_add &&
                        *left <= std::numeric_limits<std::uint64_t>::max() - *right)
                        result = *left + *right;
                    else if (operation->low_pcode.opcode == PcodeOpcode::int_sub && *left >= *right)
                        result = *left - *right;
                }
            }
        }
        active_values.erase(value_id);
        return result;
    }

    /// Creates a non-persistent symbolic entry for a transit-only function input.
    /// @param function Function whose incoming state is requested lazily.
    /// @param storage Exact machine storage slice being forwarded through the function.
    /// @return Symbolic entry that consumes no local graph value ID.
    [[nodiscard]] static GlobalDfgSymbolicValue implicit_entry(const FunctionKey& function,
                                                               const StorageLocation& storage) {
        GlobalDfgSymbolicValue value;
        value.kind = GlobalDfgValueKind::local_entry;
        value.function = function;
        value.storage = storage;
        value.detail = "ImplicitEntryRef; no persistent local node";
        return value;
    }

    /// Removes explicit Unknown rows only when the public caller opts out, while preserving incompleteness metadata.
    /// @param result Completed resolver result whose alternatives are about to cross the service boundary.
    /// @param policy Query policy that selects whether unknown remainders are returned as rows.
    /// @return No value; omitted uncertainty stays visible through the result flag and stable reason code.
    static void apply_unknown_remainder_policy(GlobalDfgResolutionResult& result,
                                               const GlobalDfgQueryPolicy& policy) {
        if (policy.include_unknown_remainders)
            return;
        const auto old_size = result.alternatives.size();
        std::erase_if(result.alternatives, [](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::unknown;
        });
        if (result.alternatives.size() != old_size) {
            result.has_unresolved_remainder = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = "unknown_remainders_omitted_by_policy";
        }
    }

    /// Applies the explicit unknown-row policy to slice explanations without hiding their incomplete status.
    /// @param result Bounded slice whose symbolic alternatives are returned to a client.
    /// @param policy Query policy selecting explicit Unknown alternatives.
    /// @return No value; omission is represented by the slice's incomplete flag and reason.
    static void apply_unknown_remainder_policy(GlobalDfgSliceResult& result,
                                               const GlobalDfgQueryPolicy& policy) {
        if (policy.include_unknown_remainders)
            return;
        const auto old_size = result.alternatives.size();
        std::erase_if(result.alternatives, [](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::unknown;
        });
        if (result.alternatives.size() != old_size) {
            result.incomplete = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = "unknown_remainders_omitted_by_policy";
        }
    }

    /// Creates a bounded unresolved alternative tied to a known function and storage slice.
    /// @param function Function whose state could not be resolved.
    /// @param storage Requested machine storage.
    /// @param reason Sanitized category explaining the incomplete relation.
    /// @return Unknown value alternative with no raw binary or user payload.
    [[nodiscard]] static GlobalDfgResolutionAlternative unknown_alternative(
        const FunctionKey& function, const StorageLocation& storage, std::string reason) {
        GlobalDfgSymbolicValue value;
        value.kind = GlobalDfgValueKind::unknown;
        value.function = function;
        value.storage = storage;
        value.detail = std::move(reason);
        return GlobalDfgResolutionAlternative{std::move(value), "unknown", GlobalDfgProofState::unknown, {}};
    }

    /// Adds one alternative unless an equivalent value/guard pair is already present.
    /// @param result Accumulator whose candidate alternatives are kept unique.
    /// @param alternative Guarded value to append.
    void append_alternative(GlobalDfgResolutionResult& result,
                            GlobalDfgResolutionAlternative alternative) const {
        const auto duplicate = std::ranges::find_if(result.alternatives, [&](const auto& current) {
            return current.value.kind == alternative.value.kind && current.value.function == alternative.value.function &&
                   current.value.value_id == alternative.value.value_id &&
                   current.value.constant_value == alternative.value.constant_value &&
                   current.value.storage == alternative.value.storage && current.guard == alternative.guard &&
                   current.value.detail == alternative.value.detail &&
                   current.value.memory_components == alternative.value.memory_components &&
                   current.value.memory_reaches_entry == alternative.value.memory_reaches_entry;
        });
        if (duplicate == result.alternatives.end())
            result.alternatives.push_back(std::move(alternative));
    }

    /// Finds the local operation position by graph identity.
    /// @param graph Local graph searched for one operation.
    /// @param operation Operation identity to find.
    /// @return Pair of owning block and operation ordinal, or no value when absent.
    [[nodiscard]] static std::optional<std::pair<GlobalDfgId, std::size_t>>
    operation_position(const GlobalDfgLocalGraph& graph, GlobalDfgId operation) {
        const auto block = graph.operation_blocks.find(operation);
        const auto ordinal = graph.operation_ordinals.find(operation);
        if (block == graph.operation_blocks.end() || ordinal == graph.operation_ordinals.end() ||
            block->second == 0U || block->second > graph.blocks.size() ||
            ordinal->second >= graph.blocks[static_cast<std::size_t>(block->second - 1U)].operations.size())
            return std::nullopt;
        const auto& block_operations = graph.blocks[static_cast<std::size_t>(block->second - 1U)].operations;
        if (block_operations[ordinal->second] != operation)
            return std::nullopt;
        return std::pair{block->second, ordinal->second};
    }

    /// Resolves the local state at a point through block definitions and individual predecessor edges.
    /// @param graph Immutable function graph owning the selected operation.
    /// @param point Operation and before/after state position.
    /// @param location Storage or memory state requested by the caller.
    /// @param policy Explicit visited-state, call-depth, and alias budgets.
    /// @param active_calls Call boundaries already expanding on this recursive resolution path.
    /// @param call_depth Current explicit interprocedural expansion depth.
    /// @return Guarded local value alternatives with unresolved state represented explicitly.
    /// @errors Returns invalid_argument for an operation absent from this graph revision.
    [[nodiscard]] Result<GlobalDfgResolutionResult> resolve_local_locked(
        const GlobalDfgLocalGraph& graph, GlobalDfgProgramPoint point, const GlobalDfgLocation& location,
        const GlobalDfgQueryPolicy& policy, std::set<std::string>& active_calls, std::size_t call_depth) const {
        const auto position = operation_position(graph, point.operation);
        if (!position)
            return std::unexpected(missing_operation_error());
        if (location.memory_contents)
            return resolve_memory_locked(graph, *position, location, policy,
                                         point.position == GlobalDfgPointPosition::after, active_calls, call_depth, 0U);
        GlobalDfgResolutionResult result;
        const auto& selected_block = graph.blocks[static_cast<std::size_t>(position->first - 1U)];
        const auto start_ordinal = position->second +
                                   (point.position == GlobalDfgPointPosition::after ? 1U : 0U);
        std::vector<LocalQueryPoint> pending{{position->first, start_ordinal,
                                               graph.operation_guards.contains(point.operation)
                                                   ? graph.operation_guards.at(point.operation).expression
                                                   : "unknown",
                                               call_depth}};
        std::set<std::tuple<GlobalDfgId, std::size_t, std::string, std::size_t>> visited;
        while (!pending.empty()) {
            if (result.visited_states >= policy.maximum_visited_states) {
                result.has_unresolved_remainder = true;
                result.incomplete_reason = "visited_state_budget";
                append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                               "query budget stopped local reaching-definition search"));
                break;
            }
            const auto current = std::move(pending.back());
            pending.pop_back();
            const auto state_key = std::tuple{current.block, current.operation_count, current.guard,
                                              current.call_depth};
            if (!visited.insert(state_key).second) {
                // Converging predecessor routes can revisit one exact query state in an acyclic CFG. Keep guards
                // distinct so the route facts are retained; an identical bounded state adds no new reaching
                // definitions because its predecessor closure was already enumerated.
                continue;
            }
            ++result.visited_states;
            const auto& block = graph.blocks[static_cast<std::size_t>(current.block - 1U)];
            for (std::size_t ordinal = std::min(current.operation_count, block.operations.size()); ordinal > 0U; --ordinal) {
                const auto operation_id = block.operations[ordinal - 1U];
                const auto& operation = graph.operations[static_cast<std::size_t>(operation_id - 1U)];
                const auto call = std::ranges::find(graph.call_boundaries, operation_id,
                                                    &GlobalDfgCallBoundary::operation);
                if (call != graph.call_boundaries.end()) {
                    if (current.call_depth >= recursive_call_depth_limit(policy) ||
                        active_calls.contains(call->id)) {
                        result.has_unresolved_remainder = true;
                        result.incomplete_reason = "call_depth_or_cycle";
                        append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                                       "call summary budget or recursion cycle"));
                        // A call boundary replaces the reaching state on this path even when its summary budget
                        // is exhausted; older definitions are not valid post-call alternatives.
                        goto value_found_on_path;
                    }
                    active_calls.insert(call->id);
                    // The service index supplies the shared owner handle while this graph's call ID stays portable.
                    const auto located = locate_call_locked(call->id);
                    std::optional<GlobalDfgResolutionResult> effect_result;
                    if (located.boundary)
                        effect_result = resolve_call_output_locked(located,
                                                                   GlobalDfgLocation{location.storage, false, {}},
                                                                   policy, active_calls, current.call_depth + 1U);
                    active_calls.erase(call->id);
                    if (located.boundary && effect_result) {
                        for (auto alternative : effect_result->alternatives) {
                            alternative.guard = current.guard == "true"
                                ? alternative.guard
                                : conjoin_guard_expressions(current.guard + " && " + alternative.guard);
                            append_alternative(result, std::move(alternative));
                        }
                        result.has_unresolved_remainder =
                            result.has_unresolved_remainder || effect_result->has_unresolved_remainder;
                        result.summary_cache_hits += effect_result->summary_cache_hits;
                        if (result.incomplete_reason.empty() && !effect_result->incomplete_reason.empty())
                            result.incomplete_reason = effect_result->incomplete_reason;
                        if (effect_result->visited_states > policy.maximum_visited_states -
                                                               std::min(result.visited_states,
                                                                        policy.maximum_visited_states))
                            result.visited_states = policy.maximum_visited_states;
                        else
                            result.visited_states += effect_result->visited_states;
                    } else {
                        result.has_unresolved_remainder = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "call_effect_lookup_unavailable";
                        append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                                       "call effect lookup is unavailable"));
                    }
                    // Do not continue to an older caller definition: the effect resolver already represents every
                    // proven preserving or clobbering branch that can reach this point.
                    goto value_found_on_path;
                }
                if (operation.output) {
                    const auto output = find_value(graph, *operation.output);
                    if (output != graph.values.end() && output->storage == location.storage) {
                        GlobalDfgResolutionAlternative alternative;
                        alternative.value = symbolic_value(graph, *output);
                        alternative.guard = current.guard;
                        alternative.certainty = current.guard.starts_with("unknown") ? GlobalDfgProofState::unknown
                                                                                       : GlobalDfgProofState::may;
                        alternative.provenance.push_back(
                            GlobalDfgNodeRef{graph.function, graph.graph_version, operation.id, true});
                        append_alternative(result, std::move(alternative));
                        goto value_found_on_path;
                    }
                    if (output != graph.values.end() && output->storage &&
                        storage_overlaps(*output->storage, location.storage)) {
                        const auto composition = std::ranges::find_if(
                            graph.values, [&](const auto& value) {
                                return value.kind == GlobalDfgValueKind::register_composition &&
                                       value.defining_operation == operation.id && value.storage == location.storage;
                            });
                        if (composition != graph.values.end()) {
                            GlobalDfgResolutionAlternative alternative;
                            alternative.value = symbolic_value(graph, *composition);
                            alternative.guard = current.guard;
                            alternative.certainty = current.guard.starts_with("unknown")
                                                        ? GlobalDfgProofState::unknown
                                                        : GlobalDfgProofState::may;
                            alternative.provenance.push_back(
                                GlobalDfgNodeRef{graph.function, graph.graph_version, operation.id, true});
                            append_alternative(result, std::move(alternative));
                        } else {
                            result.has_unresolved_remainder = true;
                            append_alternative(result, unknown_alternative(
                                                           graph.function, location.storage,
                                                           "overlapping storage write requires an explicit processor composition rule"));
                        }
                        goto value_found_on_path;
                    }
                }
            }
            for (const auto edge_id : block.predecessors) {
                const auto& edge = graph.cfg_edges[static_cast<std::size_t>(edge_id - 1U)];
                if (edge.source == 0U) {
                    GlobalDfgResolutionAlternative alternative;
                    alternative.value = implicit_entry(graph.function, location.storage);
                    alternative.guard = current.guard;
                    alternative.certainty = graph.cfg_incomplete ? GlobalDfgProofState::unknown
                                                                 : GlobalDfgProofState::may;
                    append_alternative(result, std::move(alternative));
                    continue;
                }
                const auto& source_block = graph.blocks[static_cast<std::size_t>(edge.source - 1U)];
                const auto guard = edge.guard_expression == "true"
                                       ? current.guard
                                       : current.guard.starts_with("unknown")
                                           ? current.guard
                                           : conjoin_guard_expressions(current.guard + " && " +
                                                                       edge.guard_expression);
                if (edge.transfer_kind == GlobalDfgControlTransferKind::exceptional) {
                    // Exceptional edges currently describe control only; without an edge-specific machine-state
                    // contract, neither a register nor its reaching value is proven to survive the transfer.
                    result.has_unresolved_remainder = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "exceptional_control_transfer";
                    auto unknown = unknown_alternative(
                        graph.function, location.storage,
                        "exceptional control flow has no explicit register-state transfer contract");
                    unknown.guard = guard;
                    append_alternative(result, std::move(unknown));
                }
                pending.push_back(LocalQueryPoint{edge.source, source_block.operations.size(), guard,
                                                  current.call_depth});
            }
            if (block.predecessors.empty()) {
                GlobalDfgResolutionAlternative alternative;
                alternative.value = implicit_entry(graph.function, location.storage);
                alternative.guard = current.guard;
                alternative.certainty = GlobalDfgProofState::unknown;
                append_alternative(result, std::move(alternative));
                result.has_unresolved_remainder = true;
            }
        value_found_on_path:
            continue;
        }
        result.has_unresolved_remainder = result.has_unresolved_remainder || graph.cfg_incomplete;
        if (graph.cfg_incomplete && result.incomplete_reason.empty())
            result.incomplete_reason = "incomplete_local_cfg";
        if (result.alternatives.empty()) {
            result.has_unresolved_remainder = true;
            result.incomplete_reason = "no_reaching_value";
            append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                           "no reaching machine definition was found"));
        }
        static_cast<void>(selected_block);
        return result;
    }

    /// Carries the work and optional exact result of a bounded straight-line memory-fragment probe.
    struct MemoryCompositionProbe final {
        /// Exact or caller-composable byte fragments recognized before conservative fallback.
        std::optional<GlobalDfgResolutionResult> composed_result;
        /// Number of local operations inspected before completion or fallback.
        std::size_t visited_states{};
        /// True when the probe exhausted the caller's shared state budget before proving coverage.
        bool budget_exhausted{};
    };

    /// Resolves address-ordered fragments from unconditional stores to one constant or exact symbolic byte range.
    /// @param graph Immutable local graph owning candidate stores and their SSA content values.
    /// @param position Block and operation ordinal at the selected query point.
    /// @param location Absolute constant-space bytes or an exact object-relative base-plus-offset range.
    /// @param policy Shared per-query work and alias limits.
    /// @param include_selected_operation True when the query point is after its selected operation.
    /// @return Composed fragments when one straight-line path proves their sources; otherwise an empty probe asks
    ///         the ordinary memory resolver to preserve CFG, call, alias, or caller-entry uncertainty.
    [[nodiscard]] MemoryCompositionProbe probe_memory_composition_locked(
        const GlobalDfgLocalGraph& graph, std::pair<GlobalDfgId, std::size_t> position,
        const GlobalDfgLocation& location, const GlobalDfgQueryPolicy& policy,
        bool include_selected_operation) const {
        MemoryCompositionProbe probe;
        const bool absolute_query = location.memory_contents && !location.memory_base && !location.memory_offset &&
                                    location.storage.space.name() == "const";
        const bool symbolic_query = location.memory_contents && location.memory_base && location.memory_offset &&
                                    *location.memory_offset >= 0;
        if ((!absolute_query && !symbolic_query) || location.storage.size == 0U ||
            location.storage.size > 4096U || position.first == 0U || position.first > graph.blocks.size())
            return probe;

        const auto query_start = absolute_query ? location.storage.offset
                                                : static_cast<std::uint64_t>(*location.memory_offset);
        if (query_start > std::numeric_limits<std::uint64_t>::max() - location.storage.size)
            return probe;

        /// Records the latest store fragment assigned to one byte of the query interval.
        struct ByteSource final {
            /// SSA value whose STORE supplied this address-ordered byte range.
            GlobalDfgId value{};
            /// Byte displacement within the STORE address interval.
            std::uint32_t source_offset{};
            /// Store operation preserving write-site provenance for later value-flow reports.
            GlobalDfgId store_operation{};
        };
        const auto query_end = query_start + location.storage.size;
        std::vector<std::optional<ByteSource>> byte_sources(location.storage.size);
        const auto& block = graph.blocks[static_cast<std::size_t>(position.first - 1U)];
        auto operation_limit = std::min(position.second + (include_selected_operation ? 1U : 0U),
                                        block.operations.size());
        const auto fully_covered = [&] {
            return std::ranges::all_of(byte_sources, [](const auto& source) { return source.has_value(); });
        };

        while (operation_limit > 0U && !fully_covered()) {
            if (probe.visited_states >= policy.maximum_visited_states) {
                probe.budget_exhausted = true;
                return probe;
            }
            const auto operation_id = block.operations[--operation_limit];
            ++probe.visited_states;
            const auto& operation = graph.operations[static_cast<std::size_t>(operation_id - 1U)];
            // Either annotation can change the observed bytes independently of the sequential STORE chain.
            if ((operation.low_pcode.volatile_access || operation.low_pcode.atomic_access) &&
                (!operation.low_pcode.memory_space ||
                 operation.low_pcode.memory_space == location.memory_space))
                break;
            const auto call = std::ranges::find(graph.call_boundaries, operation_id,
                                                &GlobalDfgCallBoundary::operation);
            if (call != graph.call_boundaries.end())
                break;
            if (operation.low_pcode.opcode != PcodeOpcode::store ||
                operation.low_pcode.inputs.size() < 3U || operation.inputs.size() < 3U)
                continue;

            // A store in another address space is disjoint. Missing or mismatched space metadata is a boundary,
            // because the same numeric offset cannot prove which memory bytes it changes.
            if (location.memory_space && operation.low_pcode.memory_space &&
                location.memory_space != operation.low_pcode.memory_space)
                continue;
            if (location.memory_space != operation.low_pcode.memory_space)
                break;

            const auto write_size = operation.low_pcode.inputs[2].size;
            if (write_size == 0U)
                break;
            std::uint64_t write_start{};
            if (absolute_query) {
                const auto& address = operation.low_pcode.inputs[1];
                if (address.space.name() != "const")
                    break;
                write_start = address.offset;
            } else {
                // Symbolic composition is sound only when the STORE and requested range share the exact
                // normalized base expression; a different or opaque pointer remains a possible alias boundary.
                const auto access_index = operation.memory_access
                                              ? graph.memory_access_index.find(*operation.memory_access)
                                              : graph.memory_access_index.end();
                if (access_index == graph.memory_access_index.end() ||
                    access_index->second >= graph.memory_accesses.size())
                    break;
                const auto& access = graph.memory_accesses[access_index->second];
                if (access.normalized_base != location.memory_base || !access.normalized_offset ||
                    *access.normalized_offset < 0)
                    break;
                write_start = static_cast<std::uint64_t>(*access.normalized_offset);
            }
            if (write_start > std::numeric_limits<std::uint64_t>::max() - write_size)
                break;

            const auto guard = graph.operation_guards.find(operation_id);
            if (guard == graph.operation_guards.end() || !guard->second.complete ||
                guard->second.expression != "true")
                break;

            const auto write_end = write_start + write_size;
            const auto overlap_start = std::max(query_start, write_start);
            const auto overlap_end = std::min(query_end, write_end);
            if (overlap_start >= overlap_end)
                continue;
            const auto source = find_value(graph, operation.inputs[2]);
            if (source == graph.values.end())
                break;
            for (auto byte = overlap_start; byte < overlap_end; ++byte) {
                const auto destination_offset = static_cast<std::size_t>(byte - query_start);
                if (byte_sources[destination_offset])
                    continue;
                byte_sources[destination_offset] = ByteSource{
                    source->id, static_cast<std::uint32_t>(byte - write_start), operation.id};
            }
        }
        const bool complete_coverage = fully_covered();
        const bool reached_entry = operation_limit == 0U && !block.predecessors.empty() &&
            std::ranges::all_of(block.predecessors, [&](GlobalDfgId edge_id) {
                return graph.cfg_edges[static_cast<std::size_t>(edge_id - 1U)].source == 0U;
            });
        const bool has_known_fragment = std::ranges::any_of(byte_sources, [](const auto& source) {
            return source.has_value();
        });
        if (!complete_coverage && (!reached_entry || !has_known_fragment))
            return probe;

        GlobalDfgSymbolicValue composed;
        composed.kind = GlobalDfgValueKind::memory_result;
        composed.function = graph.function;
        composed.graph_version = graph.graph_version;
        composed.storage = location.storage;
        composed.memory_reaches_entry = !complete_coverage;
        composed.detail = complete_coverage
                              ? (absolute_query ? "address_ordered_byte_fragments; scalar endianness is not inferred"
                                                : "symbolic_base_address_ordered_byte_fragments; scalar endianness is not inferred")
                              : "partial_address_ordered_byte_fragments; uncovered bytes reach function entry";
        for (std::size_t start_offset = 0U; start_offset < byte_sources.size();) {
            if (!byte_sources[start_offset]) {
                ++start_offset;
                continue;
            }
            const auto source_value = byte_sources[start_offset]->value;
            const auto source_offset = byte_sources[start_offset]->source_offset;
            const auto store_operation = byte_sources[start_offset]->store_operation;
            std::size_t end_offset = start_offset + 1U;
            while (end_offset < byte_sources.size() && byte_sources[end_offset] &&
                   byte_sources[end_offset]->value == source_value &&
                   byte_sources[end_offset]->source_offset == source_offset + end_offset - start_offset &&
                   byte_sources[end_offset]->store_operation == store_operation)
                ++end_offset;
            composed.memory_components.push_back(GlobalDfgMemoryComponent{
                GlobalDfgNodeRef{graph.function, graph.graph_version, source_value, false},
                static_cast<std::uint32_t>(start_offset), source_offset,
                static_cast<std::uint32_t>(end_offset - start_offset),
                GlobalDfgNodeRef{graph.function, graph.graph_version, store_operation, true}});
            start_offset = end_offset;
        }
        if (complete_coverage && composed.memory_components.size() == 1U) {
            const auto& only = composed.memory_components.front();
            const auto source_graph = functions_.find(function_key(only.source_value.function));
            std::uint32_t source_size = 0U;
            if (source_graph != functions_.end() &&
                source_graph->second->graph_version == only.source_value.graph_version) {
                const auto source_value = find_value(*source_graph->second, only.source_value.id);
                if (source_value != source_graph->second->values.end() && source_value->storage)
                    source_size = source_value->storage->size;
            }
            // Preserve the legacy whole-value fast path; a single proper subrange still needs its byte projection.
            if (only.destination_byte_offset == 0U && only.source_byte_offset == 0U &&
                only.size_bytes == location.storage.size && only.size_bytes == source_size)
                return probe;
        }
        GlobalDfgResolutionResult result;
        result.visited_states = probe.visited_states;
        GlobalDfgResolutionAlternative alternative;
        alternative.value = std::move(composed);
        alternative.guard = "true";
        alternative.certainty = GlobalDfgProofState::must;
        for (const auto& component : alternative.value.memory_components) {
            alternative.provenance.push_back(component.source_value);
            if (component.source_store)
                alternative.provenance.push_back(*component.source_store);
            const auto source = find_value(graph, component.source_value.id);
            if (source != graph.values.end() && source->defining_operation)
                alternative.provenance.push_back(
                    GlobalDfgNodeRef{graph.function, graph.graph_version, *source->defining_operation, true});
        }
        result.alternatives.push_back(std::move(alternative));
        if (!complete_coverage) {
            result.has_unresolved_remainder = true;
            result.incomplete_reason = "partial_memory_byte_coverage";
            append_alternative(result, unknown_alternative(
                                           graph.function, location.storage,
                                           "uncovered memory bytes enter the function from caller state"));
        }
        probe.composed_result = std::move(result);
        return probe;
    }
    /// Resolves same-function reaching stores across CFG predecessors without assuming heap non-aliasing.
    /// @param graph Function graph that owns the queried memory program point.
    /// @param position Block and operation ordinal selected by the resolver.
    /// @param location Address expression and memory space requested by the query.
    /// @param policy Alias-candidate and state budgets.
    /// @param include_selected_operation True when the query is immediately after the selected operation.
    /// @return Guarded store alternatives and an explicit unknown for uncovered, aliased, or clobbered paths.
    [[nodiscard]] Result<GlobalDfgResolutionResult> resolve_memory_locked(
        const GlobalDfgLocalGraph& graph, std::pair<GlobalDfgId, std::size_t> position,
        const GlobalDfgLocation& location, const GlobalDfgQueryPolicy& policy,
        bool include_selected_operation, std::set<std::string>& active_calls, std::size_t call_depth,
        std::size_t pointer_depth) const {
        GlobalDfgResolutionResult result;
        if (location.memory_contents && !location.memory_space) {
            // Without an address-space identity, the same numeric pointer offset may refer to an unrelated region.
            // Preserve the query as explicit Unknown instead of selecting a store from an arbitrary space.
            result.has_unresolved_remainder = true;
            result.incomplete_reason = "memory_space_unknown";
            append_alternative(result, unknown_alternative(
                                           graph.function, location.storage,
                                           "memory contents cannot be matched without an address-space identity"));
            return result;
        }
        const auto& selected_block = graph.blocks[static_cast<std::size_t>(position.first - 1U)];
        if (!selected_block.operations.empty()) {
            const auto selected_ordinal = std::min(position.second, selected_block.operations.size() - 1U);
            const auto selected_operation_id = selected_block.operations[selected_ordinal];
            const auto& selected_operation = graph.operations[static_cast<std::size_t>(selected_operation_id - 1U)];
            if (location.memory_contents &&
                (selected_operation.low_pcode.volatile_access || selected_operation.low_pcode.atomic_access) &&
                (!selected_operation.low_pcode.memory_space ||
                 selected_operation.low_pcode.memory_space == location.memory_space)) {
                // Volatile and atomic accesses lack a stable single-thread memory proof in this service model.
                result.has_unresolved_remainder = true;
                result.incomplete_reason = selected_operation.low_pcode.atomic_access
                                                ? "atomic_memory_access"
                                                : "volatile_memory_access";
                append_alternative(result, unknown_alternative(
                                               graph.function, location.storage,
                                               selected_operation.low_pcode.atomic_access
                                                   ? "atomic memory cannot be treated as a stable local value without a concurrency model"
                                                   : "volatile memory cannot be treated as a stable local value"));
                return result;
            }
        }
        const auto composition_probe = probe_memory_composition_locked(
            graph, position, location, policy, include_selected_operation);
        if (composition_probe.composed_result)
            return *composition_probe.composed_result;
        if (composition_probe.budget_exhausted) {
            result.visited_states = composition_probe.visited_states;
            result.has_unresolved_remainder = true;
            result.incomplete_reason = "visited_state_budget";
            append_alternative(result, unknown_alternative(
                                           graph.function, location.storage,
                                           "query budget stopped overlapping-store byte composition"));
            return result;
        }
        result.visited_states = composition_probe.visited_states;
        struct MemoryPoint final {
            /// Block whose earlier memory operations can reach this query path.
            GlobalDfgId block{};
            /// Exclusive operation ordinal to inspect while walking backward.
            std::size_t operation_limit{};
            /// Edge predicates encountered between this point and the original query.
            std::string guard{"true"};
        };
        const auto& query_block = graph.blocks[static_cast<std::size_t>(position.first - 1U)];
        const auto initial_limit = std::min(position.second + (include_selected_operation ? 1U : 0U),
                                            query_block.operations.size());
        std::vector<MemoryPoint> pending{{position.first, initial_limit, "true"}};
        std::set<std::string> visited;
        std::size_t alias_candidates = 0U;
        bool reached_memory_entry = false;
        bool hit_state_budget = false;
        bool hit_alias_budget = false;
        bool saw_unresolved_call = false;
        bool saw_exceptional_transfer = false;

        // A LOAD result used as the base of another address represents a pointer value, not an object identity.
        // Resolve that first read, substitute only constant pointer alternatives, then query the resulting concrete
        // byte address. Unresolved pointer alternatives stay Unknown so this bounded chase cannot invent an alias.
        if (location.memory_contents && location.memory_base && location.memory_offset) {
            auto base_load = graph.operations.cend();
            const auto load_index = graph.load_operations_by_output_storage.find(storage_key(*location.memory_base));
            std::optional<std::size_t> latest_ordinal;
            if (load_index != graph.load_operations_by_output_storage.end()) {
                for (const auto load_id : load_index->second) {
                    const auto load_position = operation_position(graph, load_id);
                    if (!load_position || load_position->first != position.first ||
                        load_position->second > position.second ||
                        (load_position->second == position.second && !include_selected_operation) ||
                        (latest_ordinal && *latest_ordinal >= load_position->second))
                        continue;
                    latest_ordinal = load_position->second;
                    base_load = find_operation(graph, load_id);
                }
            }
            if (base_load != graph.operations.end() && base_load->memory_access &&
                base_load->low_pcode.inputs.size() > 1U) {
                if (pointer_depth >= policy.maximum_pointer_dereference_depth) {
                    result.has_unresolved_remainder = true;
                    result.incomplete_reason = "pointer_dereference_depth_budget";
                    append_alternative(result, unknown_alternative(
                                                   graph.function, location.storage,
                                                   "pointer-chase depth limit stopped address substitution"));
                    return result;
                }
                const auto access = find_memory_access(graph, *base_load->memory_access);
                const auto load_position = operation_position(graph, base_load->id);
                if (access != graph.memory_accesses.end() && access->normalized_base &&
                    access->normalized_offset && load_position) {
                    GlobalDfgLocation pointer_location{
                        StorageLocation{"const", 0U, base_load->low_pcode.output->size}, true,
                        base_load->low_pcode.memory_space};
                    pointer_location.memory_base = access->normalized_base;
                    pointer_location.memory_offset = access->normalized_offset;
                    auto pointer_policy = policy;
                    auto pointer_state = resolve_memory_locked(graph, *load_position, pointer_location,
                                                               pointer_policy, false, active_calls, call_depth,
                                                               pointer_depth + 1U);
                    if (!pointer_state)
                        return std::unexpected(pointer_state.error());
                    result.visited_states = pointer_state->visited_states;
                    result.has_unresolved_remainder = pointer_state->has_unresolved_remainder;
                    result.incomplete_reason = pointer_state->incomplete_reason;
                    for (const auto& pointer_alternative : pointer_state->alternatives) {
                        const auto pointer_bits = pointer_alternative.value.constant_value;
                        if (pointer_alternative.value.kind != GlobalDfgValueKind::constant || !pointer_bits) {
                            result.has_unresolved_remainder = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "pointer_value_not_constant";
                            auto unknown = unknown_alternative(
                                graph.function, location.storage,
                                "pointer-chase base did not resolve to an exact address");
                            unknown.guard = pointer_alternative.guard;
                            unknown.provenance.push_back(GlobalDfgNodeRef{
                                graph.function, graph.graph_version, base_load->id, true});
                            append_alternative(result, std::move(unknown));
                            continue;
                        }
                        std::optional<std::uint64_t> target_address;
                        if (*location.memory_offset >= 0) {
                            const auto delta = static_cast<std::uint64_t>(*location.memory_offset);
                            if (*pointer_bits <= std::numeric_limits<std::uint64_t>::max() - delta)
                                target_address = *pointer_bits + delta;
                        } else {
                            const auto magnitude = static_cast<std::uint64_t>(-(*location.memory_offset + 1)) + 1U;
                            if (*pointer_bits >= magnitude)
                                target_address = *pointer_bits - magnitude;
                        }
                        if (!target_address) {
                            result.has_unresolved_remainder = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "pointer_address_overflow";
                            append_alternative(result, unknown_alternative(
                                                           graph.function, location.storage,
                                                           "pointer offset overflowed the address width"));
                            continue;
                        }
                        const auto remaining_states = policy.maximum_visited_states -
                            std::min(result.visited_states, policy.maximum_visited_states);
                        if (remaining_states == 0U) {
                            result.has_unresolved_remainder = true;
                            result.incomplete_reason = "visited_state_budget";
                            append_alternative(result, unknown_alternative(
                                                           graph.function, location.storage,
                                                           "query budget stopped pointer-target lookup"));
                            break;
                        }
                        auto target_policy = policy;
                        target_policy.maximum_visited_states = remaining_states;
                        GlobalDfgLocation target_location{
                            StorageLocation{"const", *target_address, location.storage.size}, true,
                            location.memory_space};
                        auto target_state = resolve_memory_locked(graph, position, target_location, target_policy,
                                                                  include_selected_operation, active_calls,
                                                                  call_depth, pointer_depth + 1U);
                        if (!target_state)
                            return std::unexpected(target_state.error());
                        result.visited_states += target_state->visited_states;
                        result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                          target_state->has_unresolved_remainder;
                        if (result.incomplete_reason.empty() && !target_state->incomplete_reason.empty())
                            result.incomplete_reason = target_state->incomplete_reason;
                        for (auto target_alternative : target_state->alternatives) {
                            target_alternative.guard = pointer_alternative.guard == "true"
                                ? target_alternative.guard
                                : "(" + pointer_alternative.guard + " && " + target_alternative.guard + ")";
                            target_alternative.provenance.push_back(GlobalDfgNodeRef{
                                graph.function, graph.graph_version, base_load->id, true});
                            append_alternative(result, std::move(target_alternative));
                        }
                    }
                    return result;
                }
            }
        }

        // Resolve a pointer register when its current value is locally exact. The symbolic-address walk below stays
        // available for unknown pointers because identical Low P-code bases can still prove a same-object store.
        if (location.memory_contents && location.memory_base && location.memory_offset &&
            position.second < graph.blocks[static_cast<std::size_t>(position.first - 1U)].operations.size()) {
            const auto operation_id =
                graph.blocks[static_cast<std::size_t>(position.first - 1U)].operations[position.second];
            const GlobalDfgProgramPoint base_point{
                operation_id,
                include_selected_operation ? GlobalDfgPointPosition::after : GlobalDfgPointPosition::before,
                graph.graph_version};
            auto remaining_policy = policy;
            remaining_policy.maximum_visited_states = policy.maximum_visited_states;
            auto base_value = resolve_local_locked(
                graph, base_point, GlobalDfgLocation{*location.memory_base, false, {}}, remaining_policy,
                active_calls, call_depth);
            if (!base_value)
                return std::unexpected(base_value.error());
            result.visited_states = base_value->visited_states;
            std::vector<std::pair<const GlobalDfgResolutionAlternative*, std::uint64_t>> exact_pointers;
            bool exact_pointer = !base_value->has_unresolved_remainder && !base_value->alternatives.empty();
            for (const auto& alternative : base_value->alternatives) {
                std::optional<std::uint64_t> bits = alternative.value.constant_value;
                if (!bits && alternative.value.value_id && alternative.value.function == graph.function &&
                    alternative.value.graph_version == graph.graph_version) {
                    std::set<GlobalDfgId> active_values;
                    bits = evaluate_constant_value_locked(graph, *alternative.value.value_id, active_values);
                }
                if (!bits) {
                    exact_pointer = false;
                    break;
                }
                exact_pointers.emplace_back(&alternative, *bits);
            }
            if (exact_pointer) {
                for (const auto& [pointer_alternative, pointer_bits] : exact_pointers) {
                    std::optional<std::uint64_t> target_address;
                    if (*location.memory_offset >= 0) {
                        const auto delta = static_cast<std::uint64_t>(*location.memory_offset);
                        if (pointer_bits <= std::numeric_limits<std::uint64_t>::max() - delta)
                            target_address = pointer_bits + delta;
                    } else {
                        const auto magnitude = static_cast<std::uint64_t>(-(*location.memory_offset + 1)) + 1U;
                        if (pointer_bits >= magnitude)
                            target_address = pointer_bits - magnitude;
                    }
                    if (!target_address) {
                        result.has_unresolved_remainder = true;
                        result.incomplete_reason = "pointer_address_overflow";
                        append_alternative(result, unknown_alternative(
                            graph.function, location.storage, "resolved pointer plus field offset overflowed"));
                        continue;
                    }
                    const auto remaining_states = policy.maximum_visited_states -
                        std::min(result.visited_states, policy.maximum_visited_states);
                    if (remaining_states == 0U) {
                        result.has_unresolved_remainder = true;
                        result.incomplete_reason = "visited_state_budget";
                        append_alternative(result, unknown_alternative(
                            graph.function, location.storage, "query budget stopped concrete pointer lookup"));
                        break;
                    }
                    auto target_policy = policy;
                    target_policy.maximum_visited_states = remaining_states;
                    const GlobalDfgLocation absolute_location{
                        StorageLocation{"const", *target_address, location.storage.size}, true,
                        location.memory_space};
                    auto target_state = resolve_memory_locked(graph, position, absolute_location, target_policy,
                                                              include_selected_operation, active_calls, call_depth,
                                                              pointer_depth + 1U);
                    if (!target_state)
                        return std::unexpected(target_state.error());
                    result.visited_states += target_state->visited_states;
                    result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                      target_state->has_unresolved_remainder;
                    if (result.incomplete_reason.empty() && !target_state->incomplete_reason.empty())
                        result.incomplete_reason = target_state->incomplete_reason;
                    for (auto alternative : target_state->alternatives) {
                        if (pointer_alternative->guard != "true")
                            alternative.guard = alternative.guard == "true"
                                ? pointer_alternative->guard
                                : "(" + pointer_alternative->guard + " && " + alternative.guard + ")";
                        alternative.provenance.insert(alternative.provenance.end(),
                                                  pointer_alternative->provenance.begin(),
                                                  pointer_alternative->provenance.end());
                        append_alternative(result, std::move(alternative));
                    }
                }
                return result;
            }
        }

        /// Combines the query path with a local operation guard while avoiding repeated loop predicates.
        /// @param path Predicates collected while walking predecessor edges.
        /// @param operation Operation whose own block guard refines the candidate.
        /// @return Bounded conjunction, or explicit unknown when either source is incomplete.
        const auto guarded_by_operation = [&](std::string path, const GlobalDfgOperation& operation) {
            const auto guard = graph.operation_guards.find(operation.id);
            if (guard == graph.operation_guards.end() || !guard->second.complete ||
                guard->second.expression.starts_with("unknown"))
                return std::string{"unknown(memory_path)"};
            if (guard->second.expression == "true" || path == guard->second.expression ||
                path.find(guard->second.expression) != std::string::npos)
                return path;
            if (path == "true")
                return guard->second.expression;
            path = "(" + path + " && " + guard->second.expression + ")";
            return path.size() <= 512U ? path : std::string{"unknown(memory_guard_budget)"};
        };

        // One abstract address interval is compared at a time. Unknown addresses and arithmetic overflow stay in
        // the candidate set because dropping either could erase a genuine memory dependency.
        while (!pending.empty()) {
            if (result.visited_states >= policy.maximum_visited_states) {
                hit_state_budget = true;
                break;
            }
            auto point = std::move(pending.back());
            pending.pop_back();
            const auto state_key = std::to_string(point.block) + ":" + std::to_string(point.operation_limit) + ":" +
                                   point.guard;
            if (!visited.insert(state_key).second)
                continue;
            ++result.visited_states;
            const auto& block = graph.blocks[static_cast<std::size_t>(point.block - 1U)];
            bool path_stopped = false;
            while (point.operation_limit > 0U) {
                if (result.visited_states >= policy.maximum_visited_states) {
                    hit_state_budget = true;
                    break;
                }
                const auto operation_id = block.operations[--point.operation_limit];
                ++result.visited_states;
                const auto& operation = graph.operations[static_cast<std::size_t>(operation_id - 1U)];
                if ((operation.low_pcode.volatile_access || operation.low_pcode.atomic_access) &&
                    (!operation.low_pcode.memory_space ||
                     operation.low_pcode.memory_space == location.memory_space)) {
                    result.has_unresolved_remainder = true;
                    result.incomplete_reason = operation.low_pcode.atomic_access
                                                    ? "atomic_memory_access"
                                                    : "volatile_memory_access";
                    auto unknown = unknown_alternative(
                        graph.function, location.storage,
                        operation.low_pcode.atomic_access
                            ? "atomic access interrupts the local memory-state proof without a concurrency model"
                            : "volatile access interrupts the local memory-state proof");
                    unknown.guard = guarded_by_operation(point.guard, operation);
                    append_alternative(result, std::move(unknown));
                    path_stopped = true;
                    break;
                }
                const bool call_boundary = std::ranges::any_of(
                    graph.call_boundaries, [&](const GlobalDfgCallBoundary& boundary) {
                        return boundary.operation == operation_id;
                    });
                if (call_boundary) {
                    const auto boundary = std::ranges::find(graph.call_boundaries, operation_id,
                                                            &GlobalDfgCallBoundary::operation);
                    const auto located = boundary == graph.call_boundaries.end()
                                             ? LocatedCall{}
                                             : locate_call_locked(boundary->id);
                    if (!located.boundary || !located.graph || active_calls.contains(boundary->id) ||
                        call_depth >= recursive_call_depth_limit(policy)) {
                        saw_unresolved_call = true;
                        result.has_unresolved_remainder = true;
                        result.incomplete_reason = active_calls.contains(boundary == graph.call_boundaries.end()
                                                                             ? std::string{}
                                                                             : boundary->id)
                                                       ? "call_summary_cycle"
                                                       : call_depth >= recursive_call_depth_limit(policy)
                                                             ? "call_depth_budget"
                                                             : "call_boundary_unavailable";
                        auto alternative = unknown_alternative(
                            graph.function, location.storage,
                            "call memory effect could not be expanded within the query context and budget");
                        alternative.guard = guarded_by_operation(point.guard, operation);
                        append_alternative(result, std::move(alternative));
                    } else {
                        const auto remaining_states = policy.maximum_visited_states -
                            std::min(result.visited_states, policy.maximum_visited_states);
                        if (remaining_states == 0U) {
                            hit_state_budget = true;
                        } else {
                            auto nested_policy = policy;
                            nested_policy.maximum_visited_states = remaining_states;
                            active_calls.insert(boundary->id);
                            auto effect = resolve_call_output_locked(located, location, nested_policy,
                                                                     active_calls, call_depth + 1U);
                            active_calls.erase(boundary->id);
                            const auto call_guard = guarded_by_operation(point.guard, operation);
                            for (auto alternative : effect.alternatives) {
                                alternative.guard = call_guard == "true"
                                    ? alternative.guard
                                    : "(" + call_guard + " && " + alternative.guard + ")";
                                alternative.provenance.push_back(GlobalDfgNodeRef{
                                    graph.function, graph.graph_version, operation.id, true});
                                append_alternative(result, std::move(alternative));
                            }
                            const auto remaining_after_effect = policy.maximum_visited_states -
                                std::min(result.visited_states, policy.maximum_visited_states);
                            if (effect.visited_states > remaining_after_effect) {
                                hit_state_budget = true;
                            } else {
                                result.visited_states += effect.visited_states;
                            }
                            result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                              effect.has_unresolved_remainder;
                            result.summary_cache_hits += effect.summary_cache_hits;
                            if (result.incomplete_reason.empty() && !effect.incomplete_reason.empty())
                                result.incomplete_reason = effect.incomplete_reason;
                            saw_unresolved_call = saw_unresolved_call || effect.has_unresolved_remainder;
                        }
                    }
                    path_stopped = true;
                    break;
                }
                if (operation.low_pcode.opcode != PcodeOpcode::store || operation.low_pcode.inputs.size() < 3U)
                    continue;
                if (location.memory_space && operation.low_pcode.memory_space != location.memory_space)
                    continue;

                const auto& address = operation.low_pcode.inputs[1];
                const auto write_size = operation.low_pcode.inputs[2].size;
                // A query backed by register/unique storage is a symbolic pointer expression, not an absolute
                // address. Matching its register offset to a constant STORE address would confuse two namespaces.
                const bool symbolic_base_query = location.memory_base.has_value() && location.memory_offset.has_value();
                const bool absolute_query = !symbolic_base_query && location.storage.space.name() == "const";
                const bool stack_frame_query = symbolic_base_query && graph.effect_profile &&
                    graph.effect_profile->stack_pointer &&
                    location.memory_base == graph.effect_profile->stack_pointer;
                const bool stack_relative_query =
                    (!symbolic_base_query && location.storage.space.name() == "stack") || stack_frame_query;
                std::optional<std::int64_t> stack_write_offset;
                if (stack_relative_query && graph.effect_profile && graph.effect_profile->stack_pointer &&
                    operation.inputs.size() > 1U) {
                    std::set<GlobalDfgId> active_values;
                    std::size_t additional_states = result.visited_states;
                    stack_write_offset = stack_expression_delta_locked(
                        graph, operation.inputs[1], *graph.effect_profile->stack_pointer, active_values, policy,
                        active_calls, call_depth, additional_states);
                    if (additional_states > policy.maximum_visited_states) {
                        result.visited_states = policy.maximum_visited_states;
                        result.has_unresolved_remainder = true;
                        result.incomplete_reason = "visited_state_budget";
                        break;
                    }
                    result.visited_states = additional_states;
                }
                const bool exact_absolute_address = absolute_query && address.space.name() == "const" &&
                                                    address.offset == location.storage.offset &&
                                                    write_size == location.storage.size;
                const auto stack_query_offset = [&]() -> std::optional<std::int64_t> {
                    if (stack_frame_query)
                        return location.memory_offset;
                    if (location.storage.offset > static_cast<std::uint64_t>(
                                                       std::numeric_limits<std::int64_t>::max()))
                        return std::nullopt;
                    return static_cast<std::int64_t>(location.storage.offset);
                }();
                const bool exact_stack_address = stack_relative_query && stack_write_offset &&
                                                 stack_query_offset &&
                                                 *stack_write_offset == *stack_query_offset &&
                                                 write_size == location.storage.size;
                const auto access_index = operation.memory_access
                                              ? graph.memory_access_index.find(*operation.memory_access)
                                              : graph.memory_access_index.end();
                const GlobalDfgMemoryAccess* current_access =
                    access_index != graph.memory_access_index.end() &&
                            access_index->second < graph.memory_accesses.size()
                        ? &graph.memory_accesses[access_index->second]
                        : nullptr;
                const bool exact_symbolic_address = symbolic_base_query && current_access &&
                                                    current_access->normalized_base == location.memory_base &&
                                                    current_access->normalized_offset == location.memory_offset &&
                                                    write_size == location.storage.size;
                const bool exact_address = exact_absolute_address || exact_stack_address || exact_symbolic_address;
                const StorageLocation write_interval{address.space, address.offset, write_size};
                StorageLocation read_interval{address.space, location.storage.offset, location.storage.size};
                if (symbolic_base_query && *location.memory_offset >= 0 &&
                    location.memory_base->offset <= std::numeric_limits<std::uint64_t>::max() -
                                                        static_cast<std::uint64_t>(*location.memory_offset)) {
                    read_interval = StorageLocation{location.memory_base->space,
                                                    location.memory_base->offset +
                                                        static_cast<std::uint64_t>(*location.memory_offset),
                                                    location.storage.size};
                }
                const bool constant_address = address.space.name() == "const";
                bool may_overlap = symbolic_base_query || !absolute_query || !constant_address ||
                                   storage_overlaps(write_interval, read_interval);
                if (symbolic_base_query && current_access &&
                    current_access->normalized_base == location.memory_base &&
                    current_access->normalized_offset && *current_access->normalized_offset >= 0 &&
                    *location.memory_offset >= 0 &&
                    location.memory_base->offset <= std::numeric_limits<std::uint64_t>::max() -
                                                        static_cast<std::uint64_t>(*current_access->normalized_offset) &&
                    location.memory_base->offset <= std::numeric_limits<std::uint64_t>::max() -
                                                        static_cast<std::uint64_t>(*location.memory_offset)) {
                    const StorageLocation symbolic_write{
                        location.memory_base->space,
                        location.memory_base->offset +
                            static_cast<std::uint64_t>(*current_access->normalized_offset),
                        write_size};
                    may_overlap = storage_overlaps(symbolic_write, read_interval);
                }
                if (stack_relative_query) {
                    // Stack locations are frame-relative coordinates. Compare them only after proving the STORE
                    // address is an affine expression of the caller's entry SP; otherwise retain a may-alias path.
                    may_overlap = true;
                    if (stack_write_offset && stack_query_offset) {
                        const auto query_start = *stack_query_offset;
                        const auto write_end = checked_stack_add(*stack_write_offset,
                                                                 static_cast<std::int64_t>(write_size));
                        const auto query_end = checked_stack_add(query_start,
                                                                 static_cast<std::int64_t>(location.storage.size));
                        if (write_end && query_end)
                            may_overlap = *stack_write_offset < *query_end && query_start < *write_end;
                    }
                }
                if (exact_address) {
                    const auto value = find_value(graph, operation.inputs[2]);
                    if (value != graph.values.end()) {
                        GlobalDfgResolutionAlternative alternative;
                        alternative.value = symbolic_value(graph, *value);
                        alternative.guard = guarded_by_operation(point.guard, operation);
                        alternative.certainty = GlobalDfgProofState::may;
                        alternative.provenance.push_back(
                            GlobalDfgNodeRef{graph.function, graph.graph_version, operation.id, true});
                        append_alternative(result, std::move(alternative));
                    } else {
                        auto unknown = unknown_alternative(graph.function, location.storage,
                                                           "exact store value is absent from the local SSA snapshot");
                        unknown.guard = guarded_by_operation(point.guard, operation);
                        append_alternative(result, std::move(unknown));
                    }
                    path_stopped = true;
                    break;
                }
                if (!may_overlap)
                    continue;

                ++alias_candidates;
                if (alias_candidates > policy.maximum_alias_candidates) {
                    hit_alias_budget = true;
                    path_stopped = true;
                    break;
                }
                const auto reason = absolute_query
                                        ? (constant_address
                                               ? "overlapping store writes only part of the requested interval"
                                               : "store address may alias the requested memory region")
                                        : stack_relative_query
                                              ? (stack_write_offset
                                                     ? "overlapping stack store writes only part of the requested interval"
                                                     : "store address is not provably based on the entry stack pointer")
                                              : "symbolic query address cannot be matched to an absolute store";
                auto unknown = unknown_alternative(graph.function, location.storage, reason);
                unknown.guard = guarded_by_operation(point.guard, operation);
                // Keep the concrete write that may alias this query attached to its residual route so callers can
                // distinguish a real path-dependent kill from a generic missing-memory predecessor.
                unknown.certainty = GlobalDfgProofState::may;
                unknown.provenance.push_back(GlobalDfgNodeRef{graph.function, graph.graph_version,
                                                               operation.id, true});
                append_alternative(result, std::move(unknown));
                if ((absolute_query && constant_address) || (stack_relative_query && stack_write_offset)) {
                    // A known partial overlap changes some requested bytes; byte composition is not represented by
                    // this memory query result, so older whole-value stores cannot be presented as exact values.
                    path_stopped = true;
                    break;
                }
                // A dynamic store might miss the requested location; keep walking to report the older value that
                // remains possible on the non-aliasing branch, alongside the explicit unknown alternative above.
            }
            if (hit_state_budget || hit_alias_budget)
                continue;
            if (path_stopped)
                continue;

            if (block.predecessors.empty()) {
                reached_memory_entry = true;
                append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                                "memory state enters the function without a local store"));
                continue;
            }
            for (const auto edge_id : block.predecessors) {
                const auto& edge = graph.cfg_edges[static_cast<std::size_t>(edge_id - 1U)];
                if (edge.source == 0U) {
                    reached_memory_entry = true;
                    append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                                    "memory state enters the function without a local store"));
                    continue;
                }
                std::string guard = point.guard;
                if (edge.guard_expression == "unknown" || edge.guard_expression.starts_with("unknown")) {
                    guard = "unknown(memory_path)";
                } else if (edge.guard_expression != "true" && guard.find(edge.guard_expression) == std::string::npos) {
                    guard = guard == "true" ? edge.guard_expression
                                              : "(" + guard + " && " + edge.guard_expression + ")";
                    if (guard.size() > 512U)
                        guard = "unknown(memory_guard_budget)";
                }
                if (edge.transfer_kind == GlobalDfgControlTransferKind::exceptional) {
                    // An exceptional route may include partial effects from the throwing operation. Preserve the
                    // normal-path store candidates, but keep a separate Unknown state until a transfer contract exists.
                    saw_exceptional_transfer = true;
                    auto unknown = unknown_alternative(
                        graph.function, location.storage,
                        "exceptional control flow has no explicit memory-state transfer contract");
                    unknown.guard = guard;
                    append_alternative(result, std::move(unknown));
                }
                pending.push_back(MemoryPoint{edge.source,
                                              graph.blocks[static_cast<std::size_t>(edge.source - 1U)].operations.size(),
                                              std::move(guard)});
            }
        }

        if (graph.cfg_incomplete) {
            append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                            "an unresolved CFG route may supply memory contents"));
        }
        result.has_unresolved_remainder = graph.cfg_incomplete || reached_memory_entry || hit_state_budget ||
                                         hit_alias_budget || saw_unresolved_call ||
                                         std::ranges::any_of(result.alternatives, [](const auto& alternative) {
                                             return alternative.value.kind == GlobalDfgValueKind::unknown;
                                         });
        if (hit_state_budget)
            result.incomplete_reason = "visited_state_budget";
        else if (hit_alias_budget)
            result.incomplete_reason = "alias_candidate_budget";
        else if (saw_unresolved_call)
            result.incomplete_reason = "unknown_call_or_memory_history";
        else if (saw_exceptional_transfer)
            result.incomplete_reason = "exceptional_control_transfer";
        else if (graph.cfg_incomplete)
            result.incomplete_reason = "incomplete_local_cfg";
        else if (reached_memory_entry && result.incomplete_reason.empty())
            // Only an encountered call sets saw_unresolved_call above. The mere existence of a later or
            // unreachable call in this graph must not relabel an otherwise ordinary function-entry memory path.
            result.incomplete_reason = "no_dominating_exact_store";
        else if (result.has_unresolved_remainder && result.incomplete_reason.empty())
            result.incomplete_reason = "may_alias_write";
        return result;
    }

    /// Resolves an SSA stack address or pointer value as an affine offset from the function-entry stack pointer.
    /// @param graph Immutable function graph owning the queried value and operations.
    /// @param value_id SSA identity currently being interpreted.
    /// @param stack_pointer Exact ABI stack-pointer storage slice that defines the expression's base.
    /// @param active_values SSA identities on the recursive evaluation path, used to reject cyclic expressions.
    /// @param policy Visited-state and call-depth limits for following preserved register values across calls.
    /// @param active_calls Call boundaries already expanded by the containing query.
    /// @param call_depth Current explicit interprocedural depth.
    /// @param additional_states Bounded work spent resolving pre-call values for preserved call effects.
    /// @return Exact signed byte displacement when the expression has one stack base and all PHI inputs agree.
    [[nodiscard]] std::optional<std::int64_t> stack_expression_delta_locked(
        const GlobalDfgLocalGraph& graph, GlobalDfgId value_id, const StorageLocation& stack_pointer,
        std::set<GlobalDfgId>& active_values, const GlobalDfgQueryPolicy& policy,
        std::set<std::string>& active_calls, std::size_t call_depth,
        std::size_t& additional_states) const {
        if (!active_values.insert(value_id).second)
            return std::nullopt;
        const auto value = find_value(graph, value_id);
        if (value == graph.values.end()) {
            active_values.erase(value_id);
            return std::nullopt;
        }
        if (value->kind == GlobalDfgValueKind::local_entry) {
            const auto result = value->storage == stack_pointer ? std::optional<std::int64_t>{0} : std::nullopt;
            active_values.erase(value_id);
            return result;
        }
        if (value->kind == GlobalDfgValueKind::phi) {
            std::optional<std::int64_t> common_delta;
            for (const auto input : value->inputs) {
                const auto input_delta = stack_expression_delta_locked(
                    graph, input, stack_pointer, active_values, policy, active_calls, call_depth, additional_states);
                if (!input_delta || (common_delta && *common_delta != *input_delta)) {
                    active_values.erase(value_id);
                    return std::nullopt;
                }
                common_delta = input_delta;
            }
            active_values.erase(value_id);
            return common_delta;
        }
        if (value->kind == GlobalDfgValueKind::call_effect && value->storage && value->call_site && graph.effect_profile &&
            graph.effect_profile->convention_is_established &&
            std::ranges::any_of(graph.effect_profile->preserved_storage, [&](const auto& preserved) {
                return storage_covers(preserved, *value->storage);
            }) &&
            !std::ranges::any_of(graph.effect_profile->volatile_storage, [&](const auto& volatile_slice) {
                return storage_overlaps(volatile_slice, *value->storage);
            })) {
            const auto boundary = std::ranges::find(graph.call_boundaries, *value->call_site,
                                                    &GlobalDfgCallBoundary::id);
            if (boundary == graph.call_boundaries.end() || active_calls.contains(boundary->id) ||
                call_depth >= recursive_call_depth_limit(policy) ||
                additional_states >= policy.maximum_visited_states) {
                active_values.erase(value_id);
                return std::nullopt;
            }
            // The ABI profile makes this post-call register equal to its pre-call value, so derive its stack alias
            // from the caller's earlier Low P-code definition instead of treating the opaque effect as a new base.
            auto nested_policy = policy;
            nested_policy.maximum_visited_states -= additional_states;
            auto nested_calls = active_calls;
            const auto before_call = resolve_local_locked(
                graph, GlobalDfgProgramPoint{boundary->operation, GlobalDfgPointPosition::before,
                                             graph.graph_version},
                GlobalDfgLocation{*value->storage, false, {}}, nested_policy, nested_calls, call_depth);
            if (!before_call || before_call->has_unresolved_remainder || before_call->alternatives.empty() ||
                before_call->visited_states > nested_policy.maximum_visited_states) {
                active_values.erase(value_id);
                return std::nullopt;
            }
            additional_states += before_call->visited_states;
            std::optional<std::int64_t> common_delta;
            for (const auto& alternative : before_call->alternatives) {
                std::optional<std::int64_t> delta;
                if (alternative.value.kind == GlobalDfgValueKind::local_entry &&
                    alternative.value.storage == stack_pointer) {
                    delta = 0;
                } else if (alternative.value.value_id) {
                    delta = stack_expression_delta_locked(
                        graph, *alternative.value.value_id, stack_pointer, active_values, policy, active_calls,
                        call_depth, additional_states);
                }
                if (!delta || (common_delta && *common_delta != *delta)) {
                    active_values.erase(value_id);
                    return std::nullopt;
                }
                common_delta = delta;
            }
            active_values.erase(value_id);
            return common_delta;
        }
        if (value->kind != GlobalDfgValueKind::operation_output || !value->defining_operation) {
            active_values.erase(value_id);
            return std::nullopt;
        }

        const auto operation = find_operation(graph, *value->defining_operation);
        std::optional<std::int64_t> result;
        if (operation != graph.operations.end() && operation->low_pcode.opcode == PcodeOpcode::copy &&
            operation->inputs.size() == 1U) {
            result = stack_expression_delta_locked(graph, operation->inputs.front(), stack_pointer, active_values,
                                                   policy, active_calls, call_depth, additional_states);
        } else if (operation != graph.operations.end() &&
                   (operation->low_pcode.opcode == PcodeOpcode::int_add ||
                    operation->low_pcode.opcode == PcodeOpcode::int_sub) &&
                   operation->inputs.size() == 2U) {
            const auto left = find_value(graph, operation->inputs[0]);
            const auto right = find_value(graph, operation->inputs[1]);
            if (left != graph.values.end() && right != graph.values.end()) {
                const auto left_constant = signed_constant(*left);
                const auto right_constant = signed_constant(*right);
                if (right_constant) {
                    const auto base_delta = stack_expression_delta_locked(
                        graph, left->id, stack_pointer, active_values, policy, active_calls, call_depth,
                        additional_states);
                    if (base_delta) {
                        result = operation->low_pcode.opcode == PcodeOpcode::int_add
                                     ? checked_stack_add(*base_delta, *right_constant)
                                     : checked_stack_subtract(*base_delta, *right_constant);
                    }
                }
                if (!result && operation->low_pcode.opcode == PcodeOpcode::int_add && left_constant) {
                    const auto base_delta = stack_expression_delta_locked(
                        graph, right->id, stack_pointer, active_values, policy, active_calls, call_depth,
                        additional_states);
                    if (base_delta)
                        result = checked_stack_add(*base_delta, *left_constant);
                }
            }
        }
        active_values.erase(value_id);
        return result;
    }

    /// Resolves a stack-pointer value visible immediately before a call to one exact frame displacement.
    /// @param call Installed call boundary whose caller state supplies the stack pointer.
    /// @param policy State, call-depth, and alias limits inherited from the public query.
    /// @param active_calls Call boundaries already active on the resolution path.
    /// @param call_depth Number of nested call links already composed.
    /// @return Exact offset from entry SP, or no result when control, calls, or arithmetic make it ambiguous.
    [[nodiscard]] std::optional<std::int64_t> current_stack_delta_locked(
        const LocatedCall& call, const GlobalDfgQueryPolicy& policy, std::set<std::string>& active_calls,
        std::size_t call_depth, std::size_t& stack_resolution_states) const {
        if (!call.graph || !call.boundary || !call.graph->effect_profile ||
            !call.graph->effect_profile->stack_pointer)
            return std::nullopt;
        const auto& stack_pointer = *call.graph->effect_profile->stack_pointer;
        auto state = resolve_local_locked(*call.graph,
                                          GlobalDfgProgramPoint{call.boundary->operation,
                                                               GlobalDfgPointPosition::before},
                                          GlobalDfgLocation{stack_pointer, false, {}}, policy, active_calls,
                                          call_depth);
        if (state)
            stack_resolution_states += state->visited_states;
        if (!state || state->has_unresolved_remainder || state->alternatives.empty())
            return std::nullopt;
        if (stack_resolution_states > policy.maximum_visited_states)
            return std::nullopt;
        std::optional<std::int64_t> common_delta;
        for (const auto& alternative : state->alternatives) {
            std::optional<std::int64_t> delta;
            if (alternative.value.kind == GlobalDfgValueKind::local_entry &&
                alternative.value.storage == stack_pointer) {
                // Demand-only stack queries may return a stable symbolic entry without allocating a local SSA ID.
                delta = 0;
            } else if (alternative.value.value_id) {
                std::set<GlobalDfgId> active_values;
                delta = stack_expression_delta_locked(*call.graph, *alternative.value.value_id, stack_pointer,
                                                      active_values, policy, active_calls, call_depth,
                                                      stack_resolution_states);
            }
            if (!delta || (common_delta && *common_delta != *delta))
                return std::nullopt;
            common_delta = delta;
        }
        return common_delta;
    }

    /// Resolves caller pre-call state, applying only established and statically proven stack transforms.
    /// @param call Located immutable owner and exact call boundary.
    /// @param callee_location Storage demanded at the target function entry.
    /// @param policy Bounded resolver policy.
    /// @param active_calls Call boundaries already active on this query path.
    /// @param call_depth Current nested summary depth.
    /// @return Caller-state alternatives with the call-site provenance attached.
    [[nodiscard]] Result<GlobalDfgResolutionResult> resolve_call_input_locked(
        const LocatedCall& call, GlobalDfgLocation callee_location, const GlobalDfgQueryPolicy& policy,
        std::set<std::string>& active_calls, std::size_t call_depth) const {
        if (!call.boundary || !call.graph)
            return std::unexpected(missing_call_error());
        const auto [candidate_keys, residual_target, target_revision] =
            target_keys_locked(call.boundary->id, *call.boundary, &policy);
        static_cast<void>(target_revision);
        bool every_candidate_rejects_input = !candidate_keys.empty() && !residual_target;
        for (const auto& candidate_key : candidate_keys) {
            const auto candidate = functions_.find(candidate_key);
            if (candidate == functions_.end() || !candidate->second->calling_convention_profile ||
                convention_allows_argument(*candidate->second->calling_convention_profile, callee_location)) {
                every_candidate_rejects_input = false;
                break;
            }
        }
        if (every_candidate_rejects_input) {
            // A known convention proves that the requested register is not an argument. Keep an explicit unknown
            // boundary value because hand-written code may still observe machine state outside the formal ABI.
            GlobalDfgResolutionResult rejected;
            rejected.has_unresolved_remainder = true;
            rejected.incomplete_reason = "storage_not_an_argument_for_calling_convention";
            rejected.target_snapshot_version = target_snapshot_version_;
            for (const auto& candidate_key : candidate_keys) {
                auto alternative = unknown_alternative(
                    call.graph->function, callee_location.storage,
                    "target calling convention does not assign this storage to an argument");
                alternative.guard = "target(" + candidate_key + ")";
                append_alternative(rejected, std::move(alternative));
            }
            return rejected;
        }
        auto mapped = callee_location;
        std::size_t stack_resolution_states = 0U;
        if (callee_location.storage.space.name() == "stack") {
            const auto& profile = call.graph->effect_profile;
            const bool tail_transfer = call.boundary->kind == GlobalDfgCallKind::tail;
            if (!profile || !profile->convention_is_established || !profile->stack_pointer ||
                (!tail_transfer && !profile->return_address_size)) {
                GlobalDfgResolutionResult unknown;
                unknown.has_unresolved_remainder = true;
                unknown.incomplete_reason = "unknown_stack_frame_transform";
                append_alternative(unknown, unknown_alternative(call.graph->function, callee_location.storage,
                                                                 "stack correspondence requires an established call profile"));
                return unknown;
            }
            const auto delta = current_stack_delta_locked(call, policy, active_calls, call_depth,
                                                          stack_resolution_states);
            if (!delta) {
                GlobalDfgResolutionResult unknown;
                unknown.visited_states = stack_resolution_states;
                unknown.has_unresolved_remainder = true;
                unknown.incomplete_reason = stack_resolution_states >= policy.maximum_visited_states
                                                ? "visited_state_budget"
                                                : "unknown_stack_pointer_transform";
                append_alternative(unknown, unknown_alternative(
                                                call.graph->function, callee_location.storage,
                                                "dynamic or path-dependent stack-pointer state cannot map this slot"));
                return unknown;
            }
            if (mapped.storage.offset >
                static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
                GlobalDfgResolutionResult unknown;
                unknown.has_unresolved_remainder = true;
                unknown.incomplete_reason = "unknown_stack_pointer_transform";
                append_alternative(unknown, unknown_alternative(
                                                call.graph->function, callee_location.storage,
                                                "stack location offset exceeds the signed frame-coordinate range"));
                return unknown;
            }
            // A normal CALL pushes a return address before callee entry. A tail transfer reuses the existing
            // continuation and must not shift the requested stack slot by another return-address width.
            if (!tail_transfer && mapped.storage.offset < *profile->return_address_size) {
                GlobalDfgResolutionResult return_address;
                return_address.has_unresolved_remainder = true;
                return_address.incomplete_reason = "callee_return_address_slot";
                append_alternative(return_address, unknown_alternative(
                                                        call.graph->function, callee_location.storage,
                                                        "requested callee stack bytes overlap the architectural return address"));
                return return_address;
            }
            auto entry_relative_offset = *delta;
            if (!tail_transfer) {
                const auto without_return_address = checked_stack_subtract(
                    static_cast<std::int64_t>(mapped.storage.offset),
                    static_cast<std::int64_t>(*profile->return_address_size));
                if (!without_return_address) {
                    GlobalDfgResolutionResult unknown;
                    unknown.has_unresolved_remainder = true;
                    unknown.incomplete_reason = "unknown_stack_pointer_transform";
                    append_alternative(unknown, unknown_alternative(
                                                    call.graph->function, callee_location.storage,
                                                    "stack slot arithmetic overflowed the frame coordinate"));
                    return unknown;
                }
                const auto combined = checked_stack_add(*without_return_address, entry_relative_offset);
                if (!combined) {
                    GlobalDfgResolutionResult unknown;
                    unknown.has_unresolved_remainder = true;
                    unknown.incomplete_reason = "unknown_stack_pointer_transform";
                    append_alternative(unknown, unknown_alternative(
                                                    call.graph->function, callee_location.storage,
                                                    "stack frame displacement overflowed the caller coordinate"));
                    return unknown;
                }
                entry_relative_offset = *combined;
            } else {
                const auto combined = checked_stack_add(static_cast<std::int64_t>(mapped.storage.offset),
                                                        entry_relative_offset);
                if (!combined) {
                    GlobalDfgResolutionResult unknown;
                    unknown.has_unresolved_remainder = true;
                    unknown.incomplete_reason = "unknown_stack_pointer_transform";
                    append_alternative(unknown, unknown_alternative(
                                                    call.graph->function, callee_location.storage,
                                                    "tail-transfer stack frame displacement overflowed"));
                    return unknown;
                }
                entry_relative_offset = *combined;
            }
            if (entry_relative_offset < 0) {
                // Local outgoing arguments commonly live below the caller's entry RSP after a stack reservation.
                // Keep that signed coordinate as a stack-pointer-relative memory query instead of wrapping it into
                // the unsigned StorageLocation offset and accidentally reading an unrelated upper-frame slot.
                mapped.memory_contents = true;
                mapped.memory_base = *profile->stack_pointer;
                mapped.memory_offset = entry_relative_offset;
                std::set<std::string> observed_memory_spaces;
                bool has_unqualified_store = false;
                bool has_relevant_store = false;
                for (const auto& operation : call.graph->operations) {
                    if (operation.low_pcode.opcode != PcodeOpcode::store)
                        continue;
                    has_relevant_store = true;
                    if (!operation.low_pcode.memory_space) {
                        has_unqualified_store = true;
                        continue;
                    }
                    if (!callee_location.memory_space ||
                        *callee_location.memory_space == *operation.low_pcode.memory_space)
                        observed_memory_spaces.insert(operation.low_pcode.memory_space->name());
                }
                if (callee_location.memory_space) {
                    mapped.memory_space = callee_location.memory_space;
                } else if (observed_memory_spaces.size() == 1U && !has_unqualified_store) {
                    mapped.memory_space = AddressSpaceId{*observed_memory_spaces.begin()};
                } else if (has_relevant_store) {
                    GlobalDfgResolutionResult unknown;
                    unknown.has_unresolved_remainder = true;
                    unknown.incomplete_reason = "stack_memory_space_ambiguous";
                    append_alternative(unknown, unknown_alternative(
                        call.graph->function, callee_location.storage,
                        "negative stack argument coordinates require one known STORE address space"));
                    return unknown;
                }
            } else {
                mapped.storage.offset = static_cast<std::uint64_t>(entry_relative_offset);
            }
            if (mapped.storage.space.name() == "stack") {
                std::set<std::string> observed_memory_spaces;
                bool has_unqualified_store = false;
                bool has_store = false;
                for (const auto& operation : call.graph->operations) {
                    if (operation.low_pcode.opcode != PcodeOpcode::store)
                        continue;
                    has_store = true;
                    if (!operation.low_pcode.memory_space) {
                        has_unqualified_store = true;
                        continue;
                    }
                    if (!callee_location.memory_space ||
                        *callee_location.memory_space == *operation.low_pcode.memory_space)
                        observed_memory_spaces.insert(operation.low_pcode.memory_space->name());
                }
                if (callee_location.memory_contents) {
                    // Explicit memory-content queries keep the caller-selected address space and use real STOREs.
                    mapped.memory_contents = true;
                } else if (callee_location.memory_space) {
                    // An explicitly selected memory space means the caller asks about bytes, not a normalized slot.
                    mapped.memory_contents = true;
                } else if (observed_memory_spaces.size() == 1U && !has_unqualified_store) {
                    // Raw Low P-code carries stack arguments through STORE addresses, while hand-normalized fixtures
                    // may still use stack-space COPYs; infer the memory path only when its space is unambiguous.
                    mapped.memory_contents = true;
                    if (!mapped.memory_space)
                        mapped.memory_space = AddressSpaceId{*observed_memory_spaces.begin()};
                } else if (observed_memory_spaces.size() > 1U || has_unqualified_store || has_store) {
                    GlobalDfgResolutionResult unknown;
                    unknown.has_unresolved_remainder = true;
                    unknown.incomplete_reason = "stack_memory_space_ambiguous";
                    append_alternative(unknown, unknown_alternative(
                                                    call.graph->function, mapped.storage,
                                                    "stack argument STOREs do not identify one memory space"));
                    return unknown;
                }
            }
        }
        auto input_policy = policy;
        std::size_t prior_stack_states = 0U;
        if (callee_location.storage.space.name() == "stack") {
            // Reuse the stack work already spent on frame mapping so the nested LOAD resolution stays inside the
            // caller's original per-query budget rather than receiving a second full allowance.
            prior_stack_states = stack_resolution_states;
            input_policy.maximum_visited_states -= std::min(input_policy.maximum_visited_states, prior_stack_states);
        }
        auto result = resolve_local_locked(*call.graph,
                                           GlobalDfgProgramPoint{call.boundary->operation,
                                                                GlobalDfgPointPosition::before},
                                           mapped, input_policy, active_calls, call_depth);
        if (!result)
            return std::unexpected(result.error());
        result->visited_states += prior_stack_states;
        if (call.boundary->kind == GlobalDfgCallKind::tail &&
            callee_location.storage.space.name() == "stack") {
            const auto callers = incoming_calls_.find(function_key(call.graph->function));
            if (callers != incoming_calls_.end()) {
                auto expanded = *result;
                expanded.alternatives.clear();
                for (const auto& alternative : result->alternatives) {
                    const bool is_transit_entry = alternative.value.kind == GlobalDfgValueKind::local_entry &&
                                                  alternative.value.storage == mapped.storage;
                    if (!is_transit_entry) {
                        append_alternative(expanded, alternative);
                        continue;
                    }
                    bool found_caller = false;
                    for (const auto& caller_site : callers->second) {
                        const auto caller = locate_call_locked(caller_site);
                        if (!caller.boundary || !caller.graph)
                            continue;
                        const auto [caller_targets, caller_residual, caller_target_version] =
                            target_keys_locked(caller_site, *caller.boundary, &policy);
                        static_cast<void>(caller_target_version);
                        if (std::ranges::find(caller_targets, function_key(call.graph->function)) ==
                            caller_targets.end())
                            continue;
                        found_caller = true;
                        if (call_depth + 1U >= recursive_call_depth_limit(policy) ||
                            active_calls.contains(caller_site)) {
                            expanded.has_unresolved_remainder = true;
                            expanded.incomplete_reason = call_depth + 1U >= recursive_call_depth_limit(policy)
                                                             ? "call_depth_budget"
                                                             : "tail_input_caller_cycle";
                            append_alternative(expanded, unknown_alternative(
                                caller.graph->function, callee_location.storage,
                                "tail input reached a repeated or depth-limited caller frame"));
                            continue;
                        }
                        auto caller_calls = active_calls;
                        caller_calls.insert(caller_site);
                        auto caller_input = resolve_call_input_locked(
                            caller, GlobalDfgLocation{mapped.storage, false, {}}, policy, caller_calls,
                            call_depth + 1U);
                        if (!caller_input) {
                            expanded.has_unresolved_remainder = true;
                            if (expanded.incomplete_reason.empty())
                                expanded.incomplete_reason = "tail_input_caller_resolution_failed";
                            append_alternative(expanded, unknown_alternative(
                                caller.graph->function, callee_location.storage,
                                "tail input could not be mapped through its installed caller"));
                            continue;
                        }
                        expanded.visited_states = std::min(
                            policy.maximum_visited_states,
                            expanded.visited_states + std::min(caller_input->visited_states,
                                policy.maximum_visited_states -
                                    std::min(expanded.visited_states, policy.maximum_visited_states)));
                        expanded.summary_cache_hits += caller_input->summary_cache_hits;
                        const auto target_guard = "target(" + function_key(call.graph->function) + ")";
                        for (auto caller_alternative : caller_input->alternatives) {
                            caller_alternative.guard = alternative.guard == "true"
                                ? caller_alternative.guard
                                : "(" + alternative.guard + " && " + caller_alternative.guard + ")";
                            if (!caller_residual)
                                caller_alternative.guard = caller_alternative.guard == "true"
                                    ? target_guard
                                    : "(" + target_guard + " && " + caller_alternative.guard + ")";
                            append_alternative(expanded, std::move(caller_alternative));
                        }
                        expanded.has_unresolved_remainder = expanded.has_unresolved_remainder ||
                                                            caller_residual ||
                                                            caller_input->has_unresolved_remainder;
                        if (expanded.incomplete_reason.empty() && !caller_input->incomplete_reason.empty())
                            expanded.incomplete_reason = caller_input->incomplete_reason;
                    }
                    if (!found_caller)
                        append_alternative(expanded, alternative);
                }
                *result = std::move(expanded);
            }
        }
        for (auto& alternative : result->alternatives) {
            alternative.provenance.push_back(GlobalDfgNodeRef{call.graph->function, call.graph->graph_version,
                                                              call.boundary->operation, true});
        }
        return result;
    }

    /// Reports one finite-domain result from a reachable call-graph preservation analysis.
    struct TargetPreservationSummary final {
        /// True only when every reachable candidate and modeled path preserves the requested slice.
        bool preserves{};
        /// Number of distinct function summaries examined for this query or zero on a cache hit.
        std::size_t visited_functions{};
        /// True when the versioned summary cache supplied the result.
        bool cache_hit{};
        /// Stable reason when the analysis could not prove preservation within its state budget.
        std::string incomplete_reason;
    };

    /// Solves call-target storage preservation with a finite descending worklist over its reachable call graph.
    /// Starting from locally safe functions lets a pure recursive SCC reach the preserving fixed point; any local
    /// write, incomplete target, or unsafe callee removes preservation and propagates that fact to its callers.
    /// @param function Candidate callee identity whose output relation is being summarized.
    /// @param storage Exact caller/callee storage slice queried; empty slices cannot establish preservation.
    /// @param maximum_visited_functions Shared query-state allowance for distinct reachable function summaries.
    /// @param query_policy Target view whose closure and cache identity must remain consistent for this summary.
    /// @return Revision-keyed preservation fact, bounded work cost, cache status, and any incompleteness reason.
    [[nodiscard]] TargetPreservationSummary target_preserves_storage_locked(
        const FunctionKey& function, const StorageLocation& storage,
        std::size_t maximum_visited_functions, const GlobalDfgQueryPolicy& query_policy) const {
        struct FunctionSummary final {
            /// Whether this graph's local operations and declared machine effects preserve the requested bytes.
            bool locally_preserving{};
            /// Every installed callee target that must also preserve the same storage slice.
            std::vector<std::string> callees;
        };
        TargetPreservationSummary result;
        const auto root_key = function_key(function);
        const auto root = functions_.find(root_key);
        if (root == functions_.end()) {
            result.incomplete_reason = "candidate_graph_unavailable";
            return result;
        }
        if (storage.size == 0U) {
            result.incomplete_reason = "empty_storage_slice";
            return result;
        }

        // The signature pins body revisions and only reachable target sets, so a changed SCC cannot reuse stale
        // preservation facts while edits to a disconnected component keep this bounded cache entry valid.
        const auto dependency_signature = target_dependency_signature_locked(*root->second, query_policy);
        const auto cache_key = root_key + "/" + storage_key(storage) + "/" + dependency_signature;
        {
            std::lock_guard cache_lock{target_preservation_cache_mutex_};
            const auto cached = target_preservation_cache_.find(cache_key);
            if (cached != target_preservation_cache_.end()) {
                if (maximum_visited_functions == 0U) {
                    result.incomplete_reason = "call_summary_state_budget";
                    return result;
                }
                result.preserves = cached->second;
                result.visited_functions = 1U;
                result.cache_hit = true;
                return result;
            }
        }

        std::unordered_map<std::string, FunctionSummary> summaries;
        std::deque<std::string> pending{root_key};
        while (!pending.empty()) {
            auto current_key = std::move(pending.front());
            pending.pop_front();
            if (summaries.contains(current_key))
                continue;
            if (result.visited_functions >= maximum_visited_functions) {
                result.incomplete_reason = "call_summary_state_budget";
                return result;
            }
            ++result.visited_functions;
            const auto graph = functions_.find(current_key);
            if (graph == functions_.end()) {
                summaries.emplace(std::move(current_key), FunctionSummary{false, {}});
                continue;
            }

            const auto& local = *graph->second;
            FunctionSummary summary;
            summary.locally_preserving = !local.cfg_incomplete && !local.has_unmodeled_control_flow &&
                !std::ranges::any_of(local.operations, [&](const GlobalDfgOperation& operation) {
                    return operation.low_pcode.output && storage_overlaps(*operation.low_pcode.output, storage);
                });
            if (local.effect_profile && local.effect_profile->convention_is_established &&
                std::ranges::any_of(local.effect_profile->volatile_storage, [&](const StorageLocation& volatile_slice) {
                    return storage_overlaps(volatile_slice, storage);
                }))
                summary.locally_preserving = false;

            if (!local.call_boundaries.empty()) {
                const bool profile_preserves_calls = local.effect_profile &&
                    local.effect_profile->convention_is_established &&
                    std::ranges::any_of(local.effect_profile->preserved_storage,
                                        [&](const StorageLocation& preserved_slice) {
                                            return storage_covers(preserved_slice, storage);
                                        }) &&
                    !std::ranges::any_of(local.effect_profile->volatile_storage,
                                         [&](const StorageLocation& volatile_slice) {
                                             return storage_overlaps(volatile_slice, storage);
                                         });
                summary.locally_preserving = summary.locally_preserving && profile_preserves_calls;
            }

            for (const auto& nested_call : local.call_boundaries) {
                const auto [nested_targets, residual, revision] =
                    target_keys_locked(nested_call.id, nested_call, &query_policy);
                static_cast<void>(revision);
                if (nested_targets.empty() || residual)
                    summary.locally_preserving = false;
                for (const auto& nested_target_key : nested_targets) {
                    if (!functions_.contains(nested_target_key)) {
                        summary.locally_preserving = false;
                        continue;
                    }
                    summary.callees.push_back(nested_target_key);
                    pending.push_back(nested_target_key);
                }
            }
            summaries.emplace(std::move(current_key), std::move(summary));
        }

        // This is a descending finite lattice: every function begins at its local upper bound, and an unsafe callee
        // can only remove preservation from its callers. A cycle without a base clobber therefore terminates safely.
        std::unordered_map<std::string, bool> preserves;
        std::unordered_map<std::string, std::vector<std::string>> callers_by_callee;
        std::deque<std::string> unsafe_functions;
        for (const auto& [current_key, summary] : summaries) {
            preserves.emplace(current_key, summary.locally_preserving);
            if (!summary.locally_preserving)
                unsafe_functions.push_back(current_key);
            for (const auto& callee_key : summary.callees)
                callers_by_callee[callee_key].push_back(current_key);
        }
        while (!unsafe_functions.empty()) {
            auto unsafe_key = std::move(unsafe_functions.front());
            unsafe_functions.pop_front();
            const auto callers = callers_by_callee.find(unsafe_key);
            if (callers == callers_by_callee.end())
                continue;
            for (const auto& caller_key : callers->second) {
                auto caller_state = preserves.find(caller_key);
                if (caller_state == preserves.end() || !caller_state->second)
                    continue;
                caller_state->second = false;
                unsafe_functions.push_back(caller_key);
            }
        }
        const auto root_state = preserves.find(root_key);
        result.preserves = root_state != preserves.end() && root_state->second;

        // Only completed facts enter the fixed-size cache; a query stopped by its state budget cannot poison a
        // later query with a larger allowance.
        constexpr std::size_t maximum_preservation_cache_entries = 512U;
        {
            std::lock_guard cache_lock{target_preservation_cache_mutex_};
            if (!target_preservation_cache_.contains(cache_key)) {
                if (target_preservation_cache_order_.size() >= maximum_preservation_cache_entries) {
                    target_preservation_cache_.erase(target_preservation_cache_order_.front());
                    target_preservation_cache_order_.pop_front();
                }
                target_preservation_cache_order_.push_back(cache_key);
            }
            target_preservation_cache_.insert_or_assign(cache_key, result.preserves);
        }
        return result;
    }

    /// Solves whether a complete known call closure can change any byte in one P-code memory space.
    /// A descending function worklist lets a no-write recursive SCC prove preservation while any local write,
    /// unknown effect, incomplete CFG, or unresolved call target retracts the fact before it reaches callers.
    /// @param function Candidate callee whose post-call memory relation is being summarized.
    /// @param memory_space Requested P-code address space; no value asks for preservation across every space.
    /// @param maximum_visited_functions Shared query-state allowance for distinct reachable function summaries.
    /// @param query_policy Target view whose closure and cache identity must remain consistent for this summary.
    /// @return Revision-keyed preservation fact, bounded work cost, cache status, and any incompleteness reason.
    [[nodiscard]] TargetPreservationSummary target_preserves_memory_space_locked(
        const FunctionKey& function, const std::optional<AddressSpaceId>& memory_space,
        std::size_t maximum_visited_functions, const GlobalDfgQueryPolicy& query_policy) const {
        struct FunctionSummary final {
            /// True only when this function has no reachable memory write or unresolved memory effect.
            bool locally_preserving{};
            /// Known complete callees whose memory effects must also preserve the queried address space.
            std::vector<std::string> callees;
        };
        TargetPreservationSummary result;
        telemetry::Span span{"global_dfg.solve_recursive_memory_preservation", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        span.attribute("recode.global_dfg.memory_summary.memory_space_known", memory_space.has_value());
        // One finalizer keeps span fields and lifecycle logs consistent across cache, budget, and fixed-point paths.
        const auto finish = [&](std::string_view outcome) {
            span.attribute("recode.global_dfg.memory_summary.visited_functions",
                           static_cast<std::int64_t>(result.visited_functions));
            span.attribute("recode.global_dfg.memory_summary.cache_hit", result.cache_hit);
            span.attribute("recode.global_dfg.memory_summary.preserves", result.preserves);
            span.attribute("recode.global_dfg.memory_summary.incomplete_reason",
                           result.incomplete_reason.empty() ? "none" : result.incomplete_reason);
            span.result(outcome);
            const auto severity = outcome == "ok" ? telemetry::Severity::debug : telemetry::Severity::warning;
            telemetry::log(severity, "global_dfg",
                           "Recursive memory preservation summary completed",
                           std::array{telemetry::Field{"recode.global_dfg.memory_summary.outcome",
                                                       std::string{outcome}},
                                      telemetry::Field{"recode.global_dfg.memory_summary.preserves",
                                                       result.preserves},
                                      telemetry::Field{"recode.global_dfg.memory_summary.cache_hit",
                                                       result.cache_hit},
                                      telemetry::Field{"recode.global_dfg.memory_summary.visited_functions",
                                                       static_cast<std::int64_t>(result.visited_functions)},
                                      telemetry::Field{"recode.global_dfg.memory_summary.incomplete_reason",
                                                       result.incomplete_reason.empty() ? "none"
                                                                                        : result.incomplete_reason}});
            return result;
        };

        const auto root_key = function_key(function);
        const auto root = functions_.find(root_key);
        if (root == functions_.end()) {
            result.incomplete_reason = "candidate_graph_unavailable";
            return finish("partial");
        }
        if (maximum_visited_functions == 0U) {
            result.incomplete_reason = "call_summary_state_budget";
            return finish("partial");
        }

        // The dependency signature pins body revisions and exact target overlays so a changed SCC cannot reuse a
        // stale no-write fact. The dedicated memory cache keeps its key domain disjoint from register-slice keys.
        const auto dependency_signature = target_dependency_signature_locked(*root->second, query_policy);
        const auto memory_space_key = memory_space ? memory_space->name() : std::string{"*"};
        const auto cache_key = root_key + "/memory-space:" + memory_space_key + "/" + dependency_signature;
        {
            std::lock_guard cache_lock{memory_preservation_cache_mutex_};
            const auto cached = memory_preservation_cache_.find(cache_key);
            if (cached != memory_preservation_cache_.end()) {
                result.preserves = cached->second;
                result.visited_functions = 1U;
                result.cache_hit = true;
                return finish("ok");
            }
        }

        std::unordered_map<std::string, FunctionSummary> summaries;
        std::deque<std::string> pending{root_key};
        while (!pending.empty()) {
            auto current_key = std::move(pending.front());
            pending.pop_front();
            if (summaries.contains(current_key))
                continue;
            if (result.visited_functions >= maximum_visited_functions) {
                result.incomplete_reason = "call_summary_state_budget";
                return finish("partial");
            }
            ++result.visited_functions;
            const auto graph = functions_.find(current_key);
            if (graph == functions_.end()) {
                summaries.emplace(std::move(current_key), FunctionSummary{false, {}});
                continue;
            }

            const auto& local = *graph->second;
            FunctionSummary summary;
            const auto reachable_blocks = reachable_block_ids(local);
            std::unordered_map<GlobalDfgId, const GlobalDfgCallBoundary*> calls_by_operation;
            for (const auto& boundary : local.call_boundaries)
                calls_by_operation.emplace(boundary.operation, &boundary);

            // A post-call summary needs at least one modeled normal exit; known non-returning functions and
            // unbounded loops have no ordinary memory state to return to the caller.
            const bool has_normal_exit = std::ranges::any_of(local.blocks, [&](const GlobalDfgBlock& block) {
                if (!reachable_blocks.contains(block.id))
                    return false;
                if (block.successors.empty())
                    return true;
                return std::ranges::any_of(local.call_boundaries, [&](const GlobalDfgCallBoundary& boundary) {
                    return boundary.block == block.id && boundary.kind == GlobalDfgCallKind::tail;
                });
            });
            const auto source_input = source_inputs_.find(current_key);
            const bool function_marked_non_returning = source_input != source_inputs_.end() &&
                                                        source_input->second.function.no_return;
            const bool entry_is_known_non_returning = known_no_return_entry_keys_.contains(function_entry_key(
                local.function.entry.space.name(), local.function.entry.offset));
            // Non-returning targets have no ordinary post-call value, even when their reachable body has no STORE.
            summary.locally_preserving = !function_marked_non_returning && !entry_is_known_non_returning &&
                                         !local.cfg_incomplete && !local.has_unmodeled_control_flow && has_normal_exit;

            for (const auto& operation : local.operations) {
                const auto semantics = recode::core::pcode_operation_semantics(operation.low_pcode.opcode);
                const auto block = local.operation_blocks.find(operation.id);
                if (block == local.operation_blocks.end()) {
                    // Missing block ownership is not evidence that an opaque effect or call is unreachable.
                    if (semantics.effects.unknown_effect || semantics.effects.writes_memory ||
                        semantics.effects.may_call || operation.low_pcode.volatile_access ||
                        operation.low_pcode.atomic_access)
                        summary.locally_preserving = false;
                    continue;
                }
                if (!reachable_blocks.contains(block->second))
                    continue;
                const auto boundary = calls_by_operation.find(operation.id);
                const bool known_call = boundary != calls_by_operation.end() && semantics.effects.may_call;
                const bool memory_space_matches = !memory_space || !operation.low_pcode.memory_space ||
                                                  operation.low_pcode.memory_space == memory_space;

                // Volatile and atomic accesses can observe or mutate memory outside a stable sequential summary.
                // Keep the barrier local when the provider identifies another address space precisely.
                if ((operation.low_pcode.volatile_access || operation.low_pcode.atomic_access) && memory_space_matches)
                    summary.locally_preserving = false;
                // A recognized call is summarized through its complete target set below; treating CALL's generic
                // opaque effect bit as an unknown write here would prevent every recursive call SCC from converging.
                if (known_call)
                    continue;
                if (semantics.effects.unknown_effect ||
                    (semantics.effects.writes_memory && memory_space_matches) || semantics.effects.may_call)
                    summary.locally_preserving = false;
            }

            for (const auto& nested_call : local.call_boundaries) {
                if (!local.operation_blocks.contains(nested_call.operation) ||
                    !reachable_blocks.contains(local.operation_blocks.at(nested_call.operation)))
                    continue;
                const auto [nested_targets, residual, revision] =
                    target_keys_locked(nested_call.id, nested_call, &query_policy);
                static_cast<void>(revision);
                if (nested_targets.empty() || residual)
                    summary.locally_preserving = false;
                for (const auto& nested_target_key : nested_targets) {
                    if (!functions_.contains(nested_target_key)) {
                        summary.locally_preserving = false;
                        continue;
                    }
                    summary.callees.push_back(nested_target_key);
                    pending.push_back(nested_target_key);
                }
            }
            summaries.emplace(std::move(current_key), std::move(summary));
        }

        // Preservation is a greatest fixed point: each graph starts with its local no-write fact, then an unsafe
        // callee removes that fact from every dependent caller. A pure cycle therefore stabilizes as preserving.
        std::unordered_map<std::string, bool> preserves;
        std::unordered_map<std::string, std::vector<std::string>> callers_by_callee;
        std::deque<std::string> unsafe_functions;
        for (const auto& [current_key, summary] : summaries) {
            preserves.emplace(current_key, summary.locally_preserving);
            if (!summary.locally_preserving)
                unsafe_functions.push_back(current_key);
            for (const auto& callee_key : summary.callees)
                callers_by_callee[callee_key].push_back(current_key);
        }
        while (!unsafe_functions.empty()) {
            auto unsafe_key = std::move(unsafe_functions.front());
            unsafe_functions.pop_front();
            const auto callers = callers_by_callee.find(unsafe_key);
            if (callers == callers_by_callee.end())
                continue;
            for (const auto& caller_key : callers->second) {
                auto caller_state = preserves.find(caller_key);
                if (caller_state == preserves.end() || !caller_state->second)
                    continue;
                caller_state->second = false;
                unsafe_functions.push_back(caller_key);
            }
        }
        const auto root_state = preserves.find(root_key);
        result.preserves = root_state != preserves.end() && root_state->second;

        // Only completed facts enter the fixed-size cache; budget-limited closure discovery cannot poison a later
        // query whose shared state allowance is larger.
        constexpr std::size_t maximum_preservation_cache_entries = 512U;
        {
            std::lock_guard cache_lock{memory_preservation_cache_mutex_};
            if (!memory_preservation_cache_.contains(cache_key)) {
                if (memory_preservation_cache_order_.size() >= maximum_preservation_cache_entries) {
                    memory_preservation_cache_.erase(memory_preservation_cache_order_.front());
                    memory_preservation_cache_order_.pop_front();
                }
                memory_preservation_cache_order_.push_back(cache_key);
            }
            memory_preservation_cache_.insert_or_assign(cache_key, result.preserves);
        }
        return finish("ok");
    }

    /// Resolves a requested storage slice at every modeled terminating exit of one known function.
    /// @param graph Immutable callee graph whose exit state is queried.
    /// @param location Exact register or memory location whose state is requested.
    /// @param policy Shared state, depth, and alias budgets for nested resolution.
    /// @param active_calls Call boundaries already active on the current resolution path.
    /// @param call_depth Current explicit summary depth.
    /// @return Joined exit alternatives, retaining uncertainty from missing exits and incomplete local control flow.
    [[nodiscard]] GlobalDfgResolutionResult resolve_function_exit_locked(
        const GlobalDfgLocalGraph& graph, const GlobalDfgLocation& location, const GlobalDfgQueryPolicy& policy,
        const std::set<std::string>& active_calls, std::size_t call_depth) const {
        GlobalDfgResolutionResult result;
        result.graph_version = graph.graph_version;
        result.target_snapshot_version = target_snapshot_version_;
        if (graph.cfg_incomplete || graph.has_unmodeled_control_flow) {
            result.has_unresolved_remainder = true;
            result.incomplete_reason = graph.has_unmodeled_control_flow ? "unmodeled_local_control_flow"
                                                                        : "incomplete_local_cfg";
        }

        const auto reachable_blocks = reachable_block_ids(graph);
        bool saw_exit = false;
        for (const auto& block : graph.blocks) {
            if (!reachable_blocks.contains(block.id))
                continue;
            if (!block.successors.empty()) {
                const auto tail_boundary = std::ranges::find_if(
                    graph.call_boundaries, [&](const auto& boundary) {
                        return boundary.block == block.id && boundary.kind == GlobalDfgCallKind::tail;
                    });
                if (tail_boundary == graph.call_boundaries.end())
                    continue;
                saw_exit = true;
                if (call_depth >= recursive_call_depth_limit(policy) || active_calls.contains(tail_boundary->id)) {
                    result.has_unresolved_remainder = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = call_depth >= recursive_call_depth_limit(policy)
                                                       ? "call_depth_budget"
                                                       : "recursive_tail_transfer_cycle";
                    append_alternative(result, unknown_alternative(
                        graph.function, location.storage,
                        "tail-transfer exit could not be followed within the active call bounds"));
                    continue;
                }
                const auto remaining_states = policy.maximum_visited_states -
                    std::min(result.visited_states, policy.maximum_visited_states);
                if (remaining_states == 0U) {
                    result.has_unresolved_remainder = true;
                    result.incomplete_reason = "visited_state_budget";
                    append_alternative(result, unknown_alternative(
                        graph.function, location.storage, "query budget stopped tail-transfer output resolution"));
                    break;
                }
                auto tail_policy = policy;
                tail_policy.maximum_visited_states = remaining_states;
                auto tail_calls = active_calls;
                tail_calls.insert(tail_boundary->id);
                const auto tail_call = locate_call_locked(tail_boundary->id);
                const auto tail_result = resolve_call_output_locked(
                    tail_call, location, tail_policy, tail_calls, call_depth + 1U);
                if (!tail_call.boundary || !tail_call.graph) {
                    result.has_unresolved_remainder = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "tail_transfer_target_unavailable";
                    append_alternative(result, unknown_alternative(
                        graph.function, location.storage, "tail-transfer call owner was not installed"));
                    continue;
                }
                result.visited_states += std::min(tail_result.visited_states, remaining_states);
                result.summary_cache_hits += tail_result.summary_cache_hits;
                for (auto alternative : tail_result.alternatives)
                    append_alternative(result, std::move(alternative));
                result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                  tail_result.has_unresolved_remainder;
                if (result.incomplete_reason.empty() && !tail_result.incomplete_reason.empty())
                    result.incomplete_reason = tail_result.incomplete_reason;
                continue;
            }
            saw_exit = true;
            if (block.operations.empty()) {
                result.has_unresolved_remainder = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "empty_callee_exit";
                append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                               "callee has an empty modeled exit block"));
                continue;
            }

            const auto remaining_states = policy.maximum_visited_states -
                std::min(result.visited_states, policy.maximum_visited_states);
            if (remaining_states == 0U) {
                result.has_unresolved_remainder = true;
                result.incomplete_reason = "visited_state_budget";
                break;
            }
            auto exit_policy = policy;
            exit_policy.maximum_visited_states = remaining_states;
            auto nested_calls = active_calls;
            const auto exit = resolve_local_locked(
                graph,
                GlobalDfgProgramPoint{block.operations.back(), GlobalDfgPointPosition::after, graph.graph_version},
                location, exit_policy, nested_calls, call_depth);
            if (!exit) {
                result.has_unresolved_remainder = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "callee_exit_resolution_failed";
                append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                               "callee exit state could not be resolved"));
                continue;
            }
            result.visited_states += std::min(exit->visited_states, remaining_states);
            result.summary_cache_hits += exit->summary_cache_hits;
            for (const auto& alternative : exit->alternatives)
                append_alternative(result, alternative);
            result.has_unresolved_remainder = result.has_unresolved_remainder || exit->has_unresolved_remainder;
            if (result.incomplete_reason.empty() && !exit->incomplete_reason.empty())
                result.incomplete_reason = exit->incomplete_reason;
        }

        if (!saw_exit) {
            result.has_unresolved_remainder = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = "callee_has_no_reachable_exit";
            append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                           "callee has no modeled terminating exit"));
        } else if (result.alternatives.empty()) {
            result.has_unresolved_remainder = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = "callee_exit_has_no_value_alternative";
            append_alternative(result, unknown_alternative(graph.function, location.storage,
                                                           "callee exit produced no value alternative"));
        }
        return result;
    }

    /// Finds the only call that can supply a function's return register when the local body is a proven relay.
    /// @param graph Immutable candidate callee whose post-call state may be returned unchanged.
    /// @param location Register slice requested by the caller; memory results are intentionally excluded.
    /// @return The local CALL boundary only when every local operation and CFG fact proves a single relay path.
    /// @post Rejection leaves the general resolver responsible for all branches, effects, tails, and unknown routes.
    [[nodiscard]] const GlobalDfgCallBoundary* proven_return_relay_locked(
        const GlobalDfgLocalGraph& graph, const GlobalDfgLocation& location) const {
        if (location.memory_contents || location.storage.space.name() != "register" || graph.cfg_incomplete ||
            graph.has_unmodeled_control_flow || !graph.dominance_complete || !graph.post_dominance_complete ||
            graph.blocks.size() != 2U || graph.operations.size() != 2U || graph.call_boundaries.size() != 1U)
            return nullptr;

        if (graph.calling_convention_profile &&
            !convention_register_effect(*graph.calling_convention_profile, location.storage).first)
            return nullptr;

        // Exceptional and non-returning edges carry control facts that a value-only relay cannot discharge.
        if (std::ranges::any_of(graph.cfg_edges, [](const GlobalDfgCfgEdge& edge) {
                return edge.transfer_kind != GlobalDfgControlTransferKind::normal;
            }))
            return nullptr;

        // Machine-level preservation is stronger than a same-named local register write: this relay cannot
        // manufacture an output for a storage slice that its own established ABI says is preserved.
        if (graph.effect_profile && graph.effect_profile->convention_is_established &&
            std::ranges::any_of(graph.effect_profile->preserved_storage, [&](const StorageLocation& preserved_slice) {
                return storage_covers(preserved_slice, location.storage);
            }))
            return nullptr;

        const auto source = source_inputs_.find(function_key(graph.function));
        if ((source != source_inputs_.end() && source->second.function.no_return) ||
            known_no_return_entry_keys_.contains(function_entry_key(graph.function.entry.space.name(),
                                                                    graph.function.entry.offset)))
            return nullptr;

        const auto& call_operation = graph.operations.front();
        const auto& return_operation = graph.operations.back();
        const auto& boundary = graph.call_boundaries.front();
        const auto call_block = std::ranges::find(graph.blocks, boundary.block, &GlobalDfgBlock::id);
        const auto return_block = std::ranges::find_if(graph.blocks, [&](const auto& candidate) {
            return std::ranges::find(candidate.operations, return_operation.id) != candidate.operations.end();
        });
        // An indirect boundary is a valid relay shape; its pinned query-time target set is checked before traversal.
        const bool is_supported_call_boundary =
            (boundary.kind == GlobalDfgCallKind::direct && boundary.direct_target.has_value() &&
             call_operation.low_pcode.opcode == PcodeOpcode::call) ||
            (boundary.kind == GlobalDfgCallKind::indirect &&
             call_operation.low_pcode.opcode == PcodeOpcode::call_ind);
        if (call_block == graph.blocks.end() || return_block == graph.blocks.end() || call_block == return_block ||
            call_block->operations.size() != 1U || call_block->operations.front() != call_operation.id ||
            call_block->successors.size() != 1U || return_block->operations.size() != 1U ||
            return_block->operations.front() != return_operation.id || !return_block->successors.empty() ||
            return_operation.low_pcode.opcode != PcodeOpcode::return_op ||
            boundary.operation != call_operation.id || !is_supported_call_boundary)
            return nullptr;

        const auto normal_return_edge = std::ranges::find_if(graph.cfg_edges, [&](const auto& edge) {
            return edge.source == call_block->id && edge.destination == return_block->id &&
                   edge.predicate == GlobalDfgEdgePredicate::unconditional && edge.guard_expression == "true" &&
                   edge.transfer_kind == GlobalDfgControlTransferKind::normal;
        });
        if (normal_return_edge == graph.cfg_edges.end())
            return nullptr;

        const auto call_guard = graph.operation_guards.find(call_operation.id);
        const auto return_guard = graph.operation_guards.find(return_operation.id);
        if (call_guard == graph.operation_guards.end() || return_guard == graph.operation_guards.end() ||
            !call_guard->second.complete || !return_guard->second.complete ||
            call_guard->second.expression != "true" || return_guard->second.expression != "true")
            return nullptr;
        return &boundary;
    }

    /// Resolves a complete chain of exact call/return relays without recursive host-stack growth.
    /// @param call Initial caller boundary whose output is requested.
    /// @param location Register slice returned through the relay chain.
    /// @param policy Public query budgets and selected reference/summary mode.
    /// @param active_calls Ancestor call sites that must still participate in cycle detection.
    /// @param call_depth Explicit route depth already consumed by an enclosing query.
    /// @return A resolved result when at least one exact relay was summarized; no value asks the raw resolver to run.
    /// @post Every summarized continuation is tied to its exact caller boundary, target, guard, and provenance.
    [[nodiscard]] std::optional<GlobalDfgResolutionResult> resolve_return_relay_chain_locked(
        const LocatedCall& call, const GlobalDfgLocation& location, const GlobalDfgQueryPolicy& policy,
        const std::set<std::string>& active_calls, std::size_t call_depth) const {
        if (!call.graph || !call.boundary || location.memory_contents ||
            location.storage.space.name() != "register" || call_depth >= policy.maximum_call_depth ||
            policy.maximum_visited_states == 0U)
            return std::nullopt;

        const auto [initial_targets, initial_residual, initial_target_version] =
            target_keys_locked(call.boundary->id, *call.boundary, &policy);
        static_cast<void>(initial_target_version);
        if (initial_targets.size() != 1U || initial_residual)
            return std::nullopt;
        auto target = functions_.find(initial_targets.front());
        if (target == functions_.end())
            return std::nullopt;
        const auto* first_relay = proven_return_relay_locked(*target->second, location);
        if (!first_relay)
            return std::nullopt;

        /// One exact caller boundary and target identity form a matched continuation frame during iterative unwind.
        struct ReturnRelayFrame final {
            /// Call boundary whose continuation resumes after the summarized target returns.
            LocatedCall continuation;
            /// Sole exhaustive target selected at this exact boundary.
            std::string target_key;
        };
        std::vector<ReturnRelayFrame> frames;
        frames.push_back(ReturnRelayFrame{call, initial_targets.front()});
        std::set<std::string> visited_call_sites{call.boundary->id};
        LocatedCall current = locate_call_locked(first_relay->id);
        std::size_t work_states = 1U;
        bool guard_route_compacted{};

        telemetry::Span span{"global_dfg.solve_return_relay_chain", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        span.attribute("recode.global_dfg.return_relay.storage_space",
                       bounded_telemetry_label(location.storage.space.name()));
        span.attribute("recode.global_dfg.return_relay.storage_size",
                       static_cast<std::int64_t>(location.storage.size));

        /// Adds a summarized outer route to every candidate while retaining inner-to-outer value provenance order.
        /// @param result Leaf result or an explicitly constructed unresolved summary result.
        /// @return The result with exact relay target guards, operation references, and bounded work accounting.
        const auto unwind_frames = [&](GlobalDfgResolutionResult result) {
            constexpr std::size_t maximum_rendered_guard_bytes = 512U;
            std::size_t rendered_target_guard_bytes{};
            bool target_route_exceeds_render_budget{};
            for (auto frame = frames.rbegin(); frame != frames.rend(); ++frame) {
                const auto target_guard_bytes = std::string_view{"target()"}.size() + frame->target_key.size();
                const auto separator_bytes = rendered_target_guard_bytes == 0U ? 0U : 4U;
                if (target_guard_bytes > maximum_rendered_guard_bytes ||
                    separator_bytes > maximum_rendered_guard_bytes -
                                          std::min(target_guard_bytes, maximum_rendered_guard_bytes) ||
                    rendered_target_guard_bytes > maximum_rendered_guard_bytes -
                                                      std::min(maximum_rendered_guard_bytes,
                                                               target_guard_bytes + separator_bytes)) {
                    target_route_exceeds_render_budget = true;
                    break;
                }
                rendered_target_guard_bytes += target_guard_bytes + separator_bytes;
            }
            // Exact direct targets are tautological selection facts; when their rendering exceeds the guard cap,
            // graph-qualified call provenance retains the entire route without emitting an incomplete guard string.
            std::vector<bool> compact_guard_routes;
            compact_guard_routes.reserve(result.alternatives.size());
            for (const auto& alternative : result.alternatives) {
                const auto leaf_guard_bytes = alternative.guard == "true" ? 0U : alternative.guard.size() + 4U;
                const bool compact_this_guard = target_route_exceeds_render_budget ||
                    leaf_guard_bytes > maximum_rendered_guard_bytes ||
                    rendered_target_guard_bytes > maximum_rendered_guard_bytes -
                                                      std::min(maximum_rendered_guard_bytes, leaf_guard_bytes);
                compact_guard_routes.push_back(compact_this_guard);
                guard_route_compacted = guard_route_compacted || compact_this_guard;
            }
            for (auto frame = frames.rbegin(); frame != frames.rend(); ++frame) {
                for (std::size_t index = 0U; index < result.alternatives.size(); ++index) {
                    auto& alternative = result.alternatives[index];
                    if (!compact_guard_routes[index]) {
                        const auto target_guard = "target(" + frame->target_key + ")";
                        alternative.guard = alternative.guard == "true"
                                                ? target_guard
                                                : conjoin_guard_expressions(target_guard + " && " + alternative.guard);
                    }
                    alternative.provenance.push_back(GlobalDfgNodeRef{
                        frame->continuation.graph->function, frame->continuation.graph->graph_version,
                        frame->continuation.boundary->operation, true});
                }
            }
            const auto remaining_states = policy.maximum_visited_states -
                                          std::min(work_states, policy.maximum_visited_states);
            result.visited_states = work_states + std::min(result.visited_states, remaining_states);
            result.target_snapshot_version = target_snapshot_version_;
            return result;
        };

        /// Emits one guarded Unknown when a chain ends in a cycle or explicit summary budget frontier.
        /// @param reason Stable bounded category describing why no terminating leaf was followed.
        /// @param detail Short user-facing explanation retained on the Unknown value.
        /// @return Partial result carrying the route already proven by the iterative frames.
        const auto unresolved_chain = [&](std::string reason, std::string detail) {
            GlobalDfgResolutionResult result;
            result.graph_version = call.graph->graph_version;
            result.target_snapshot_version = target_snapshot_version_;
            result.has_unresolved_remainder = true;
            result.incomplete_reason = std::move(reason);
            auto alternative = unknown_alternative(call.graph->function, location.storage, std::move(detail));
            alternative.guard = "true";
            append_alternative(result, std::move(alternative));
            return unwind_frames(std::move(result));
        };

        /// Completes the summary span and returns its structured result after one aggregate log record.
        /// @param result Fully unwound summary result.
        /// @param outcome Stable low-cardinality outcome label.
        /// @return The summary result as an engaged optional, signaling that the raw outer resolver must not repeat it.
        const auto finish = [&](GlobalDfgResolutionResult result, std::string_view outcome)
            -> std::optional<GlobalDfgResolutionResult> {
            span.attribute("recode.global_dfg.return_relay.frame_count",
                           static_cast<std::int64_t>(frames.size()));
            span.attribute("recode.global_dfg.return_relay.work_states", static_cast<std::int64_t>(work_states));
            span.attribute("recode.global_dfg.return_relay.guard_route_compacted", guard_route_compacted);
            span.attribute("recode.global_dfg.return_relay.outcome", outcome);
            span.attribute("recode.global_dfg.return_relay.incomplete_reason", result.incomplete_reason);
            span.result(result.has_unresolved_remainder ? "partial" : "ok");
            telemetry::log(result.has_unresolved_remainder ? telemetry::Severity::warning
                                                           : telemetry::Severity::debug,
                           "global_dfg", "Iterative matched return-relay summary completed",
                           std::array{telemetry::Field{"recode.global_dfg.return_relay.frame_count",
                                                       static_cast<std::int64_t>(frames.size())},
                                      telemetry::Field{"recode.global_dfg.return_relay.work_states",
                                                       static_cast<std::int64_t>(work_states)},
                                      telemetry::Field{"recode.global_dfg.return_relay.outcome",
                                                       std::string{outcome}},
                                      telemetry::Field{"recode.global_dfg.result_category",
                                                       result.incomplete_reason.empty() ? "complete"
                                                                                        : result.incomplete_reason}});
            return std::optional<GlobalDfgResolutionResult>{std::move(result)};
        };

        while (true) {
            if (!current.graph || !current.boundary)
                return finish(unresolved_chain("return_relay_continuation_unavailable",
                                               "a proven relay call boundary lost its graph owner"), "owner_unavailable");

            if (visited_call_sites.contains(current.boundary->id) ||
                active_calls.contains(current.boundary->id))
                return finish(unresolved_chain("return_summary_cycle_without_grounded_exit",
                                               "a return-only relay cycle has no grounded exit value"), "cycle");

            // Entering the first relay adds one callee-exit frame and one nested call frame. Every further relay
            // adds the same two explicit recursive frames, so the iterative summary must spend an equivalent budget.
            const auto depth_base = std::min(call_depth, policy.maximum_call_depth);
            const auto remaining_depth_budget = policy.maximum_call_depth - depth_base;
            const auto relay_depth = frames.size() > remaining_depth_budget / 2U
                                         ? remaining_depth_budget
                                         : frames.size() * 2U;
            const auto consumed_depth = depth_base + relay_depth;
            if (consumed_depth >= policy.maximum_call_depth)
                return finish(unresolved_chain("call_depth_budget",
                                               "return-relay summary reached the configured call-depth budget"),
                              "call_depth_budget");
            if (work_states >= policy.maximum_visited_states)
                return finish(unresolved_chain("visited_state_budget",
                                               "return-relay summary reached the configured visited-state budget"),
                              "visited_state_budget");

            const auto [targets, residual, target_version] =
                target_keys_locked(current.boundary->id, *current.boundary, &policy);
            static_cast<void>(target_version);
            if (targets.size() == 1U && !residual) {
                const auto candidate = functions_.find(targets.front());
                if (candidate != functions_.end()) {
                    if (const auto* nested_relay = proven_return_relay_locked(*candidate->second, location)) {
                        visited_call_sites.insert(current.boundary->id);
                        frames.push_back(ReturnRelayFrame{current, targets.front()});
                        ++work_states;
                        current = locate_call_locked(nested_relay->id);
                        continue;
                    }
                }
            }

            const auto remaining_states = policy.maximum_visited_states - work_states;
            if (remaining_states == 0U)
                return finish(unresolved_chain("visited_state_budget",
                                               "no work budget remains for the first non-relay return target"),
                              "visited_state_budget");
            auto leaf_policy = policy;
            leaf_policy.maximum_visited_states = remaining_states;
            leaf_policy.maximum_call_depth = policy.maximum_call_depth - consumed_depth;
            leaf_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
            auto leaf_active_calls = active_calls;
            for (const auto& frame : frames)
                leaf_active_calls.insert(frame.continuation.boundary->id);
            leaf_active_calls.insert(current.boundary->id);
            auto leaf = resolve_call_output_locked(current, location, leaf_policy, leaf_active_calls, 0U);
            const GlobalDfgNodeRef leaf_boundary{current.graph->function, current.graph->graph_version,
                                                 current.boundary->operation, true};
            for (auto& alternative : leaf.alternatives) {
                // The bounded recursive reference resolver can reach a concrete exit through a cycle without
                // retaining the leaf call as provenance; the iterative summary owns this exact boundary and adds
                // it before the already matched outer relay frames are unwound.
                if (std::ranges::find(alternative.provenance, leaf_boundary) == alternative.provenance.end())
                    alternative.provenance.push_back(leaf_boundary);
            }
            return finish(unwind_frames(std::move(leaf)), "resolved_leaf");
        }
    }

    /// Produces call-output alternatives from the current target-set snapshot and established preservation facts.
    /// @param call Exact call boundary and immutable caller graph.
    /// @param location Caller storage slice requested after the operation.
    /// @param policy Bounded resolver policy.
    /// @param active_calls Call boundaries already active on the current query path.
    /// @param call_depth Current explicit summary depth.
    /// @return Candidate-specific register or memory values with unresolved target and path effects retained.
    [[nodiscard]] GlobalDfgResolutionResult resolve_call_output_locked(
        const LocatedCall& call, const GlobalDfgLocation& location, const GlobalDfgQueryPolicy& policy,
        std::set<std::string>& active_calls, std::size_t call_depth) const {
        GlobalDfgResolutionResult result;
        if (!call.boundary || !call.graph) {
            result.has_unresolved_remainder = true;
            result.incomplete_reason = "missing_call_owner";
            return result;
        }
        if (policy.return_resolution_mode == GlobalDfgReturnResolutionMode::iterative_relay_summaries) {
            if (auto relay_result = resolve_return_relay_chain_locked(call, location, policy, active_calls, call_depth))
                return std::move(*relay_result);
        }
        const auto [target_keys, residual, target_version] =
            target_keys_locked(call.boundary->id, *call.boundary, &policy);
        static_cast<void>(target_version);

        /// Adds nested resolver work without allowing a composed call query to exceed its public state budget.
        /// @param nested_states Visited states reported by one candidate's caller-side preservation lookup.
        /// @return No value; saturates the aggregate count at the same explicit policy limit.
        const auto accumulate_nested_cost = [&](std::size_t nested_states) {
            const auto bounded_total = std::min(result.visited_states, policy.maximum_visited_states);
            const auto remaining = policy.maximum_visited_states - bounded_total;
            result.visited_states = nested_states > remaining ? policy.maximum_visited_states
                                                               : bounded_total + nested_states;
        };

        if (location.memory_contents) {
            /// Combines one callee's known write fragments with the pre-call bytes they leave untouched.
            /// @param callee_alternative Partial fragment map that reaches the callee's incoming memory.
            /// @param caller_alternative Exact caller-side value or complete fragment map before the call.
            /// @param target_guard Predicate identifying the candidate target that supplied the writes.
            /// @return Complete composed alternative, or no value when either side lacks exact bytes.
            const auto compose_entry_fragments = [&](const GlobalDfgResolutionAlternative& callee_alternative,
                                                     const GlobalDfgResolutionAlternative& caller_alternative,
                                                     std::string_view target_guard)
                -> std::optional<GlobalDfgResolutionAlternative> {
                constexpr std::uint32_t maximum_composed_memory_bytes = 4096U;
                const auto width = location.storage.size;
                if (width == 0U || width > maximum_composed_memory_bytes ||
                    caller_alternative.value.kind == GlobalDfgValueKind::unknown ||
                    caller_alternative.value.memory_reaches_entry)
                    return std::nullopt;
                std::vector<std::optional<GlobalDfgMemoryComponent>> bytes(width);
                if (!caller_alternative.value.memory_components.empty()) {
                    for (const auto& component : caller_alternative.value.memory_components) {
                        const auto component_end = static_cast<std::uint64_t>(component.destination_byte_offset) +
                                                   component.size_bytes;
                        if (component_end > width || component.size_bytes == 0U)
                            return std::nullopt;
                        for (std::uint32_t offset = 0U; offset < component.size_bytes; ++offset) {
                            const auto destination = component.destination_byte_offset + offset;
                            bytes[destination] = GlobalDfgMemoryComponent{
                                component.source_value, destination, component.source_byte_offset + offset, 1U,
                                component.source_store};
                        }
                    }
                } else if (caller_alternative.value.value_id && caller_alternative.value.function &&
                           caller_alternative.value.graph_version && caller_alternative.value.storage &&
                           caller_alternative.value.storage->size >= width) {
                    const GlobalDfgMemoryComponent caller_source{
                        GlobalDfgNodeRef{*caller_alternative.value.function,
                                         *caller_alternative.value.graph_version,
                                         *caller_alternative.value.value_id, false},
                        0U, 0U, width};
                    for (std::uint32_t offset = 0U; offset < width; ++offset)
                        bytes[offset] = GlobalDfgMemoryComponent{caller_source.source_value, offset, offset, 1U,
                                                                caller_source.source_store};
                } else {
                    return std::nullopt;
                }

                for (const auto& component : callee_alternative.value.memory_components) {
                    const auto component_end = static_cast<std::uint64_t>(component.destination_byte_offset) +
                                               component.size_bytes;
                    if (component_end > width || component.size_bytes == 0U)
                        return std::nullopt;
                    for (std::uint32_t offset = 0U; offset < component.size_bytes; ++offset) {
                        const auto destination = component.destination_byte_offset + offset;
                        bytes[destination] = GlobalDfgMemoryComponent{
                            component.source_value, destination, component.source_byte_offset + offset, 1U,
                            component.source_store};
                    }
                }
                if (!std::ranges::all_of(bytes, [](const auto& byte) { return byte.has_value(); }))
                    return std::nullopt;

                GlobalDfgResolutionAlternative composed;
                composed.value.kind = GlobalDfgValueKind::memory_result;
                composed.value.function = call.graph->function;
                composed.value.graph_version = call.graph->graph_version;
                composed.value.storage = location.storage;
                composed.value.detail =
                    "interprocedural_address_ordered_byte_fragments; scalar endianness is not inferred";
                composed.guard = target_guard == "true" ? caller_alternative.guard
                    : caller_alternative.guard == "true" ? std::string{target_guard}
                    : "(" + std::string{target_guard} + " && " + caller_alternative.guard + ")";
                if (callee_alternative.guard != "true")
                    composed.guard = composed.guard == "true" ? callee_alternative.guard
                        : "(" + composed.guard + " && " + callee_alternative.guard + ")";
                composed.certainty = caller_alternative.certainty;
                composed.provenance = caller_alternative.provenance;
                composed.provenance.insert(composed.provenance.end(), callee_alternative.provenance.begin(),
                                           callee_alternative.provenance.end());
                composed.provenance.push_back(
                    GlobalDfgNodeRef{call.graph->function, call.graph->graph_version,
                                     call.boundary->operation, true});
                for (std::uint32_t start = 0U; start < width;) {
                    const auto source = bytes[start]->source_value;
                    const auto source_offset = bytes[start]->source_byte_offset;
                    const auto source_store = bytes[start]->source_store;
                    std::uint32_t end = start + 1U;
                    while (end < width && bytes[end]->source_value == source &&
                           bytes[end]->source_byte_offset == source_offset + end - start &&
                           bytes[end]->source_store == source_store)
                        ++end;
                    composed.value.memory_components.push_back(
                        GlobalDfgMemoryComponent{source, start, source_offset, end - start, source_store});
                    start = end;
                }
                return composed;
            };

            for (const auto& target_key : target_keys) {
                const auto target = functions_.find(target_key);
                if (target == functions_.end()) {
                    result.has_unresolved_remainder = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "candidate_graph_unavailable";
                    append_alternative(result, unknown_alternative(call.graph->function, location.storage,
                                                                   "callee graph is unavailable for memory summary"));
                    continue;
                }

                // A recursive no-write summary can answer memory queries without following a cycle through nested
                // exits. This remains valid at the explicit call-depth ceiling because the summary itself is an
                // iterative, separately budgeted fixed point over the complete candidate closure.
                const auto remaining_summary_states = policy.maximum_visited_states -
                    std::min(result.visited_states, policy.maximum_visited_states);
                auto memory_preservation = target_preserves_memory_space_locked(
                    target->second->function, location.memory_space, remaining_summary_states, policy);
                accumulate_nested_cost(memory_preservation.visited_functions);
                if (memory_preservation.cache_hit)
                    ++result.summary_cache_hits;
                if (memory_preservation.preserves) {
                    const auto remaining_caller_states = policy.maximum_visited_states -
                        std::min(result.visited_states, policy.maximum_visited_states);
                    if (remaining_caller_states == 0U) {
                        result.has_unresolved_remainder = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "visited_state_budget";
                        append_alternative(result, unknown_alternative(
                            call.graph->function, location.storage,
                            "query budget stopped reading caller memory preserved by the recursive callee closure"));
                        continue;
                    }
                    auto caller_policy = policy;
                    caller_policy.maximum_visited_states = remaining_caller_states;
                    std::set<std::string> caller_calls = active_calls;
                    auto caller_state = resolve_local_locked(
                        *call.graph,
                        GlobalDfgProgramPoint{call.boundary->operation, GlobalDfgPointPosition::before,
                                              call.graph->graph_version},
                        location, caller_policy, caller_calls, call_depth);
                    if (!caller_state) {
                        result.has_unresolved_remainder = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "caller_memory_base_resolution_failed";
                        append_alternative(result, unknown_alternative(
                            call.graph->function, location.storage,
                            "caller memory before the write-free recursive closure could not be resolved"));
                        continue;
                    }
                    accumulate_nested_cost(caller_state->visited_states);
                    result.summary_cache_hits += caller_state->summary_cache_hits;
                    const auto target_guard = "target(" + target_key + ")";
                    for (auto alternative : caller_state->alternatives) {
                        alternative.guard = target_guard + " && " + alternative.guard;
                        alternative.provenance.push_back(GlobalDfgNodeRef{
                            call.graph->function, call.graph->graph_version, call.boundary->operation, true});
                        append_alternative(result, std::move(alternative));
                    }
                    result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                      caller_state->has_unresolved_remainder;
                    if (result.incomplete_reason.empty() && !caller_state->incomplete_reason.empty())
                        result.incomplete_reason = caller_state->incomplete_reason;
                    continue;
                }
                if (memory_preservation.incomplete_reason == "call_summary_state_budget") {
                    result.has_unresolved_remainder = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = memory_preservation.incomplete_reason;
                    append_alternative(result, unknown_alternative(
                        call.graph->function, location.storage,
                        "recursive memory effects exceeded the shared call-summary state budget"));
                    continue;
                }
                if (call_depth >= recursive_call_depth_limit(policy)) {
                    result.has_unresolved_remainder = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "call_depth_budget";
                    append_alternative(result, unknown_alternative(
                        call.graph->function, location.storage,
                        "memory summary call-depth budget was exhausted before effects could be resolved"));
                    continue;
                }

                const auto reachable_blocks = reachable_block_ids(*target->second);
                auto target_memory_location = location;
                bool target_stores_proven_disjoint = false;
                if (location.memory_base && location.memory_offset &&
                    location.memory_base->space.name() != "const") {
                    // A caller may preserve an object pointer in a nonvolatile register while the callee accesses
                    // that same object through an ABI argument register. Translate the symbolic base only when
                    // both views resolve to one identical caller SSA value after exact full-width COPY aliases.
                    const auto caller_point = GlobalDfgProgramPoint{
                        call.boundary->operation, GlobalDfgPointPosition::before, call.graph->graph_version};
                    auto caller_calls = active_calls;
                    const auto caller_base_state = resolve_local_locked(
                        *call.graph, caller_point,
                        GlobalDfgLocation{*location.memory_base, false, {}}, policy, caller_calls, call_depth);
                    if (caller_base_state && !caller_base_state->has_unresolved_remainder &&
                        caller_base_state->alternatives.size() == 1U) {
                        // COPY normalization is deliberately narrower than general value-flow equivalence: computed
                        // pointer arithmetic or a PHI must not manufacture an exact same-object memory alias.
                        const auto canonical_caller_pointer = [&](const GlobalDfgSymbolicValue& symbolic)
                            -> std::optional<std::string> {
                            if (symbolic.function != std::optional<FunctionKey>{call.graph->function} ||
                                (symbolic.graph_version &&
                                 symbolic.graph_version != std::optional<std::uint64_t>{call.graph->graph_version}))
                                return std::nullopt;
                            auto value_id = symbolic.value_id;
                            if (!value_id && symbolic.kind == GlobalDfgValueKind::local_entry && symbolic.storage)
                                // Transit-only ABI input references are intentionally nonpersistent; their exact
                                // storage is a sufficient identity within this one caller graph and pinned call.
                                return "entry:" + storage_key(*symbolic.storage);
                            if (!value_id)
                                return std::nullopt;
                            auto current_value = *value_id;
                            std::set<GlobalDfgId> visited_values;
                            while (visited_values.insert(current_value).second) {
                                const auto value = find_value(*call.graph, current_value);
                                if (value == call.graph->values.end())
                                    return std::nullopt;
                                if (value->kind == GlobalDfgValueKind::local_entry && value->storage)
                                    return "entry:" + storage_key(*value->storage);
                                if (!value->defining_operation)
                                    return "value:" + std::to_string(current_value);
                                const auto definition = find_operation(*call.graph, *value->defining_operation);
                                if (definition == call.graph->operations.end() ||
                                    definition->low_pcode.opcode != PcodeOpcode::copy ||
                                    definition->inputs.size() != 1U ||
                                    definition->low_pcode.inputs.size() != 1U || !value->storage ||
                                    definition->low_pcode.inputs.front().size != value->storage->size)
                                    return "value:" + std::to_string(current_value);
                                current_value = definition->inputs.front();
                            }
                            return std::nullopt;
                        };
                        const auto caller_pointer = canonical_caller_pointer(
                            caller_base_state->alternatives.front().value);
                        if (caller_pointer) {
                            for (const auto& access : target->second->memory_accesses) {
                                if (!access.normalized_base || !access.normalized_offset ||
                                    access.memory_space != location.memory_space ||
                                    !target->second->operation_blocks.contains(access.operation) ||
                                    !reachable_blocks.contains(target->second->operation_blocks.at(access.operation)))
                                    continue;
                                std::set<std::string> input_calls = active_calls;
                                const auto mapped_base = resolve_call_input_locked(
                                    call, GlobalDfgLocation{*access.normalized_base, false, {}}, policy,
                                    input_calls, call_depth);
                                if (!mapped_base || mapped_base->has_unresolved_remainder ||
                                    mapped_base->alternatives.size() != 1U)
                                    continue;
                                const auto callee_pointer = canonical_caller_pointer(
                                    mapped_base->alternatives.front().value);
                                if (!callee_pointer || *callee_pointer != *caller_pointer)
                                    continue;
                                target_memory_location.memory_base = access.normalized_base;
                                target_memory_location.memory_offset = location.memory_offset;
                                break;
                            }
                        }
                    }
                }
                if (location.storage.space.name() == "const" && target->second->call_boundaries.empty()) {
                    bool saw_reachable_store = false;
                    bool every_store_address_known = true;
                    bool saw_overlapping_store = false;
                    std::optional<std::pair<StorageLocation, std::int64_t>> matching_symbolic_address;
                    const auto query_end = location.storage.offset <=
                                                   std::numeric_limits<std::uint64_t>::max() - location.storage.size
                                               ? std::optional<std::uint64_t>{location.storage.offset +
                                                                             location.storage.size}
                                               : std::nullopt;
                    for (const auto& access : target->second->memory_accesses) {
                        if (!access.is_write || !target->second->operation_blocks.contains(access.operation) ||
                            !reachable_blocks.contains(target->second->operation_blocks.at(access.operation)))
                            continue;
                        const auto operation = find_operation(*target->second, access.operation);
                        if (operation == target->second->operations.end() ||
                            operation->low_pcode.opcode != PcodeOpcode::store)
                            continue;
                        saw_reachable_store = true;
                        if (!location.memory_space || operation->low_pcode.memory_space != location.memory_space ||
                            !access.normalized_base || !access.normalized_offset || access.size_bytes == 0U) {
                            every_store_address_known = false;
                            continue;
                        }

                        std::optional<std::uint64_t> base_address;
                        if (access.normalized_base->space.name() == "const") {
                            base_address = access.normalized_base->offset;
                        } else {
                            std::set<std::string> input_calls = active_calls;
                            auto input = resolve_call_input_locked(
                                call, GlobalDfgLocation{*access.normalized_base, false, {}}, policy, input_calls,
                                call_depth);
                            if (!input || input->has_unresolved_remainder || input->alternatives.size() != 1U) {
                                every_store_address_known = false;
                                continue;
                            }
                            accumulate_nested_cost(input->visited_states);
                            result.summary_cache_hits += input->summary_cache_hits;
                            const auto& pointer = input->alternatives.front().value;
                            base_address = pointer.constant_value;
                            if (!base_address && pointer.function == call.graph->function && pointer.value_id &&
                                pointer.graph_version == call.graph->graph_version) {
                                std::set<GlobalDfgId> active_values;
                                base_address = evaluate_constant_value_locked(*call.graph, *pointer.value_id,
                                                                              active_values);
                            }
                        }
                        if (!base_address) {
                            every_store_address_known = false;
                            continue;
                        }
                        std::optional<std::uint64_t> store_address;
                        if (*access.normalized_offset >= 0) {
                            const auto displacement = static_cast<std::uint64_t>(*access.normalized_offset);
                            if (*base_address <= std::numeric_limits<std::uint64_t>::max() - displacement)
                                store_address = *base_address + displacement;
                        } else {
                            const auto displacement = static_cast<std::uint64_t>(
                                -(*access.normalized_offset + 1)) + 1U;
                            if (*base_address >= displacement)
                                store_address = *base_address - displacement;
                        }
                        if (!store_address || !query_end ||
                            *store_address > std::numeric_limits<std::uint64_t>::max() - access.size_bytes) {
                            every_store_address_known = false;
                            continue;
                        }
                        const auto store_end = *store_address + access.size_bytes;
                        const bool overlaps = *store_address < *query_end && location.storage.offset < store_end;
                        if (!overlaps)
                            continue;
                        saw_overlapping_store = true;
                        if (*store_address != location.storage.offset || access.size_bytes != location.storage.size ||
                            (matching_symbolic_address &&
                             *matching_symbolic_address !=
                                 std::pair{*access.normalized_base, *access.normalized_offset})) {
                            every_store_address_known = false;
                            continue;
                        }
                        matching_symbolic_address = std::pair{*access.normalized_base, *access.normalized_offset};
                    }
                    if (saw_reachable_store && every_store_address_known && !saw_overlapping_store)
                        target_stores_proven_disjoint = true;
                    else if (saw_reachable_store && every_store_address_known && saw_overlapping_store &&
                             matching_symbolic_address) {
                        target_memory_location.memory_base = matching_symbolic_address->first;
                        target_memory_location.memory_offset = matching_symbolic_address->second;
                    }
                }
                if (target_stores_proven_disjoint) {
                    std::set<std::string> caller_calls = active_calls;
                    auto caller_state = resolve_local_locked(
                        *call.graph,
                        GlobalDfgProgramPoint{call.boundary->operation, GlobalDfgPointPosition::before,
                                              call.graph->graph_version},
                        location, policy, caller_calls, call_depth);
                    if (!caller_state) {
                        result.has_unresolved_remainder = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "caller_memory_base_resolution_failed";
                        append_alternative(result, unknown_alternative(
                            call.graph->function, location.storage,
                            "caller memory before a proven-disjoint callee store could not be resolved"));
                        continue;
                    }
                    accumulate_nested_cost(caller_state->visited_states);
                    result.summary_cache_hits += caller_state->summary_cache_hits;
                    const auto target_guard = "target(" + target_key + ")";
                    for (auto alternative : caller_state->alternatives) {
                        alternative.guard = target_guard + " && " + alternative.guard;
                        alternative.provenance.push_back(GlobalDfgNodeRef{
                            call.graph->function, call.graph->graph_version, call.boundary->operation, true});
                        append_alternative(result, std::move(alternative));
                    }
                    result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                      caller_state->has_unresolved_remainder;
                    if (result.incomplete_reason.empty() && !caller_state->incomplete_reason.empty())
                        result.incomplete_reason = caller_state->incomplete_reason;
                    continue;
                }
                bool saw_exit = false;
                for (const auto& block : target->second->blocks) {
                    if (!reachable_blocks.contains(block.id) || !block.successors.empty())
                        continue;
                    saw_exit = true;
                    if (block.operations.empty()) {
                        result.has_unresolved_remainder = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "empty_callee_exit";
                        continue;
                    }
                    std::set<std::string> nested_calls = active_calls;
                    auto exit_state = resolve_local_locked(
                        *target->second,
                        GlobalDfgProgramPoint{block.operations.back(), GlobalDfgPointPosition::after,
                                               target->second->graph_version},
                        target_memory_location, policy, nested_calls, call_depth + 1U);
                    if (!exit_state) {
                        result.has_unresolved_remainder = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "callee_memory_exit_resolution_failed";
                        continue;
                    }
                    accumulate_nested_cost(exit_state->visited_states);
                    result.summary_cache_hits += exit_state->summary_cache_hits;
                    const auto target_guard = "target(" + target_key + ")";
                    const bool has_entry_fragments = std::ranges::any_of(
                        exit_state->alternatives, [](const auto& alternative) {
                            return alternative.value.kind == GlobalDfgValueKind::memory_result &&
                                   alternative.value.memory_reaches_entry &&
                                   !alternative.value.memory_components.empty();
                        });
                    bool composition_incomplete = false;
                    for (const auto& alternative : exit_state->alternatives) {
                        if (has_entry_fragments && alternative.value.kind == GlobalDfgValueKind::unknown &&
                            alternative.value.detail ==
                                "uncovered memory bytes enter the function from caller state")
                            continue;
                        if (alternative.value.kind == GlobalDfgValueKind::memory_result &&
                            alternative.value.memory_reaches_entry &&
                            !alternative.value.memory_components.empty()) {
                            auto caller_policy = policy;
                            caller_policy.maximum_visited_states =
                                policy.maximum_visited_states -
                                std::min(result.visited_states, policy.maximum_visited_states);
                            if (caller_policy.maximum_visited_states == 0U) {
                                composition_incomplete = true;
                                result.incomplete_reason = "visited_state_budget";
                                append_alternative(result, unknown_alternative(
                                    call.graph->function, location.storage,
                                    "query budget stopped caller-byte composition"));
                                continue;
                            }
                            std::set<std::string> caller_calls = active_calls;
                            auto caller_input = resolve_local_locked(
                                *call.graph,
                                GlobalDfgProgramPoint{call.boundary->operation, GlobalDfgPointPosition::before,
                                                      call.graph->graph_version},
                                location, caller_policy, caller_calls, call_depth);
                            if (!caller_input) {
                                composition_incomplete = true;
                                if (result.incomplete_reason.empty())
                                    result.incomplete_reason = "caller_memory_base_resolution_failed";
                                append_alternative(result, unknown_alternative(
                                    call.graph->function, location.storage,
                                    "caller bytes could not be resolved for partial callee stores"));
                                continue;
                            }
                            accumulate_nested_cost(caller_input->visited_states);
                            result.summary_cache_hits += caller_input->summary_cache_hits;
                            for (const auto& caller_alternative : caller_input->alternatives) {
                                const auto composed = compose_entry_fragments(alternative, caller_alternative,
                                                                              target_guard);
                                if (!composed) {
                                    composition_incomplete = true;
                                    auto unknown = unknown_alternative(
                                        call.graph->function, location.storage,
                                        "partial callee stores cannot cover unknown caller bytes");
                                    unknown.guard = target_guard + " && " + caller_alternative.guard;
                                    append_alternative(result, std::move(unknown));
                                    continue;
                                }
                                append_alternative(result, *composed);
                            }
                            composition_incomplete = composition_incomplete ||
                                                     caller_input->has_unresolved_remainder;
                            continue;
                        }
                        // A callee memory-entry alternative is a preserved caller-memory route only when the
                        // resolver says it reached entry without a local store. Unknown calls and alias writes keep
                        // their own Unknown alternative because they may have changed the requested bytes.
                        if (alternative.value.kind == GlobalDfgValueKind::unknown &&
                            alternative.value.detail == "memory state enters the function without a local store") {
                            if (has_entry_fragments)
                                continue;
                            std::set<std::string> caller_calls = active_calls;
                            auto caller_input = resolve_local_locked(
                                *call.graph,
                                GlobalDfgProgramPoint{call.boundary->operation, GlobalDfgPointPosition::before,
                                                      call.graph->graph_version},
                                location, policy, caller_calls, call_depth);
                            if (caller_input) {
                                accumulate_nested_cost(caller_input->visited_states);
                                result.summary_cache_hits += caller_input->summary_cache_hits;
                                for (auto preserved : caller_input->alternatives) {
                                    preserved.guard = target_guard + " && " + preserved.guard;
                                    preserved.provenance.push_back(GlobalDfgNodeRef{
                                        call.graph->function, call.graph->graph_version, call.boundary->operation,
                                        true});
                                    append_alternative(result, std::move(preserved));
                                }
                                result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                                  caller_input->has_unresolved_remainder;
                                if (result.incomplete_reason.empty() && !caller_input->incomplete_reason.empty())
                                    result.incomplete_reason = caller_input->incomplete_reason;
                                continue;
                            }
                        }
                        auto guarded = alternative;
                        guarded.guard = target_guard + " && " + guarded.guard;
                        guarded.provenance.push_back(GlobalDfgNodeRef{
                            call.graph->function, call.graph->graph_version, call.boundary->operation, true});
                        append_alternative(result, std::move(guarded));
                    }
                    result.has_unresolved_remainder = result.has_unresolved_remainder || composition_incomplete ||
                        (has_entry_fragments ? false : exit_state->has_unresolved_remainder);
                    if (!has_entry_fragments && result.incomplete_reason.empty() &&
                        !exit_state->incomplete_reason.empty())
                        result.incomplete_reason = exit_state->incomplete_reason;
                }
                if (!saw_exit) {
                    result.has_unresolved_remainder = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "callee_has_no_reachable_exit";
                    append_alternative(result, unknown_alternative(call.graph->function, location.storage,
                                                                   "callee has no modeled terminating exit"));
                }
            }
            if (residual || target_keys.empty()) {
                result.has_unresolved_remainder = true;
                result.incomplete_reason = residual ? "residual_unknown_call_target" : "unresolved_call_target";
                append_alternative(result, unknown_alternative(call.graph->function, location.storage,
                                                               "an unresolved target may modify memory"));
            }
            return result;
        }

        /// Conjoins call-target and local-path predicates without adding redundant true terms.
        /// @param first Existing guard accumulated from an outer boundary or CFG edge.
        /// @param second New guard contributed by this callee exit or caller binding.
        /// @return Bounded readable conjunction preserving both path conditions.
        const auto combine_call_guard = [](std::string_view first, std::string_view second) {
            if (first.empty() || first == "true")
                return std::string{second.empty() ? "true" : second};
            if (second.empty() || second == "true")
                return std::string{first};
            return conjoin_guard_expressions(std::string{first} + " && " + std::string{second});
        };

        bool every_candidate_preserves = !target_keys.empty();
        for (const auto& target_key : target_keys) {
            const auto target = functions_.find(target_key);
            TargetPreservationSummary preservation;
            if (target != functions_.end()) {
                const auto remaining_states = policy.maximum_visited_states -
                    std::min(result.visited_states, policy.maximum_visited_states);
                auto preservation_policy = policy;
                preservation_policy.maximum_visited_states = remaining_states;
                preservation = target_preserves_storage_locked(target->second->function, location.storage,
                                                               remaining_states, preservation_policy);
                accumulate_nested_cost(preservation.visited_functions);
                if (preservation.cache_hit)
                    ++result.summary_cache_hits;
            }
            if (target == functions_.end()) {
                every_candidate_preserves = false;
                result.has_unresolved_remainder = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "candidate_graph_unavailable";
                append_alternative(result, unknown_alternative(call.graph->function, location.storage,
                                                               "callee graph is unavailable for storage resolution"));
                continue;
            }
            if (target->second->calling_convention_profile && location.storage.space.name() == "register") {
                const auto [is_return_register, is_preserved_register] = convention_register_effect(
                    *target->second->calling_convention_profile, location.storage);
                if (!is_return_register && !is_preserved_register) {
                    // A volatile non-return register has no ABI value relation to the callee's same-named write.
                    // Preserve uncertainty instead of presenting an arbitrary register write as a function result.
                    every_candidate_preserves = false;
                    result.has_unresolved_remainder = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "storage_is_not_a_return_register";
                    auto alternative = unknown_alternative(
                        call.graph->function, location.storage,
                        "target calling convention does not return this register and does not preserve it");
                    alternative.guard = "target(" + target_key + ")";
                    append_alternative(result, std::move(alternative));
                    continue;
                }
                if (!is_return_register && is_preserved_register) {
                    // Callee-preserved registers carry the caller's prior state; their callee-local writes are not
                    // legitimate ABI outputs even if malformed or hand-authored Low P-code contains one.
                    every_candidate_preserves = every_candidate_preserves && !residual;
                    const auto remaining_states = policy.maximum_visited_states -
                        std::min(result.visited_states, policy.maximum_visited_states);
                    if (remaining_states == 0U) {
                        result.has_unresolved_remainder = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "visited_state_budget";
                        append_alternative(result, unknown_alternative(
                            call.graph->function, location.storage,
                            "query budget stopped reading the caller value of a preserved register"));
                        continue;
                    }
                    auto caller_policy = policy;
                    caller_policy.maximum_visited_states = remaining_states;
                    auto caller_state = resolve_local_locked(
                        *call.graph,
                        GlobalDfgProgramPoint{call.boundary->operation, GlobalDfgPointPosition::before,
                                              call.graph->graph_version},
                        location, caller_policy, active_calls, call_depth);
                    if (!caller_state || caller_state->alternatives.empty()) {
                        result.has_unresolved_remainder = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "preserved_input_lookup_failed";
                        append_alternative(result, unknown_alternative(
                            call.graph->function, location.storage,
                            "caller state for a preserved register could not be resolved"));
                        continue;
                    }
                    accumulate_nested_cost(caller_state->visited_states);
                    result.summary_cache_hits += caller_state->summary_cache_hits;
                    for (auto alternative : caller_state->alternatives) {
                        alternative.guard = "target(" + target_key + ") && " + alternative.guard;
                        alternative.provenance.push_back(GlobalDfgNodeRef{
                            call.graph->function, call.graph->graph_version, call.boundary->operation, true});
                        append_alternative(result, std::move(alternative));
                    }
                    result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                      caller_state->has_unresolved_remainder;
                    if (result.incomplete_reason.empty() && !caller_state->incomplete_reason.empty())
                        result.incomplete_reason = caller_state->incomplete_reason;
                    continue;
                }
            }
            if (!preservation.preserves) {
                every_candidate_preserves = false;
                const auto remaining_exit_states = policy.maximum_visited_states -
                    std::min(result.visited_states, policy.maximum_visited_states);
                if (remaining_exit_states == 0U) {
                    result.has_unresolved_remainder = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "visited_state_budget";
                    append_alternative(result, unknown_alternative(
                        call.graph->function, location.storage,
                        "query budget stopped callee exit-state resolution"));
                    continue;
                }

                // A clobber summary only says that the callee may change this slice. Inspecting its actual exits can
                // still prove a return value, including a nested call's value, without manufacturing a local read.
                auto exit_policy = policy;
                exit_policy.maximum_visited_states = remaining_exit_states;
                const auto exit_state = resolve_function_exit_locked(
                    *target->second, location, exit_policy, active_calls, call_depth + 1U);
                accumulate_nested_cost(exit_state.visited_states);
                result.summary_cache_hits += exit_state.summary_cache_hits;
                bool every_exit_value_is_known = !exit_state.has_unresolved_remainder &&
                                                 !exit_state.alternatives.empty();
                for (auto alternative : exit_state.alternatives) {
                    if (alternative.value.kind == GlobalDfgValueKind::local_entry &&
                        alternative.value.storage == location.storage) {
                        const auto remaining_input_states = policy.maximum_visited_states -
                            std::min(result.visited_states, policy.maximum_visited_states);
                        if (remaining_input_states == 0U) {
                            every_exit_value_is_known = false;
                            result.incomplete_reason = "visited_state_budget";
                            continue;
                        }
                        auto caller_policy = policy;
                        caller_policy.maximum_visited_states = remaining_input_states;
                        std::set<std::string> caller_calls = active_calls;
                        auto caller_state = resolve_local_locked(
                            *call.graph,
                            GlobalDfgProgramPoint{call.boundary->operation, GlobalDfgPointPosition::before,
                                                  call.graph->graph_version},
                            GlobalDfgLocation{location.storage, false, {}}, caller_policy, caller_calls,
                            call_depth);
                        if (!caller_state || caller_state->alternatives.empty()) {
                            every_exit_value_is_known = false;
                            continue;
                        }
                        accumulate_nested_cost(caller_state->visited_states);
                        result.summary_cache_hits += caller_state->summary_cache_hits;
                        every_exit_value_is_known = every_exit_value_is_known &&
                                                    !caller_state->has_unresolved_remainder;
                        const auto target_guard = "target(" + target_key + ")";
                        for (auto preserved : caller_state->alternatives) {
                            preserved.guard = combine_call_guard(
                                target_guard, combine_call_guard(alternative.guard, preserved.guard));
                            preserved.provenance.push_back(GlobalDfgNodeRef{
                                call.graph->function, call.graph->graph_version, call.boundary->operation, true});
                            append_alternative(result, std::move(preserved));
                        }
                        result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                          caller_state->has_unresolved_remainder;
                        if (result.incomplete_reason.empty() && !caller_state->incomplete_reason.empty())
                            result.incomplete_reason = caller_state->incomplete_reason;
                        continue;
                    }
                    const bool is_resolved_definition = alternative.value.kind != GlobalDfgValueKind::unknown &&
                                                        alternative.value.kind != GlobalDfgValueKind::local_entry &&
                                                        alternative.value.function && alternative.value.value_id;
                    if (!is_resolved_definition) {
                        every_exit_value_is_known = false;
                        continue;
                    }
                    if (alternative.value.kind == GlobalDfgValueKind::operation_output &&
                        alternative.value.function && alternative.value.graph_version == target->second->graph_version &&
                        alternative.value.value_id) {
                        const auto source_value = find_value(*target->second, *alternative.value.value_id);
                        if (source_value != target->second->values.end() && source_value->defining_operation) {
                            const auto source_guard = target->second->operation_guards.find(
                                *source_value->defining_operation);
                            if (source_guard != target->second->operation_guards.end()) {
                                // Exit-state resolution starts from a joined return block; use the concrete SSA
                                // definition's path condition so sibling return values do not inherit the join's OR.
                                alternative.guard = source_guard->second.expression;
                                if (!source_guard->second.complete || alternative.guard.starts_with("unknown")) {
                                    alternative.certainty = GlobalDfgProofState::unknown;
                                    every_exit_value_is_known = false;
                                    result.has_unresolved_remainder = true;
                                    if (result.incomplete_reason.empty())
                                        result.incomplete_reason = "callee_return_guard_incomplete";
                                }
                            }
                        }
                    }
                    const auto target_guard = "target(" + target_key + ")";
                    alternative.guard = alternative.guard == "true"
                                            ? target_guard
                                            : "(" + target_guard + " && " + alternative.guard + ")";
                    // Provenance follows the value toward the caller: nested call relays precede this boundary.
                    alternative.provenance.push_back(GlobalDfgNodeRef{
                        call.graph->function, call.graph->graph_version, call.boundary->operation, true});
                    append_alternative(result, std::move(alternative));
                }
                result.has_unresolved_remainder = result.has_unresolved_remainder ||
                                                  exit_state.has_unresolved_remainder;
                if (!every_exit_value_is_known) {
                    result.has_unresolved_remainder = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = !preservation.incomplete_reason.empty()
                                                       ? preservation.incomplete_reason
                                                       : !exit_state.incomplete_reason.empty()
                                                             ? exit_state.incomplete_reason
                                                             : "candidate_may_modify_storage";
                    append_alternative(result, unknown_alternative(
                        call.graph->function, location.storage,
                        "callee may change the requested storage without a proven exit value"));
                } else if (result.incomplete_reason.empty() && !exit_state.incomplete_reason.empty()) {
                    result.incomplete_reason = exit_state.incomplete_reason;
                }
                continue;
            }
            const auto remaining_input_states = policy.maximum_visited_states -
                std::min(result.visited_states, policy.maximum_visited_states);
            if (remaining_input_states == 0U) {
                every_candidate_preserves = false;
                result.has_unresolved_remainder = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "visited_state_budget";
                append_alternative(result, unknown_alternative(
                    call.graph->function, location.storage,
                    "query budget stopped caller state resolution after the callee summary"));
                continue;
            }
            auto caller_policy = policy;
            caller_policy.maximum_visited_states = remaining_input_states;
            auto input = resolve_local_locked(*call.graph,
                                              GlobalDfgProgramPoint{call.boundary->operation,
                                                                   GlobalDfgPointPosition::before},
                                              location, caller_policy, active_calls, call_depth);
            if (!input) {
                every_candidate_preserves = false;
                result.has_unresolved_remainder = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "preserved_input_lookup_failed";
                continue;
            }
            accumulate_nested_cost(input->visited_states);
            result.summary_cache_hits += input->summary_cache_hits;
            for (auto alternative : input->alternatives) {
                alternative.guard = "target(" + target_key + ") && " + alternative.guard;
                alternative.provenance.push_back(GlobalDfgNodeRef{call.graph->function, call.graph->graph_version,
                                                                  call.boundary->operation, true});
                append_alternative(result, std::move(alternative));
            }
            result.has_unresolved_remainder = result.has_unresolved_remainder || input->has_unresolved_remainder;
            if (result.incomplete_reason.empty() && !input->incomplete_reason.empty())
                result.incomplete_reason = input->incomplete_reason;
        }
        if (residual || target_keys.empty()) {
            result.has_unresolved_remainder = true;
            result.incomplete_reason = residual ? "residual_unknown_call_target" : "unresolved_call_target";
            append_alternative(result, unknown_alternative(call.graph->function, location.storage,
                                                           "call may change the requested state through an unresolved target"));
        }
        if (result.alternatives.empty()) {
            result.has_unresolved_remainder = true;
            append_alternative(result, unknown_alternative(call.graph->function, location.storage,
                                                           "call effect summary is unavailable"));
        }
        if (every_candidate_preserves && !residual && !result.has_unresolved_remainder)
            result.incomplete_reason.clear();
        return result;
    }

    /// Builds or reuses SCC labels for the currently pinned known call graph.
    /// @param policy Target view and alias budget used to select known call edges.
    /// @return Immutable graph-body labels; only the latest target/overlay revision is retained.
    [[nodiscard]] std::shared_ptr<const FunctionCallComponentSnapshot> function_call_components_locked(
        const GlobalDfgQueryPolicy& policy) const {
        std::lock_guard cache_lock{function_call_components_mutex_};
        if (function_call_components_cache_ &&
            function_call_components_cache_->target_snapshot_version == target_snapshot_version_ &&
            function_call_components_cache_->maximum_alias_candidates == policy.maximum_alias_candidates &&
            function_call_components_cache_->analysis_target_overlay == policy.analysis_target_overlay)
            return function_call_components_cache_;

        telemetry::Span span{"global_dfg.index_call_components", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg"};
        std::vector<const GlobalDfgLocalGraph*> graphs;
        graphs.reserve(functions_.size());
        for (const auto& [key, graph] : functions_) {
            static_cast<void>(key);
            graphs.push_back(graph.get());
        }
        std::ranges::sort(graphs, [](const auto* left, const auto* right) {
            return function_key(left->function) < function_key(right->function);
        });
        std::unordered_map<std::string, std::size_t> graph_index;
        graph_index.reserve(graphs.size());
        for (std::size_t index = 0U; index < graphs.size(); ++index)
            graph_index.emplace(function_key(graphs[index]->function), index);

        // This structural graph is shared across all storage queries at one target snapshot. Only entry-reachable
        // call sites participate: unreachable decoded instructions are not executable recursion edges. Value-specific
        // propagation still checks each call-site binding, while SCC membership distinguishes recursion from a
        // long acyclic relay before the input-summary worklist expands downstream functions.
        std::vector<std::vector<bool>> reachable_blocks_by_index;
        reachable_blocks_by_index.reserve(graphs.size());
        for (const auto* graph : graphs) {
            std::vector<bool> reachable(graph->blocks.size(), false);
            std::deque<GlobalDfgId> pending_blocks;
            for (const auto& edge : graph->cfg_edges) {
                if (edge.source == 0U && edge.destination && *edge.destination > 0U &&
                    *edge.destination <= graph->blocks.size()) {
                    const auto block_index = static_cast<std::size_t>(*edge.destination - 1U);
                    if (!reachable[block_index]) {
                        reachable[block_index] = true;
                        pending_blocks.push_back(*edge.destination);
                    }
                }
            }
            if (pending_blocks.empty() && !graph->blocks.empty()) {
                // Malformed legacy graphs use the same deterministic first-block fallback as the CFG builder.
                reachable.front() = true;
                pending_blocks.push_back(graph->blocks.front().id);
            }
            while (!pending_blocks.empty()) {
                const auto block_id = pending_blocks.front();
                pending_blocks.pop_front();
                if (block_id == 0U || block_id > graph->blocks.size())
                    continue;
                const auto& block = graph->blocks[static_cast<std::size_t>(block_id - 1U)];
                for (const auto edge_id : block.successors) {
                    if (edge_id == 0U || edge_id > graph->cfg_edges.size())
                        continue;
                    const auto& edge = graph->cfg_edges[static_cast<std::size_t>(edge_id - 1U)];
                    if (!edge.destination || *edge.destination == 0U ||
                        *edge.destination > graph->blocks.size())
                        continue;
                    const auto next_index = static_cast<std::size_t>(*edge.destination - 1U);
                    if (reachable[next_index])
                        continue;
                    reachable[next_index] = true;
                    pending_blocks.push_back(*edge.destination);
                }
            }
            reachable_blocks_by_index.push_back(std::move(reachable));
        }
        std::vector<std::vector<std::size_t>> callees(graphs.size());
        std::vector<std::vector<std::size_t>> callers(graphs.size());
        std::size_t edge_count = 0U;
        for (std::size_t caller_index = 0U; caller_index < graphs.size(); ++caller_index) {
            for (const auto& boundary : graphs[caller_index]->call_boundaries) {
                if (boundary.block == 0U || boundary.block > reachable_blocks_by_index[caller_index].size() ||
                    !reachable_blocks_by_index[caller_index][static_cast<std::size_t>(boundary.block - 1U)])
                    continue;
                const auto [targets, residual, target_revision] =
                    target_keys_locked(boundary.id, boundary, &policy);
                static_cast<void>(residual);
                static_cast<void>(target_revision);
                for (const auto& target_key : targets) {
                    const auto target_index = graph_index.find(target_key);
                    if (target_index != graph_index.end())
                        callees[caller_index].push_back(target_index->second);
                }
            }
            std::ranges::sort(callees[caller_index]);
            callees[caller_index].erase(std::unique(callees[caller_index].begin(), callees[caller_index].end()),
                                        callees[caller_index].end());
            edge_count += callees[caller_index].size();
            for (const auto callee_index : callees[caller_index])
                callers[callee_index].push_back(caller_index);
        }

        // Iterative Kosaraju passes keep call-graph depth independent from the native C++ stack.
        std::vector<bool> visited(graphs.size(), false);
        std::vector<std::size_t> finishing_order;
        finishing_order.reserve(graphs.size());
        for (std::size_t start = 0U; start < graphs.size(); ++start) {
            if (visited[start])
                continue;
            visited[start] = true;
            std::vector<std::pair<std::size_t, std::size_t>> pending{{start, 0U}};
            while (!pending.empty()) {
                auto& [current, next_callee] = pending.back();
                if (next_callee == callees[current].size()) {
                    finishing_order.push_back(current);
                    pending.pop_back();
                    continue;
                }
                const auto next = callees[current][next_callee++];
                if (visited[next])
                    continue;
                visited[next] = true;
                pending.emplace_back(next, 0U);
            }
        }
        const auto unassigned = std::numeric_limits<std::size_t>::max();
        std::vector<std::size_t> component_by_index(graphs.size(), unassigned);
        std::size_t component_count = 0U;
        for (auto order = finishing_order.rbegin(); order != finishing_order.rend(); ++order) {
            if (component_by_index[*order] != unassigned)
                continue;
            std::vector<std::size_t> pending{*order};
            component_by_index[*order] = component_count;
            while (!pending.empty()) {
                const auto current = pending.back();
                pending.pop_back();
                for (const auto caller_index : callers[current]) {
                    if (component_by_index[caller_index] != unassigned)
                        continue;
                    component_by_index[caller_index] = component_count;
                    pending.push_back(caller_index);
                }
            }
            ++component_count;
        }

        auto snapshot = std::make_shared<FunctionCallComponentSnapshot>();
        snapshot->target_snapshot_version = target_snapshot_version_;
        snapshot->maximum_alias_candidates = policy.maximum_alias_candidates;
        snapshot->analysis_target_overlay = policy.analysis_target_overlay;
        snapshot->component_by_graph.reserve(graphs.size());
        snapshot->reachable_blocks_by_graph.reserve(graphs.size());
        for (std::size_t index = 0U; index < graphs.size(); ++index) {
            snapshot->component_by_graph.emplace(graphs[index], component_by_index[index]);
            snapshot->reachable_blocks_by_graph.emplace(graphs[index], std::move(reachable_blocks_by_index[index]));
        }
        span.attribute("recode.global_dfg.function_count", static_cast<std::int64_t>(graphs.size()));
        span.attribute("recode.global_dfg.call_edge_count", static_cast<std::int64_t>(edge_count));
        span.attribute("recode.global_dfg.call_component_count", static_cast<std::int64_t>(component_count));
        span.attribute("recode.global_dfg.target_snapshot_version",
                       static_cast<std::int64_t>(target_snapshot_version_));
        span.attribute("recode.global_dfg.query.alias_candidate_limit",
                       static_cast<std::int64_t>(policy.maximum_alias_candidates));
        span.attribute("recode.global_dfg.query.has_target_overlay",
                       policy.analysis_target_overlay != nullptr);
        span.result("ok");
        function_call_components_cache_ = snapshot;
        return snapshot;
    }

    /// Computes a finite-domain input summary with an iterative solver over value-carrying call boundaries.
    /// @param function Function whose incoming storage is being summarized.
    /// @param storage Exact storage slice whose original bits must reach a consumer.
    /// @param policy Shared state, inter-SCC depth, and snapshot preconditions for nested call expansion.
    /// @param positive_cache Optional result-local cache populated only with fully proved May summaries.
    /// @param cache_hit Optional output set when the exact positive summary is reused without expansion.
    /// @return Revision-pinned May, ProvenNo, or Unknown summary with aggregate visited-state accounting.
    [[nodiscard]] GlobalDfgInputSummaryResult effective_input_locked(
        const FunctionKey& function, const StorageLocation& storage, const GlobalDfgQueryPolicy& policy,
        std::map<std::string, GlobalDfgInputSummaryResult, std::less<>>* positive_cache = nullptr,
        bool* cache_hit = nullptr) const {
        struct PendingSummary final {
            /// Stable graph-map key for the function whose value-specific summary is pending.
            std::string function_key;
            /// Shortest structural-SCC route used by nested local resolvers while the transfer graph is discovered.
            std::size_t depth{};
        };
        struct FunctionSummary final {
            /// Local proof about whether the function body consumes the requested incoming bits.
            GlobalDfgProofState local_state{GlobalDfgProofState::unknown};
            /// True when an unresolved local or boundary effect can change the root's existential result.
            bool has_uncertainty{};
            /// First stable reason explaining why this function cannot support a complete negative proof.
            std::string incomplete_reason;
            /// Candidate callees reached when the original input is proven to reach their entry storage.
            std::vector<std::string> callees;
        };
        GlobalDfgInputSummaryResult result;
        const auto root = functions_.find(function_key(function));
        if (root == functions_.end()) {
            result.incomplete_reason = "root_graph_unavailable";
            return result;
        }
        result.graph_version = root->second->graph_version;
        result.target_snapshot_version = target_snapshot_version_;
        result.exit_policy = policy.exit_policy;
        const auto root_key = function_key(function);
        if (cache_hit != nullptr)
            *cache_hit = false;
        if (positive_cache != nullptr) {
            const auto cached = positive_cache->find(
                effective_input_cache_key(function, storage, policy, target_snapshot_version_));
            if (cached != positive_cache->end()) {
                result = cached->second;
                result.graph_version = root->second->graph_version;
                result.target_snapshot_version = target_snapshot_version_;
                result.visited_states = 0U;
                if (cache_hit != nullptr)
                    *cache_hit = true;
                return result;
            }
        }
        const auto call_components = function_call_components_locked(policy);
        std::deque<PendingSummary> pending{{root_key, 0U}};
        std::map<std::string, std::size_t, std::less<>> shallowest_depth;
        std::map<std::string, FunctionSummary, std::less<>> summaries;
        bool work_budget_exhausted = false;

        // Build only the value-specific call graph: a CFG call edge is a summary dependency only if the queried
        // incoming bits still reach that exact call boundary. Structural SCC edges cost no inter-component depth,
        // so a large recursive component can converge while a long acyclic relay still respects the caller's limit.
        while (!pending.empty() && !work_budget_exhausted) {
            if (result.visited_states >= policy.maximum_visited_states) {
                work_budget_exhausted = true;
                result.incomplete_reason = "visited_state_budget";
                break;
            }
            auto current = std::move(pending.front());
            pending.pop_front();
            const auto& key = current.function_key;
            const auto previous = shallowest_depth.find(key);
            if (previous != shallowest_depth.end() && previous->second <= current.depth)
                continue;
            shallowest_depth.insert_or_assign(key, current.depth);
            ++result.visited_states;
            const auto graph_iterator = functions_.find(key);
            if (graph_iterator == functions_.end()) {
                FunctionSummary missing;
                missing.has_uncertainty = true;
                missing.incomplete_reason = "candidate_graph_unavailable";
                summaries.insert_or_assign(key, std::move(missing));
                continue;
            }
            const auto& graph = *graph_iterator->second;
            FunctionSummary summary;
            summary.local_state = local_input_state(graph, storage);
            if (summary.local_state == GlobalDfgProofState::unknown) {
                summary.has_uncertainty = true;
                summary.incomplete_reason = "local_input_summary_unknown";
            }
            if (graph.cfg_incomplete || graph.has_unmodeled_control_flow)
                summary.has_uncertainty = true;
            if (summary.has_uncertainty && summary.incomplete_reason.empty())
                summary.incomplete_reason = graph.has_unmodeled_control_flow ? "unmodeled_local_control_flow"
                                                                             : "incomplete_local_cfg";

            const auto reachable_blocks = call_components->reachable_blocks_by_graph.find(graph_iterator->second.get());
            if (reachable_blocks == call_components->reachable_blocks_by_graph.end()) {
                summary.has_uncertainty = true;
                if (summary.incomplete_reason.empty())
                    summary.incomplete_reason = "reachable_block_index_unavailable";
                summaries.insert_or_assign(key, std::move(summary));
                continue;
            }

            for (const auto& boundary : graph.call_boundaries) {
                // Dead decoded call instructions cannot transfer an incoming value or create a recursive route.
                if (boundary.block == 0U || boundary.block > reachable_blocks->second.size() ||
                    !reachable_blocks->second[static_cast<std::size_t>(boundary.block - 1U)])
                    continue;
                if (result.visited_states >= policy.maximum_visited_states) {
                    work_budget_exhausted = true;
                    summary.has_uncertainty = true;
                    summary.incomplete_reason = "visited_state_budget";
                    break;
                }
                ++result.visited_states;
                auto nested_policy = policy;
                nested_policy.maximum_visited_states = policy.maximum_visited_states - result.visited_states;
                std::set<std::string> active_calls;
                auto incoming = resolve_local_locked(
                    graph, GlobalDfgProgramPoint{boundary.operation, GlobalDfgPointPosition::before},
                    GlobalDfgLocation{storage, false, {}}, nested_policy, active_calls, current.depth);
                if (!incoming) {
                    summary.has_uncertainty = true;
                    if (summary.incomplete_reason.empty())
                        summary.incomplete_reason = "call_input_summary_resolution_failed";
                    continue;
                }
                if (incoming->visited_states > policy.maximum_visited_states - result.visited_states) {
                    result.visited_states = policy.maximum_visited_states;
                    work_budget_exhausted = true;
                    summary.has_uncertainty = true;
                    summary.incomplete_reason = "visited_state_budget";
                } else {
                    result.visited_states += incoming->visited_states;
                }
                if (incoming->has_unresolved_remainder) {
                    summary.has_uncertainty = true;
                    if (summary.incomplete_reason.empty())
                        summary.incomplete_reason = incoming->incomplete_reason.empty()
                                                        ? "call_input_summary_incomplete"
                                                        : incoming->incomplete_reason;
                }
                const bool carries_original_input = std::ranges::any_of(
                    incoming->alternatives, [&](const auto& alternative) {
                        return alternative.value.kind == GlobalDfgValueKind::local_entry &&
                               alternative.value.function && function_key(*alternative.value.function) == key;
                    });
                if (!carries_original_input)
                    continue;
                const auto [targets, residual, target_revision] =
                    target_keys_locked(boundary.id, boundary, &policy);
                static_cast<void>(target_revision);
                if (residual || targets.empty()) {
                    summary.has_uncertainty = true;
                    if (summary.incomplete_reason.empty())
                        summary.incomplete_reason = residual ? "residual_call_target" : "call_target_unavailable";
                }
                const auto current_component = call_components->component_by_graph.find(&graph);
                if (current_component == call_components->component_by_graph.end()) {
                    summary.has_uncertainty = true;
                    if (summary.incomplete_reason.empty())
                        summary.incomplete_reason = "call_component_unavailable";
                    continue;
                }
                for (const auto& target_key : targets) {
                    summary.callees.push_back(target_key);
                    const auto target = functions_.find(target_key);
                    if (target == functions_.end()) {
                        summary.has_uncertainty = true;
                        if (summary.incomplete_reason.empty())
                            summary.incomplete_reason = "candidate_graph_unavailable";
                        continue;
                    }
                    const auto target_component = call_components->component_by_graph.find(target->second.get());
                    if (target_component == call_components->component_by_graph.end()) {
                        summary.has_uncertainty = true;
                        if (summary.incomplete_reason.empty())
                            summary.incomplete_reason = "call_component_unavailable";
                        continue;
                    }
                    const bool stays_in_recursive_component =
                        target_component->second == current_component->second;
                    const auto next_depth = current.depth + (stays_in_recursive_component ? 0U : 1U);
                    if (next_depth > policy.maximum_call_depth) {
                        summary.has_uncertainty = true;
                        if (summary.incomplete_reason.empty())
                            summary.incomplete_reason = "call_depth_budget";
                        continue;
                    }

                    // Zero-weight SCC links go to the deque front; cross-component links go to the back. This
                    // 0-1 BFS ordering ensures a later route can lower a function's depth before it is finalized.
                    PendingSummary next{target_key, next_depth};
                    if (stays_in_recursive_component)
                        pending.push_front(std::move(next));
                    else
                        pending.push_back(std::move(next));
                }
            }
            std::ranges::sort(summary.callees);
            summary.callees.erase(std::unique(summary.callees.begin(), summary.callees.end()),
                                  summary.callees.end());
            summaries.insert_or_assign(key, std::move(summary));
        }

        if (work_budget_exhausted) {
            result.state = GlobalDfgProofState::unknown;
            result.incomplete_reason = "visited_state_budget";
            return result;
        }

        // Reverse only discovered value-carrying edges to prove which caller summaries have a grounded local read.
        std::map<std::string, std::vector<std::string>, std::less<>> reverse_callees;
        for (const auto& [key, summary] : summaries) {
            reverse_callees.try_emplace(key);
            for (const auto& callee : summary.callees) {
                if (summaries.contains(callee))
                    reverse_callees[callee].push_back(key);
            }
        }
        for (auto& [key, callers] : reverse_callees) {
            static_cast<void>(key);
            std::ranges::sort(callers);
            callers.erase(std::unique(callers.begin(), callers.end()), callers.end());
        }

        std::map<std::string, std::size_t, std::less<>> positive_distance;
        std::deque<std::string> positive_pending;
        for (const auto& [key, summary] : summaries) {
            if (summary.local_state != GlobalDfgProofState::may &&
                summary.local_state != GlobalDfgProofState::must)
                continue;
            positive_distance.emplace(key, 0U);
            positive_pending.push_back(key);
        }
        while (!positive_pending.empty()) {
            auto consumer_key = std::move(positive_pending.front());
            positive_pending.pop_front();
            const auto consumer_depth = positive_distance.at(consumer_key);
            const auto consumer_graph = functions_.find(consumer_key);
            if (consumer_graph == functions_.end())
                continue;
            const auto consumer_component = call_components->component_by_graph.find(consumer_graph->second.get());
            const auto callers = reverse_callees.find(consumer_key);
            if (consumer_component == call_components->component_by_graph.end() ||
                callers == reverse_callees.end())
                continue;
            for (const auto& caller_key : callers->second) {
                const auto caller_graph = functions_.find(caller_key);
                if (caller_graph == functions_.end())
                    continue;
                const auto caller_component = call_components->component_by_graph.find(caller_graph->second.get());
                if (caller_component == call_components->component_by_graph.end())
                    continue;
                const auto edge_cost = caller_component->second == consumer_component->second ? 0U : 1U;
                const auto next_depth = consumer_depth + edge_cost;
                const auto previous_depth = positive_distance.find(caller_key);
                if (previous_depth != positive_distance.end() && previous_depth->second <= next_depth)
                    continue;
                positive_distance.insert_or_assign(caller_key, next_depth);
                if (edge_cost == 0U)
                    positive_pending.push_front(caller_key);
                else
                    positive_pending.push_back(caller_key);
            }
        }

        if (positive_cache != nullptr && positive_cache->size() < 65536U) {
            // One complete closure answers every downstream summary on this slice's fixed storage and target view.
            // Reverse reachability from local consumers lets later relay states reuse those proofs instead of
            // repeatedly rescanning the remaining suffix of a long acyclic call chain.
            for (const auto& [key, distance] : positive_distance) {
                if (positive_cache->size() >= 65536U)
                    break;
                if (distance > policy.maximum_call_depth)
                    continue;
                const auto graph = functions_.find(key);
                if (graph == functions_.end())
                    continue;
                GlobalDfgInputSummaryResult positive;
                positive.state = GlobalDfgProofState::may;
                positive.graph_version = graph->second->graph_version;
                positive.target_snapshot_version = target_snapshot_version_;
                positive.exit_policy = policy.exit_policy;
                positive_cache->try_emplace(
                    effective_input_cache_key(graph->second->function, storage, policy,
                                              target_snapshot_version_),
                    std::move(positive));
            }
        }

        bool saw_uncertain_fact = false;
        for (const auto& [key, summary] : summaries) {
            static_cast<void>(key);
            if (summary.local_state == GlobalDfgProofState::may ||
                summary.local_state == GlobalDfgProofState::must) {
                result.state = GlobalDfgProofState::may;
                result.incomplete_reason.clear();
                return result;
            }
            if (summary.has_uncertainty) {
                saw_uncertain_fact = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = summary.incomplete_reason.empty()
                                                   ? "unresolved_input_summary_fact"
                                                   : summary.incomplete_reason;
            }
        }
        result.state = saw_uncertain_fact ? GlobalDfgProofState::unknown : GlobalDfgProofState::proven_no;
        if (result.state == GlobalDfgProofState::proven_no)
            result.incomplete_reason.clear();
        else if (result.incomplete_reason.empty())
            result.incomplete_reason = "unresolved_input_summary_fact";
        return result;
    }

    /// Traverses local SSA and indexed call links in one direction under a normalized state budget.
    /// @param origin Starting operation or value identity.
    /// @param policy State, alias, and context limits.
    /// @param forward True for consumers, false for origins.
    /// @return Stable graph nodes reachable in the selected direction and a completeness marker.
    [[nodiscard]] GlobalDfgSliceResult slice_locked(GlobalDfgSliceOrigin origin,
                                                    const GlobalDfgQueryPolicy& policy, bool forward) const {
        return slice_locked(std::span<const GlobalDfgSliceOrigin>{&origin, 1U}, policy, forward);
    }

    /// Adds one distinct frontier while enforcing the portable per-result retention cap.
    /// @param frontiers Existing frontier records accumulated for this query result.
    /// @param truncated Flag set when a new distinct record exceeds the cap.
    /// @param frontier Exact or summarized stop point to retain.
    /// @return No value; duplicate records are ignored and excess scope is reported through truncated.
    static void append_frontier(std::vector<GlobalDfgTraversalFrontier>& frontiers, bool& truncated,
                                GlobalDfgTraversalFrontier frontier) {
        const auto duplicate = std::ranges::find_if(frontiers, [&](const auto& existing) {
            return existing.node == frontier.node && existing.ranges == frontier.ranges &&
                   existing.reason == frontier.reason && existing.guard == frontier.guard &&
                   existing.call_chain == frontier.call_chain &&
                   existing.call_context_id == frontier.call_context_id &&
                   existing.call_chain_truncated == frontier.call_chain_truncated &&
                   existing.certainty == frontier.certainty;
        });
        if (duplicate != frontiers.end())
            return;
        if (frontiers.size() >= global_dfg_max_frontiers_per_result) {
            truncated = true;
            return;
        }
        frontiers.push_back(std::move(frontier));
    }

    /// Orders frontier records independently of worklist insertion and hash-table iteration order.
    /// @param left First stop point with its local node, bit range, route, and reason.
    /// @param right Second stop point with the same evidence dimensions.
    /// @return True when left has the stable canonical frontier ordering key.
    [[nodiscard]] static bool traversal_frontier_less(const GlobalDfgTraversalFrontier& left,
                                                      const GlobalDfgTraversalFrontier& right) {
        if (left.node.has_value() != right.node.has_value())
            return left.node.has_value() < right.node.has_value();
        if (left.node && right.node) {
            const auto& left_node = *left.node;
            const auto& right_node = *right.node;
            if (left_node.global_memory_location.has_value() != right_node.global_memory_location.has_value())
                return left_node.global_memory_location.has_value() < right_node.global_memory_location.has_value();
            if (left_node.global_memory_location && right_node.global_memory_location) {
                const auto left_memory = std::tie(left_node.global_memory_location->memory_space,
                                                  left_node.global_memory_location->start_address,
                                                  left_node.global_memory_location->size_bytes);
                const auto right_memory = std::tie(right_node.global_memory_location->memory_space,
                                                   right_node.global_memory_location->start_address,
                                                   right_node.global_memory_location->size_bytes);
                if (left_memory != right_memory)
                    return left_memory < right_memory;
            } else {
                const auto left_function = function_key(left_node.function);
                const auto right_function = function_key(right_node.function);
                if (left_function != right_function)
                    return left_function < right_function;
                if (left_node.graph_version != right_node.graph_version)
                    return left_node.graph_version < right_node.graph_version;
                if (left_node.is_operation != right_node.is_operation)
                    return left_node.is_operation < right_node.is_operation;
                if (left_node.id != right_node.id)
                    return left_node.id < right_node.id;
            }
        }
        if (left.reason != right.reason)
            return left.reason < right.reason;
        if (left.guard != right.guard)
            return left.guard < right.guard;
        if (left.ranges != right.ranges) {
            return std::ranges::lexicographical_compare(left.ranges, right.ranges, [](const auto& first,
                                                                                     const auto& second) {
                return std::tie(first.begin_bit, first.end_bit) <
                       std::tie(second.begin_bit, second.end_bit);
            });
        }
        if (left.call_chain != right.call_chain)
            return left.call_chain < right.call_chain;
        if (left.call_context_id != right.call_context_id)
            return left.call_context_id < right.call_context_id;
        if (left.call_chain_truncated != right.call_chain_truncated)
            return left.call_chain_truncated < right.call_chain_truncated;
        return left.certainty < right.certainty;
    }

    /// Traverses multiple origins with one deduplication set so overlaps share bounded work without losing contexts.
    /// @param origins Validated local nodes and global-memory ranges selected as joint roots.
    /// @param policy Shared state, call-depth, alias, and revision limits for the complete batch.
    /// @param forward True for consumers, false for dependency origins.
    /// @param checkpoint Optional mutable worklist state retained between bounded page calls.
    /// @param page_work_limit Additional states to expand before yielding; zero preserves the materialized API.
    /// @return Union of all reachable nodes/edges with one shared completeness and visited-state summary.
    [[nodiscard]] GlobalDfgSliceResult slice_locked(std::span<const GlobalDfgSliceOrigin> origins,
                                                    const GlobalDfgQueryPolicy& policy, bool forward,
                                                    SliceTraversalCheckpoint* checkpoint = nullptr,
                                                    std::size_t page_work_limit = 0U) const {
        SliceTraversalCheckpoint local_checkpoint;
        auto& saved = checkpoint ? *checkpoint : local_checkpoint;
        auto& result = saved.result;
        /// Reuses only complete positive proofs; negative and Unknown results still need their own frontier analysis.
        /// @param function Target function whose incoming storage is being checked.
        /// @param storage Exact input slice requested at that target's entry.
        /// @param summary_policy Shared query limits with the remaining slice budget.
        /// @return A positive cached proof or a newly computed summary, charging actual work to the slice result.
        const auto summarize_input = [&](const FunctionKey& function, const StorageLocation& storage,
                                         const GlobalDfgQueryPolicy& summary_policy) {
            bool cache_hit = false;
            auto summary = effective_input_locked(function, storage, summary_policy,
                                                  &saved.positive_input_summaries, &cache_hit);
            if (cache_hit)
                ++result.summary_cache_hits;
            return summary;
        };
        const bool initialize = !saved.initialized;
        if (!initialize && (saved.forward != forward || !origins.empty() ||
                            result.target_snapshot_version != target_snapshot_version_)) {
            result.incomplete = true;
            result.incomplete_reason = "slice_cursor_context_mismatch";
            append_frontier(result.frontiers, result.frontiers_truncated,
                            GlobalDfgTraversalFrontier{{}, {}, result.incomplete_reason, "unknown", {},
                                                      GlobalDfgProofState::unknown});
            return result;
        }
        if (initialize) {
            saved.initialized = true;
            saved.forward = forward;
            saved.policy = policy;
            result.target_snapshot_version = target_snapshot_version_;
        }
        if (policy.expected_target_snapshot_version &&
            *policy.expected_target_snapshot_version != result.target_snapshot_version) {
            result.incomplete = true;
            result.incomplete_reason = "stale_target_snapshot";
            append_frontier(result.frontiers, result.frontiers_truncated,
                            GlobalDfgTraversalFrontier{{}, {}, result.incomplete_reason, "unknown", {},
                                                      GlobalDfgProofState::unknown});
            return result;
        }
        auto& pending = saved.pending;
        pending.reserve(pending.size() + origins.size());
        if (initialize) {
            for (const auto& origin : origins) {
            const bool starts_at_global_memory = origin.global_memory_location.has_value();
            if (starts_at_global_memory &&
                (origin.global_memory_location->memory_space.empty() || origin.global_memory_location->size_bytes == 0U ||
                 origin.global_memory_location->start_address >
                     std::numeric_limits<std::uint64_t>::max() - origin.global_memory_location->size_bytes)) {
                result.incomplete = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "invalid_global_memory_origin";
                append_frontier(result.frontiers, result.frontiers_truncated,
                                GlobalDfgTraversalFrontier{
                                    GlobalDfgNodeRef{FunctionKey{}, 0U, 0U, false,
                                                     origin.global_memory_location},
                                    {}, result.incomplete_reason, "unknown", {}, GlobalDfgProofState::unknown});
                continue;
            }
            const auto root = starts_at_global_memory
                                  ? (functions_.empty() ? functions_.end() : functions_.begin())
                                  : functions_.find(function_key(origin.function));
            if (root == functions_.end()) {
                result.incomplete = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "missing_function_graph";
                append_frontier(result.frontiers, result.frontiers_truncated,
                                GlobalDfgTraversalFrontier{{}, {}, result.incomplete_reason, "unknown", {},
                                                          GlobalDfgProofState::unknown});
                continue;
            }
            if (!starts_at_global_memory &&
                ((origin.graph_version && *origin.graph_version != root->second->graph_version) ||
                 (policy.expected_graph_version && *policy.expected_graph_version != root->second->graph_version))) {
                result.incomplete = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "stale_graph_reference";
                const auto actual_version = root->second->graph_version;
                append_frontier(result.frontiers, result.frontiers_truncated,
                                GlobalDfgTraversalFrontier{
                                    GlobalDfgNodeRef{origin.function, actual_version, origin.node,
                                                     origin.is_operation},
                                    {}, result.incomplete_reason, "unknown", {}, GlobalDfgProofState::unknown});
                continue;
            }
            // A global range has no owning revision. The first graph is only a worklist host; global memory indexes
            // supply provenance and no host-local operation is attached to the root state.
            SliceState initial{starts_at_global_memory ? root->second->function : origin.function,
                               origin.node, false, origin.is_operation, {}, 0U};
            initial.global_memory_location = origin.global_memory_location;
            pending.push_back(std::move(initial));
            }
        }
        if (pending.empty())
            return result;
        auto& visited = saved.visited;
        auto& interned_call_contexts = saved.interned_call_contexts;
        /// Extends a matched route by interning only its new frame; existing prefixes stay shared and immutable.
        /// @param parent Current outer-to-inner route prefix.
        /// @param site Stable call-site identity in the caller graph.
        /// @param callee Canonical function key selected for this call edge.
        /// @return Shared route handle with a result-local ID, or the parent handle after recording an ID frontier.
        const auto enter_call = [&](const SliceCallContext& parent, std::string site, std::string callee) {
            const auto key = std::tuple{parent.id(), site, callee};
            const auto existing = interned_call_contexts.find(key);
            if (existing != interned_call_contexts.end())
                return SliceCallContext{existing->second};
            if (result.call_contexts.size() >= std::numeric_limits<std::uint32_t>::max()) {
                result.incomplete = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "call_context_id_budget";
                return parent;
            }
            const auto callee_graph = functions_.find(callee);
            if (callee_graph == functions_.end()) {
                result.incomplete = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "missing_call_context_callee";
                return parent;
            }
            const auto id = static_cast<std::uint32_t>(result.call_contexts.size() + 1U);
            const auto depth = parent.size() + 1U;
            result.call_contexts.push_back(GlobalDfgSliceCallContext{
                id, parent.id(), site, callee_graph->second->function, depth});
            auto context_node = std::make_shared<const SliceCallContextNode>(
                SliceCallContextNode{parent.tail, SliceCallFrame{std::move(site), std::move(callee)}, id, depth});
            interned_call_contexts.emplace(key, context_node);
            return SliceCallContext{std::move(context_node)};
        };
        /// Materializes a compatibility route only while its size remains inside the explicit caller policy.
        /// @param context Shared exact route whose public call-site sequence is requested.
        /// @return Outer-to-inner call sites, or an empty vector when the materialization cap is exceeded.
        const auto public_call_chain = [&](const SliceCallContext& context) {
            std::vector<GlobalDfgCallSiteId> call_chain;
            if (context.size() > policy.maximum_materialized_call_chain_depth)
                return call_chain;
            call_chain.reserve(context.size());
            for (auto frame = context.tail; frame; frame = frame->parent)
                call_chain.push_back(frame->frame.call_site);
            std::ranges::reverse(call_chain);
            return call_chain;
        };
        /// Attaches the compact context identity and a bounded compatibility route to one public record.
        /// @param record Edge or frontier with the shared call-context fields.
        /// @param context Exact parent-linked route selected for that record.
        const auto assign_public_call_context = [&](auto& record, const SliceCallContext& context) {
            record.call_context_id = context.id();
            record.call_chain_truncated = context.size() > policy.maximum_materialized_call_chain_depth;
            record.call_chain = public_call_chain(context);
        };
        /// Combines two route predicates without letting an already widened condition grow further.
        /// @param existing Predicate accumulated by the current traversal state.
        /// @param added Predicate introduced by one CFG or caller edge.
        /// @return Bounded conjunction or a stable unknown marker after widening.
        const auto combine_guard = [](std::string_view existing, std::string_view added) {
            if (added.empty() || added == "true" || existing == added)
                return std::string{existing};
            if (existing.starts_with("unknown"))
                return std::string{existing};
            if (added.starts_with("unknown"))
                return std::string{added};
            if (existing == "true")
                return std::string{added};
            return conjoin_guard_expressions(std::string{existing} + " && " + std::string{added});
        };
        /// Extends one route guard while collapsing loop predicates before they can grow without bound.
        /// @param graph Local graph that owns the selected CFG edge.
        /// @param state Existing traversal state whose guard describes the path so far.
        /// @param edge_id CFG edge whose predicate is crossed by this dependency relation.
        /// @return Combined predicate, or a stable unknown for missing edges and loops.
        const auto guard_through_edge = [&](const GlobalDfgLocalGraph& graph, const SliceState& state,
                                            GlobalDfgId edge_id) {
            const auto edge = std::ranges::find(graph.cfg_edges, edge_id, &GlobalDfgCfgEdge::id);
            if (edge == graph.cfg_edges.end())
                return std::string{"unknown(missing_slice_edge)"};
            if (edge->is_back_edge)
                return std::string{"unknown(slice_loop_guard)"};
            return combine_guard(state.guard, edge->guard_expression);
        };
        /// Resolves an explicit or symbolic traversal state to a stable node in its owning graph revision.
        /// @param state Local state whose node identity should be exposed in the public slice relation list.
        /// @return Node reference when the graph contains the node, otherwise no reference for virtual states.
        const auto slice_node_ref = [&](const SliceState& state) -> std::optional<GlobalDfgNodeRef> {
            if (state.global_memory_location)
                return GlobalDfgNodeRef{FunctionKey{}, 0U, 0U, false, state.global_memory_location};
            const auto owner = functions_.find(function_key(state.function));
            if (owner == functions_.end())
                return std::nullopt;
            auto node_id = state.node;
            auto is_operation = state.is_operation;
            if (state.implicit && node_id == 0U && state.storage) {
                const auto entry = std::ranges::find_if(owner->second->values, [&](const GlobalDfgValue& value) {
                    return value.kind == GlobalDfgValueKind::local_entry && value.storage == state.storage;
                });
                if (entry == owner->second->values.end())
                    return state.linkage_anchor;
                node_id = entry->id;
                is_operation = false;
            }
            if (node_id == 0U)
                return state.linkage_anchor;
            const bool exists = is_operation
                                    ? std::ranges::any_of(owner->second->operations, [&](const auto& operation) {
                                          return operation.id == node_id;
                                      })
                                    : std::ranges::any_of(owner->second->values, [&](const auto& value) {
                                          return value.id == node_id;
                                      });
            if (!exists)
                return state.linkage_anchor;
            return GlobalDfgNodeRef{owner->second->function, owner->second->graph_version, node_id,
                                    is_operation};
        };
        /// Classifies a raw operand edge so pointer and branch roles do not collapse into ordinary value flow.
        /// @param opcode Low P-code consumer that owns the operand.
        /// @param ordinal Zero-based input position in the consumer operation.
        /// @return Semantic relationship carried by this exact operand position.
        const auto operation_input_kind = [](PcodeOpcode opcode, std::size_t ordinal) {
            if ((opcode == PcodeOpcode::load || opcode == PcodeOpcode::store) && ordinal == 1U)
                return GlobalDfgEdgeKind::address_dependence;
            if (opcode == PcodeOpcode::cbranch && ordinal == 1U)
                return GlobalDfgEdgeKind::control_dependence;
            return GlobalDfgEdgeKind::value_def_use;
        };
        saved.paused_for_page = false;
        std::size_t page_work_items{};
        while (!pending.empty()) {
            if (result.visited_states >= policy.maximum_visited_states) {
                result.incomplete = true;
                result.incomplete_reason = "visited_state_budget";
                break;
            }
            if (page_work_limit != 0U && page_work_items >= page_work_limit) {
                // Preserve pending exact states without calling a voluntary page boundary incomplete.
                saved.paused_for_page = true;
                break;
            }
            auto current = std::move(pending.back());
            pending.pop_back();
            const auto graph_iterator = functions_.find(function_key(current.function));
            if (graph_iterator == functions_.end()) {
                result.incomplete = true;
                result.incomplete_reason = "missing_function_graph";
                continue;
            }
            const auto& graph = *graph_iterator->second;
            /// Queues one neighbor and records the typed semantic edge independent of traversal direction.
            /// @param next Neighbor state selected by the current local or interprocedural relation.
            /// @param kind Dependency category that explains why the neighbor is reachable.
            /// @param certainty Confidence that this relation holds under its guard.
            /// @return No value; appends the neighbor and any materialized node-to-node relation.
            const auto enqueue = [&](SliceState next, GlobalDfgEdgeKind kind,
                                     GlobalDfgProofState certainty,
                                     std::optional<GlobalDfgLocation> global_memory_location = std::nullopt) {
                const auto current_node = slice_node_ref(current);
                const auto next_node = slice_node_ref(next);
                if (current_node && next_node && *current_node != *next_node) {
                    // Keep the public node set closed over every edge endpoint, including virtual entry relays that
                    // resolve to an existing call operation instead of a persistent local-entry value.
                    result.nodes.push_back(*current_node);
                    result.nodes.push_back(*next_node);
                    GlobalDfgSliceEdge edge;
                    edge.dependency = forward ? *current_node : *next_node;
                    edge.dependent = forward ? *next_node : *current_node;
                    edge.kind = kind;
                    edge.guard = next.guard;
                    edge.certainty = certainty;
                    edge.global_memory_location = std::move(global_memory_location);
                    // Entry bindings are selected by the newly entered frame; local and return edges retain the
                    // active context so identical static endpoints do not erase distinct call-site provenance.
                    const auto& edge_context = kind == GlobalDfgEdgeKind::call_argument_binding ||
                                                       next.call_context.size() > current.call_context.size()
                                                   ? next.call_context
                                                   : current.call_context;
                    assign_public_call_context(edge, edge_context);
                    result.edges.push_back(std::move(edge));
                }
                pending.push_back(std::move(next));
            };
            /// Detects a known direct call route so global-memory edges do not bypass matched call-site context.
            /// @param caller_key Function key owning a call boundary.
            /// @param callee_key Function key selected by that boundary.
            /// @return True when the installed target snapshot connects this exact caller and callee.
            const auto directly_calls = [&](const std::string& caller_key, const std::string& callee_key) {
                const auto call_sites = incoming_calls_.find(callee_key);
                if (call_sites == incoming_calls_.end())
                    return false;
                return std::ranges::any_of(call_sites->second, [&](const auto& call_site) {
                    const auto owner = call_site_owners_.find(call_site);
                    return owner != call_site_owners_.end() && owner->second == caller_key;
                });
            };
            /// Connects a local absolute-memory access to its shared overlap-component vertex when a peer exists.
            /// @param access Current operation's exact LOAD or STORE record.
            /// @return No value; queues one global-memory state after a bounded opposite-kind access is confirmed.
            const auto traverse_global_memory = [&](const GlobalDfgMemoryAccess& access) {
                const auto current_interval = absolute_memory_interval(access);
                if (!current_interval || !access.memory_space)
                    return;
                const auto indexed_space = global_memory_accesses_by_space_.find(access.memory_space->name());
                if (indexed_space == global_memory_accesses_by_space_.end())
                    return;

                const auto& indexed_accesses = indexed_space->second;
                // Prefix maximum ends allow interval lookup to skip the unrelated history before this range.
                auto candidate = std::lower_bound(
                    indexed_accesses.begin(), indexed_accesses.end(), current_interval->first,
                    [](const GlobalMemoryAccessIndexEntry& entry, std::uint64_t query_start) {
                        return entry.prefix_max_end <= query_start;
                    });
                const auto current_function_key = function_key(graph.function);
                // Close overlapping intervals transitively so differently sized accesses share one stable vertex.
                auto component_start = current_interval->first;
                auto component_end = current_interval->second;
                std::set<std::string> examined_component_accesses;
                bool component_grew = true;
                while (component_grew) {
                    component_grew = false;
                    auto component_candidate = std::lower_bound(
                        indexed_accesses.begin(), indexed_accesses.end(), component_start,
                        [](const GlobalMemoryAccessIndexEntry& entry, std::uint64_t query_start) {
                            return entry.prefix_max_end <= query_start;
                        });
                    for (; component_candidate != indexed_accesses.end() &&
                           component_candidate->first_byte < component_end; ++component_candidate) {
                        const auto access_identity = component_candidate->function_key + "/" +
                                                     std::to_string(component_candidate->access_id);
                        if (!examined_component_accesses.insert(access_identity).second)
                            continue;
                        if (examined_component_accesses.size() > policy.maximum_alias_candidates) {
                            result.incomplete = true;
                            result.incomplete_reason = "memory_slice_candidate_budget";
                            return;
                        }
                        if (component_candidate->end_byte <= component_start)
                            continue;
                        const auto expanded_start = std::min(component_start, component_candidate->first_byte);
                        const auto expanded_end = std::max(component_end, component_candidate->end_byte);
                        component_grew = component_grew || expanded_start != component_start ||
                                         expanded_end != component_end;
                        component_start = expanded_start;
                        component_end = expanded_end;
                    }
                }

                std::size_t inspected_candidates = 0U;
                bool has_cross_function_peer = false;
                candidate = std::lower_bound(
                    indexed_accesses.begin(), indexed_accesses.end(), component_start,
                    [](const GlobalMemoryAccessIndexEntry& entry, std::uint64_t query_start) {
                        return entry.prefix_max_end <= query_start;
                    });
                for (; candidate != indexed_accesses.end() && candidate->first_byte < component_end;
                     ++candidate) {
                    // Bound interval records inspected as well as edges emitted; many expired ranges can sit behind
                    // an older long interval in the prefix-maximum index.
                    if (inspected_candidates >= policy.maximum_alias_candidates) {
                        result.incomplete = true;
                        result.incomplete_reason = "memory_slice_candidate_budget";
                        break;
                    }
                    ++inspected_candidates;
                    if (candidate->end_byte <= component_start || candidate->function_key == current_function_key ||
                        candidate->is_write == access.is_write)
                        continue;
                    // Matched caller/callee memory effects use the existing call resolver and must not bypass its
                    // exact target, guard, and stack/object binding with an unscoped program-wide may edge.
                    if (directly_calls(current_function_key, candidate->function_key) ||
                        directly_calls(candidate->function_key, current_function_key))
                        continue;
                    const auto candidate_graph = functions_.find(candidate->function_key);
                    if (candidate_graph == functions_.end()) {
                        result.incomplete = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "global_memory_index_stale";
                        continue;
                    }
                    const auto& other_graph = *candidate_graph->second;
                    const auto other_access = find_memory_access(other_graph, candidate->access_id);
                    const auto other_operation = find_operation(other_graph, candidate->operation);
                    if (other_access == other_graph.memory_accesses.end() ||
                        other_operation == other_graph.operations.end()) {
                        result.incomplete = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "global_memory_index_stale";
                        continue;
                    }
                    const auto other_interval = absolute_memory_interval(*other_access);
                    if (!other_interval)
                        continue;
                    if (access.is_write == other_access->is_write ||
                        std::max(current_interval->first, other_interval->first) >=
                            std::min(current_interval->second, other_interval->second))
                        continue;
                    has_cross_function_peer = true;
                    break;
                }
                if (!has_cross_function_peer)
                    return;

                SliceState global_state{graph.function, 0U, false, false, {}, current.call_depth,
                                        current.call_context, "unknown(global_memory_execution_context)"};
                global_state.global_memory_location = GlobalDfgGlobalMemoryLocation{
                    access.memory_space->name(), component_start, component_end - component_start};
                global_state.global_memory_excluded_function = current_function_key;
                const auto edge_location = GlobalDfgLocation{
                    StorageLocation{"const", current_interval->first,
                                    static_cast<std::uint32_t>(current_interval->second - current_interval->first)},
                    true, access.memory_space};
                enqueue(std::move(global_state), GlobalDfgEdgeKind::global_memory_content,
                        GlobalDfgProofState::may, edge_location);
            };
            /// Expands a shared global-memory vertex to reachable reads or writes in the requested direction.
            /// @param location Canonical address-space range represented by the current synthetic DFG node.
            /// @return No value; queues matching local operations and attaches exact intersecting byte ranges.
            const auto traverse_global_memory_node = [&](const GlobalDfgGlobalMemoryLocation& location) {
                if (location.memory_space.empty() || location.size_bytes == 0U ||
                    location.start_address > std::numeric_limits<std::uint64_t>::max() - location.size_bytes) {
                    result.incomplete = true;
                    result.incomplete_reason = "invalid_global_memory_node";
                    return;
                }
                const auto indexed_space = global_memory_accesses_by_space_.find(location.memory_space);
                if (indexed_space == global_memory_accesses_by_space_.end())
                    return;
                const auto range_end = location.start_address + location.size_bytes;
                const auto& indexed_accesses = indexed_space->second;
                auto candidate = std::lower_bound(
                    indexed_accesses.begin(), indexed_accesses.end(), location.start_address,
                    [](const GlobalMemoryAccessIndexEntry& entry, std::uint64_t query_start) {
                        return entry.prefix_max_end <= query_start;
                    });
                std::size_t inspected_candidates = 0U;
                for (; candidate != indexed_accesses.end() && candidate->first_byte < range_end; ++candidate) {
                    if (candidate->end_byte <= location.start_address)
                        continue;
                    if (inspected_candidates++ >= policy.maximum_alias_candidates) {
                        result.incomplete = true;
                        result.incomplete_reason = "memory_slice_candidate_budget";
                        break;
                    }
                    if ((forward && candidate->is_write) || (!forward && !candidate->is_write) ||
                        (current.global_memory_excluded_function &&
                         candidate->function_key == *current.global_memory_excluded_function))
                        continue;
                    // Same-function ordering belongs to local memory SSA; matched direct calls retain their own
                    // context-bound resolver edges instead of being widened into a program-wide memory relation.
                    if (current.global_memory_excluded_function &&
                        (directly_calls(*current.global_memory_excluded_function, candidate->function_key) ||
                         directly_calls(candidate->function_key, *current.global_memory_excluded_function)))
                        continue;

                    const auto candidate_graph = functions_.find(candidate->function_key);
                    if (candidate_graph == functions_.end()) {
                        result.incomplete = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "global_memory_index_stale";
                        continue;
                    }
                    const auto& neighbor_graph = *candidate_graph->second;
                    const auto access = find_memory_access(neighbor_graph, candidate->access_id);
                    const auto operation = find_operation(neighbor_graph, candidate->operation);
                    if (access == neighbor_graph.memory_accesses.end() || operation == neighbor_graph.operations.end()) {
                        result.incomplete = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = "global_memory_index_stale";
                        continue;
                    }
                    const auto interval = absolute_memory_interval(*access);
                    if (!interval)
                        continue;
                    const auto overlap_start = std::max(location.start_address, interval->first);
                    const auto overlap_end = std::min(range_end, interval->second);
                    if (overlap_start >= overlap_end)
                        continue;
                    const auto overlap_size = overlap_end - overlap_start;
                    if (overlap_size > std::numeric_limits<std::uint32_t>::max()) {
                        result.incomplete = true;
                        result.incomplete_reason = "global_memory_range_too_wide";
                        continue;
                    }
                    SliceState neighbor{neighbor_graph.function, operation->id, false, true, {},
                                        current.call_depth, current.call_context,
                                        "unknown(global_memory_execution_context)"};
                    const auto exact_location = GlobalDfgLocation{
                        StorageLocation{"const", overlap_start, static_cast<std::uint32_t>(overlap_size)},
                        true, access->memory_space};
                    enqueue(std::move(neighbor), GlobalDfgEdgeKind::global_memory_content,
                            GlobalDfgProofState::may, exact_location);

                    if (!forward && access->content_value) {
                        const auto stored_value = find_value(neighbor_graph, *access->content_value);
                        if (stored_value != neighbor_graph.values.end()) {
                            GlobalDfgResolutionAlternative alternative;
                            alternative.value.kind = stored_value->kind;
                            alternative.value.function = neighbor_graph.function;
                            alternative.value.graph_version = neighbor_graph.graph_version;
                            alternative.value.value_id = stored_value->id;
                            alternative.value.storage = stored_value->storage;
                            alternative.value.constant_value = stored_value->constant_value;
                            alternative.value.detail =
                                "Possible value from a global STORE; execution order is unknown";
                            alternative.guard = "unknown(global_memory_execution_context)";
                            alternative.certainty = GlobalDfgProofState::may;
                            alternative.provenance.push_back(GlobalDfgNodeRef{
                                neighbor_graph.function, neighbor_graph.graph_version, operation->id, true});
                            result.alternatives.push_back(std::move(alternative));
                        }
                    }
                    result.incomplete = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "global_memory_order_unknown";
                }
            };
            /// Appends one interprocedural return edge and keeps both endpoints in the public node set.
            /// @param dependency Value or operation that supplies the returned bits.
            /// @param dependent Value or operation whose result receives those bits.
            /// @param guard Predicate under which this return relation holds.
            /// @param certainty Proof strength attached to the modeled call-target path.
            /// @return No value; records the semantic edge unless it would be a self-loop.
            const auto append_return_edge = [&](const GlobalDfgNodeRef& dependency,
                                                const GlobalDfgNodeRef& dependent, std::string guard,
                                                GlobalDfgProofState certainty) {
                if (dependency == dependent)
                    return;
                result.nodes.push_back(dependency);
                result.nodes.push_back(dependent);
                result.edges.push_back(GlobalDfgSliceEdge{dependency, dependent,
                                                         GlobalDfgEdgeKind::call_effect,
                                                         std::move(guard), certainty});
                assign_public_call_context(result.edges.back(), current.call_context);
            };
            /// Selects call-boundary operations in provenance order for interprocedural value and argument routes.
            /// @param provenance Ordered resolver evidence attached to one symbolic result alternative.
            /// @return Existing call-boundary operations in the order data flows along the resolved path.
            const auto call_boundary_relays = [&](const std::vector<GlobalDfgNodeRef>& provenance) {
                std::vector<GlobalDfgNodeRef> relays;
                for (const auto& reference : provenance) {
                    if (!reference.is_operation)
                        continue;
                    const auto owner = functions_.find(function_key(reference.function));
                    if (owner == functions_.end() || owner->second->graph_version != reference.graph_version)
                        continue;
                    const auto boundary = std::ranges::find(owner->second->call_boundaries, reference.id,
                                                            &GlobalDfgCallBoundary::operation);
                    if (boundary != owner->second->call_boundaries.end())
                        relays.push_back(reference);
                }
                return relays;
            };
            /// Draws a resolved return-value route through call instructions and into its consumer effect.
            /// @param source Exact SSA value returned from the deepest known callee.
            /// @param relays Call operations traversed from that value toward the caller.
            /// @param destination Final call-effect value or local consumer node.
            /// @param guard Conjunction explaining the selected target and local path.
            /// @param certainty Confidence that the complete route exists under the guard.
            /// @return No value; records every route edge without scheduling relay calls as ordinary operands.
            const auto append_return_route = [&](const GlobalDfgNodeRef& source,
                                                 const std::vector<GlobalDfgNodeRef>& relays,
                                                 const GlobalDfgNodeRef& destination, std::string guard,
                                                 GlobalDfgProofState certainty) {
                auto dependency = source;
                for (const auto& relay : relays) {
                    append_return_edge(dependency, relay, guard, certainty);
                    dependency = relay;
                }
                append_return_edge(dependency, destination, std::move(guard), certainty);
            };
            /// Maps a local stack LOAD address to the corresponding callee-entry stack slot when its ABI frame is exact.
            /// @param graph Function graph that owns the memory access and established stack-pointer description.
            /// @param access Read access whose address may be based on the function-entry stack pointer.
            /// @return Stack-space location for a caller-provided slot, or no value for locals and ambiguous frames.
            const auto stack_argument_location = [&](const GlobalDfgLocalGraph& graph,
                                                     const GlobalDfgMemoryAccess& access)
                -> std::optional<StorageLocation> {
                if (access.is_write || !access.address_value || access.size_bytes == 0U || !graph.effect_profile ||
                    !graph.effect_profile->convention_is_established || !graph.effect_profile->stack_pointer ||
                    !graph.effect_profile->return_address_size)
                    return std::nullopt;
                std::set<GlobalDfgId> active_values;
                std::set<std::string> active_stack_calls;
                std::size_t stack_resolution_states = result.visited_states;
                const auto entry_offset = stack_expression_delta_locked(
                    graph, *access.address_value, *graph.effect_profile->stack_pointer, active_values, policy,
                    active_stack_calls, 0U, stack_resolution_states);
                if (stack_resolution_states > policy.maximum_visited_states) {
                    result.visited_states = policy.maximum_visited_states;
                    result.incomplete = true;
                    result.incomplete_reason = "visited_state_budget";
                    return std::nullopt;
                }
                result.visited_states = stack_resolution_states;
                if (!entry_offset || *entry_offset < 0 ||
                    *entry_offset < static_cast<std::int64_t>(*graph.effect_profile->return_address_size) ||
                    static_cast<std::uint64_t>(*entry_offset) >
                        std::numeric_limits<std::uint64_t>::max() - access.size_bytes)
                    return std::nullopt;
                return StorageLocation{"stack", static_cast<std::uint64_t>(*entry_offset), access.size_bytes};
            };
            /// Rejects an incoming stack binding when a local store or unknown effect may already replace its bytes.
            /// @param graph Function graph whose compact memory predecessor chain is inspected.
            /// @param access Current LOAD whose caller-provided stack contents are being considered.
            /// @return True when earlier local state prevents an exact caller-to-load relation.
            const auto has_prior_stack_write = [&](const GlobalDfgLocalGraph& graph,
                                                   const GlobalDfgMemoryAccess& access) {
                if (access.has_unknown_effect)
                    return true;
                std::vector<GlobalDfgId> frontier = access.may_reach_accesses;
                std::unordered_set<GlobalDfgId> examined;
                while (!frontier.empty()) {
                    if (result.visited_states >= policy.maximum_visited_states) {
                        result.incomplete = true;
                        result.incomplete_reason = "memory_slice_candidate_budget";
                        return true;
                    }
                    const auto prior_id = frontier.back();
                    frontier.pop_back();
                    if (!examined.insert(prior_id).second)
                        continue;
                    ++result.visited_states;
                    const auto prior_index = graph.memory_access_index.find(prior_id);
                    if (prior_index == graph.memory_access_index.end()) {
                        result.incomplete = true;
                        return true;
                    }
                    const auto& prior = graph.memory_accesses[prior_index->second];
                    if (prior.is_write && memory_accesses_may_alias(access, prior))
                        return true;
                    frontier.insert(frontier.end(), prior.may_reach_accesses.begin(), prior.may_reach_accesses.end());
                }
                return false;
            };
            /// Records a stack argument's source, every call/tail relay, and its callee LOAD as one ABI-proven route.
            /// @param source Caller-side value or STORE that supplies the argument bytes.
            /// @param call_relays Ordered call operations that carry the stack bytes across function boundaries.
            /// @param destination Callee LOAD that reads the entry-frame slot.
            /// @param guard Bounded path predicate for the source, caller, and selected call target.
            /// @param certainty Proof state reported by the caller-input resolver.
            /// @return No value; keeps visible edges and compact call-context records on the same exact route.
            const auto append_stack_argument_route = [&](const GlobalDfgNodeRef& source,
                                                         const std::vector<GlobalDfgNodeRef>& call_relays,
                                                         const GlobalDfgNodeRef& destination,
                                                         std::string guard,
                                                         GlobalDfgProofState certainty) {
                if (source == destination)
                    return;
                std::vector<GlobalDfgNodeRef> route{source};
                for (const auto& relay : call_relays)
                    if (route.back() != relay)
                        route.push_back(relay);
                if (route.back() != destination)
                    route.push_back(destination);

                // A stack-only transfer has no SSA operand edge to carry its invocation path, so reconstruct the
                // exact callee selected by each relay from the next function in the resolved source-to-destination
                // route. This keeps the compact context table authoritative even when legacy vectors are truncated.
                std::vector<SliceCallFrame> relay_frames;
                relay_frames.reserve(call_relays.size());
                for (std::size_t relay_index = 0U; relay_index < call_relays.size(); ++relay_index) {
                    const auto& relay = call_relays[relay_index];
                    const auto owner = functions_.find(function_key(relay.function));
                    // Stale provenance cannot establish a durable frame; never infer a replacement from a reused ID.
                    if (owner == functions_.end() || owner->second->graph_version != relay.graph_version)
                        continue;
                    const auto boundary = std::ranges::find(owner->second->call_boundaries, relay.id,
                                                            &GlobalDfgCallBoundary::operation);
                    // A non-call or removed operation is not a valid interprocedural frame.
                    if (boundary == owner->second->call_boundaries.end())
                        continue;
                    const auto& next_function = relay_index + 1U < call_relays.size()
                                                    ? call_relays[relay_index + 1U].function
                                                    : destination.function;
                    const auto selected_callee = function_key(next_function);
                    const auto [targets, residual, target_revision] =
                        target_keys_locked(boundary->id, *boundary, &policy);
                    static_cast<void>(target_revision);
                    if (std::ranges::find(targets, selected_callee) == targets.end()) {
                        // Keep the route visible, but do not claim a call-context frame that contradicts the
                        // currently published target relation. The incomplete reason lets clients reject it.
                        result.incomplete = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = residual ? "residual_call_target"
                                                                : "stack_argument_route_target_mismatch";
                        continue;
                    }
                    relay_frames.push_back(SliceCallFrame{boundary->id, selected_callee});
                }

                // The state may already carry an outer-to-inner prefix when a traversal reaches a nested stack
                // relay. Reuse only the exact suffix/prefix overlap; a repeated recursive call site remains a new
                // frame instead of being globally de-duplicated by its static ID.
                std::vector<SliceCallFrame> current_frames;
                for (auto frame = current.call_context.tail; frame; frame = frame->parent)
                    current_frames.push_back(frame->frame);
                std::ranges::reverse(current_frames);
                std::size_t overlap = std::min(current_frames.size(), relay_frames.size());
                while (overlap > 0U) {
                    const auto current_suffix = current_frames.end() - static_cast<std::ptrdiff_t>(overlap);
                    // Both the site and selected callee matter: one static site may participate in recursion.
                    const auto same_frame = [](const SliceCallFrame& left, const SliceCallFrame& right) {
                        return left.call_site == right.call_site && left.callee_key == right.callee_key;
                    };
                    if (std::equal(current_suffix, current_frames.end(), relay_frames.begin(), same_frame))
                        break;
                    --overlap;
                }
                auto route_context = current.call_context;
                for (std::size_t index = overlap; index < relay_frames.size(); ++index)
                    route_context = enter_call(route_context, relay_frames[index].call_site,
                                               relay_frames[index].callee_key);

                for (std::size_t index = 1U; index < route.size(); ++index) {
                    const auto& dependency = route[index - 1U];
                    const auto& dependent = route[index];
                    if (dependency == dependent)
                        continue;
                    result.nodes.push_back(dependency);
                    result.nodes.push_back(dependent);
                    GlobalDfgSliceEdge edge{dependency, dependent,
                                            GlobalDfgEdgeKind::call_argument_binding,
                                            guard, certainty};
                    assign_public_call_context(edge, route_context);
                    result.edges.push_back(std::move(edge));
                }
            };
            const auto visit_key = function_key(current.function) + "/" + std::to_string(current.node) + "/" +
                                   std::to_string(current.implicit) + "/" + std::to_string(current.is_operation) +
                                   "/" + (current.storage ? storage_key(*current.storage) : std::string{"-"}) + "/" +
                                   std::to_string(current.call_depth) + "/ctx:" +
                                   std::to_string(current.call_context.id()) + "/" +
                                   current.guard + "/" +
                                   (current.linkage_anchor
                                        ? function_key(current.linkage_anchor->function) + "/" +
                                              std::to_string(current.linkage_anchor->graph_version) + "/" +
                                              std::to_string(current.linkage_anchor->id) + "/" +
                                              std::to_string(current.linkage_anchor->is_operation)
                                        : std::string{"-"}) + "/" +
                                   (current.global_memory_location
                                        ? current.global_memory_location->memory_space + "/" +
                                              std::to_string(current.global_memory_location->start_address) + "/" +
                                              std::to_string(current.global_memory_location->size_bytes)
                                        : std::string{"-"}) + "/" +
                                   current.global_memory_excluded_function.value_or("-");
            if (!visited.insert(visit_key).second)
                continue;
            ++page_work_items;
            ++result.visited_states;
            if (!current.global_memory_location && (graph.cfg_incomplete || graph.has_unmodeled_control_flow)) {
                result.incomplete = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = graph.has_unmodeled_control_flow ? "unmodeled_local_control_flow"
                                                                                 : "incomplete_local_cfg";
            }
            if (current.global_memory_location) {
                result.nodes.push_back(GlobalDfgNodeRef{FunctionKey{}, 0U, 0U, false,
                                                        current.global_memory_location});
            } else if (!current.implicit) {
                result.nodes.push_back(GlobalDfgNodeRef{graph.function, graph.graph_version, current.node,
                                                        current.is_operation});
            }
            if (current.global_memory_location) {
                traverse_global_memory_node(*current.global_memory_location);
                continue;
            }
            if (current.implicit) {
                if (forward) {
                    if (!current.storage || current.call_depth >= policy.maximum_call_depth) {
                        result.incomplete = true;
                        result.incomplete_reason = current.storage ? "call_depth_budget" :
                                                                     "missing_transit_storage";
                        continue;
                    }
                    // A transit-only input has no SSA value to follow locally. Find nested calls that preserve
                    // this exact incoming slice and enter their targets whose effective summary consumes it.
                    for (const auto& boundary : graph.call_boundaries) {
                        LocatedCall nested_call{graph_iterator->second, &boundary};
                        const auto [targets, residual, target_revision] =
                            target_keys_locked(boundary.id, boundary, &policy);
                        static_cast<void>(target_revision);
                        if (targets.empty() || residual)
                            result.incomplete = true;
                        std::set<std::string> active_calls;
                        auto incoming = resolve_call_input_locked(
                            nested_call, GlobalDfgLocation{*current.storage, false, {}}, policy, active_calls,
                            current.call_depth + 1U);
                        if (!incoming) {
                            result.incomplete = true;
                            continue;
                        }
                        result.alternatives.insert(result.alternatives.end(), incoming->alternatives.begin(),
                                                   incoming->alternatives.end());
                        for (const auto& binding : incoming->alternatives) {
                            const bool carries_transit_input =
                                binding.value.kind == GlobalDfgValueKind::local_entry &&
                                binding.value.function &&
                                function_key(*binding.value.function) == function_key(graph.function) &&
                                !binding.value.value_id;
                            if (!carries_transit_input)
                                continue;
                            auto call_guard = combine_guard(current.guard, binding.guard);
                            const auto local_guard = graph.operation_guards.find(boundary.operation);
                            if (local_guard == graph.operation_guards.end() || !local_guard->second.complete ||
                                local_guard->second.expression.starts_with("unknown")) {
                                call_guard = "unknown(call_context_guard)";
                                result.incomplete = true;
                            } else {
                                call_guard = combine_guard(call_guard, local_guard->second.expression);
                            }
                            for (const auto& target_key : targets) {
                                const auto target = functions_.find(target_key);
                                if (target == functions_.end()) {
                                    result.incomplete = true;
                                    continue;
                                }
                                auto summary_policy = policy;
                                summary_policy.maximum_visited_states =
                                    policy.maximum_visited_states -
                                    std::min(result.visited_states, policy.maximum_visited_states);
                                auto summary = summarize_input(target->second->function, *current.storage,
                                                               summary_policy);
                                const auto remaining_states = policy.maximum_visited_states -
                                    std::min(result.visited_states, policy.maximum_visited_states);
                                if (summary.visited_states > remaining_states) {
                                    result.visited_states = policy.maximum_visited_states;
                                    result.incomplete = true;
                                    result.incomplete_reason = "visited_state_budget";
                                    continue;
                                }
                                result.visited_states += summary.visited_states;
                                if (summary.state == GlobalDfgProofState::proven_no)
                                    continue;
                                if (summary.state == GlobalDfgProofState::unknown) {
                                    result.incomplete = true;
                                    if (result.incomplete_reason.empty())
                                        result.incomplete_reason = summary.incomplete_reason;
                                }
                                enqueue(SliceState{graph.function, boundary.operation, false, true,
                                                   current.storage, current.call_depth,
                                                   current.call_context, call_guard},
                                        GlobalDfgEdgeKind::call_argument_binding, binding.certainty);
                            }
                        }
                        result.incomplete = result.incomplete || incoming->has_unresolved_remainder;
                    }
                    continue;
                }
                if (current.call_depth >= policy.maximum_call_depth) {
                    result.incomplete = true;
                    result.incomplete_reason = "call_depth_budget";
                    continue;
                }
                const auto callers = incoming_calls_.find(function_key(current.function));
                if (callers == incoming_calls_.end()) {
                    result.incomplete = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "no_caller_for_implicit_entry";
                    continue;
                }
                std::vector<std::string> matching_callers;
                auto caller_context = current.call_context;
                if (caller_context.empty()) {
                    matching_callers = callers->second;
                } else if (caller_context.back().callee_key == function_key(current.function)) {
                    matching_callers.push_back(caller_context.back().call_site);
                    caller_context.pop_back();
                } else {
                    result.incomplete = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "call_context_mismatch";
                    continue;
                }
                for (const auto& site : matching_callers) {
                    const auto call = locate_call_locked(site);
                    if (!call.boundary || !current.storage) {
                        result.incomplete = true;
                        continue;
                    }
                    std::set<std::string> active_calls;
                    auto inputs = resolve_call_input_locked(call, GlobalDfgLocation{*current.storage, false, {}},
                                                            policy, active_calls, current.call_depth + 1U);
                    if (!inputs) {
                        result.incomplete = true;
                        continue;
                    }
                    for (const auto& alternative : inputs->alternatives) {
                        result.alternatives.push_back(alternative);
                        const auto caller_guard = combine_guard(current.guard, alternative.guard);
                        if (caller_guard.starts_with("unknown"))
                            result.incomplete = true;
                        if (alternative.value.kind == GlobalDfgValueKind::local_entry &&
                            alternative.value.function && !alternative.value.value_id) {
                            SliceState caller_entry{*alternative.value.function, 0U, true, false,
                                                    current.storage, current.call_depth + 1U,
                                                    caller_context, caller_guard};
                            const auto caller_graph = functions_.find(function_key(*alternative.value.function));
                            const bool has_persistent_entry = caller_graph != functions_.end() &&
                                std::ranges::any_of(caller_graph->second->values, [&](const GlobalDfgValue& value) {
                                    return value.kind == GlobalDfgValueKind::local_entry &&
                                           value.storage == current.storage;
                                });
                            if (!has_persistent_entry && call.graph && call.boundary) {
                                // The caller's call operation is the visible relay when its untouched input was
                                // intentionally kept virtual in the local graph.
                                caller_entry.linkage_anchor = GlobalDfgNodeRef{
                                    call.graph->function, call.graph->graph_version, call.boundary->operation, true};
                            }
                            enqueue(std::move(caller_entry),
                                    GlobalDfgEdgeKind::call_argument_binding, alternative.certainty);
                        } else if (alternative.value.function && alternative.value.value_id) {
                            enqueue(SliceState{*alternative.value.function, *alternative.value.value_id,
                                               false, false, {}, current.call_depth + 1U,
                                               caller_context, caller_guard},
                                    GlobalDfgEdgeKind::call_argument_binding, alternative.certainty);
                        }
                    }
                    result.incomplete = result.incomplete || inputs->has_unresolved_remainder;
                }
                continue;
            }
            if (current.is_operation) {
                const auto operation = find_operation(graph, current.node);
                if (operation == graph.operations.end()) {
                    result.incomplete = true;
                    continue;
                }
                if (operation->memory_access) {
                    const auto access = find_memory_access(graph, *operation->memory_access);
                    if (access == graph.memory_accesses.end()) {
                        result.incomplete = true;
                    } else if (!forward && operation->low_pcode.opcode == PcodeOpcode::load) {
                        if (access->has_unknown_effect) {
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "unknown_memory_effect";
                        }
                        if (operation->low_pcode.inputs.size() < 2U) {
                            result.incomplete = true;
                        } else {
                            auto address = operation->low_pcode.inputs[1];
                            address.size = access->size_bytes;
                            GlobalDfgLocation memory_location{address, true, access->memory_space};
                            if (access->normalized_base && access->normalized_offset) {
                                // Keep the same affine base/offset key used by the memory index so an exact later
                                // STORE can kill older writes instead of treating every historical alias as live.
                                const auto& base = *access->normalized_base;
                                const auto displacement = *access->normalized_offset;
                                std::optional<std::uint64_t> absolute_address;
                                if (base.space.name() == "const") {
                                    if (displacement >= 0) {
                                        const auto delta = static_cast<std::uint64_t>(displacement);
                                        if (base.offset <= std::numeric_limits<std::uint64_t>::max() - delta)
                                            absolute_address = base.offset + delta;
                                    } else {
                                        const auto magnitude =
                                            static_cast<std::uint64_t>(-(displacement + 1)) + 1U;
                                        if (base.offset >= magnitude)
                                            absolute_address = base.offset - magnitude;
                                    }
                                }
                                if (absolute_address) {
                                    // Canonicalize constant-base expressions to absolute memory so equivalent
                                    // `base + offset` and direct-constant addresses share one query identity.
                                    memory_location.storage =
                                        StorageLocation{"const", *absolute_address, access->size_bytes};
                                } else {
                                    memory_location.storage = StorageLocation{"const", 0U, access->size_bytes};
                                    memory_location.memory_base = base;
                                    memory_location.memory_offset = displacement;
                                }
                            }
                            std::set<std::string> active_calls;
                            auto contents = resolve_local_locked(
                                graph, GlobalDfgProgramPoint{operation->id, GlobalDfgPointPosition::before},
                                memory_location, policy, active_calls,
                                current.call_depth);
                            if (!contents) {
                                result.incomplete = true;
                            } else {
                                // Query-point resolution removes stores killed by later exact writes and retains
                                // only the producer provenance for each byte-level memory alternative.
                                result.alternatives.insert(result.alternatives.end(), contents->alternatives.begin(),
                                                           contents->alternatives.end());
                                result.incomplete = result.incomplete || contents->has_unresolved_remainder;
                                for (const auto& alternative : contents->alternatives) {
                                    for (const auto& source : alternative.provenance) {
                                        if (source.function == graph.function && source.is_operation)
                                            enqueue(SliceState{graph.function, source.id, false, true, {},
                                                               current.call_depth, current.call_context,
                                                               current.guard},
                                                    GlobalDfgEdgeKind::memory_content, alternative.certainty);
                                    }
                                }
                            }
                        }
                        traverse_global_memory(*access);
                        const auto stack_location = stack_argument_location(graph, *access);
                        if (stack_location && !has_prior_stack_write(graph, *access)) {
                            const auto callers = incoming_calls_.find(function_key(graph.function));
                            if (callers == incoming_calls_.end()) {
                                result.incomplete = true;
                                if (result.incomplete_reason.empty())
                                    result.incomplete_reason = "no_caller_for_implicit_entry";
                            } else if (current.call_depth >= policy.maximum_call_depth) {
                                result.incomplete = true;
                                result.incomplete_reason = "call_depth_budget";
                            } else {
                                auto caller_context = current.call_context;
                                std::vector<std::string> matching_callers;
                                if (caller_context.empty()) {
                                    matching_callers = callers->second;
                                } else if (caller_context.back().callee_key == function_key(graph.function)) {
                                    matching_callers.push_back(caller_context.back().call_site);
                                    caller_context.pop_back();
                                } else {
                                    result.incomplete = true;
                                    if (result.incomplete_reason.empty())
                                        result.incomplete_reason = "call_context_mismatch";
                                }
                                const GlobalDfgNodeRef load_reference{
                                    graph.function, graph.graph_version, operation->id, true};
                                for (const auto& site : matching_callers) {
                                    const auto caller = locate_call_locked(site);
                                    if (!caller.boundary || !caller.graph) {
                                        result.incomplete = true;
                                        continue;
                                    }
                                    const auto [targets, residual, target_revision] =
                                        target_keys_locked(site, *caller.boundary, &policy);
                                    static_cast<void>(target_revision);
                                    if (residual) {
                                        result.incomplete = true;
                                        if (result.incomplete_reason.empty())
                                            result.incomplete_reason = "residual_call_target";
                                    }
                                    if (std::ranges::find(targets, function_key(graph.function)) == targets.end())
                                        continue;
                                    std::set<std::string> active_calls;
                                    auto inputs = resolve_call_input_locked(
                                        caller, GlobalDfgLocation{*stack_location, false, {}}, policy,
                                        active_calls, current.call_depth + 1U);
                                    if (!inputs) {
                                        result.incomplete = true;
                                        continue;
                                    }
                                    result.alternatives.insert(result.alternatives.end(), inputs->alternatives.begin(),
                                                               inputs->alternatives.end());
                                    for (const auto& alternative : inputs->alternatives) {
                                        auto route_guard = combine_guard(current.guard, alternative.guard);
                                        const auto call_guard = caller.graph->operation_guards.find(
                                            caller.boundary->operation);
                                        if (call_guard == caller.graph->operation_guards.end() ||
                                            !call_guard->second.complete ||
                                            call_guard->second.expression.starts_with("unknown")) {
                                            route_guard = "unknown(call_context_guard)";
                                            result.incomplete = true;
                                        } else {
                                            route_guard = combine_guard(route_guard,
                                                                         call_guard->second.expression);
                                        }
                                        const GlobalDfgNodeRef call_reference{
                                            caller.graph->function, caller.graph->graph_version,
                                            caller.boundary->operation, true};
                                        auto argument_relays = call_boundary_relays(alternative.provenance);
                                        if (std::ranges::find(argument_relays, call_reference) ==
                                            argument_relays.end())
                                            argument_relays.push_back(call_reference);
                                        bool linked_source = false;
                                        for (const auto& source : alternative.provenance) {
                                            if (!source.is_operation)
                                                continue;
                                            const auto source_graph = functions_.find(function_key(source.function));
                                            if (source_graph == functions_.end() ||
                                                source_graph->second->graph_version != source.graph_version)
                                                continue;
                                            const auto source_operation = find_operation(*source_graph->second,
                                                                                         source.id);
                                            if (source_operation == source_graph->second->operations.end() ||
                                                source_operation->low_pcode.opcode != PcodeOpcode::store)
                                                continue;
                                            append_stack_argument_route(source, argument_relays, load_reference,
                                                                        route_guard, alternative.certainty);
                                            pending.push_back(SliceState{
                                                source.function, source.id, false, true, {},
                                                current.call_depth + argument_relays.size(), caller_context,
                                                route_guard});
                                            linked_source = true;
                                        }
                                        const auto value_source_graph = alternative.value.function
                                            ? functions_.find(function_key(*alternative.value.function))
                                            : functions_.end();
                                        if (!linked_source && alternative.value.function &&
                                            alternative.value.graph_version && alternative.value.value_id &&
                                            value_source_graph != functions_.end() &&
                                            value_source_graph->second->graph_version ==
                                                *alternative.value.graph_version &&
                                            alternative.value.kind != GlobalDfgValueKind::unknown) {
                                            const GlobalDfgNodeRef source_reference{
                                                *alternative.value.function, *alternative.value.graph_version,
                                                *alternative.value.value_id, false};
                                            append_stack_argument_route(source_reference, argument_relays,
                                                                        load_reference, route_guard,
                                                                        alternative.certainty);
                                            pending.push_back(SliceState{
                                                *alternative.value.function, *alternative.value.value_id,
                                                false, false, {},
                                                current.call_depth + argument_relays.size(), caller_context,
                                                route_guard});
                                        }
                                    }
                                    result.incomplete = result.incomplete || inputs->has_unresolved_remainder;
                                }
                            }
                        }
                    } else if (forward && operation->low_pcode.opcode == PcodeOpcode::store) {
                        traverse_global_memory(*access);
                        if (access->has_unknown_effect) {
                            // Preserve an explicit frontier reason when an imprecise STORE may also affect aliases
                            // outside the call-site-specific stack binding shown by the traversal.
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "unknown_store_aliases";
                        }
                        std::size_t inspected_loads = 0U;
                        for (const auto& later : graph.memory_accesses) {
                            if (later.is_write || !memory_accesses_may_alias(*access, later))
                                continue;
                            if (inspected_loads++ >= policy.maximum_visited_states) {
                                result.incomplete = true;
                                result.incomplete_reason = "memory_slice_candidate_budget";
                                break;
                            }
                            const auto load = find_operation(graph, later.operation);
                            if (load == graph.operations.end() || load->low_pcode.inputs.size() < 2U) {
                                result.incomplete = true;
                                continue;
                            }
                            auto load_address = load->low_pcode.inputs[1];
                            load_address.size = later.size_bytes;
                            std::set<std::string> active_calls;
                            auto contents = resolve_local_locked(
                                graph, GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before},
                                GlobalDfgLocation{load_address, true, later.memory_space}, policy, active_calls,
                                current.call_depth);
                            if (!contents) {
                                result.incomplete = true;
                                continue;
                            }
                            result.alternatives.insert(result.alternatives.end(), contents->alternatives.begin(),
                                                       contents->alternatives.end());
                            const bool reaches_store = std::ranges::any_of(
                                contents->alternatives, [&](const GlobalDfgResolutionAlternative& alternative) {
                                    return std::ranges::any_of(alternative.provenance,
                                                               [&](const GlobalDfgNodeRef& source) {
                                        return source.function == graph.function && source.is_operation &&
                                               source.id == operation->id;
                                    });
                                });
                            if (reaches_store)
                                enqueue(SliceState{graph.function, load->id, false, true, {},
                                                   current.call_depth, current.call_context, current.guard},
                                        GlobalDfgEdgeKind::memory_content, GlobalDfgProofState::may);
                            else if (contents->has_unresolved_remainder)
                                result.incomplete = true;
                        }
                        if (current.call_depth >= policy.maximum_call_depth) {
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "call_depth_budget";
                        } else {
                            for (const auto& boundary : graph.call_boundaries) {
                                LocatedCall outgoing_call{graph_iterator->second, &boundary};
                                const auto [targets, residual, target_revision] =
                                    target_keys_locked(boundary.id, boundary, &policy);
                                static_cast<void>(target_revision);
                                if (targets.empty() || residual) {
                                    result.incomplete = true;
                                    if (result.incomplete_reason.empty())
                                        result.incomplete_reason = "residual_call_target";
                                }
                                for (const auto& target_key : targets) {
                                    const auto target = functions_.find(target_key);
                                    if (target == functions_.end()) {
                                        result.incomplete = true;
                                        continue;
                                    }
                                    for (const auto& target_access : target->second->memory_accesses) {
                                        const auto stack_location =
                                            stack_argument_location(*target->second, target_access);
                                        if (!stack_location || has_prior_stack_write(*target->second, target_access))
                                            continue;
                                        std::set<std::string> active_calls;
                                        auto inputs = resolve_call_input_locked(
                                            outgoing_call, GlobalDfgLocation{*stack_location, false, {}}, policy,
                                            active_calls, current.call_depth + 1U);
                                        if (!inputs) {
                                            result.incomplete = true;
                                            continue;
                                        }
                                        for (const auto& alternative : inputs->alternatives) {
                                            const bool current_store_supplies_slot =
                                                std::ranges::any_of(alternative.provenance,
                                                                    [&](const GlobalDfgNodeRef& source) {
                                                return source.function == graph.function &&
                                                       source.graph_version == graph.graph_version &&
                                                       source.is_operation && source.id == operation->id;
                                            });
                                            if (!current_store_supplies_slot)
                                                continue;
                                            auto route_guard = combine_guard(current.guard, alternative.guard);
                                            const auto caller_guard = graph.operation_guards.find(boundary.operation);
                                            if (caller_guard == graph.operation_guards.end() ||
                                                !caller_guard->second.complete ||
                                                caller_guard->second.expression.starts_with("unknown")) {
                                                route_guard = "unknown(call_context_guard)";
                                                result.incomplete = true;
                                            } else {
                                                route_guard = combine_guard(route_guard,
                                                                             caller_guard->second.expression);
                                            }
                                            const auto callee_guard =
                                                target->second->operation_guards.find(target_access.operation);
                                            if (callee_guard == target->second->operation_guards.end() ||
                                                !callee_guard->second.complete ||
                                                callee_guard->second.expression.starts_with("unknown")) {
                                                route_guard = "unknown(call_context_guard)";
                                                result.incomplete = true;
                                            } else {
                                                route_guard = combine_guard(route_guard,
                                                                             callee_guard->second.expression);
                                            }
                                            const GlobalDfgNodeRef store_reference{
                                                graph.function, graph.graph_version, operation->id, true};
                                            const GlobalDfgNodeRef call_reference{
                                                graph.function, graph.graph_version, boundary.operation, true};
                                            const GlobalDfgNodeRef load_reference{
                                                target->second->function, target->second->graph_version,
                                                target_access.operation, true};
                                            append_stack_argument_route(store_reference,
                                                                        std::vector<GlobalDfgNodeRef>{call_reference},
                                                                        load_reference, route_guard,
                                                                        alternative.certainty);
                                            result.alternatives.push_back(alternative);
                                            pending.push_back(SliceState{
                                                target->second->function, target_access.operation, false, true, {},
                                                current.call_depth + 1U,
                                                enter_call(current.call_context, boundary.id, target_key), route_guard});
                                        }
                                        if (inputs->has_unresolved_remainder &&
                                            std::ranges::any_of(inputs->alternatives,
                                                                [&](const GlobalDfgResolutionAlternative& alt) {
                                                return std::ranges::any_of(alt.provenance,
                                                                           [&](const GlobalDfgNodeRef& source) {
                                                    return source.function == graph.function &&
                                                           source.graph_version == graph.graph_version &&
                                                           source.is_operation && source.id == operation->id;
                                                });
                                            }))
                                            result.incomplete = true;
                                    }
                                }
                            }
                        }
                    }
                }
                if (!forward) {
                    for (std::size_t ordinal = 0; ordinal < operation->inputs.size(); ++ordinal)
                        enqueue(SliceState{graph.function, operation->inputs[ordinal], false, false, {},
                                           current.call_depth, current.call_context, current.guard},
                                operation_input_kind(operation->low_pcode.opcode, ordinal),
                                GlobalDfgProofState::must);
                } else if (operation->output) {
                    enqueue(SliceState{graph.function, *operation->output, false, false, {},
                                       current.call_depth, current.call_context, current.guard},
                            GlobalDfgEdgeKind::value_def_use, GlobalDfgProofState::must);
                }
            } else {
                const auto value = find_value(graph, current.node);
                if (value == graph.values.end()) {
                    result.incomplete = true;
                    continue;
                }
                if (forward) {
                    for (const auto& use : value->uses) {
                        if (use.consumer_is_value) {
                            auto use_guard = current.guard;
                            const auto consumer_value = find_value(graph, use.consumer);
                            if (consumer_value != graph.values.end() &&
                                consumer_value->kind == GlobalDfgValueKind::phi &&
                                use.input_ordinal < consumer_value->phi_incoming_edges.size()) {
                                use_guard = guard_through_edge(graph, current,
                                                               consumer_value->phi_incoming_edges[use.input_ordinal]);
                                if (use_guard.starts_with("unknown"))
                                    result.incomplete = true;
                            }
                            const auto relation = consumer_value != graph.values.end() &&
                                                          consumer_value->kind == GlobalDfgValueKind::phi
                                                      ? GlobalDfgEdgeKind::phi_incoming
                                                      : GlobalDfgEdgeKind::value_def_use;
                            enqueue(SliceState{graph.function, use.consumer, false, false, {},
                                               current.call_depth, current.call_context,
                                               std::move(use_guard)},
                                    relation, relation == GlobalDfgEdgeKind::phi_incoming
                                                 ? GlobalDfgProofState::may
                                                 : GlobalDfgProofState::must);
                        } else {
                            const auto consumer = find_operation(graph, use.consumer);
                            const auto relation = consumer == graph.operations.end()
                                                      ? GlobalDfgEdgeKind::unknown_external
                                                      : operation_input_kind(consumer->low_pcode.opcode,
                                                                             use.input_ordinal);
                            enqueue(SliceState{graph.function, use.consumer, false, true, {},
                                               current.call_depth, current.call_context, current.guard},
                                    relation, relation == GlobalDfgEdgeKind::unknown_external
                                                 ? GlobalDfgProofState::unknown
                                                 : GlobalDfgProofState::must);
                        }
                    }
                    if (value->storage && current.call_depth < policy.maximum_call_depth) {
                        for (const auto& boundary : graph.call_boundaries) {
                            // Interprocedural input queries are anchored before their CALL. A value defined at or
                            // after that program point cannot feed this boundary, even if its storage overlaps a
                            // candidate argument register; scanning it would create a backward-in-time data edge.
                            const auto call_position = graph.operation_index.find(boundary.operation);
                            const auto definition_position = value->defining_operation
                                ? graph.operation_index.find(*value->defining_operation)
                                : graph.operation_index.end();
                            if (call_position != graph.operation_index.end() &&
                                definition_position != graph.operation_index.end() &&
                                call_position->second <= definition_position->second)
                                continue;
                            LocatedCall caller_call{graph_iterator->second, &boundary};
                            const auto [targets, residual, version] =
                                target_keys_locked(boundary.id, boundary, &policy);
                            static_cast<void>(version);
                            if (targets.empty() || residual)
                                result.incomplete = true;
                            for (const auto& target_key : targets) {
                                const auto target = functions_.find(target_key);
                                if (target == functions_.end()) {
                                    result.incomplete = true;
                                    continue;
                                }
                                // Local read rows omit transit-only storage, so effective summaries supply the
                                // additional exact register range needed to enter a virtual callee state.
                                std::vector<StorageLocation> candidate_reads;
                                for (const auto& read : target->second->local_input_reads) {
                                    if (read.storage.space.name() == "unique" || read.storage.space.name() == "const")
                                        continue;
                                    if (std::ranges::find(candidate_reads, read.storage) == candidate_reads.end())
                                        candidate_reads.push_back(read.storage);
                                }
                                std::optional<GlobalDfgInputSummaryResult> transit_summary;
                                if (value->storage && value->storage->space.name() != "unique" &&
                                    value->storage->space.name() != "const") {
                                    auto summary_policy = policy;
                                    summary_policy.maximum_visited_states =
                                        policy.maximum_visited_states -
                                        std::min(result.visited_states, policy.maximum_visited_states);
                                    transit_summary = summarize_input(target->second->function,
                                                                      *value->storage, summary_policy);
                                    const auto remaining_states = policy.maximum_visited_states -
                                        std::min(result.visited_states, policy.maximum_visited_states);
                                    if (transit_summary->visited_states > remaining_states) {
                                        result.visited_states = policy.maximum_visited_states;
                                        result.incomplete = true;
                                        result.incomplete_reason = "visited_state_budget";
                                    } else {
                                        result.visited_states += transit_summary->visited_states;
                                    }
                                    if (transit_summary->state == GlobalDfgProofState::unknown) {
                                        result.incomplete = true;
                                        if (result.incomplete_reason.empty())
                                            result.incomplete_reason = transit_summary->incomplete_reason;
                                    }
                                    if (transit_summary->state != GlobalDfgProofState::proven_no &&
                                        std::ranges::find(candidate_reads, *value->storage) == candidate_reads.end())
                                        candidate_reads.push_back(*value->storage);
                                }
                                for (const auto& read_storage : candidate_reads) {
                                    std::set<std::string> input_calls;
                                    auto mapped = resolve_call_input_locked(
                                        caller_call, GlobalDfgLocation{read_storage, false, {}}, policy, input_calls,
                                        current.call_depth + 1U);
                                    if (!mapped) {
                                        result.incomplete = true;
                                        continue;
                                    }
                                    const auto entry = std::ranges::find_if(
                                        target->second->values, [&](const GlobalDfgValue& candidate) {
                                            return candidate.kind == GlobalDfgValueKind::local_entry &&
                                                   candidate.storage == read_storage;
                                        });
                                    const bool transit_only = value->storage == read_storage && transit_summary &&
                                        transit_summary->state != GlobalDfgProofState::proven_no;
                                    for (const auto& binding : mapped->alternatives) {
                                        const bool same_graph = binding.value.function &&
                                            function_key(*binding.value.function) == function_key(graph.function);
                                        const bool exact_local_value = binding.value.value_id == current.node;
                                        // Invocation resolution intentionally keeps unchanged ABI inputs symbolic;
                                        // reconnect that local-entry abstraction only to the exact same storage slice.
                                        const bool same_implicit_entry =
                                            binding.value.kind == GlobalDfgValueKind::local_entry &&
                                            !binding.value.value_id && binding.value.storage &&
                                            *binding.value.storage == read_storage &&
                                            value->kind == GlobalDfgValueKind::local_entry &&
                                            value->storage == read_storage;
                                        if (!same_graph || (!exact_local_value && !same_implicit_entry))
                                            continue;
                                        const auto bound_guard = combine_guard(current.guard, binding.guard);
                                        if (bound_guard.starts_with("unknown"))
                                            result.incomplete = true;
                                        if (entry != target->second->values.end()) {
                                            enqueue(SliceState{target->second->function, entry->id, false, false,
                                                               {}, current.call_depth + 1U,
                                                               enter_call(current.call_context, boundary.id, target_key),
                                                               bound_guard},
                                                    GlobalDfgEdgeKind::call_argument_binding, binding.certainty);
                                        } else if (transit_only) {
                                            SliceState transit_entry{target->second->function, 0U, true, false,
                                                                     read_storage, current.call_depth + 1U,
                                                                     enter_call(current.call_context, boundary.id, target_key),
                                                                     bound_guard};
                                            transit_entry.linkage_anchor = GlobalDfgNodeRef{
                                                graph.function, graph.graph_version, current.node, false};
                                            enqueue(std::move(transit_entry),
                                                    GlobalDfgEdgeKind::call_argument_binding, binding.certainty);
                                        } else {
                                            result.incomplete = true;
                                        }
                                    }
                                    result.incomplete = result.incomplete || mapped->has_unresolved_remainder;
                                }
                            }
                        }
                    } else if (value->storage && current.call_depth >= policy.maximum_call_depth) {
                        result.incomplete = true;
                        result.incomplete_reason = "call_depth_budget";
                    }
                    const auto storage_space = value->storage ? value->storage->space.name() : std::string{};
                    bool may_escape_through_function_exit = true;
                    if (value->storage && storage_space == "register" && graph.calling_convention_profile) {
                        const auto [is_return_register, is_preserved_register] = convention_register_effect(
                            *graph.calling_convention_profile, *value->storage);
                        // A volatile, non-return input has no ABI relation to a caller after this function exits.
                        // Avoid probing a fictitious result path, which otherwise makes a useful local slice partial.
                        may_escape_through_function_exit = is_return_register || is_preserved_register;
                    }
                    if (value->storage && may_escape_through_function_exit &&
                        storage_space != "const" && storage_space != "unique") {
                        const auto reachable_blocks = reachable_block_ids(graph);
                        bool reaches_function_exit = false;
                        bool saw_function_exit = false;
                        for (const auto& block : graph.blocks) {
                            if (!reachable_blocks.contains(block.id) || !block.successors.empty())
                                continue;
                            saw_function_exit = true;
                            if (block.operations.empty()) {
                                result.incomplete = true;
                                continue;
                            }
                            std::set<std::string> active_calls;
                            const auto last_operation = block.operations.back();
                            auto exit_state = resolve_local_locked(
                                graph, GlobalDfgProgramPoint{last_operation, GlobalDfgPointPosition::after},
                                GlobalDfgLocation{*value->storage, false, {}}, policy, active_calls,
                                current.call_depth);
                            if (!exit_state) {
                                result.incomplete = true;
                                continue;
                            }
                            const bool exits_with_current_value =
                                std::ranges::any_of(exit_state->alternatives,
                                                    [&](const GlobalDfgResolutionAlternative& alternative) {
                                    if (!alternative.value.function ||
                                        function_key(*alternative.value.function) != function_key(graph.function))
                                        return false;
                                    if (alternative.value.value_id == current.node)
                                        return true;
                                    return !alternative.value.value_id &&
                                           value->kind == GlobalDfgValueKind::local_entry &&
                                           alternative.value.kind == GlobalDfgValueKind::local_entry &&
                                           alternative.value.storage == value->storage;
                                });
                            reaches_function_exit = reaches_function_exit || exits_with_current_value;
                            const auto known_callers = incoming_calls_.find(function_key(graph.function));
                            if (exit_state->has_unresolved_remainder &&
                                (exits_with_current_value ||
                                 (known_callers != incoming_calls_.end() && !known_callers->second.empty()))) {
                                result.incomplete = true;
                                if (result.incomplete_reason.empty())
                                    result.incomplete_reason = exit_state->incomplete_reason.empty()
                                                                   ? "incomplete_exit_state"
                                                                   : exit_state->incomplete_reason;
                            }
                        }
                        if (!saw_function_exit)
                            result.incomplete = true;
                        if (reaches_function_exit) {
                            const auto callers = incoming_calls_.find(function_key(graph.function));
                            if (callers != incoming_calls_.end()) {
                                std::vector<std::string> matching_callers;
                                auto caller_context = current.call_context;
                                if (caller_context.empty()) {
                                    matching_callers = callers->second;
                                } else if (caller_context.back().callee_key == function_key(graph.function)) {
                                    matching_callers.push_back(caller_context.back().call_site);
                                    caller_context.pop_back();
                                } else {
                                    result.incomplete = true;
                                    result.incomplete_reason = "call_context_mismatch";
                                }
                                for (const auto& site : matching_callers) {
                                    const auto located = locate_call_locked(site);
                                    if (!located.boundary || !located.graph) {
                                        result.incomplete = true;
                                        continue;
                                    }
                                    const auto [targets, residual, version] =
                                        target_keys_locked(site, *located.boundary, &policy);
                                    static_cast<void>(version);
                                    if (residual) {
                                        result.incomplete = true;
                                        if (result.incomplete_reason.empty())
                                            result.incomplete_reason = "residual_return_target";
                                    }
                                    if (std::ranges::find(targets, function_key(graph.function)) == targets.end())
                                        continue;
                                    const auto returned = std::ranges::find_if(
                                        located.graph->values, [&](const GlobalDfgValue& candidate) {
                                            return candidate.kind == GlobalDfgValueKind::call_effect &&
                                                   candidate.call_site == site &&
                                                   candidate.storage == value->storage;
                                        });
                                    if (returned != located.graph->values.end()) {
                                        auto return_guard = current.guard;
                                        const auto call_guard =
                                            located.graph->operation_guards.find(located.boundary->operation);
                                        if (call_guard == located.graph->operation_guards.end() ||
                                            !call_guard->second.complete ||
                                            call_guard->second.expression.starts_with("unknown")) {
                                            return_guard = "unknown(return_context_guard)";
                                            result.incomplete = true;
                                            if (result.incomplete_reason.empty())
                                                result.incomplete_reason = "incomplete_return_context_guard";
                                        } else {
                                            return_guard = combine_guard(return_guard,
                                                                         call_guard->second.expression);
                                        }
                                        enqueue(SliceState{located.graph->function, returned->id, false, false,
                                                           {}, current.call_depth + 1U, caller_context,
                                                           std::move(return_guard)},
                                                GlobalDfgEdgeKind::call_effect, GlobalDfgProofState::may);
                                        continue;
                                    }

                                    // No local read means the builder correctly omitted B's opaque call-effect
                                    // value. Prove that B's exit still carries this exact child result, then relay
                                    // it through B's CALL operation to any callers that do observe the result.
                                    struct PendingReturnRelay final {
                                        /// Transit-only function whose returned storage is the original source value.
                                        FunctionKey function;
                                        /// Call operations from the source value toward this function's exit.
                                        std::vector<GlobalDfgNodeRef> relays;
                                        /// Guard accumulated across the child return and this transit function.
                                        std::string guard;
                                        /// Remaining outer call frames after the source function's caller was matched.
                                        SliceCallContext call_context;
                                        /// Interprocedural depth already spent before this relay is expanded.
                                        std::size_t depth{};
                                    };
                                    std::vector<PendingReturnRelay> relay_pending;
                                    const GlobalDfgNodeRef source{
                                        graph.function, graph.graph_version, current.node, false};
                                    const GlobalDfgLocation returned_location{*value->storage, false, {}};
                                    std::set<std::string> active_return_calls;
                                    const auto relay_exit = resolve_function_exit_locked(
                                        *located.graph, returned_location, policy, active_return_calls,
                                        current.call_depth + 1U);
                                    if (relay_exit.visited_states >
                                        policy.maximum_visited_states -
                                            std::min(result.visited_states, policy.maximum_visited_states)) {
                                        result.visited_states = policy.maximum_visited_states;
                                        result.incomplete = true;
                                        result.incomplete_reason = "visited_state_budget";
                                    } else {
                                        result.visited_states += relay_exit.visited_states;
                                    }
                                    if (relay_exit.has_unresolved_remainder) {
                                        result.incomplete = true;
                                        if (result.incomplete_reason.empty())
                                            result.incomplete_reason = relay_exit.incomplete_reason.empty()
                                                                           ? "incomplete_transit_return_exit"
                                                                           : relay_exit.incomplete_reason;
                                    }
                                    for (const auto& alternative : relay_exit.alternatives) {
                                        if (!alternative.value.function || !alternative.value.graph_version ||
                                            !alternative.value.value_id ||
                                            function_key(*alternative.value.function) !=
                                                function_key(source.function) ||
                                            *alternative.value.graph_version != source.graph_version ||
                                            *alternative.value.value_id != source.id)
                                            continue;
                                        auto relays = call_boundary_relays(alternative.provenance);
                                        const GlobalDfgNodeRef child_call_operation{
                                            located.graph->function, located.graph->graph_version,
                                            located.boundary->operation, true};
                                        if (std::ranges::find(relays, child_call_operation) == relays.end())
                                            relays.push_back(child_call_operation);
                                        if (relays.empty()) {
                                            result.incomplete = true;
                                            if (result.incomplete_reason.empty())
                                                result.incomplete_reason = "missing_transitive_return_provenance";
                                            continue;
                                        }
                                        relay_pending.push_back(PendingReturnRelay{
                                            located.graph->function, std::move(relays),
                                            combine_guard(current.guard, alternative.guard),
                                            caller_context,
                                            current.call_depth + 1U});
                                    }
                                    if (relay_pending.empty()) {
                                        // A completed exit query with no matching source proves that this value is
                                        // not returned through the caller. Absence of a return relay is a valid
                                        // stopping point; only an unresolved exit state above makes it partial.
                                        continue;
                                    }

                                    std::set<std::string> expanded_return_relays;
                                    while (!relay_pending.empty()) {
                                        if (result.visited_states >= policy.maximum_visited_states) {
                                            result.incomplete = true;
                                            result.incomplete_reason = "visited_state_budget";
                                            break;
                                        }
                                        auto relay = std::move(relay_pending.back());
                                        relay_pending.pop_back();
                                        std::string relay_key = function_key(relay.function) + "/" + relay.guard;
                                        for (const auto& reference : relay.relays)
                                            relay_key += "/" + function_key(reference.function) + ":" +
                                                         std::to_string(reference.id);
                                        relay_key += "/ctx:" + std::to_string(relay.call_context.id());
                                        if (!expanded_return_relays.insert(relay_key).second)
                                            continue;
                                        ++result.visited_states;
                                        if (relay.depth >= policy.maximum_call_depth) {
                                            result.incomplete = true;
                                            if (result.incomplete_reason.empty())
                                                result.incomplete_reason = "call_depth_budget";
                                            continue;
                                        }
                                        const auto outer_callers = incoming_calls_.find(function_key(relay.function));
                                        if (outer_callers == incoming_calls_.end())
                                            continue;
                                        auto caller_context = relay.call_context;
                                        std::vector<std::string> matching_outer_sites;
                                        if (caller_context.empty()) {
                                            matching_outer_sites = outer_callers->second;
                                        } else if (caller_context.back().callee_key ==
                                                   function_key(relay.function)) {
                                            matching_outer_sites.push_back(caller_context.back().call_site);
                                            caller_context.pop_back();
                                        } else {
                                            result.incomplete = true;
                                            if (result.incomplete_reason.empty())
                                                result.incomplete_reason = "call_context_mismatch";
                                            continue;
                                        }
                                        for (const auto& outer_site : matching_outer_sites) {
                                            const auto outer_call = locate_call_locked(outer_site);
                                            if (!outer_call.graph || !outer_call.boundary) {
                                                result.incomplete = true;
                                                continue;
                                            }
                                            const auto [outer_targets, outer_residual, outer_revision] =
                                                target_keys_locked(outer_site, *outer_call.boundary, &policy);
                                            static_cast<void>(outer_revision);
                                            if (std::ranges::find(outer_targets, function_key(relay.function)) ==
                                                outer_targets.end())
                                                continue;
                                            if (outer_residual) {
                                                result.incomplete = true;
                                                if (result.incomplete_reason.empty())
                                                    result.incomplete_reason = "residual_return_target";
                                            }
                                            auto outer_guard = combine_guard(
                                                relay.guard, "target(" + function_key(relay.function) + ")");
                                            const auto outer_operation_guard =
                                                outer_call.graph->operation_guards.find(outer_call.boundary->operation);
                                            if (outer_operation_guard == outer_call.graph->operation_guards.end() ||
                                                !outer_operation_guard->second.complete ||
                                                outer_operation_guard->second.expression.starts_with("unknown")) {
                                                outer_guard = "unknown(return_context_guard)";
                                                result.incomplete = true;
                                                if (result.incomplete_reason.empty())
                                                    result.incomplete_reason = "incomplete_return_context_guard";
                                            } else {
                                                outer_guard = combine_guard(
                                                    outer_guard, outer_operation_guard->second.expression);
                                            }
                                            const auto outer_effect = std::ranges::find_if(
                                                outer_call.graph->values, [&](const GlobalDfgValue& candidate) {
                                                    return candidate.kind == GlobalDfgValueKind::call_effect &&
                                                           candidate.call_site == outer_site &&
                                                           candidate.storage == value->storage;
                                                });
                                            auto outer_relays = relay.relays;
                                            outer_relays.push_back(GlobalDfgNodeRef{
                                                outer_call.graph->function, outer_call.graph->graph_version,
                                                outer_call.boundary->operation, true});
                                            if (outer_effect != outer_call.graph->values.end()) {
                                                append_return_route(
                                                    source, outer_relays,
                                                    GlobalDfgNodeRef{outer_call.graph->function,
                                                                     outer_call.graph->graph_version,
                                                                     outer_effect->id, false},
                                                    outer_guard, GlobalDfgProofState::may);
                                                pending.push_back(SliceState{
                                                    outer_call.graph->function, outer_effect->id, false, false, {},
                                                    relay.depth + 1U, caller_context, outer_guard});
                                                continue;
                                            }

                                            // A second transit-only caller is followed only when its complete
                                            // exit-state query confirms the same originating SSA value.
                                            std::set<std::string> outer_active_calls;
                                            const auto outer_exit = resolve_function_exit_locked(
                                                *outer_call.graph, returned_location, policy, outer_active_calls,
                                                relay.depth + 1U);
                                            if (outer_exit.visited_states >
                                                policy.maximum_visited_states -
                                                    std::min(result.visited_states,
                                                             policy.maximum_visited_states)) {
                                                result.visited_states = policy.maximum_visited_states;
                                                result.incomplete = true;
                                                result.incomplete_reason = "visited_state_budget";
                                            } else {
                                                result.visited_states += outer_exit.visited_states;
                                            }
                                            if (outer_exit.has_unresolved_remainder) {
                                                result.incomplete = true;
                                                if (result.incomplete_reason.empty())
                                                    result.incomplete_reason = outer_exit.incomplete_reason.empty()
                                                                                   ? "incomplete_transit_return_exit"
                                                                                   : outer_exit.incomplete_reason;
                                            }
                                            for (const auto& alternative : outer_exit.alternatives) {
                                                const bool carries_source = alternative.value.function &&
                                                                            alternative.value.graph_version &&
                                                                            alternative.value.value_id &&
                                                                            function_key(*alternative.value.function) ==
                                                                                function_key(source.function) &&
                                                                            *alternative.value.graph_version ==
                                                                                source.graph_version &&
                                                                            *alternative.value.value_id == source.id;
                                                if (!carries_source)
                                                    continue;
                                                relay_pending.push_back(PendingReturnRelay{
                                                    outer_call.graph->function, outer_relays,
                                                    combine_guard(outer_guard, alternative.guard),
                                                    caller_context,
                                                    relay.depth + 1U});
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                } else if (value->kind == GlobalDfgValueKind::local_entry && value->storage) {
                    // This virtual state performs caller lookup; it does not add a second semantic node edge.
                    pending.push_back(SliceState{graph.function, 0U, true, false, value->storage, current.call_depth,
                                                 current.call_context, current.guard});
                } else if (value->kind == GlobalDfgValueKind::phi ||
                           value->kind == GlobalDfgValueKind::register_composition) {
                    for (std::size_t ordinal = 0; ordinal < value->inputs.size(); ++ordinal) {
                        auto input_guard = current.guard;
                        if (value->kind == GlobalDfgValueKind::phi &&
                            ordinal < value->phi_incoming_edges.size()) {
                            input_guard = guard_through_edge(graph, current, value->phi_incoming_edges[ordinal]);
                            if (input_guard.starts_with("unknown"))
                                result.incomplete = true;
                        }
                        enqueue(SliceState{graph.function, value->inputs[ordinal], false, false, {},
                                           current.call_depth, current.call_context,
                                           std::move(input_guard)},
                                value->kind == GlobalDfgValueKind::phi ? GlobalDfgEdgeKind::phi_incoming
                                                                       : GlobalDfgEdgeKind::value_def_use,
                                value->kind == GlobalDfgValueKind::phi ? GlobalDfgProofState::may
                                                                       : GlobalDfgProofState::must);
                    }
                } else if (value->kind == GlobalDfgValueKind::operation_output && value->defining_operation) {
                    enqueue(SliceState{graph.function, *value->defining_operation, false, true, {},
                                       current.call_depth, current.call_context, current.guard},
                            GlobalDfgEdgeKind::value_def_use, GlobalDfgProofState::must);
                } else if (value->kind == GlobalDfgValueKind::call_effect && value->storage && value->call_site) {
                    const auto call = locate_call_locked(*value->call_site);
                    if (forward) {
                        // Local value uses were already queued above. A call result flows from the callee to this
                        // caller-side effect, so following it forward back into the callee would reverse causality.
                        if (!call.boundary || !call.graph) {
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "missing_call_owner";
                            continue;
                        }
                        const auto [forward_targets, forward_residual, forward_version] =
                            target_keys_locked(*value->call_site, *call.boundary, &policy);
                        static_cast<void>(forward_version);
                        bool every_target_rejects_result = !forward_targets.empty() && !forward_residual;
                        for (const auto& target_key : forward_targets) {
                            const auto target = functions_.find(target_key);
                            if (target == functions_.end() || !target->second->calling_convention_profile) {
                                every_target_rejects_result = false;
                                break;
                            }
                            const auto [is_return_register, is_preserved_register] = convention_register_effect(
                                *target->second->calling_convention_profile, *value->storage);
                            if (is_return_register || is_preserved_register) {
                                every_target_rejects_result = false;
                                break;
                            }
                        }
                        if (every_target_rejects_result) {
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "storage_is_not_a_return_register";
                        }
                        // A forward slice ends at local consumers; backward slices own callee-result lookup.
                        continue;
                    }
                    const auto [targets, residual, version] =
                        call.boundary ? target_keys_locked(*value->call_site, *call.boundary, &policy)
                                      : std::tuple<std::vector<std::string>, bool, std::uint64_t>{{}, true, 0U};
                    static_cast<void>(version);
                    if (targets.empty() || residual) {
                        result.incomplete = true;
                        if (result.incomplete_reason.empty())
                            result.incomplete_reason = residual ? "residual_call_target" : "missing_call_target";
                        if (call.boundary && call.graph && residual) {
                            // A residual target is omitted at this exact call boundary; pin the frontier here so
                            // report consumers do not mistake an unrelated last-discovered leaf for the stop point.
                            GlobalDfgTraversalFrontier frontier{
                                GlobalDfgNodeRef{call.graph->function, call.graph->graph_version,
                                                call.boundary->operation, true},
                                {}, "residual_call_target", current.guard, {}, GlobalDfgProofState::unknown};
                            assign_public_call_context(frontier, current.call_context);
                            append_frontier(result.frontiers, result.frontiers_truncated, std::move(frontier));
                        }
                    }
                    if (current.call_depth >= policy.maximum_call_depth) {
                        result.incomplete = true;
                        result.incomplete_reason = "call_depth_budget";
                        continue;
                    }
                    if (!call.boundary || !call.graph) {
                        result.incomplete = true;
                        continue;
                    }
                    for (const auto& target_key : targets) {
                        const auto target = functions_.find(target_key);
                        if (target == functions_.end()) {
                            result.incomplete = true;
                            continue;
                        }
                        if (target->second->calling_convention_profile &&
                            value->storage->space.name() == "register") {
                            const auto [is_return_register, is_preserved_register] = convention_register_effect(
                                *target->second->calling_convention_profile, *value->storage);
                            if (!is_return_register && !is_preserved_register) {
                                // Do not turn a same-named volatile callee write into a caller result without an ABI slot.
                                result.incomplete = true;
                                if (result.incomplete_reason.empty())
                                    result.incomplete_reason = "storage_is_not_a_return_register";
                                continue;
                            }
                            if (!is_return_register && is_preserved_register) {
                                // Nonvolatile state comes from the caller's pre-call value, not a malformed callee write.
                                const auto remaining_states = policy.maximum_visited_states -
                                    std::min(result.visited_states, policy.maximum_visited_states);
                                if (remaining_states == 0U) {
                                    result.incomplete = true;
                                    result.incomplete_reason = "visited_state_budget";
                                    continue;
                                }
                                auto caller_policy = policy;
                                caller_policy.maximum_visited_states = remaining_states;
                                std::set<std::string> active_calls;
                                const auto caller_state = resolve_local_locked(
                                    *call.graph,
                                    GlobalDfgProgramPoint{call.boundary->operation,
                                                          GlobalDfgPointPosition::before,
                                                          call.graph->graph_version},
                                    GlobalDfgLocation{*value->storage, false, {}}, caller_policy,
                                    active_calls, current.call_depth);
                                if (!caller_state) {
                                    result.incomplete = true;
                                    if (result.incomplete_reason.empty())
                                        result.incomplete_reason = "preserved_input_lookup_failed";
                                    continue;
                                }
                                result.visited_states +=
                                    std::min(caller_state->visited_states, remaining_states);
                                for (const auto& alternative : caller_state->alternatives) {
                                    if (!alternative.value.function || !alternative.value.value_id ||
                                        alternative.value.kind == GlobalDfgValueKind::unknown) {
                                        result.incomplete = true;
                                        if (result.incomplete_reason.empty())
                                            result.incomplete_reason = "preserved_input_lookup_incomplete";
                                        continue;
                                    }
                                    auto return_guard = combine_guard(current.guard,
                                                                      "target(" + target_key + ")");
                                    return_guard = combine_guard(return_guard, alternative.guard);
                                    enqueue(SliceState{*alternative.value.function,
                                                       *alternative.value.value_id, false, false, {},
                                                       current.call_depth, current.call_context,
                                                       std::move(return_guard)},
                                            GlobalDfgEdgeKind::call_effect, alternative.certainty);
                                }
                                result.incomplete = result.incomplete || caller_state->has_unresolved_remainder;
                                if (result.incomplete_reason.empty() &&
                                    !caller_state->incomplete_reason.empty())
                                    result.incomplete_reason = caller_state->incomplete_reason;
                                continue;
                            }
                        }
                        const auto reachable_blocks = reachable_block_ids(*target->second);
                        bool found_exit = false;
                        for (const auto& block : target->second->blocks) {
                            const auto tail_boundary = std::ranges::find_if(
                                target->second->call_boundaries, [&](const GlobalDfgCallBoundary& boundary) {
                                    return boundary.block == block.id && boundary.kind == GlobalDfgCallKind::tail;
                                });
                            if (!reachable_blocks.contains(block.id) ||
                                (!block.successors.empty() && tail_boundary == target->second->call_boundaries.end()))
                                continue;
                            found_exit = true;
                            if (block.operations.empty()) {
                                result.incomplete = true;
                                continue;
                            }
                            const auto last_operation = block.operations.back();
                            std::set<std::string> active_calls;
                            std::optional<GlobalDfgResolutionResult> exit_state;
                            if (tail_boundary != target->second->call_boundaries.end()) {
                                // A tail branch is a function exit even though its CFG edge has an external
                                // destination. Resolve its target's return register under the same caller frame;
                                // treating this block as an ordinary non-exit would silently drop the return path.
                                const auto tail_call = locate_call_locked(tail_boundary->id);
                                active_calls.insert(*value->call_site);
                                exit_state = resolve_call_output_locked(
                                    tail_call, GlobalDfgLocation{*value->storage, false, {}}, policy, active_calls,
                                    current.call_depth + 1U);
                                const auto remaining_states = policy.maximum_visited_states -
                                    std::min(result.visited_states, policy.maximum_visited_states);
                                if (exit_state->visited_states > remaining_states) {
                                    result.visited_states = policy.maximum_visited_states;
                                    result.incomplete = true;
                                    if (result.incomplete_reason.empty())
                                        result.incomplete_reason = "visited_state_budget";
                                    continue;
                                }
                                result.visited_states += exit_state->visited_states;
                            } else {
                                auto local_exit = resolve_local_locked(
                                    *target->second,
                                    GlobalDfgProgramPoint{last_operation, GlobalDfgPointPosition::after},
                                    GlobalDfgLocation{*value->storage, false, {}}, policy, active_calls,
                                    current.call_depth + 1U);
                                if (!local_exit) {
                                    result.incomplete = true;
                                    continue;
                                }
                                exit_state = std::move(*local_exit);
                            }
                            const auto context = enter_call(current.call_context, *value->call_site, target_key);
                            if (exit_state->has_unresolved_remainder) {
                                result.incomplete = true;
                                if (result.incomplete_reason.empty())
                                    result.incomplete_reason = exit_state->incomplete_reason.empty()
                                                                  ? "incomplete_function_exit"
                                                                  : exit_state->incomplete_reason;
                                // Exit resolution may summarize nested CALL/RETURN relays instead of scheduling
                                // their call-effect values. Recover residual target stops from the successful
                                // alternatives' provenance so the traversal still names the omitted call site.
                                for (const auto& alternative : exit_state->alternatives) {
                                    for (const auto& relay_reference : call_boundary_relays(alternative.provenance)) {
                                        const auto relay_owner = functions_.find(
                                            function_key(relay_reference.function));
                                        if (relay_owner == functions_.end())
                                            continue;
                                        const auto relay_boundary = std::ranges::find(
                                            relay_owner->second->call_boundaries, relay_reference.id,
                                            &GlobalDfgCallBoundary::operation);
                                        if (relay_boundary == relay_owner->second->call_boundaries.end())
                                            continue;
                                        const auto [relay_targets, relay_residual, relay_revision] =
                                            target_keys_locked(relay_boundary->id, *relay_boundary, &policy);
                                        static_cast<void>(relay_targets);
                                        static_cast<void>(relay_revision);
                                        if (!relay_residual)
                                            continue;
                                        auto frontier_guard = combine_guard(
                                            current.guard, "target(" + target_key + ")");
                                        const auto relay_operation_guard =
                                            relay_owner->second->operation_guards.find(relay_boundary->operation);
                                        if (relay_operation_guard == relay_owner->second->operation_guards.end() ||
                                            !relay_operation_guard->second.complete ||
                                            relay_operation_guard->second.expression.starts_with("unknown")) {
                                            frontier_guard = "unknown(residual_call_guard)";
                                        } else {
                                            frontier_guard = combine_guard(
                                                frontier_guard, relay_operation_guard->second.expression);
                                        }
                                        GlobalDfgTraversalFrontier frontier{
                                            relay_reference, {}, "residual_call_target", std::move(frontier_guard), {},
                                            GlobalDfgProofState::unknown};
                                        assign_public_call_context(frontier, context);
                                        append_frontier(result.frontiers, result.frontiers_truncated,
                                                        std::move(frontier));
                                    }
                                }
                            }
                            for (const auto& alternative : exit_state->alternatives) {
                                result.alternatives.push_back(alternative);
                                // Preserve both the caller's selected callee and any nested target guards returned
                                // while resolving that callee's exit state.
                                auto return_guard = combine_guard(current.guard, "target(" + target_key + ")");
                                return_guard = combine_guard(return_guard, alternative.guard);
                                if (alternative.value.function &&
                                    function_key(*alternative.value.function) == target_key &&
                                    alternative.value.value_id) {
                                    enqueue(SliceState{target->second->function,
                                                       *alternative.value.value_id, false, false, {},
                                                       current.call_depth + 1U, context, return_guard},
                                            GlobalDfgEdgeKind::call_effect, alternative.certainty);
                                } else if (alternative.value.function &&
                                           alternative.value.kind == GlobalDfgValueKind::local_entry) {
                                    // A transit-only exit still returns its entry state; keep the call frame so the
                                    // next implicit-entry expansion unwinds only this exact caller site. If the
                                    // target has no persistent entry SSA node, anchor its virtual state at this CALL
                                    // so the returned value remains connected to the caller-visible traversal.
                                    SliceState transit_entry{target->second->function, 0U, true, false,
                                                             value->storage, current.call_depth + 1U, context,
                                                             return_guard};
                                    transit_entry.linkage_anchor = GlobalDfgNodeRef{
                                        graph.function, graph.graph_version, call.boundary->operation, true};
                                    enqueue(std::move(transit_entry),
                                            GlobalDfgEdgeKind::call_effect, alternative.certainty);
                                } else if (alternative.value.function && alternative.value.graph_version &&
                                           alternative.value.value_id &&
                                           alternative.value.kind != GlobalDfgValueKind::unknown) {
                                    auto relays = call_boundary_relays(alternative.provenance);
                                    const auto call_operation = std::ranges::find(
                                        graph.operations, value->defining_operation.value_or(0U),
                                        &GlobalDfgOperation::id);
                                    if (value->defining_operation && call_operation != graph.operations.end() &&
                                        std::ranges::any_of(graph.call_boundaries, [&](const auto& boundary) {
                                            return boundary.operation == call_operation->id;
                                        }))
                                        relays.push_back(GlobalDfgNodeRef{
                                            graph.function, graph.graph_version, call_operation->id, true});
                                    if (relays.empty()) {
                                        result.incomplete = true;
                                        if (result.incomplete_reason.empty())
                                            result.incomplete_reason = "missing_transitive_return_provenance";
                                        continue;
                                    }

                                    // A callee may return a nested call's value without creating any local RAX SSA
                                    // node. Keep its CALL operation as the explicit relay instead of inventing a
                                    // COPY or attributing the source to the callee's uncertain entry register.
                                    const GlobalDfgNodeRef source{
                                        *alternative.value.function, *alternative.value.graph_version,
                                        *alternative.value.value_id, false};
                                    const GlobalDfgNodeRef dependent{
                                        graph.function, graph.graph_version, current.node, false};
                                    append_return_route(source, relays, dependent, return_guard,
                                                        alternative.certainty);

                                    auto source_context = context;
                                    auto context_state = current;
                                    context_state.call_context = source_context;
                                    // The current call frame already covers the outermost call effect; only nested
                                    // relay calls need to be appended before the source value is expanded.
                                    for (std::size_t relay_index = relays.size(); relay_index > 0U; --relay_index) {
                                        const auto& relay = relays[relay_index - 1U];
                                        const auto relay_owner = functions_.find(function_key(relay.function));
                                        if (relay_owner == functions_.end())
                                            continue;
                                        const auto relay_call = std::ranges::find(
                                            relay_owner->second->call_boundaries, relay.id,
                                            &GlobalDfgCallBoundary::operation);
                                        if (relay_call == relay_owner->second->call_boundaries.end() ||
                                            relay_call->id == *value->call_site)
                                            continue;
                                        const auto callee_key = relay_index > 1U
                                                                    ? function_key(relays[relay_index - 2U].function)
                                                                    : function_key(*alternative.value.function);
                                        context_state.call_context = source_context;
                                        source_context = enter_call(context_state.call_context, relay_call->id, callee_key);
                                        context_state.call_context = source_context;
                                    }
                                    pending.push_back(SliceState{
                                        *alternative.value.function, *alternative.value.value_id, false, false, {},
                                        current.call_depth + relays.size(), std::move(source_context), return_guard});
                                } else {
                                    result.incomplete = true;
                                }
                            }
                            result.incomplete = result.incomplete || exit_state->has_unresolved_remainder;
                        }
                        result.incomplete = result.incomplete || !found_exit;
                    }
                }
            }
            if (current.is_operation && forward) {
                const auto operation = find_operation(graph, current.node);
                if (operation != graph.operations.end()) {
                    const auto call = std::ranges::find(graph.call_boundaries, operation->id,
                                                        &GlobalDfgCallBoundary::operation);
                    if (call != graph.call_boundaries.end()) {
                        const auto [targets, residual, version] = target_keys_locked(call->id, *call, &policy);
                        static_cast<void>(version);
                        if (targets.empty() || residual)
                            result.incomplete = true;
                        auto call_guard = current.guard;
                        const auto guard = graph.operation_guards.find(call->operation);
                        if (guard == graph.operation_guards.end() || !guard->second.complete ||
                            guard->second.expression.starts_with("unknown")) {
                            call_guard = "unknown(call_context_guard)";
                            result.incomplete = true;
                        } else {
                            call_guard = combine_guard(current.guard, guard->second.expression);
                        }
                        for (const auto& target_key : targets) {
                            const auto target = functions_.find(target_key);
                            if (target == functions_.end()) {
                                result.incomplete = true;
                                continue;
                            }
                            // A relay call carries one requested entry slice; ordinary call-operation visits keep
                            // the previous behavior of following every locally consumed target input.
                            std::vector<StorageLocation> candidate_reads;
                            for (const auto& read : target->second->local_input_reads) {
                                if (std::ranges::find(candidate_reads, read.storage) == candidate_reads.end())
                                    candidate_reads.push_back(read.storage);
                            }
                            if (current.storage &&
                                std::ranges::find(candidate_reads, *current.storage) == candidate_reads.end())
                                candidate_reads.push_back(*current.storage);
                            for (const auto& read_storage : candidate_reads) {
                                const bool transit_candidate = current.storage == read_storage;
                                if (transit_candidate) {
                                    auto summary_policy = policy;
                                    summary_policy.maximum_visited_states =
                                        policy.maximum_visited_states -
                                        std::min(result.visited_states, policy.maximum_visited_states);
                                    const auto summary = summarize_input(target->second->function, read_storage,
                                                                         summary_policy);
                                    const auto remaining_states = policy.maximum_visited_states -
                                        std::min(result.visited_states, policy.maximum_visited_states);
                                    if (summary.visited_states > remaining_states) {
                                        result.visited_states = policy.maximum_visited_states;
                                        result.incomplete = true;
                                        result.incomplete_reason = "visited_state_budget";
                                        continue;
                                    }
                                    result.visited_states += summary.visited_states;
                                    if (summary.state == GlobalDfgProofState::proven_no)
                                        continue;
                                    if (summary.state == GlobalDfgProofState::unknown) {
                                        result.incomplete = true;
                                        if (result.incomplete_reason.empty())
                                            result.incomplete_reason = summary.incomplete_reason;
                                    }
                                }
                                const auto entry = std::ranges::find_if(target->second->values, [&](const auto& item) {
                                    return item.kind == GlobalDfgValueKind::local_entry &&
                                           item.storage == read_storage;
                                });
                                if (entry != target->second->values.end())
                                    enqueue(SliceState{target->second->function, entry->id, false, false, {},
                                                       current.call_depth + 1U,
                                                       enter_call(current.call_context, call->id, target_key),
                                                       call_guard},
                                            GlobalDfgEdgeKind::call_argument_binding,
                                            GlobalDfgProofState::may);
                                else if (transit_candidate) {
                                    SliceState transit_entry{target->second->function, 0U, true, false,
                                                             read_storage, current.call_depth + 1U,
                                                             enter_call(current.call_context, call->id, target_key),
                                                             call_guard};
                                    transit_entry.linkage_anchor = GlobalDfgNodeRef{
                                        graph.function, graph.graph_version, operation->id, true};
                                    enqueue(std::move(transit_entry),
                                            GlobalDfgEdgeKind::call_argument_binding,
                                            GlobalDfgProofState::may);
                                }
                                else
                                    result.incomplete = true;
                            }
                        }
                    }
                }
            }
        }
        saved.last_page_work_items = page_work_items;
        // Keep the public slice contract actionable even when a local fallback only knows that a dependency edge
        // was omitted; callers must never receive an incomplete result with a blank explanation.
        if (result.incomplete && result.incomplete_reason.empty())
            result.incomplete_reason = "unmodeled_dependency_relation";
        if (result.incomplete && !saved.paused_for_page) {
            const bool budget_frontier = result.incomplete_reason.find("budget") != std::string::npos;
            if (budget_frontier) {
                // The remaining worklist is the exact omitted scope at a state/depth budget, including its path
                // condition and call chain; retain a bounded sample rather than implying the first reason is global.
                for (const auto& state : pending) {
                    if (result.frontiers.size() >= global_dfg_max_frontiers_per_result) {
                        result.frontiers_truncated = true;
                        break;
                    }
                    GlobalDfgTraversalFrontier frontier{
                        slice_node_ref(state), {}, result.incomplete_reason, state.guard, {},
                        GlobalDfgProofState::unknown};
                    assign_public_call_context(frontier, state.call_context);
                    append_frontier(result.frontiers, result.frontiers_truncated, std::move(frontier));
                }
            }
            // Without a recorded stop state, retain only a result-level frontier. The last emitted node is merely
            // an ordering artifact of traversal and is not evidence that the query stopped at that value.
            if (result.frontiers.empty())
                append_frontier(result.frontiers, result.frontiers_truncated,
                                GlobalDfgTraversalFrontier{{}, {}, result.incomplete_reason, "unknown", {},
                                                          GlobalDfgProofState::unknown});
        }
        std::ranges::stable_sort(result.frontiers, traversal_frontier_less);
        std::ranges::sort(result.nodes, [](const auto& left, const auto& right) {
            if (function_key(left.function) != function_key(right.function))
                return function_key(left.function) < function_key(right.function);
            if (left.is_operation != right.is_operation)
                return left.is_operation < right.is_operation;
            return left.id < right.id;
        });
        result.nodes.erase(std::unique(result.nodes.begin(), result.nodes.end(), [](const auto& left, const auto& right) {
                               return function_key(left.function) == function_key(right.function) &&
                                      left.graph_version == right.graph_version && left.id == right.id &&
                                      left.is_operation == right.is_operation;
                           }),
                           result.nodes.end());
        const auto node_less = [](const GlobalDfgNodeRef& left, const GlobalDfgNodeRef& right) {
            if (function_key(left.function) != function_key(right.function))
                return function_key(left.function) < function_key(right.function);
            if (left.graph_version != right.graph_version)
                return left.graph_version < right.graph_version;
            if (left.is_operation != right.is_operation)
                return left.is_operation < right.is_operation;
            return left.id < right.id;
        };
        std::ranges::sort(result.edges, [&](const GlobalDfgSliceEdge& left, const GlobalDfgSliceEdge& right) {
            if (node_less(left.dependency, right.dependency))
                return true;
            if (node_less(right.dependency, left.dependency))
                return false;
            if (node_less(left.dependent, right.dependent))
                return true;
            if (node_less(right.dependent, left.dependent))
                return false;
            if (left.kind != right.kind)
                return left.kind < right.kind;
            if (left.guard != right.guard)
                return left.guard < right.guard;
            if (left.certainty != right.certainty)
                return left.certainty < right.certainty;
            if (left.call_chain != right.call_chain)
                return left.call_chain < right.call_chain;
            if (left.call_context_id != right.call_context_id)
                return left.call_context_id < right.call_context_id;
            return left.call_chain_truncated < right.call_chain_truncated;
        });
        result.edges.erase(std::unique(result.edges.begin(), result.edges.end(), [](const auto& left, const auto& right) {
                               return function_key(left.dependency.function) ==
                                          function_key(right.dependency.function) &&
                                      left.dependency.graph_version == right.dependency.graph_version &&
                                      left.dependency.id == right.dependency.id &&
                                      left.dependency.is_operation == right.dependency.is_operation &&
                                      function_key(left.dependent.function) == function_key(right.dependent.function) &&
                                      left.dependent.graph_version == right.dependent.graph_version &&
                                      left.dependent.id == right.dependent.id &&
                                      left.dependent.is_operation == right.dependent.is_operation &&
                                      left.kind == right.kind && left.guard == right.guard &&
                                      left.certainty == right.certainty && left.call_chain == right.call_chain &&
                                      left.call_context_id == right.call_context_id &&
                                      left.call_chain_truncated == right.call_chain_truncated;
                           }),
                           result.edges.end());
        apply_unknown_remainder_policy(result, policy);
        return result;
    }

    /// Serializes multi-step publication and replacement operations before they acquire the graph-state lock.
    /// This keeps staged persistence reloads and ordinary mutations from publishing over one another.
    mutable std::mutex publication_mutex_;
    /// Immutable service defaults except during an atomic portable-snapshot replacement under mutex_.
    GlobalDfgServiceOptions options_;
    /// Shared permit state allows live graph leases to release safely after service teardown.
    std::shared_ptr<GraphLeaseBudget> graph_lease_budget_;
    /// Immutable capacity for completed contextual value-flow sessions retained for page continuation.
    std::size_t maximum_value_flow_cursor_sessions_{};
    /// Immutable byte estimate limit for all retained value-flow cursor results.
    std::size_t maximum_value_flow_cursor_bytes_{};
    /// Immutable capacity for direction-specific slice worklists retained between client page requests.
    std::size_t maximum_slice_cursor_sessions_{};
    /// Immutable approximate byte budget for all resumable slice checkpoints.
    std::size_t maximum_slice_cursor_bytes_{};
    /// Process-local nonce that prevents cursor IDs from crossing service-instance boundaries.
    std::uint64_t cursor_service_identity_{};
    /// Serializes cursor-page session lookup, bounded eviction, and continuation offsets.
    mutable std::mutex value_flow_cursor_mutex_;
    /// Completed range-flow results keyed by opaque session identity; entries hold no local graph handles.
    mutable std::map<std::uint64_t, ValueFlowCursorSession> value_flow_cursor_sessions_;
    /// Approximate aggregate memory charge for retained value-flow page sessions.
    mutable std::size_t value_flow_cursor_bytes_{};
    /// Monotonic identity assigned to the next retained page session under the cursor mutex.
    mutable std::uint64_t next_value_flow_cursor_session_{1U};
    /// LRU clock advanced only when a new result is stored or a page continuation is consumed.
    mutable std::uint64_t value_flow_cursor_lru_sequence_{};
    /// Serializes resumable slice lookup, LRU eviction, byte accounting, and page sequence changes.
    mutable std::mutex slice_cursor_mutex_;
    /// Active worklist checkpoints keyed by service-local identities; graph bodies are looked up per page.
    mutable std::map<std::uint64_t, SliceCursorSession> slice_cursor_sessions_;
    /// Approximate aggregate byte charge for retained slice worklists and result-local route tables.
    mutable std::size_t slice_cursor_bytes_{};
    /// Monotonic identity assigned to the next retained slice worklist under its cursor mutex.
    mutable std::uint64_t next_slice_cursor_session_{1U};
    /// LRU clock advanced only when a slice session is created or a continuation page is consumed.
    mutable std::uint64_t slice_cursor_lru_sequence_{};
    /// Lock protecting graph publication, target snapshots, and all cross-function indexes.
    mutable std::shared_mutex mutex_;
    /// Immutable function graphs indexed by canonical function identity.
    std::map<std::string, std::shared_ptr<const GlobalDfgLocalGraph>> functions_;
    /// Original inputs retained so snapshots can rebuild graphs without serializing derived IDs or pointers.
    std::map<std::string, GlobalDfgFunctionInput> source_inputs_;
    /// Alias-safe no-return counts keyed by address, so one graph update does not rescan the program catalog.
    std::unordered_map<std::string, FunctionEntryReturnabilitySummary> no_return_entry_summaries_;
    /// Exact entry keys whose installed aliases all promise no normal return.
    std::unordered_set<std::string> known_no_return_entry_keys_;
    /// Call-specific candidate sets whose revisions are independent from local graph IDs.
    std::unordered_map<std::string, CallTargetSet> target_sets_;
    /// Complete replaceable snapshots published by semantic analyses without overwriting external target facts.
    std::unordered_map<std::string, AnalysisCallTargetSource> analysis_target_sources_;
    /// Reverse index for producer rows, keeping normal call-target queries proportional to one site's producers.
    std::unordered_map<std::string, std::map<std::string, AnalysisCallTargetRow, std::less<>>>
        analysis_target_sets_by_site_;
    /// Function identities grouped by exact entry address for direct-target resolution.
    std::unordered_map<std::string, std::vector<std::string>> functions_by_entry_;
    /// Caller identities grouped by direct target address, including unresolved targets used by no-return updates.
    std::unordered_map<std::string, std::vector<std::string>> direct_callers_by_entry_;
    /// Call-site identities mapped to their owning function graph key.
    std::unordered_map<std::string, std::string> call_site_owners_;
    /// Callee function keys mapped to only their indexed incoming call-site IDs.
    std::unordered_map<std::string, std::vector<std::string>> incoming_calls_;
    /// Current target keys per call site, used to apply one-row reverse-index deltas.
    std::unordered_map<std::string, std::vector<std::string>> incoming_targets_by_site_;
    /// Absolute constant-address memory accesses, grouped by P-code memory space and interval-sorted for range lookup.
    std::unordered_map<std::string, std::vector<GlobalMemoryAccessIndexEntry>> global_memory_accesses_by_space_;
    /// Exact image mappings indexed by address space and sorted start address for bounded range reads.
    std::map<std::string, std::vector<GlobalDfgMachineDataRegion>, std::less<>> machine_data_regions_by_space_;
    /// Loader relocation expressions indexed in the same address-space order as their mapped image locations.
    std::map<std::string, std::vector<GlobalDfgMachineDataRelocation>, std::less<>>
        machine_data_relocations_by_space_;
    /// Digest-only complete inventory rebuilt atomically whenever mapped machine data is replaced or restored.
    GlobalDfgMachineDataManifest machine_data_manifest_{make_machine_data_manifest({}, {})};
    /// Serializes replacement of call-graph SCC labels while read queries keep their immutable snapshot handle.
    mutable std::mutex function_call_components_mutex_;
    /// Latest structural call-graph components, keyed by stable graph-body pointers and pinned target view.
    mutable std::shared_ptr<const FunctionCallComponentSnapshot> function_call_components_cache_;
    /// Serializes a fixed-size point-resolution cache independently of immutable graph reads.
    mutable std::mutex resolution_cache_mutex_;
    /// Completed point resolutions keyed by graph, target snapshot, query arguments, and policy.
    mutable std::unordered_map<std::string, GlobalDfgResolutionResult> resolution_cache_;
    /// FIFO eviction order bounds cached result memory under varied client queries.
    mutable std::deque<std::string> resolution_cache_order_;
    /// Serializes access to completed register-slice preservation summaries.
    mutable std::mutex target_preservation_cache_mutex_;
    /// Bounded preservation facts keyed by exact register slice and reachable graph/target revisions.
    mutable std::unordered_map<std::string, bool> target_preservation_cache_;
    /// FIFO eviction order for preservation facts whose dependency signatures are no longer queried.
    mutable std::deque<std::string> target_preservation_cache_order_;
    /// Serializes access to complete recursive memory-space summaries.
    mutable std::mutex memory_preservation_cache_mutex_;
    /// Bounded no-write facts keyed by memory space and reachable graph/target revisions.
    mutable std::unordered_map<std::string, bool> memory_preservation_cache_;
    /// FIFO eviction order for memory summaries whose dependency signatures are no longer queried.
    mutable std::deque<std::string> memory_preservation_cache_order_;
    /// Process-local monotonically increasing graph revision allocator.
    std::atomic<std::uint64_t> next_graph_version_{1U};
    /// Monotonic target-set revision source independent from graph revisions.
    std::uint64_t next_target_revision_{};
    /// Monotonic coherent target snapshot revision used in query cache keys and result contracts.
    std::uint64_t target_snapshot_version_{};
    /// Monotonic revision for machine image bytes and relocation facts, separate from local graph revisions.
    std::uint64_t machine_data_snapshot_version_{};
};

} // namespace recode::services::global_dfg::detail

namespace recode::services::global_dfg::detail {

/// Computes transparent value-flow paths while preserving the original graph as the sole operation inventory.
/// @param origin Persistent SSA value and optional selected bit intervals.
/// @param policy Shared budgets and switches for address, selector, and control dependencies.
/// @param forward True to follow consumers; false to follow value origins.
/// @return Range-labelled transitions, bounded traversal states, and any inherited slice frontier.
GlobalDfgValueFlowResult GlobalDataFlowService::value_flow_locked(GlobalDfgValueFlowOrigin origin,
                                                                  const GlobalDfgValueFlowPolicy& policy,
                                                                  bool forward,
                                                                  ValueFlowTraversalCheckpoint* checkpoint,
                                                                  std::size_t maximum_work_items) const {
    struct Mapping final {
        /// Source interval in the canonical input-to-output direction; empty for a generated constant.
        GlobalDfgBitRange source;
        /// Destination interval in the canonical input-to-output direction.
        GlobalDfgBitRange destination;
        /// Semantic transform applied to these intervals.
        GlobalDfgValueFlowSemantics semantics{GlobalDfgValueFlowSemantics::unresolved_dependency};
        /// Soundness of the interval relation, independent from path certainty.
        GlobalDfgValueFlowPrecision precision{GlobalDfgValueFlowPrecision::unresolved};
        /// Human-readable explanation retained for report edges.
        std::string detail;
        /// Constant bit repeated throughout destination when semantics is constant_fill.
        std::optional<bool> constant_bit_value;
    };
    struct KnownBits final {
        std::uint32_t width{};
        std::uint64_t zero{};
        std::uint64_t one{};
    };
    using State = ValueFlowTraversalState;
    GlobalDfgValueFlowResult local_result;
    const bool resuming = checkpoint && checkpoint->initialized;
    auto& result = checkpoint ? checkpoint->result : local_result;
    if (!resuming) {
        result = {};
        result.target_snapshot_version = target_snapshot_version_;
    }
    /// Records one bounded value-flow stop point while preserving the selected range and route context.
    /// @param node Canonical node nearest the missing or unsupported relation, when one is known.
    /// @param ranges Selected LSB-first intervals affected by the incomplete relation.
    /// @param reason Stable frontier reason shared with legacy incomplete_reason when this is the first stop.
    /// @param guard Path condition accumulated for this exact state.
    /// @param call_chain Matched invocation route accumulated for this exact state.
    /// @param certainty Confidence assigned to the route reaching the stop point.
    /// @return No value; duplicate records are removed and the result cap marks omitted frontiers.
    const auto record_frontier = [&](std::optional<GlobalDfgNodeRef> node,
                                     std::vector<GlobalDfgBitRange> ranges, std::string reason,
                                     std::string guard = "unknown",
                                     std::vector<GlobalDfgCallSiteId> call_chain = {},
                                     GlobalDfgProofState certainty = GlobalDfgProofState::unknown) {
        append_frontier(result.frontiers, result.frontiers_truncated,
                        GlobalDfgTraversalFrontier{std::move(node), std::move(ranges), std::move(reason),
                                                   std::move(guard), std::move(call_chain), certainty});
    };
    const auto root = functions_.find(function_key(origin.function));
    if (root == functions_.end()) {
        result.incomplete = true;
        result.incomplete_reason = "missing_function_graph";
        record_frontier({}, origin.ranges, result.incomplete_reason);
        return result;
    }
    if ((origin.graph_version && *origin.graph_version != root->second->graph_version) ||
        (policy.query.expected_graph_version && *policy.query.expected_graph_version != root->second->graph_version)) {
        result.incomplete = true;
        result.incomplete_reason = "stale_graph_reference";
        record_frontier(GlobalDfgNodeRef{origin.function, root->second->graph_version, origin.value, false},
                        origin.ranges, result.incomplete_reason);
        return result;
    }
    if (policy.query.expected_target_snapshot_version &&
        *policy.query.expected_target_snapshot_version != result.target_snapshot_version) {
        result.incomplete = true;
        result.incomplete_reason = "stale_target_snapshot";
        record_frontier(GlobalDfgNodeRef{origin.function, root->second->graph_version, origin.value, false},
                        origin.ranges, result.incomplete_reason);
        return result;
    }
    const auto root_value = find_value(*root->second, origin.value);
    if (root_value == root->second->values.end()) {
        result.incomplete = true;
        result.incomplete_reason = "missing_value";
        record_frontier(GlobalDfgNodeRef{origin.function, root->second->graph_version, origin.value, false},
                        origin.ranges, result.incomplete_reason);
        return result;
    }
    const auto checked_width = [](const std::optional<StorageLocation>& storage) -> std::optional<std::uint32_t> {
        if (!storage || storage->size == 0U ||
            static_cast<std::uint64_t>(storage->size) * 8U > std::numeric_limits<std::uint32_t>::max())
            return std::nullopt;
        return static_cast<std::uint32_t>(storage->size * 8U);
    };
    const auto root_width = checked_width(root_value->storage);
    if (!root_width) {
        result.incomplete = true;
        result.incomplete_reason = "value_has_no_supported_bit_width";
        record_frontier(GlobalDfgNodeRef{root->second->function, root->second->graph_version, origin.value, false},
                        origin.ranges, result.incomplete_reason);
        return result;
    }
    if (origin.ranges.empty())
        origin.ranges.push_back(GlobalDfgBitRange{0U, *root_width});
    std::ranges::sort(origin.ranges, [](const auto& left, const auto& right) {
        return left.begin_bit < right.begin_bit ||
               (left.begin_bit == right.begin_bit && left.end_bit < right.end_bit);
    });
    std::vector<GlobalDfgBitRange> initial_ranges;
    for (const auto& range : origin.ranges) {
        if (range.begin_bit >= range.end_bit || range.end_bit > *root_width) {
            result.incomplete = true;
            result.incomplete_reason = "invalid_bit_range";
            record_frontier(GlobalDfgNodeRef{root->second->function, root->second->graph_version, origin.value, false},
                            {range}, result.incomplete_reason);
            return result;
        }
        if (!initial_ranges.empty() && range.begin_bit <= initial_ranges.back().end_bit)
            initial_ranges.back().end_bit = std::max(initial_ranges.back().end_bit, range.end_bit);
        else
            initial_ranges.push_back(range);
    }

    // The existing dependency slice supplies matched call frames, CFG guards, and conservative boundary reasons.
    GlobalDfgSliceResult local_raw_slice;
    if (resuming) {
        local_raw_slice = checkpoint->raw_slice;
    } else {
        local_raw_slice = slice_locked(
            GlobalDfgSliceOrigin{origin.function, origin.value, false, root->second->graph_version}, policy.query,
            forward);
    }
    const auto& raw_slice = local_raw_slice;
    // Slice completeness is coarser than the selected bit ranges. Defer a callerless-entry warning until the
    // range-aware worklist actually reaches that input; masked-out parameters must not make an unrelated route partial.
    if (!resuming) {
        result.incomplete = raw_slice.incomplete && raw_slice.incomplete_reason != "no_caller_for_implicit_entry";
        if (result.incomplete) {
            result.incomplete_reason = raw_slice.incomplete_reason;
            for (const auto& frontier : raw_slice.frontiers)
                record_frontier(frontier.node, initial_ranges, frontier.reason, frontier.guard,
                                frontier.call_chain, frontier.certainty);
        }
        result.target_snapshot_version = raw_slice.target_snapshot_version;
    }

    /// Evaluates constant/known bits only through transformations whose bit behavior is locally explicit.
    /// @param graph Immutable owner of the recursively inspected SSA values and operations.
    /// @param value_id Value whose known-zero/known-one facts are requested.
    /// @param active Recursion guard for malformed cycles and loop-carried PHIs.
    /// @return Exact known masks for values at most 64 bits wide; unsupported portions stay unknown.
    std::function<KnownBits(const GlobalDfgLocalGraph&, GlobalDfgId, std::set<GlobalDfgId>&)> known_bits;
    std::map<std::string, KnownBits> known_bits_cache;
    known_bits = [&](const GlobalDfgLocalGraph& graph, GlobalDfgId value_id,
                     std::set<GlobalDfgId>& active) -> KnownBits {
        const auto cache_key = function_key(graph.function) + "/" + std::to_string(graph.graph_version) + "/" +
                               std::to_string(value_id);
        if (const auto cached = known_bits_cache.find(cache_key); cached != known_bits_cache.end())
            return cached->second;
        const auto value = find_value(graph, value_id);
        const auto width = value == graph.values.end() ? std::nullopt : checked_width(value->storage);
        if (!width || *width > 64U) {
            known_bits_cache.emplace(cache_key, KnownBits{});
            return {};
        }
        if (!active.insert(value_id).second)
            return {};
        const auto mask = *width == 64U ? std::numeric_limits<std::uint64_t>::max()
                                        : ((std::uint64_t{1U} << *width) - 1U);
        KnownBits facts{*width, 0U, 0U};
        if (value->kind == GlobalDfgValueKind::constant && value->constant_value) {
            facts.one = *value->constant_value & mask;
            facts.zero = (~*value->constant_value) & mask;
        } else if (value->kind == GlobalDfgValueKind::operation_output && value->defining_operation) {
            const auto operation = find_operation(graph, *value->defining_operation);
            if (operation != graph.operations.end() && !operation->inputs.empty()) {
                const auto input_facts = [&](std::size_t ordinal) {
                    return ordinal < operation->inputs.size()
                               ? known_bits(graph, operation->inputs[ordinal], active)
                               : KnownBits{};
                };
                if (operation->low_pcode.opcode == PcodeOpcode::copy ||
                    operation->low_pcode.opcode == PcodeOpcode::cast) {
                    facts = input_facts(0U);
                    facts.width = *width;
                    facts.zero &= mask;
                    facts.one &= mask;
                } else if (operation->low_pcode.opcode == PcodeOpcode::int_negate) {
                    // INT_NEGATE is bitwise NOT in P-code; carrying exact facts here lets later masks prune bits
                    // without confusing it with arithmetic INT_2COMP.
                    const auto input = input_facts(0U);
                    facts.zero = input.one & mask;
                    facts.one = input.zero & mask;
                } else if (operation->low_pcode.opcode == PcodeOpcode::int_zext &&
                           !operation->low_pcode.inputs.empty()) {
                    const auto input = input_facts(0U);
                    const auto input_width = checked_width(
                        std::optional<StorageLocation>{operation->low_pcode.inputs.front()});
                    if (input_width) {
                        const auto input_mask = *input_width >= 64U
                                                    ? std::numeric_limits<std::uint64_t>::max()
                                                    : ((std::uint64_t{1U} << *input_width) - 1U);
                        facts.zero = (input.zero | (mask & ~input_mask)) & mask;
                    }
                    facts.one = input.one & mask;
                } else if (operation->low_pcode.opcode == PcodeOpcode::int_and ||
                           operation->low_pcode.opcode == PcodeOpcode::int_or ||
                           operation->low_pcode.opcode == PcodeOpcode::int_xor) {
                    const auto left = input_facts(0U);
                    const auto right = input_facts(1U);
                    if (left.width == *width && right.width == *width) {
                        if (operation->low_pcode.opcode == PcodeOpcode::int_and) {
                            facts.zero = (left.zero | right.zero) & mask;
                            facts.one = left.one & right.one;
                        } else if (operation->low_pcode.opcode == PcodeOpcode::int_or) {
                            facts.zero = left.zero & right.zero;
                            facts.one = (left.one | right.one) & mask;
                        } else {
                            facts.zero = ((left.zero & right.zero) | (left.one & right.one)) & mask;
                            facts.one = ((left.one & right.zero) | (left.zero & right.one)) & mask;
                        }
                    }
                } else if ((operation->low_pcode.opcode == PcodeOpcode::int_left ||
                            operation->low_pcode.opcode == PcodeOpcode::int_right) &&
                           operation->inputs.size() >= 2U) {
                    const auto input = input_facts(0U);
                    const auto shift_value = find_value(graph, operation->inputs[1]);
                    if (shift_value != graph.values.end() && shift_value->constant_value && input.width != 0U) {
                        const auto amount = *shift_value->constant_value;
                        if (amount >= input.width) {
                            facts.zero = mask;
                        } else {
                            const auto shift = static_cast<unsigned>(amount);
                            if (operation->low_pcode.opcode == PcodeOpcode::int_left) {
                                const auto low_fill = shift == 0U ? 0U : ((std::uint64_t{1U} << shift) - 1U);
                                facts.zero = ((input.zero << shift) | low_fill) & mask;
                                facts.one = (input.one << shift) & mask;
                            } else {
                                const auto top_fill = shift == 0U
                                                          ? 0U
                                                          : (mask & ~((std::uint64_t{1U} << (*width - shift)) - 1U));
                                facts.zero = (input.zero >> shift) | top_fill;
                                facts.one = input.one >> shift;
                            }
                        }
                    }
                }
            }
        }
        active.erase(value_id);
        known_bits_cache.emplace(cache_key, facts);
        return facts;
    };

    /// Returns whether one selected interval contains an individual bit coordinate.
    /// @param ranges Normalized intervals for a value.
    /// @param bit Candidate bit index.
    /// @return True when the bit is selected.
    const auto selected_bit = [](const std::vector<GlobalDfgBitRange>& ranges, std::uint32_t bit) {
        return std::ranges::any_of(ranges, [bit](const auto& range) {
            return range.begin_bit <= bit && bit < range.end_bit;
        });
    };
    /// Clips one exact linear mapping to selected source bits or selected destination bits.
    /// @param selected Current ranges interpreted according to is_forward.
    /// @param source_start First bit in the full source mapping.
    /// @param destination_start First bit in the full destination mapping.
    /// @param length Mapping width before clipping.
    /// @param semantics Content transform carried by the mapping.
    /// @param detail Human-readable explanation of the operation semantics.
    /// @param is_forward True maps selected input bits to outputs; false maps output bits back to inputs.
    /// @return Clipped intervals in source-to-destination orientation.
    const auto linear_mappings = [](const std::vector<GlobalDfgBitRange>& selected,
                                    std::uint32_t source_start, std::uint32_t destination_start,
                                    std::uint32_t length, GlobalDfgValueFlowSemantics semantics,
                                    std::string detail, bool is_forward) {
        std::vector<Mapping> output;
        const auto selected_start = is_forward ? source_start : destination_start;
        const auto mapped_end = static_cast<std::uint32_t>(std::min<std::uint64_t>(
            static_cast<std::uint64_t>(selected_start) + length,
            std::numeric_limits<std::uint32_t>::max()));
        for (const auto& range : selected) {
            const auto begin = std::max(range.begin_bit, selected_start);
            const auto end = std::min(range.end_bit, mapped_end);
            if (begin >= end)
                continue;
            const auto delta = begin - selected_start;
            const auto target_start = (is_forward ? destination_start : source_start) + delta;
            const GlobalDfgBitRange target{target_start, target_start + (end - begin)};
            const bool exact = semantics == GlobalDfgValueFlowSemantics::exact_identity ||
                               semantics == GlobalDfgValueFlowSemantics::extraction_or_composition ||
                               semantics == GlobalDfgValueFlowSemantics::inversion;
            output.push_back(Mapping{is_forward ? GlobalDfgBitRange{begin, end} : target,
                                     is_forward ? target : GlobalDfgBitRange{begin, end}, semantics,
                                     exact ? GlobalDfgValueFlowPrecision::exact_mapping
                                           : GlobalDfgValueFlowPrecision::conservative_support,
                                     detail});
        }
        return output;
    };
    /// Assigns non-payload P-code operands their explicit query role.
    /// @param opcode Operation owning the operand.
    /// @param ordinal Zero-based Low P-code input position.
    /// @return Address, selector, control, or ordinary payload role for this operand.
    const auto operation_role = [](PcodeOpcode opcode, std::size_t ordinal) {
        if ((opcode == PcodeOpcode::load || opcode == PcodeOpcode::store) && ordinal == 1U)
            return GlobalDfgValueFlowRole::address;
        if (opcode == PcodeOpcode::cbranch || opcode == PcodeOpcode::branch_ind)
            return GlobalDfgValueFlowRole::control;
        if ((opcode == PcodeOpcode::int_left || opcode == PcodeOpcode::int_right ||
             opcode == PcodeOpcode::int_sright || opcode == PcodeOpcode::subpiece) && ordinal == 1U)
            return GlobalDfgValueFlowRole::selector;
        if (opcode == PcodeOpcode::insert && ordinal >= 2U)
            return GlobalDfgValueFlowRole::selector;
        return GlobalDfgValueFlowRole::payload;
    };

    /// Maps one operation operand to or from its result using conservative, opcode-specific range rules.
    /// @param graph Immutable owner of operation operands and constants.
    /// @param operation Low P-code operation whose transfer is being followed.
    /// @param ordinal Operand position whose influence is queried.
    /// @param selected Input ranges in forward mode or result ranges in backward mode.
    /// @param is_forward Select image versus preimage of the same semantic rule.
    /// @return Zero or more clipped semantic mappings; unsupported operations are explicitly unresolved.
    const auto map_operation = [&](const GlobalDfgLocalGraph& graph, const GlobalDfgOperation& operation,
                                   std::size_t ordinal, const std::vector<GlobalDfgBitRange>& selected,
                                   bool is_forward) {
        std::vector<Mapping> mappings;
        if (ordinal >= operation.inputs.size() || ordinal >= operation.low_pcode.inputs.size())
            return mappings;
        const auto output_width = checked_width(operation.low_pcode.output);
        const auto input_width = checked_width(std::optional<StorageLocation>{operation.low_pcode.inputs[ordinal]});
        if (!output_width || !input_width)
            return mappings;
        const auto opcode = operation.low_pcode.opcode;
        const auto role = operation_role(opcode, ordinal);
        if ((role == GlobalDfgValueFlowRole::address && !policy.include_address_dependencies) ||
            (role == GlobalDfgValueFlowRole::selector && !policy.include_selector_dependencies) ||
            (role == GlobalDfgValueFlowRole::control && !policy.include_control_dependencies))
            return mappings;

        if (opcode == PcodeOpcode::load && ordinal == 1U) {
            for (const auto& range : selected) {
                mappings.push_back(Mapping{
                    is_forward ? range : GlobalDfgBitRange{0U, *input_width},
                    is_forward ? GlobalDfgBitRange{0U, *output_width} : range,
                    GlobalDfgValueFlowSemantics::computed_dependency,
                    GlobalDfgValueFlowPrecision::conservative_support,
                    "LOAD address selects the memory content; address bits are not copied into the loaded value"});
            }
            return mappings;
        }

        if (opcode == PcodeOpcode::copy || opcode == PcodeOpcode::cast) {
            return linear_mappings(selected, 0U, 0U, std::min(*input_width, *output_width),
                                   opcode == PcodeOpcode::copy ? GlobalDfgValueFlowSemantics::exact_identity
                                                              : GlobalDfgValueFlowSemantics::extraction_or_composition,
                                   std::string{recode::core::pcode_opcode_name(opcode)}, is_forward);
        }
        if (opcode == PcodeOpcode::subpiece && ordinal == 0U && operation.low_pcode.inputs.size() > 1U &&
            operation.low_pcode.inputs[1].space.name() == "const") {
            const auto offset = operation.low_pcode.inputs[1].offset;
            if (offset <= std::numeric_limits<std::uint32_t>::max() / 8U) {
                const auto start = static_cast<std::uint32_t>(offset * 8U);
                if (start < *input_width)
                    return linear_mappings(selected, start, 0U,
                                           std::min(*output_width, *input_width - start),
                                           GlobalDfgValueFlowSemantics::extraction_or_composition,
                                           "SUBPIECE selects byte offset 0x" + std::format("{:x}", offset),
                                           is_forward);
            }
            return mappings;
        }
        if (opcode == PcodeOpcode::insert) {
            // INSERT has two payloads followed by a bit offset and bit count. Model the preserved
            // base and inserted lane independently so a lane update never looks like a full-vector copy.
            const auto get_selector = [&](std::size_t selector_ordinal) -> std::optional<std::uint32_t> {
                if (selector_ordinal >= operation.inputs.size())
                    return std::nullopt;
                const auto selector = find_value(graph, operation.inputs[selector_ordinal]);
                if (selector == graph.values.end() || !selector->constant_value ||
                    *selector->constant_value > std::numeric_limits<std::uint32_t>::max())
                    return std::nullopt;
                return static_cast<std::uint32_t>(*selector->constant_value);
            };
            const auto bit_offset = get_selector(2U);
            const auto bit_count = get_selector(3U);
            const auto valid_insert = bit_offset && bit_count && *bit_count != 0U &&
                *bit_offset <= *output_width && *bit_count <= *output_width - *bit_offset &&
                *bit_count <= *input_width;
            if (!valid_insert) {
                for (const auto& range : selected) {
                    const auto source = is_forward ? range : GlobalDfgBitRange{0U, *input_width};
                    const auto destination = is_forward ? GlobalDfgBitRange{0U, *output_width} : range;
                    mappings.push_back(Mapping{source, destination,
                                               GlobalDfgValueFlowSemantics::unresolved_dependency,
                                               GlobalDfgValueFlowPrecision::unresolved,
                                               "INSERT bit offset/size is absent or outside the value widths"});
                }
                return mappings;
            }
            if (ordinal == 0U) {
                const auto base_width = std::min(*input_width, *output_width);
                const auto high_begin = *bit_offset + *bit_count;
                if (*bit_offset != 0U)
                    mappings = linear_mappings(selected, 0U, 0U, std::min(*bit_offset, base_width),
                                               GlobalDfgValueFlowSemantics::extraction_or_composition,
                                               "INSERT preserves base bits below the replaced interval", is_forward);
                if (high_begin < base_width) {
                    auto high = linear_mappings(selected, high_begin, high_begin, base_width - high_begin,
                                                GlobalDfgValueFlowSemantics::extraction_or_composition,
                                                "INSERT preserves base bits above the replaced interval", is_forward);
                    mappings.insert(mappings.end(), std::make_move_iterator(high.begin()),
                                    std::make_move_iterator(high.end()));
                }
                return mappings;
            }
            if (ordinal == 1U)
                return linear_mappings(selected, 0U, *bit_offset, *bit_count,
                                       GlobalDfgValueFlowSemantics::extraction_or_composition,
                                       "INSERT composes the selected source bits into the destination interval", is_forward);
            if (policy.include_selector_dependencies && !selected.empty()) {
                for (const auto& range : selected) {
                    mappings.push_back(Mapping{is_forward ? range : GlobalDfgBitRange{0U, *input_width},
                                               is_forward ? GlobalDfgBitRange{0U, *output_width} : range,
                                               GlobalDfgValueFlowSemantics::computed_dependency,
                                               GlobalDfgValueFlowPrecision::conservative_support,
                                               "INSERT selector determines the destination bit interval"});
                }
            }
            return mappings;
        }
        if (opcode == PcodeOpcode::subpiece && ordinal == 1U) {
            for (const auto& range : selected)
                mappings.push_back(Mapping{is_forward ? GlobalDfgBitRange{range.begin_bit,
                                                                          std::min(range.end_bit, *input_width)}
                                                       : GlobalDfgBitRange{0U, *input_width},
                                           is_forward ? GlobalDfgBitRange{0U, *output_width} : range,
                                           GlobalDfgValueFlowSemantics::computed_dependency,
                                           GlobalDfgValueFlowPrecision::conservative_support,
                                           "SUBPIECE byte selector chooses the extracted source range"});
            return mappings;
        }
        if (opcode == PcodeOpcode::piece && operation.low_pcode.inputs.size() > 1U) {
            const auto low_width = static_cast<std::uint32_t>(operation.low_pcode.inputs[1].size * 8U);
            if (ordinal == 1U)
                return linear_mappings(selected, 0U, 0U, std::min(*input_width, low_width),
                                       GlobalDfgValueFlowSemantics::extraction_or_composition,
                                       "PIECE places the low operand", is_forward);
            if (ordinal == 0U)
                return linear_mappings(selected, 0U, low_width,
                                       std::min(*input_width, *output_width - std::min(*output_width, low_width)),
                                       GlobalDfgValueFlowSemantics::extraction_or_composition,
                                       "PIECE places the high operand", is_forward);
            return mappings;
        }
        if ((opcode == PcodeOpcode::int_zext || opcode == PcodeOpcode::int_sext) && ordinal == 0U) {
            mappings = linear_mappings(selected, 0U, 0U, std::min(*input_width, *output_width),
                                       GlobalDfgValueFlowSemantics::exact_identity,
                                       std::string{recode::core::pcode_opcode_name(opcode)} + " preserves low bits",
                                       is_forward);
            if (*output_width <= *input_width)
                return mappings;
            if (opcode == PcodeOpcode::int_zext) {
                if (!is_forward) {
                    for (const auto& range : selected) {
                        const auto begin = std::max(range.begin_bit, *input_width);
                        if (begin < range.end_bit)
                            mappings.push_back(Mapping{{0U, 0U}, {begin, range.end_bit},
                                                       GlobalDfgValueFlowSemantics::constant_fill,
                                                       GlobalDfgValueFlowPrecision::exact_mapping,
                                                       "INT_ZEXT fills selected high bits with zero", false});
                    }
                }
            } else if (is_forward) {
                if (selected_bit(selected, *input_width - 1U))
                    mappings.push_back(Mapping{{*input_width - 1U, *input_width},
                                               {*input_width, *output_width},
                                               GlobalDfgValueFlowSemantics::sign_replication,
                                               GlobalDfgValueFlowPrecision::conservative_support,
                                               "INT_SEXT replicates the source sign bit"});
            } else {
                for (const auto& range : selected) {
                    const auto begin = std::max(range.begin_bit, *input_width);
                    if (begin < range.end_bit)
                        mappings.push_back(Mapping{{*input_width - 1U, *input_width}, {begin, range.end_bit},
                                                   GlobalDfgValueFlowSemantics::sign_replication,
                                                   GlobalDfgValueFlowPrecision::conservative_support,
                                                   "INT_SEXT high bits depend on the source sign bit"});
                }
            }
            return mappings;
        }
        if (opcode == PcodeOpcode::int_and || opcode == PcodeOpcode::int_or || opcode == PcodeOpcode::int_xor) {
            if (*input_width > 4096U || *output_width > 4096U || operation.inputs.size() < 2U)
                return mappings;
            if (!is_forward && ordinal == 0U && operation.output) {
                // Backward queries need an explicit source-free edge for output bits proven constant by the bitwise
                // operation. Emitting it once per operation keeps masks visible without making a masked-out data
                // operand appear to contribute those bits.
                std::set<GlobalDfgId> output_active;
                const auto output_facts = known_bits(graph, *operation.output, output_active);
                const auto output_fact_width = std::min(output_facts.width, 64U);
                std::optional<Mapping> constant_run;
                const auto flush_constant_run = [&]() {
                    if (constant_run) {
                        mappings.push_back(std::move(*constant_run));
                        constant_run.reset();
                    }
                };
                for (std::uint32_t bit = 0U; bit < output_fact_width; ++bit) {
                    if (!selected_bit(selected, bit)) {
                        flush_constant_run();
                        continue;
                    }
                    const auto bit_mask = std::uint64_t{1U} << bit;
                    const bool known_zero = (output_facts.zero & bit_mask) != 0U;
                    const bool known_one = (output_facts.one & bit_mask) != 0U;
                    if (!known_zero && !known_one) {
                        flush_constant_run();
                        continue;
                    }
                    const bool fill_value = known_one;
                    if (constant_run && constant_run->constant_bit_value == fill_value &&
                        constant_run->destination.end_bit == bit) {
                        ++constant_run->destination.end_bit;
                    } else {
                        flush_constant_run();
                        constant_run = Mapping{{0U, 0U}, {bit, bit + 1U},
                                               GlobalDfgValueFlowSemantics::constant_fill,
                                               GlobalDfgValueFlowPrecision::exact_mapping,
                                               std::string{recode::core::pcode_opcode_name(opcode)} +
                                                   (fill_value ? " produces a known one bit"
                                                               : " produces a known zero bit"),
                                               fill_value};
                    }
                }
                flush_constant_run();
            }
            const auto other_ordinal = ordinal == 0U ? 1U : 0U;
            std::set<GlobalDfgId> active;
            const auto other = known_bits(graph, operation.inputs[other_ordinal], active);
            std::set<GlobalDfgId> current_active;
            const auto current_facts = known_bits(graph, operation.inputs[ordinal], current_active);
            const auto width = std::min(*input_width, *output_width);
            std::optional<Mapping> run;
            for (std::uint32_t bit = 0U; bit < width; ++bit) {
                if (!selected_bit(selected, bit)) {
                    if (run) {
                        mappings.push_back(std::move(*run));
                        run.reset();
                    }
                    continue;
                }
                // Known-bit facts cover only the low 64 bits; wide lanes stay conservative without undefined shifts.
                const auto bit_mask = bit < 64U ? (std::uint64_t{1U} << bit) : 0U;
                const bool current_known = bit_mask != 0U &&
                                           ((current_facts.zero | current_facts.one) & bit_mask) != 0U;
                if (current_known) {
                    if (run) {
                        mappings.push_back(std::move(*run));
                        run.reset();
                    }
                    continue;
                }
                const bool other_zero = (other.zero & bit_mask) != 0U;
                const bool other_one = (other.one & bit_mask) != 0U;
                bool no_dependency{};
                auto semantics = GlobalDfgValueFlowSemantics::computed_dependency;
                auto precision = GlobalDfgValueFlowPrecision::conservative_support;
                if (opcode == PcodeOpcode::int_and) {
                    no_dependency = other_zero;
                    if (other_one) {
                        semantics = GlobalDfgValueFlowSemantics::exact_identity;
                        precision = GlobalDfgValueFlowPrecision::exact_mapping;
                    }
                } else if (opcode == PcodeOpcode::int_or) {
                    no_dependency = other_one;
                    if (other_zero) {
                        semantics = GlobalDfgValueFlowSemantics::exact_identity;
                        precision = GlobalDfgValueFlowPrecision::exact_mapping;
                    }
                } else if (other_zero || other_one) {
                    semantics = other_one ? GlobalDfgValueFlowSemantics::inversion
                                          : GlobalDfgValueFlowSemantics::exact_identity;
                    precision = GlobalDfgValueFlowPrecision::exact_mapping;
                }
                if (no_dependency) {
                    if (run) {
                        mappings.push_back(std::move(*run));
                        run.reset();
                    }
                    continue;
                }
                if (run && run->semantics == semantics && run->precision == precision &&
                    run->source.end_bit == bit && run->destination.end_bit == bit) {
                    ++run->source.end_bit;
                    ++run->destination.end_bit;
                } else {
                    if (run)
                        mappings.push_back(std::move(*run));
                    run = Mapping{{bit, bit + 1U}, {bit, bit + 1U}, semantics, precision,
                                  std::string{recode::core::pcode_opcode_name(opcode)} +
                                      (semantics == GlobalDfgValueFlowSemantics::computed_dependency
                                           ? " same-bit computed support"
                                           : " constant-bit mapping")};
                }
            }
            if (run)
                mappings.push_back(std::move(*run));
            return mappings;
        }
        if (opcode == PcodeOpcode::int_left || opcode == PcodeOpcode::int_right ||
            opcode == PcodeOpcode::int_sright) {
            if (ordinal == 1U) {
                if (policy.include_selector_dependencies && !selected.empty()) {
                    for (const auto& range : selected) {
                        const auto source = is_forward ? range : GlobalDfgBitRange{0U, *input_width};
                        const auto destination = is_forward ? GlobalDfgBitRange{0U, *output_width} : range;
                        mappings.push_back(Mapping{source, destination,
                                                   GlobalDfgValueFlowSemantics::computed_dependency,
                                                   GlobalDfgValueFlowPrecision::conservative_support,
                                                   "shift count selects the output bit positions"});
                    }
                }
                return mappings;
            }
            const auto shift_value = operation.inputs.size() > 1U
                                         ? find_value(graph, operation.inputs[1]) : graph.values.end();
            if (shift_value == graph.values.end() || !shift_value->constant_value) {
                for (const auto& range : selected)
                    mappings.push_back(Mapping{is_forward ? range : GlobalDfgBitRange{0U, *input_width},
                                               is_forward ? GlobalDfgBitRange{0U, *output_width} : range,
                                               GlobalDfgValueFlowSemantics::computed_dependency,
                                               GlobalDfgValueFlowPrecision::conservative_support,
                                               "dynamic shift conservatively selects value-bit positions"});
                return mappings;
            }
            const auto amount = *shift_value->constant_value;
            if (opcode == PcodeOpcode::int_left) {
                const auto shift = static_cast<std::uint32_t>(std::min<std::uint64_t>(amount, *output_width));
                if (is_forward) {
                    const auto source_limit = shift < *output_width ? *output_width - shift : 0U;
                    mappings = linear_mappings(selected, 0U, shift, std::min(*input_width, source_limit),
                                               GlobalDfgValueFlowSemantics::extraction_or_composition,
                                               "INT_LEFT moves bits toward more significant positions", true);
                    return mappings;
                }
                std::vector<GlobalDfgBitRange> translated;
                for (const auto& range : selected) {
                    if (range.end_bit > shift)
                        translated.push_back(GlobalDfgBitRange{range.begin_bit > shift ? range.begin_bit - shift : 0U,
                                                               range.end_bit - shift});
                    const auto fill_end = std::min(range.end_bit, shift);
                    if (range.begin_bit < fill_end)
                        mappings.push_back(Mapping{{0U, 0U}, {range.begin_bit, fill_end},
                                                   GlobalDfgValueFlowSemantics::constant_fill,
                                                   GlobalDfgValueFlowPrecision::exact_mapping,
                                                   "INT_LEFT fills vacated low bits with zero", false});
                }
                auto inputs = linear_mappings(translated, 0U, shift,
                                              shift < *output_width ? std::min(*input_width, *output_width - shift) : 0U,
                                              GlobalDfgValueFlowSemantics::extraction_or_composition, "INT_LEFT preimage",
                                              true);
                mappings.insert(mappings.end(), std::make_move_iterator(inputs.begin()),
                                std::make_move_iterator(inputs.end()));
                return mappings;
            }
            const auto shift = static_cast<std::uint32_t>(std::min<std::uint64_t>(amount, *input_width));
            const auto data_width = amount < *input_width
                                        ? std::min(*output_width, *input_width - shift) : 0U;
            if (data_width != 0U)
                mappings = linear_mappings(selected, shift, 0U, data_width,
                                           GlobalDfgValueFlowSemantics::extraction_or_composition,
                                           opcode == PcodeOpcode::int_sright
                                               ? "INT_SRIGHT shifts data bits toward less significant positions"
                                               : "INT_RIGHT selects the source bit positions",
                                           is_forward);
            if (opcode == PcodeOpcode::int_right) {
                if (!is_forward) {
                    for (const auto& range : selected) {
                        const auto begin = std::max(range.begin_bit, data_width);
                        const auto end = std::min(range.end_bit, *output_width);
                        if (begin < end)
                            mappings.push_back(Mapping{{0U, 0U}, {begin, end},
                                                       GlobalDfgValueFlowSemantics::constant_fill,
                                                       GlobalDfgValueFlowPrecision::exact_mapping,
                                                       "INT_RIGHT fills vacated high bits with zero", false});
                    }
                }
            } else {
                const auto replicated_begin = std::min(data_width, *output_width);
                if (is_forward) {
                    if (selected_bit(selected, *input_width - 1U) && replicated_begin < *output_width)
                        mappings.push_back(Mapping{{*input_width - 1U, *input_width},
                                                   {replicated_begin, *output_width},
                                                   GlobalDfgValueFlowSemantics::sign_replication,
                                                   GlobalDfgValueFlowPrecision::conservative_support,
                                                   "INT_SRIGHT replicates the source sign bit into vacated high bits"});
                } else {
                    for (const auto& range : selected) {
                        const auto begin = std::max(range.begin_bit, replicated_begin);
                        const auto end = std::min(range.end_bit, *output_width);
                        if (begin < end)
                            mappings.push_back(Mapping{{*input_width - 1U, *input_width}, {begin, end},
                                                       GlobalDfgValueFlowSemantics::sign_replication,
                                                       GlobalDfgValueFlowPrecision::conservative_support,
                                                       "INT_SRIGHT high bits depend on the source sign bit"});
                    }
                }
            }
            return mappings;
        }
        if (opcode == PcodeOpcode::int_negate && ordinal == 0U) {
            if (*input_width == *output_width)
                return linear_mappings(selected, 0U, 0U, *input_width,
                                       GlobalDfgValueFlowSemantics::inversion,
                                       "INT_NEGATE inverts each selected bit", is_forward);
            for (const auto& range : selected)
                mappings.push_back(Mapping{is_forward ? range : GlobalDfgBitRange{0U, *input_width},
                                           is_forward ? GlobalDfgBitRange{0U, *output_width} : range,
                                           GlobalDfgValueFlowSemantics::unresolved_dependency,
                                           GlobalDfgValueFlowPrecision::unresolved,
                                           "INT_NEGATE requires equal input and output widths for exact inversion"});
            return mappings;
        }
        if (opcode == PcodeOpcode::int_add || opcode == PcodeOpcode::int_sub ||
            opcode == PcodeOpcode::int_two_comp) {
            for (const auto& range : selected) {
                if (is_forward) {
                    const auto begin = std::min(range.begin_bit, *output_width);
                    if (begin < *output_width)
                        mappings.push_back(Mapping{range, {begin, *output_width},
                                                   GlobalDfgValueFlowSemantics::computed_dependency,
                                                   GlobalDfgValueFlowPrecision::conservative_support,
                                                   std::string{recode::core::pcode_opcode_name(opcode)} +
                                                       " carry/borrow support; destination bits are computed"});
                } else if (range.end_bit != 0U) {
                    mappings.push_back(Mapping{{0U, std::min(range.end_bit, *input_width)}, range,
                                               GlobalDfgValueFlowSemantics::computed_dependency,
                                               GlobalDfgValueFlowPrecision::conservative_support,
                                               std::string{recode::core::pcode_opcode_name(opcode)} +
                                                   " output may depend on all lower input bits"});
                }
            }
            return mappings;
        }
        if (opcode == PcodeOpcode::float_add || opcode == PcodeOpcode::float_sub ||
            opcode == PcodeOpcode::float_mult || opcode == PcodeOpcode::float_div ||
            opcode == PcodeOpcode::int_mult || opcode == PcodeOpcode::int_div ||
            opcode == PcodeOpcode::int_sdiv) {
            for (const auto& range : selected)
                mappings.push_back(Mapping{is_forward ? range : GlobalDfgBitRange{0U, *input_width},
                                           is_forward ? GlobalDfgBitRange{0U, *output_width} : range,
                                           GlobalDfgValueFlowSemantics::computed_dependency,
                                           GlobalDfgValueFlowPrecision::conservative_support,
                                           std::string{recode::core::pcode_opcode_name(opcode)} +
                                               " computes result bits from the selected input"});
            return mappings;
        }
        for (const auto& range : selected)
            mappings.push_back(Mapping{is_forward ? range : GlobalDfgBitRange{0U, *input_width},
                                       is_forward ? GlobalDfgBitRange{0U, *output_width} : range,
                                       GlobalDfgValueFlowSemantics::unresolved_dependency,
                                       GlobalDfgValueFlowPrecision::unresolved,
                                       std::string{"No reviewed bit-transfer model for "} +
                                           std::string{recode::core::pcode_opcode_name(opcode)}});
        return mappings;
    };

    /// Combines bounded local and outer guards without turning an unknown route into a true predicate.
    /// @param outer Guard accumulated before this transition.
    /// @param inner Guard introduced by an operation or CFG/call edge.
    /// @return Exact conjunction when bounded, or a stable unknown marker after widening.
    const auto join_guard = [](std::string_view outer, std::string_view inner) {
        if (inner.empty() || inner == "true" || outer == inner)
            return std::string{outer};
        if (outer == "true")
            return std::string{inner};
        if (outer.starts_with("unknown") || inner.starts_with("unknown"))
            return std::string{"unknown(value_flow_guard)"};
        auto joined = "(" + std::string{outer} + " && " + std::string{inner} + ")";
        return joined.size() <= 512U ? joined : std::string{"unknown(value_flow_guard_budget)"};
    };

    /// Adds one operation-hidden edge and queues its next selected data range.
    /// @param source Source value or no value for an explicit constant/memory frontier.
    /// @param destination Destination SSA value or sink operation.
    /// @param mapping Clipped bit mapping emitted by the semantic transfer rule.
    /// @param operation Canonical P-code operation retained as a witness, when present.
    /// @param ordinal Operation input ordinal responsible for this dependency.
    /// @param guard Predicate for this exact path.
    /// @param certainty Confidence in the path relation, distinct from bit-map precision.
    /// @param call_chain Matched call-site route for global edges.
    /// @param pending Shared worklist receiving data-valued destinations.
    /// @param additional_witnesses Other canonical nodes that establish a composed relation.
    /// @return No value; records one semantic transition and its continuation state.
    const auto add_transition = [&](std::optional<GlobalDfgNodeRef> source, GlobalDfgNodeRef destination,
                                   Mapping mapping, std::optional<GlobalDfgNodeRef> operation,
                                   std::optional<std::uint32_t> ordinal, GlobalDfgValueFlowRole role,
                                   std::string guard, GlobalDfgProofState certainty,
                                   std::vector<GlobalDfgCallSiteId> call_chain, std::vector<State>& pending,
                                   std::vector<GlobalDfgNodeRef> additional_witnesses = {}) {
        GlobalDfgValueFlowTransition transition;
        transition.source = source;
        transition.destination = destination;
        if (source && mapping.source.begin_bit < mapping.source.end_bit)
            transition.source_ranges.push_back(mapping.source);
        if (mapping.destination.begin_bit < mapping.destination.end_bit)
            transition.destination_ranges.push_back(mapping.destination);
        transition.semantics = mapping.semantics;
        transition.precision = mapping.precision;
        transition.constant_bit_value = mapping.constant_bit_value;
        transition.role = role;
        transition.input_ordinal = ordinal;
        transition.guard = std::move(guard);
        transition.certainty = certainty;
        transition.call_chain = std::move(call_chain);
        transition.detail = std::move(mapping.detail);
        if (operation) {
            transition.witnesses.push_back(*operation);
            const auto owner = functions_.find(function_key(operation->function));
            if (owner != functions_.end()) {
                const auto found = find_operation(*owner->second, operation->id);
                if (found != owner->second->operations.end())
                    transition.operation = found->low_pcode.opcode;
            }
        }
        for (const auto& witness : additional_witnesses)
            if (std::ranges::find(transition.witnesses, witness) == transition.witnesses.end())
                transition.witnesses.push_back(witness);
        const auto same_transition = [&](const auto& existing) {
            return existing.source == transition.source && existing.destination == transition.destination &&
                   existing.source_ranges == transition.source_ranges &&
                   existing.destination_ranges == transition.destination_ranges &&
                   existing.semantics == transition.semantics && existing.precision == transition.precision &&
                   existing.constant_bit_value == transition.constant_bit_value &&
                   existing.role == transition.role && existing.operation == transition.operation &&
                   existing.input_ordinal == transition.input_ordinal && existing.guard == transition.guard &&
                   existing.call_chain == transition.call_chain && existing.witnesses == transition.witnesses &&
                   existing.detail == transition.detail;
        };
        const auto duplicate = std::ranges::any_of(result.transitions, same_transition);
        const auto next = forward ? std::optional<GlobalDfgNodeRef>{destination} : source;
        const auto next_ranges = forward ? std::vector<GlobalDfgBitRange>{mapping.destination}
                                         : std::vector<GlobalDfgBitRange>{mapping.source};
        if (next && !next->is_operation && next_ranges.front().begin_bit < next_ranges.front().end_bit)
            pending.push_back(State{*next, next_ranges, transition.guard, certainty, transition.call_chain});
        if (!duplicate)
            result.transitions.push_back(std::move(transition));
        if (!destination.is_operation && std::ranges::find(result.nodes, destination) == result.nodes.end())
            result.nodes.push_back(destination);
        if (source && !source->is_operation && std::ranges::find(result.nodes, *source) == result.nodes.end())
            result.nodes.push_back(*source);
    };

    /// Creates one stable key for a graph-qualified canonical node reference.
    /// @param reference Local operation or value whose owner revision must remain part of its identity.
    /// @return Deterministic key used only to deduplicate candidate memory-load queries.
    const auto node_key = [](const GlobalDfgNodeRef& reference) {
        return function_key(reference.function) + "/" + std::to_string(reference.graph_version) + "/" +
               (reference.is_operation ? "op/" : "value/") + std::to_string(reference.id);
    };
    std::map<std::string, ValueFlowMemoryLoad> local_memory_load_flows;
    auto& memory_load_flows = checkpoint ? checkpoint->memory_load_flows : local_memory_load_flows;
    if (!resuming) for (const auto& edge : raw_slice.edges) {
        if (edge.kind != GlobalDfgEdgeKind::memory_content || !edge.dependent.is_operation)
            continue;
        const auto owner = functions_.find(function_key(edge.dependent.function));
        if (owner == functions_.end() || owner->second->graph_version != edge.dependent.graph_version)
            continue;
        const auto operation = find_operation(*owner->second, edge.dependent.id);
        if (operation == owner->second->operations.end() || operation->low_pcode.opcode != PcodeOpcode::load ||
            !operation->output || !operation->memory_access || operation->low_pcode.inputs.size() < 2U)
            continue;
        const auto key = node_key(edge.dependent);
        auto [flow, inserted] = memory_load_flows.try_emplace(key);
        if (!inserted) {
            flow->second.routes.push_back(edge);
            continue;
        }
        flow->second.operation = edge.dependent;
        flow->second.output = GlobalDfgNodeRef{owner->second->function, owner->second->graph_version,
                                               *operation->output, false};
        flow->second.routes.push_back(edge);
        const auto access = find_memory_access(*owner->second, *operation->memory_access);
        if (access == owner->second->memory_accesses.end() || access->size_bytes == 0U)
            continue;

        // The resolver owns alias, write-kill, and incoming-memory semantics; value flow only projects its fragments.
        auto address = operation->low_pcode.inputs[1];
        address.size = access->size_bytes;
        GlobalDfgLocation location{address, true, access->memory_space};
        if (access->normalized_base && access->normalized_offset) {
            const auto& base = *access->normalized_base;
            const auto displacement = *access->normalized_offset;
            std::optional<std::uint64_t> absolute_address;
            if (base.space.name() == "const") {
                if (displacement >= 0) {
                    const auto delta = static_cast<std::uint64_t>(displacement);
                    if (base.offset <= std::numeric_limits<std::uint64_t>::max() - delta)
                        absolute_address = base.offset + delta;
                } else {
                    const auto magnitude = static_cast<std::uint64_t>(-(displacement + 1)) + 1U;
                    if (base.offset >= magnitude)
                        absolute_address = base.offset - magnitude;
                }
            }
            if (absolute_address) {
                location.storage = StorageLocation{"const", *absolute_address, access->size_bytes};
            } else {
                location.storage = StorageLocation{"const", 0U, access->size_bytes};
                location.memory_base = base;
                location.memory_offset = displacement;
            }
        }
        std::set<std::string> active_calls;
        auto resolution = resolve_local_locked(
            *owner->second, GlobalDfgProgramPoint{operation->id, GlobalDfgPointPosition::before,
                                                  owner->second->graph_version},
            location, policy.query, active_calls, 0U);
        if (resolution) {
            flow->second.resolution = std::move(*resolution);
            flow->second.resolved = true;
        } else {
            result.incomplete = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = "memory_route_resolution_failed";
            record_frontier(edge.dependent, initial_ranges, "memory_route_resolution_failed", edge.guard,
                            edge.call_chain, edge.certainty);
        }
    }

    const GlobalDfgNodeRef root_ref{root->second->function, root->second->graph_version, origin.value, false};
    std::vector<State> local_pending;
    auto& pending = checkpoint ? checkpoint->pending : local_pending;
    std::set<std::string> local_visited;
    auto& visited = checkpoint ? checkpoint->visited : local_visited;
    if (!resuming) {
        pending.push_back(State{root_ref, initial_ranges});
        if (checkpoint) {
            checkpoint->root_ref = root_ref;
            checkpoint->initial_ranges = initial_ranges;
            checkpoint->raw_slice = raw_slice;
            checkpoint->referenced_graph_versions.clear();
            const auto retain_graph_version = [&](const GlobalDfgNodeRef& node) {
                checkpoint->referenced_graph_versions.insert_or_assign(function_key(node.function),
                                                                         node.graph_version);
            };
            retain_graph_version(root_ref);
            for (const auto& node : raw_slice.nodes)
                retain_graph_version(node);
            for (const auto& edge : raw_slice.edges) {
                retain_graph_version(edge.dependency);
                retain_graph_version(edge.dependent);
            }
            for (const auto& frontier : raw_slice.frontiers)
                if (frontier.node)
                    retain_graph_version(*frontier.node);
            checkpoint->initialized = true;
        }
    }
    /// Creates deterministic worklist identity without merging distinct ranges, guards, or call routes.
    /// @param state State whose contextual identity is serialized.
    /// @return Stable key for visited-state suppression.
    const auto state_key = [](const State& state) {
        std::string key = function_key(state.value.function) + "/" + std::to_string(state.value.graph_version) +
                          "/" + std::to_string(state.value.id) + "/" + state.guard + "/";
        for (const auto& range : state.ranges)
            key += std::to_string(range.begin_bit) + "-" + std::to_string(range.end_bit) + ",";
        for (const auto& site : state.call_chain)
            key += "/" + std::to_string(site.size()) + ":" + site;
        return key;
    };

    // CALL effects are sparse and are not linked from their pre-call values, so build a graph-local index once
    // instead of rescanning every SSA value for each traversal state. Resolver and target snapshots are also stable
    // for this locked query; caching them prevents repeated ABI checks from consuming the traversal's state budget.
    using PreservedTargetResult = std::tuple<std::vector<std::string>, bool, std::uint64_t>;
    using PreservedInputCache = std::pair<std::optional<GlobalDfgResolutionResult>, bool>;
    std::unordered_map<std::string, std::unordered_map<std::string, std::vector<GlobalDfgId>>>
        call_effects_by_graph_and_storage;
    std::unordered_map<std::string, PreservedTargetResult> preserved_targets_by_call;
    std::unordered_map<std::string, PreservedInputCache> preserved_inputs_by_call_and_depth;

    std::size_t page_work_items{};
    bool paused_for_page{};
    if (checkpoint)
        checkpoint->paused_for_page = false;
    while (!pending.empty()) {
        if (checkpoint && maximum_work_items != 0U && page_work_items >= maximum_work_items) {
            paused_for_page = true;
            break;
        }
        if (result.visited_states >= policy.query.maximum_visited_states) {
            result.incomplete = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = "value_flow_state_budget";
            for (const auto& state : pending)
                record_frontier(state.value, state.ranges, result.incomplete_reason, state.guard,
                                state.call_chain, state.certainty);
            pending.clear();
            break;
        }
        auto current = std::move(pending.back());
        pending.pop_back();
        if (!visited.insert(state_key(current)).second)
            continue;
        ++result.visited_states;
        ++page_work_items;
        const auto owner = functions_.find(function_key(current.value.function));
        if (owner == functions_.end() || owner->second->graph_version != current.value.graph_version) {
            result.incomplete = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = "stale_cross_function_graph";
            record_frontier(current.value, current.ranges, "stale_cross_function_graph", current.guard,
                            current.call_chain, current.certainty);
            continue;
        }
        const auto& graph = *owner->second;
        const auto value = find_value(graph, current.value.id);
        if (value == graph.values.end()) {
            result.incomplete = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = "missing_cross_function_value";
            record_frontier(current.value, current.ranges, "missing_cross_function_value", current.guard,
                            current.call_chain, current.certainty);
            continue;
        }
        const auto current_width = checked_width(value->storage);
        if (!current_width) {
            result.incomplete = true;
            if (result.incomplete_reason.empty())
                result.incomplete_reason = "value_has_no_supported_bit_width";
            record_frontier(current.value, current.ranges, "value_has_no_supported_bit_width", current.guard,
                            current.call_chain, current.certainty);
            continue;
        }
        if (std::ranges::find(result.nodes, current.value) == result.nodes.end())
            result.nodes.push_back(current.value);

        if (!forward && value->kind == GlobalDfgValueKind::local_entry) {
            const bool has_matched_caller = std::ranges::any_of(raw_slice.edges, [&](const auto& edge) {
                return edge.kind == GlobalDfgEdgeKind::call_argument_binding && edge.dependent == current.value;
            });
            if (!has_matched_caller) {
                // A standalone function input is a real traversal endpoint, but its unavailable caller is an
                // explicit frontier rather than a fabricated source node or an empty report diagram.
                Mapping external_input{{0U, 0U}, current.ranges.front(),
                                       GlobalDfgValueFlowSemantics::unresolved_dependency,
                                       GlobalDfgValueFlowPrecision::unresolved,
                                       "Function-entry value has no matched caller binding in the installed graph set"};
                add_transition({}, current.value, std::move(external_input), {}, {},
                               GlobalDfgValueFlowRole::payload, current.guard, GlobalDfgProofState::unknown,
                               current.call_chain, pending);
                result.incomplete = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "no_caller_for_implicit_entry";
                record_frontier(current.value, current.ranges, "no_caller_for_implicit_entry", current.guard,
                                current.call_chain, GlobalDfgProofState::unknown);
            }
        }

        /// Traverses one Low P-code input to output mapping and retains the operation as provenance.
        /// @param source Value at the current operation input.
        /// @param destination Value defined by the operation.
        /// @param operation Original operation connecting the endpoints.
        /// @param ordinal Selected input port.
        /// @param selected Bit ranges at the direction's starting endpoint.
        /// @param is_forward True when the selected value is the source endpoint.
        /// @param pending Shared state queue.
        /// @return No value; maps all soundly modeled ranges into the result graph.
        const auto cross_operation = [&](const GlobalDfgNodeRef& source, const GlobalDfgNodeRef& destination,
                                         const GlobalDfgOperation& operation, std::size_t ordinal,
                                         const std::vector<GlobalDfgBitRange>& selected, bool is_forward,
                                         std::vector<State>& pending_states) {
            const auto mappings = map_operation(graph, operation, ordinal, selected, is_forward);
            auto guard = current.guard;
            auto certainty = current.certainty;
            if (const auto found = graph.operation_guards.find(operation.id); found != graph.operation_guards.end()) {
                guard = join_guard(guard, found->second.expression);
                if (!found->second.complete)
                    certainty = GlobalDfgProofState::unknown;
            }
            const auto operation_ref = GlobalDfgNodeRef{graph.function, graph.graph_version, operation.id, true};
            const auto path_certainty = operation.low_pcode.opcode == PcodeOpcode::load &&
                                                operation_role(operation.low_pcode.opcode, ordinal) ==
                                                    GlobalDfgValueFlowRole::address
                                            ? GlobalDfgProofState::may : certainty;
            for (const auto& mapping : mappings) {
                if (mapping.precision == GlobalDfgValueFlowPrecision::unresolved) {
                    result.incomplete = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "unsupported_value_transfer";
                    const auto affected_range = is_forward ? mapping.destination : mapping.source;
                    record_frontier(operation_ref, {affected_range}, "unsupported_value_transfer", guard,
                                    current.call_chain, GlobalDfgProofState::unknown);
                }
                const auto flow_source = mapping.semantics == GlobalDfgValueFlowSemantics::constant_fill
                                             ? std::optional<GlobalDfgNodeRef>{}
                                             : std::optional<GlobalDfgNodeRef>{source};
                add_transition(flow_source, destination, mapping, operation_ref,
                               static_cast<std::uint32_t>(ordinal),
                               operation_role(operation.low_pcode.opcode, ordinal),
                               guard, path_certainty, current.call_chain, pending_states);
            }
        };

        if (forward) {
            for (const auto& use : value->uses) {
                if (use.consumer_is_value) {
                    const auto consumer = find_value(graph, use.consumer);
                    if (consumer == graph.values.end() || use.input_ordinal >= consumer->inputs.size())
                        continue;
                    if (consumer->kind == GlobalDfgValueKind::phi) {
                        if (use.input_ordinal >= consumer->phi_incoming_edges.size())
                            continue;
                        const auto edge = std::ranges::find(graph.cfg_edges,
                                                            consumer->phi_incoming_edges[use.input_ordinal],
                                                            &GlobalDfgCfgEdge::id);
                        if (edge == graph.cfg_edges.end()) {
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "missing_phi_edge";
                            continue;
                        }
                        auto guard = join_guard(current.guard, edge->guard_expression);
                        if (edge->is_back_edge || edge->predicate == GlobalDfgEdgePredicate::unknown) {
                            guard = "unknown(phi_edge_guard)";
                            result.incomplete = true;
                        }
                        const GlobalDfgNodeRef destination{graph.function, graph.graph_version, consumer->id, false};
                        const auto width = checked_width(consumer->storage);
                        if (!width)
                            continue;
                        for (const auto& range : current.ranges) {
                            const auto end = std::min(range.end_bit, *width);
                            const auto begin = std::min(range.begin_bit, end);
                            if (begin < end)
                                add_transition(current.value, destination,
                                               Mapping{{begin, end}, {begin, end},
                                                       GlobalDfgValueFlowSemantics::exact_identity,
                                                       GlobalDfgValueFlowPrecision::exact_mapping,
                                                       "MULTIEQUAL selects this value on its incoming CFG edge"},
                                               {}, static_cast<std::uint32_t>(use.input_ordinal),
                                               GlobalDfgValueFlowRole::payload, guard,
                                               edge->predicate == GlobalDfgEdgePredicate::unconditional
                                                   ? GlobalDfgProofState::must : GlobalDfgProofState::may,
                                               current.call_chain, pending);
                        }
                    } else if (consumer->kind == GlobalDfgValueKind::register_composition &&
                               consumer->register_composition && consumer->storage) {
                        const auto full = *consumer->storage;
                        const auto write = *consumer->register_composition;
                        if (write.written_storage.space != full.space || write.written_storage.offset < full.offset)
                            continue;
                        const auto relative = write.written_storage.offset - full.offset;
                        if (relative > std::numeric_limits<std::uint32_t>::max() / 8U ||
                            write.written_storage.size > std::numeric_limits<std::uint32_t>::max() / 8U)
                            continue;
                        const auto changed_begin = static_cast<std::uint32_t>(relative * 8U);
                        const auto changed_end = changed_begin + write.written_storage.size * 8U;
                        const GlobalDfgNodeRef destination{graph.function, graph.graph_version, consumer->id, false};
                        const bool is_written_input = use.input_ordinal + 1U == consumer->inputs.size();
                        for (const auto& range : current.ranges) {
                            if (is_written_input) {
                                const auto begin = std::max(range.begin_bit, changed_begin);
                                const auto end = std::min(range.end_bit, changed_end);
                                if (begin < end)
                                    add_transition(current.value, destination,
                                                   Mapping{{begin - changed_begin, end - changed_begin}, {begin, end},
                                                           GlobalDfgValueFlowSemantics::extraction_or_composition,
                                                           GlobalDfgValueFlowPrecision::exact_mapping,
                                                           "Register write replaces only the declared storage range"},
                                                   {}, static_cast<std::uint32_t>(use.input_ordinal),
                                                   GlobalDfgValueFlowRole::payload, current.guard, current.certainty,
                                                   current.call_chain, pending);
                            } else if (write.mode == GlobalDfgRegisterWriteMode::preserve_unwritten_bits) {
                                const std::array<GlobalDfgBitRange, 2> preserved{
                                    GlobalDfgBitRange{range.begin_bit, std::min(range.end_bit, changed_begin)},
                                    GlobalDfgBitRange{std::max(range.begin_bit, changed_end), range.end_bit}};
                                for (const auto& part : preserved)
                                    if (part.begin_bit < part.end_bit)
                                        add_transition(current.value, destination,
                                                       Mapping{part, part, GlobalDfgValueFlowSemantics::exact_identity,
                                                               GlobalDfgValueFlowPrecision::exact_mapping,
                                                               "Register composition preserves bits outside its write"},
                                                       {}, static_cast<std::uint32_t>(use.input_ordinal),
                                                       GlobalDfgValueFlowRole::payload, current.guard,
                                                       current.certainty, current.call_chain, pending);
                            }
                        }
                    }
                    continue;
                }
                const auto operation = find_operation(graph, use.consumer);
                if (operation == graph.operations.end())
                    continue;
                if (operation->low_pcode.opcode == PcodeOpcode::store && use.input_ordinal == 2U) {
                    const auto width = checked_width(std::optional<StorageLocation>{operation->low_pcode.inputs[2]});
                    if (!width)
                        continue;
                    const GlobalDfgNodeRef operation_ref{graph.function, graph.graph_version, operation->id, true};
                    for (const auto& range : current.ranges)
                        if (range.end_bit <= *width)
                            add_transition(current.value, operation_ref,
                                           Mapping{range, range, GlobalDfgValueFlowSemantics::exact_identity,
                                                   GlobalDfgValueFlowPrecision::exact_mapping,
                                                   "STORE consumes these payload bits; the address is a separate role"},
                                           operation_ref, static_cast<std::uint32_t>(use.input_ordinal),
                                           GlobalDfgValueFlowRole::payload, current.guard, current.certainty,
                                           current.call_chain, pending);
                    continue;
                }
                if (!operation->output)
                    continue;
                const auto output = find_value(graph, *operation->output);
                if (output == graph.values.end())
                    continue;
                cross_operation(current.value, GlobalDfgNodeRef{graph.function, graph.graph_version, output->id, false},
                                *operation, use.input_ordinal, current.ranges, true, pending);
            }

            // Sparse call-effect nodes are post-call values, so ordinary local use lists omit their preserved
            // pre-call source. Reconstruct only ABI-proven preservation edges whose exact reaching value is this
            // state; this lets a live nonvolatile pointer keep flowing across an intervening call without treating
            // every CALL as a transparent COPY.
            if (value->storage && value->storage->space.name() == "register") {
                const auto graph_key = function_key(graph.function) + "/" + std::to_string(graph.graph_version);
                auto [graph_effects, graph_was_indexed] = call_effects_by_graph_and_storage.try_emplace(graph_key);
                if (graph_was_indexed) {
                    for (const auto& candidate : graph.values) {
                        if (candidate.kind == GlobalDfgValueKind::call_effect && candidate.storage &&
                            candidate.call_site && candidate.defining_operation &&
                            candidate.storage->space.name() == "register")
                            graph_effects->second[storage_key(*candidate.storage)].push_back(candidate.id);
                    }
                }
                const auto indexed_effects = graph_effects->second.find(storage_key(*value->storage));
                if (indexed_effects != graph_effects->second.end()) {
                    for (const auto effect_id : indexed_effects->second) {
                    const auto effect_value = find_value(graph, effect_id);
                    if (effect_value == graph.values.end() || effect_value->id == current.value.id)
                        continue;
                    const auto& effect = *effect_value;
                    const auto call = locate_call_locked(*effect.call_site);
                    if (!call.boundary || !call.graph ||
                        function_key(call.graph->function) != function_key(graph.function) ||
                        call.graph->graph_version != graph.graph_version)
                        continue;

                    auto [target_cache, target_was_resolved] =
                        preserved_targets_by_call.try_emplace(*effect.call_site);
                    if (target_was_resolved)
                        target_cache->second = target_keys_locked(*effect.call_site, *call.boundary, &policy.query);
                    const auto& [targets, residual, target_revision] = target_cache->second;
                    static_cast<void>(target_revision);
                    if (targets.empty())
                        continue;

                    // A merged call effect can receive the old state only along target alternatives that preserve
                    // this exact storage range. Keep each target as a guarded route and leave other effects opaque.
                    for (const auto& target_key : targets) {
                        const auto target = functions_.find(target_key);
                        if (target == functions_.end() || !target->second->calling_convention_profile)
                            continue;
                        const auto [is_return_register, is_preserved_register] = convention_register_effect(
                            *target->second->calling_convention_profile, *effect.storage);
                        if (is_return_register || !is_preserved_register)
                            continue;

                        const auto incoming_key = *effect.call_site + "/" + storage_key(*effect.storage) + "/" +
                                                  std::to_string(current.call_chain.size());
                        auto [incoming_cache, incoming_was_resolved] =
                            preserved_inputs_by_call_and_depth.try_emplace(incoming_key);
                        if (incoming_was_resolved) {
                            std::set<std::string> active_calls;
                            const auto incoming = resolve_local_locked(
                                graph,
                                GlobalDfgProgramPoint{call.boundary->operation, GlobalDfgPointPosition::before,
                                                      graph.graph_version},
                                GlobalDfgLocation{*effect.storage, false, {}}, policy.query, active_calls,
                                current.call_chain.size());
                            if (incoming)
                                incoming_cache->second.first = *incoming;
                        }
                        auto& [incoming_result, incoming_states_charged] = incoming_cache->second;
                        if (!incoming_result)
                            continue;
                        if (!incoming_states_charged) {
                            const auto remaining_states = policy.query.maximum_visited_states -
                                std::min(result.visited_states, policy.query.maximum_visited_states);
                            if (incoming_result->visited_states > remaining_states) {
                                result.incomplete = true;
                                if (result.incomplete_reason.empty())
                                    result.incomplete_reason = "value_flow_state_budget";
                                record_frontier(GlobalDfgNodeRef{graph.function, graph.graph_version,
                                                                call.boundary->operation, true},
                                                current.ranges, result.incomplete_reason, current.guard,
                                                current.call_chain, GlobalDfgProofState::unknown);
                                continue;
                            }
                            result.visited_states += incoming_result->visited_states;
                            incoming_states_charged = true;
                        }
                        const auto& incoming = *incoming_result;

                        for (const auto& alternative : incoming.alternatives) {
                            if (alternative.value.function != std::optional<recode::core::FunctionKey>{graph.function} ||
                                alternative.value.graph_version != graph.graph_version ||
                                alternative.value.value_id != std::optional<GlobalDfgId>{current.value.id})
                                continue;
                            const auto effect_width = checked_width(effect.storage);
                            if (!effect_width || *effect_width != *current_width)
                                continue;

                            auto guard = join_guard(current.guard, "target(" + target_key + ")");
                            guard = join_guard(guard, alternative.guard);
                            auto certainty = current.certainty;
                            if (alternative.certainty == GlobalDfgProofState::unknown || residual ||
                                incoming.has_unresolved_remainder ||
                                targets.size() != 1U)
                                certainty = GlobalDfgProofState::may;
                            else if (alternative.certainty == GlobalDfgProofState::may)
                                certainty = GlobalDfgProofState::may;
                            const auto call_guard = graph.operation_guards.find(call.boundary->operation);
                            if (call_guard != graph.operation_guards.end()) {
                                guard = join_guard(guard, call_guard->second.expression);
                                if (!call_guard->second.complete)
                                    certainty = GlobalDfgProofState::unknown;
                            }
                            if (incoming.has_unresolved_remainder) {
                                result.incomplete = true;
                                if (result.incomplete_reason.empty())
                                    result.incomplete_reason = incoming.incomplete_reason.empty()
                                                                   ? "preserved_input_lookup_incomplete"
                                                                   : incoming.incomplete_reason;
                                record_frontier(GlobalDfgNodeRef{graph.function, graph.graph_version,
                                                                call.boundary->operation, true},
                                                current.ranges, result.incomplete_reason, guard,
                                                current.call_chain, GlobalDfgProofState::unknown);
                            }

                            auto route = current.call_chain;
                            if (std::ranges::find(route, *effect.call_site) == route.end())
                                route.push_back(*effect.call_site);
                            const GlobalDfgNodeRef call_witness{
                                graph.function, graph.graph_version, call.boundary->operation, true};
                            const GlobalDfgNodeRef destination{
                                graph.function, graph.graph_version, effect.id, false};
                            for (const auto& range : current.ranges) {
                                if (range.end_bit > *effect_width)
                                    continue;
                                add_transition(current.value, destination,
                                               Mapping{range, range,
                                                       GlobalDfgValueFlowSemantics::exact_identity,
                                                       GlobalDfgValueFlowPrecision::exact_mapping,
                                                       "ABI-preserved register state crosses this CALL unchanged"},
                                               call_witness, {}, GlobalDfgValueFlowRole::payload, guard, certainty,
                                               route, pending);
                            }
                        }

                        // A listed preserving target remains useful evidence when the target set is open, but the
                        // unresolved alternative must stay visible to clients as a separate traversal frontier.
                        if (residual) {
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "residual_call_target";
                            record_frontier(GlobalDfgNodeRef{graph.function, graph.graph_version,
                                                            call.boundary->operation, true},
                                            current.ranges, "residual_call_target",
                                            join_guard(current.guard, "target(unknown)"), current.call_chain,
                                            GlobalDfgProofState::unknown);
                        }
                    }
                    }
                }
            }
        } else {
            if (value->kind == GlobalDfgValueKind::operation_output && value->defining_operation) {
                const auto operation = find_operation(graph, *value->defining_operation);
                if (operation != graph.operations.end()) {
                    if (operation->low_pcode.opcode == PcodeOpcode::load) {
                        const GlobalDfgNodeRef load_ref{graph.function, graph.graph_version, operation->id, true};
                        const bool has_memory_predecessor = std::ranges::any_of(raw_slice.edges, [&](const auto& edge) {
                            return edge.kind == GlobalDfgEdgeKind::memory_content && edge.dependent == load_ref;
                        });
                        if (!has_memory_predecessor) {
                            GlobalDfgValueFlowTransition frontier;
                            frontier.destination = current.value;
                            frontier.destination_ranges = current.ranges;
                            frontier.semantics = GlobalDfgValueFlowSemantics::unresolved_dependency;
                            frontier.precision = GlobalDfgValueFlowPrecision::unresolved;
                            frontier.role = GlobalDfgValueFlowRole::payload;
                            frontier.operation = PcodeOpcode::load;
                            frontier.guard = current.guard;
                            frontier.certainty = GlobalDfgProofState::unknown;
                            frontier.call_chain = current.call_chain;
                            frontier.witnesses.push_back(load_ref);
                            frontier.detail = "LOAD is a memory-content frontier until a range-aware predecessor is proven";
                            if (std::ranges::none_of(result.transitions, [&](const auto& existing) {
                                    return !existing.source && existing.destination == frontier.destination &&
                                           existing.destination_ranges == frontier.destination_ranges &&
                                           existing.operation == frontier.operation;
                                }))
                                result.transitions.push_back(std::move(frontier));
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "unresolved_memory_content_range";
                        }
                    } else {
                        for (std::size_t ordinal = 0; ordinal < operation->inputs.size(); ++ordinal) {
                            const auto input = find_value(graph, operation->inputs[ordinal]);
                            if (input == graph.values.end())
                                continue;
                            const bool selector_input =
                                ((operation->low_pcode.opcode == PcodeOpcode::int_left ||
                                  operation->low_pcode.opcode == PcodeOpcode::int_right ||
                                  operation->low_pcode.opcode == PcodeOpcode::int_sright ||
                                  operation->low_pcode.opcode == PcodeOpcode::subpiece) && ordinal == 1U);
                            if (selector_input && !policy.include_selector_dependencies)
                                continue;
                            cross_operation(GlobalDfgNodeRef{graph.function, graph.graph_version, input->id, false},
                                            current.value, *operation, ordinal, current.ranges, false, pending);
                        }
                    }
                }
            } else if (value->kind == GlobalDfgValueKind::phi) {
                for (std::size_t ordinal = 0; ordinal < value->inputs.size(); ++ordinal) {
                    const auto input = find_value(graph, value->inputs[ordinal]);
                    if (input == graph.values.end())
                        continue;
                    auto guard = current.guard;
                    auto certainty = GlobalDfgProofState::may;
                    if (ordinal < value->phi_incoming_edges.size()) {
                        const auto edge = std::ranges::find(graph.cfg_edges, value->phi_incoming_edges[ordinal],
                                                            &GlobalDfgCfgEdge::id);
                        if (edge == graph.cfg_edges.end()) {
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "missing_phi_edge";
                            continue;
                        }
                        guard = join_guard(guard, edge->guard_expression);
                        certainty = edge->predicate == GlobalDfgEdgePredicate::unconditional
                                        ? GlobalDfgProofState::must : GlobalDfgProofState::may;
                        if (edge->is_back_edge || edge->predicate == GlobalDfgEdgePredicate::unknown) {
                            guard = "unknown(phi_edge_guard)";
                            result.incomplete = true;
                        }
                    }
                    const auto width = checked_width(input->storage);
                    if (!width)
                        continue;
                    for (const auto& range : current.ranges) {
                        const auto end = std::min(range.end_bit, *width);
                        const auto begin = std::min(range.begin_bit, end);
                        if (begin < end)
                            add_transition(GlobalDfgNodeRef{graph.function, graph.graph_version, input->id, false},
                                           current.value,
                                           Mapping{{begin, end}, {begin, end},
                                                   GlobalDfgValueFlowSemantics::exact_identity,
                                                   GlobalDfgValueFlowPrecision::exact_mapping,
                                                   "MULTIEQUAL input is selected on this exact CFG edge"},
                                           {}, static_cast<std::uint32_t>(ordinal),
                                           GlobalDfgValueFlowRole::payload, guard, certainty,
                                           current.call_chain, pending);
                    }
                }
            } else if (value->kind == GlobalDfgValueKind::register_composition &&
                       value->register_composition && value->storage) {
                const auto full = *value->storage;
                const auto write = *value->register_composition;
                if (write.written_storage.space == full.space && write.written_storage.offset >= full.offset) {
                    const auto relative = write.written_storage.offset - full.offset;
                    if (relative <= std::numeric_limits<std::uint32_t>::max() / 8U &&
                        write.written_storage.size <= std::numeric_limits<std::uint32_t>::max() / 8U) {
                        const auto changed_begin = static_cast<std::uint32_t>(relative * 8U);
                        const auto changed_end = changed_begin + write.written_storage.size * 8U;
                        for (std::size_t ordinal = 0; ordinal < value->inputs.size(); ++ordinal) {
                            const auto input = find_value(graph, value->inputs[ordinal]);
                            if (input == graph.values.end())
                                continue;
                            if (ordinal + 1U == value->inputs.size()) {
                                for (const auto& range : current.ranges) {
                                    const auto begin = std::max(range.begin_bit, changed_begin);
                                    const auto end = std::min(range.end_bit, changed_end);
                                    if (begin < end)
                                        add_transition(GlobalDfgNodeRef{graph.function, graph.graph_version,
                                                                       input->id, false},
                                                       current.value,
                                                       Mapping{{begin - changed_begin, end - changed_begin}, {begin, end},
                                                               GlobalDfgValueFlowSemantics::extraction_or_composition,
                                                               GlobalDfgValueFlowPrecision::exact_mapping,
                                                               "Narrow write supplies only its declared destination slice"},
                                                       {}, static_cast<std::uint32_t>(ordinal),
                                                       GlobalDfgValueFlowRole::payload, current.guard,
                                                       current.certainty, current.call_chain, pending);
                                }
                            } else if (write.mode == GlobalDfgRegisterWriteMode::preserve_unwritten_bits) {
                                for (const auto& range : current.ranges) {
                                    const std::array<GlobalDfgBitRange, 2> preserved{
                                        GlobalDfgBitRange{range.begin_bit, std::min(range.end_bit, changed_begin)},
                                        GlobalDfgBitRange{std::max(range.begin_bit, changed_end), range.end_bit}};
                                    for (const auto& part : preserved)
                                        if (part.begin_bit < part.end_bit)
                                            add_transition(GlobalDfgNodeRef{graph.function, graph.graph_version,
                                                                           input->id, false},
                                                           current.value,
                                                           Mapping{part, part,
                                                                   GlobalDfgValueFlowSemantics::exact_identity,
                                                                   GlobalDfgValueFlowPrecision::exact_mapping,
                                                                   "Unwritten register bits remain from the previous value"},
                                                           {}, static_cast<std::uint32_t>(ordinal),
                                                           GlobalDfgValueFlowRole::payload, current.guard,
                                                           current.certainty, current.call_chain, pending);
                                }
                            }
                        }
                    }
                }
            }
        }

        for (const auto& [key, load_flow] : memory_load_flows) {
            static_cast<void>(key);
            const bool is_selected_load_output = !forward && load_flow.output == current.value;
            if (!is_selected_load_output && !forward)
                continue;
            if (!load_flow.resolved) {
                if (is_selected_load_output) {
                    for (const auto& range : current.ranges) {
                        Mapping unresolved{{0U, 0U}, range,
                                           GlobalDfgValueFlowSemantics::unresolved_dependency,
                                           GlobalDfgValueFlowPrecision::unresolved,
                                           "LOAD memory fragments could not be resolved to a scalar bit layout"};
                        add_transition({}, current.value, std::move(unresolved), load_flow.operation, {},
                                       GlobalDfgValueFlowRole::payload, current.guard,
                                       GlobalDfgProofState::unknown, current.call_chain, pending);
                    }
                    result.incomplete = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "unresolved_memory_content_range";
                }
                continue;
            }
            const auto load_owner = functions_.find(function_key(load_flow.output.function));
            if (load_owner == functions_.end() ||
                load_owner->second->graph_version != load_flow.output.graph_version)
                continue;
            const auto load_value = find_value(*load_owner->second, load_flow.output.id);
            const auto load_operation = find_operation(*load_owner->second, load_flow.operation.id);
            if (load_value == load_owner->second->values.end() || load_operation == load_owner->second->operations.end() ||
                !load_value->storage || !load_operation->memory_access)
                continue;
            const auto load_access = find_memory_access(*load_owner->second, *load_operation->memory_access);
            const auto load_width = checked_width(load_value->storage);
            if (load_access == load_owner->second->memory_accesses.end() || !load_width)
                continue;

            for (const auto& alternative : load_flow.resolution.alternatives) {
                if (alternative.value.memory_components.empty() && alternative.value.value_id &&
                    alternative.value.function && alternative.value.graph_version) {
                    const GlobalDfgNodeRef source_ref{*alternative.value.function,
                                                      *alternative.value.graph_version,
                                                      *alternative.value.value_id, false};
                    const auto source_graph = functions_.find(function_key(source_ref.function));
                    if (source_graph != functions_.end() &&
                        source_graph->second->graph_version == source_ref.graph_version) {
                        const auto source_value = find_value(*source_graph->second, source_ref.id);
                        const auto source_width = source_value == source_graph->second->values.end()
                                                      ? std::nullopt : checked_width(source_value->storage);
                        if (source_width && *source_width == *load_width &&
                            (is_selected_load_output || source_ref == current.value)) {
                            auto identities = linear_mappings(
                                current.ranges, 0U, 0U, *load_width,
                                GlobalDfgValueFlowSemantics::exact_identity,
                                "Equal-width whole memory transfer preserves scalar value bits", forward);
                            for (auto& identity : identities) {
                                const auto route_iterator = std::ranges::find_if(
                                    load_flow.routes, [&](const auto& candidate) {
                                        return std::ranges::find(alternative.provenance, candidate.dependency) !=
                                               alternative.provenance.end();
                                    });
                                const auto route = route_iterator == load_flow.routes.end()
                                                       ? std::optional<GlobalDfgSliceEdge>{}
                                                       : std::optional<GlobalDfgSliceEdge>{*route_iterator};
                                const auto certainty = route && route->certainty == GlobalDfgProofState::must &&
                                                               alternative.certainty == GlobalDfgProofState::must
                                                           ? current.certainty
                                                           : GlobalDfgProofState::may;
                                auto guard = join_guard(current.guard, alternative.guard);
                                if (route)
                                    guard = join_guard(guard, route->guard);
                                add_transition(source_ref, load_flow.output, std::move(identity),
                                               load_flow.operation, {}, GlobalDfgValueFlowRole::payload,
                                               std::move(guard), certainty,
                                               route ? route->call_chain : current.call_chain, pending,
                                               route ? std::vector<GlobalDfgNodeRef>{route->dependency}
                                                     : std::vector<GlobalDfgNodeRef>{});
                            }
                        }
                    }
                }
                for (const auto& component : alternative.value.memory_components) {
                    const auto source_graph = functions_.find(function_key(component.source_value.function));
                    if (source_graph == functions_.end() ||
                        source_graph->second->graph_version != component.source_value.graph_version)
                        continue;
                    const auto source_value = find_value(*source_graph->second, component.source_value.id);
                    const auto source_width = source_value == source_graph->second->values.end()
                                                  ? std::nullopt : checked_width(source_value->storage);
                    if (!source_width)
                        continue;
                    if (component.source_byte_offset > source_value->storage->size ||
                        component.destination_byte_offset > load_access->size_bytes ||
                        component.size_bytes > source_value->storage->size - component.source_byte_offset ||
                        component.size_bytes > load_access->size_bytes - component.destination_byte_offset ||
                        component.size_bytes == 0U)
                        continue;

                    std::vector<GlobalDfgNodeRef> store_witnesses;
                    std::optional<GlobalDfgSliceEdge> selected_route;
                    if (component.source_store)
                        store_witnesses.push_back(*component.source_store);
                    for (const auto& route : load_flow.routes) {
                        if (!route.dependency.is_operation)
                            continue;
                        if (component.source_store && route.dependency != *component.source_store)
                            continue;
                        const auto store_graph = functions_.find(function_key(route.dependency.function));
                        if (store_graph == functions_.end() ||
                            store_graph->second->graph_version != route.dependency.graph_version)
                            continue;
                        const auto store_operation = find_operation(*store_graph->second, route.dependency.id);
                        if (store_operation == store_graph->second->operations.end() ||
                            store_operation->low_pcode.opcode != PcodeOpcode::store ||
                            store_operation->inputs.size() < 3U ||
                            store_operation->inputs[2] != component.source_value.id ||
                            route.dependency.function != component.source_value.function ||
                            route.dependency.graph_version != component.source_value.graph_version)
                            continue;
                        if (std::ranges::find(store_witnesses, route.dependency) == store_witnesses.end())
                            store_witnesses.push_back(route.dependency);
                        if (std::ranges::find(alternative.provenance, route.dependency) !=
                            alternative.provenance.end()) {
                            selected_route = route;
                            break;
                        }
                    }
                    if (!selected_route && !load_flow.routes.empty())
                        continue;
                    if (forward && component.source_value != current.value)
                        continue;
                    if (!forward && !is_selected_load_output)
                        continue;

                    const auto source_bytes = source_value->storage->size;
                    const auto destination_bytes = load_access->size_bytes;
                    const bool whole_transfer = component.source_byte_offset == 0U &&
                                                component.destination_byte_offset == 0U &&
                                                component.size_bytes == source_bytes &&
                                                component.size_bytes == destination_bytes &&
                                                *source_width == *load_width;
                    const bool byte_order_known = source_graph->second->memory_big_endian &&
                                                  load_owner->second->memory_big_endian &&
                                                  source_graph->second->memory_big_endian ==
                                                      load_owner->second->memory_big_endian;
                    std::vector<Mapping> mappings;
                    if (whole_transfer || byte_order_known) {
                        const bool big_endian = whole_transfer
                                                    ? false
                                                    : *load_owner->second->memory_big_endian;
                        const auto source_byte_offset = big_endian
                                                            ? source_bytes - component.source_byte_offset -
                                                                  component.size_bytes
                                                            : component.source_byte_offset;
                        const auto destination_byte_offset = big_endian
                                                                 ? destination_bytes -
                                                                       component.destination_byte_offset -
                                                                       component.size_bytes
                                                                 : component.destination_byte_offset;
                        mappings = linear_mappings(current.ranges, source_byte_offset * 8U,
                                                   destination_byte_offset * 8U, component.size_bytes * 8U,
                                                   whole_transfer
                                                       ? GlobalDfgValueFlowSemantics::exact_identity
                                                       : GlobalDfgValueFlowSemantics::extraction_or_composition,
                                                   whole_transfer
                                                       ? "Equal-width whole memory transfer preserves scalar bit identity"
                                                       : "Memory fragment projected through explicit byte order",
                                                   forward);
                    } else {
                        for (const auto& range : current.ranges) {
                            if (forward) {
                                const auto begin = std::min(range.begin_bit, *source_width);
                                const auto end = std::min(range.end_bit, *source_width);
                                if (begin < end)
                                    mappings.push_back(Mapping{{begin, end}, {0U, *load_width},
                                                               GlobalDfgValueFlowSemantics::unresolved_dependency,
                                                               GlobalDfgValueFlowPrecision::unresolved,
                                                               "Partial memory projection needs explicit target byte order"});
                            } else {
                                const auto begin = std::min(range.begin_bit, *load_width);
                                const auto end = std::min(range.end_bit, *load_width);
                                if (begin < end)
                                    mappings.push_back(Mapping{{0U, *source_width}, {begin, end},
                                                               GlobalDfgValueFlowSemantics::unresolved_dependency,
                                                               GlobalDfgValueFlowPrecision::unresolved,
                                                               "Partial memory projection needs explicit target byte order"});
                            }
                        }
                    }
                    if (mappings.empty())
                        continue;
                    auto witnesses = store_witnesses;
                    if (alternative.value.memory_components.size() > 1U && !selected_route)
                        witnesses.clear();
                    auto guard = join_guard(current.guard, alternative.guard);
                    if (selected_route)
                        guard = join_guard(guard, selected_route->guard);
                    // Memory resolution has exact reaching-store provenance; the coarser dependency slice may mark
                    // that same known-address edge as May, so retain the resolver's Must fact only when it names it.
                    const bool exact_store_is_in_resolver_provenance =
                        component.source_store && alternative.certainty == GlobalDfgProofState::must &&
                        std::ranges::find(alternative.provenance, *component.source_store) !=
                            alternative.provenance.end();
                    const bool route_is_proven = !selected_route ||
                                                 selected_route->certainty == GlobalDfgProofState::must ||
                                                 exact_store_is_in_resolver_provenance;
                    const auto certainty = alternative.certainty == GlobalDfgProofState::must && route_is_proven
                                               ? current.certainty
                                               : GlobalDfgProofState::may;
                    for (auto& mapping : mappings) {
                        if (mapping.precision == GlobalDfgValueFlowPrecision::unresolved) {
                            result.incomplete = true;
                            if (result.incomplete_reason.empty())
                                result.incomplete_reason = "memory_byte_order_unavailable";
                        }
                        add_transition(component.source_value, load_flow.output, std::move(mapping),
                                      load_flow.operation, {}, GlobalDfgValueFlowRole::payload, guard, certainty,
                                      selected_route ? selected_route->call_chain : current.call_chain, pending,
                                      witnesses);
                    }
                }
                if (is_selected_load_output && alternative.value.memory_reaches_entry) {
                    for (const auto& range : current.ranges) {
                        Mapping unknown{{0U, 0U}, range,
                                        GlobalDfgValueFlowSemantics::unresolved_dependency,
                                        GlobalDfgValueFlowPrecision::unresolved,
                                        "Uncovered memory bytes retain the incoming function memory state"};
                        add_transition({}, load_flow.output, std::move(unknown), load_flow.operation, {},
                                       GlobalDfgValueFlowRole::payload,
                                       join_guard(current.guard, alternative.guard), GlobalDfgProofState::unknown,
                                       current.call_chain, pending);
                    }
                    result.incomplete = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = load_flow.resolution.incomplete_reason.empty()
                                                       ? "unresolved_memory_content_range"
                                                       : load_flow.resolution.incomplete_reason;
                }
            }
            if (is_selected_load_output && load_flow.resolution.has_unresolved_remainder) {
                result.incomplete = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = load_flow.resolution.incomplete_reason.empty()
                                                   ? "unresolved_memory_content_range"
                                                   : load_flow.resolution.incomplete_reason;
                for (const auto& range : current.ranges) {
                    Mapping unresolved{{0U, 0U}, range,
                                       GlobalDfgValueFlowSemantics::unresolved_dependency,
                                       GlobalDfgValueFlowPrecision::unresolved,
                                       "The load has an unresolved memory alternative"};
                    add_transition({}, load_flow.output, std::move(unresolved), load_flow.operation, {},
                                   GlobalDfgValueFlowRole::payload, current.guard,
                                   GlobalDfgProofState::unknown, current.call_chain, pending);
                }
            }
        }

        /// Represents one still-hidden operation point while composing a CALL/RETURN relation path.
        /// @param endpoint Next canonical operation or value reached along one resolver-produced path.
        /// @param guard Conjunction of the guards seen along the path so far.
        /// @param certainty Least proof state among the path's call-boundary edges.
        /// @param call_chain Ordered, deduplicated invocation identities carried by those edges.
        /// @param witnesses Canonical operation nodes retained as evidence for the collapsed relation.
        struct CallBoundaryTrace final {
            /// Current path endpoint; operation endpoints are traversal-only and never become synthetic values.
            GlobalDfgNodeRef endpoint;
            /// Data-flow role fixed by the first boundary; argument and return routes cannot be spliced together.
            GlobalDfgEdgeKind relation_kind{GlobalDfgEdgeKind::unknown_external};
            /// Path predicate accumulated without discarding unknown guard information.
            std::string guard;
            /// Path confidence accumulated independently from range-map precision.
            GlobalDfgProofState certainty{GlobalDfgProofState::must};
            /// Call-site route identifying which invocation chain established the relation.
            std::vector<GlobalDfgCallSiteId> call_chain;
            /// CALL, CALLIND, or tail-call operations explaining this transparent boundary transition.
            std::vector<GlobalDfgNodeRef> witnesses;
        };
        /// Accepts only interprocedural value relations; a return-address continuation is control, not payload.
        /// @param kind Canonical dependency edge category being considered for a hidden call relay.
        /// @return True for argument and call-effect edges, which must remain separate route families.
        const auto is_call_relation = [](GlobalDfgEdgeKind kind) {
            return kind == GlobalDfgEdgeKind::call_argument_binding || kind == GlobalDfgEdgeKind::call_effect;
        };
        /// Combines certainty while preserving the distinction between a possible path and unknown proof.
        /// @param left Certainty accumulated before the edge.
        /// @param right Certainty attached to the new edge.
        /// @return Must only when both pieces are Must; otherwise May or Unknown as appropriate.
        const auto join_certainty = [](GlobalDfgProofState left, GlobalDfgProofState right) {
            using recode::core::contracts::GlobalDfgProofState;
            if (left == GlobalDfgProofState::unknown || right == GlobalDfgProofState::unknown)
                return GlobalDfgProofState::unknown;
            if (left == GlobalDfgProofState::may || right == GlobalDfgProofState::may)
                return GlobalDfgProofState::may;
            if (left == GlobalDfgProofState::proven_no || right == GlobalDfgProofState::proven_no)
                return GlobalDfgProofState::proven_no;
            return GlobalDfgProofState::must;
        };
        /// Adds one edge's guard, call-site path, confidence, and operation evidence to a bounded trace.
        /// @param trace Current partial interprocedural relation path.
        /// @param edge Canonical slice edge with the same argument/return role as the initial boundary.
        /// @return Updated path state with all non-value evidence retained.
        const auto append_call_evidence = [&](CallBoundaryTrace trace, const GlobalDfgSliceEdge& edge) {
            // A CALL operation is a shared control boundary, not a data identity between its argument and result.
            // Keeping this route role fixed prevents a return query from jumping onto an unrelated input binding.
            if (edge.kind != trace.relation_kind)
                return trace;
            trace.guard = join_guard(trace.guard, edge.guard);
            trace.certainty = join_certainty(trace.certainty, edge.certainty);
            for (const auto& site : edge.call_chain)
                if (std::ranges::find(trace.call_chain, site) == trace.call_chain.end())
                    trace.call_chain.push_back(site);
            for (const auto* endpoint : {&edge.dependency, &edge.dependent})
                if (endpoint->is_operation &&
                    std::ranges::find(trace.witnesses, *endpoint) == trace.witnesses.end())
                    trace.witnesses.push_back(*endpoint);
            return trace;
        };

        // The slice may route a return through one or more CALL operation nodes, especially through transit-only
        // functions. Collapse only those resolver-labeled edges into one value-to-value transition; retain every
        // original CALL operation as a witness and never invent an operation-output SSA value for the relay.
        std::vector<CallBoundaryTrace> boundary_pending;
        for (const auto& edge : raw_slice.edges) {
            if (!is_call_relation(edge.kind))
                continue;
            const auto& from = forward ? edge.dependency : edge.dependent;
            const auto& to = forward ? edge.dependent : edge.dependency;
            if (from == current.value && to != current.value)
                boundary_pending.push_back(append_call_evidence(
                    CallBoundaryTrace{to, edge.kind, current.guard, current.certainty, current.call_chain, {}}, edge));
        }
        std::set<std::string> boundary_visited;
        while (!boundary_pending.empty()) {
            auto trace = std::move(boundary_pending.back());
            boundary_pending.pop_back();
            std::string trace_key = function_key(trace.endpoint.function) + "/" +
                                    std::to_string(trace.endpoint.graph_version) + "/" +
                                    std::to_string(trace.endpoint.id) + "/" +
                                    (trace.endpoint.is_operation ? "op/" : "value/") + trace.guard + "/" +
                                    std::to_string(static_cast<unsigned>(trace.certainty));
            for (const auto& site : trace.call_chain)
                trace_key += "/c" + std::to_string(site.size()) + ":" + site;
            for (const auto& witness : trace.witnesses)
                trace_key += "/w" + function_key(witness.function) + ":" + std::to_string(witness.id);
            if (!boundary_visited.insert(std::move(trace_key)).second)
                continue;
            if (boundary_visited.size() > policy.query.maximum_visited_states) {
                result.incomplete = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "value_flow_call_boundary_budget";
                break;
            }
            if (trace.endpoint.is_operation) {
                bool advanced = false;
                for (const auto& edge : raw_slice.edges) {
                    if (!is_call_relation(edge.kind))
                        continue;
                    const auto& from = forward ? edge.dependency : edge.dependent;
                    const auto& to = forward ? edge.dependent : edge.dependency;
                    if (edge.kind == trace.relation_kind && from == trace.endpoint && to != trace.endpoint) {
                        advanced = true;
                        boundary_pending.push_back(append_call_evidence(
                            CallBoundaryTrace{to, trace.relation_kind, trace.guard, trace.certainty, trace.call_chain,
                                              trace.witnesses}, edge));
                    }
                }
                if (!advanced) {
                    // Transit-only ABI state may end at a CALL anchor without a persistent caller SSA value. Keep
                    // the missing endpoint explicit; declaring this route complete would hide a real input frontier.
                    result.incomplete = true;
                    if (result.incomplete_reason.empty())
                        result.incomplete_reason = "call_boundary_value_unmaterialized";
                    for (const auto& range : current.ranges) {
                        Mapping unresolved{{0U, 0U}, range,
                                           GlobalDfgValueFlowSemantics::unresolved_dependency,
                                           GlobalDfgValueFlowPrecision::unresolved,
                                           "CALL relay reached an implicit caller value with no persistent SSA node"};
                        add_transition({}, current.value, std::move(unresolved), trace.endpoint, {},
                                       GlobalDfgValueFlowRole::payload, trace.guard,
                                       GlobalDfgProofState::unknown, trace.call_chain, pending,
                                       trace.witnesses);
                    }
                }
                continue;
            }

            const auto& source = forward ? current.value : trace.endpoint;
            const auto& destination = forward ? trace.endpoint : current.value;
            if (source == destination)
                continue;
            const auto source_graph = functions_.find(function_key(source.function));
            const auto destination_graph = functions_.find(function_key(destination.function));
            if (source_graph == functions_.end() || destination_graph == functions_.end())
                continue;
            const auto source_value = find_value(*source_graph->second, source.id);
            const auto destination_value = find_value(*destination_graph->second, destination.id);
            const auto source_width = source_value == source_graph->second->values.end()
                                          ? std::nullopt : checked_width(source_value->storage);
            const auto destination_width = destination_value == destination_graph->second->values.end()
                                               ? std::nullopt : checked_width(destination_value->storage);
            if (!source_width || !destination_width)
                continue;
            // Direct call-effect edges can already connect a callee value to its caller result without carrying an
            // explicit slice frame. Recover the owning CALL from the persistent call-effect value so the compact
            // transition still has an auditable call-site route and canonical P-code witness.
            const auto remember_call_site = [&](const std::optional<GlobalDfgCallSiteId>& site) {
                if (!site)
                    return;
                if (std::ranges::find(trace.call_chain, *site) == trace.call_chain.end())
                    trace.call_chain.push_back(*site);
                const auto located = locate_call_locked(*site);
                if (located.boundary && located.graph) {
                    const GlobalDfgNodeRef call_witness{located.graph->function, located.graph->graph_version,
                                                        located.boundary->operation, true};
                    if (std::ranges::find(trace.witnesses, call_witness) == trace.witnesses.end())
                        trace.witnesses.push_back(call_witness);
                }
            };
            const auto call_site_candidates = trace.call_chain;
            for (const auto& site : call_site_candidates)
                remember_call_site(std::optional<GlobalDfgCallSiteId>{site});
            remember_call_site(destination_value->call_site);
            remember_call_site(source_value->call_site);
            const auto boundary_candidates = trace.witnesses;
            for (const auto& witness : boundary_candidates) {
                if (!witness.is_operation)
                    continue;
                const auto call_owner = functions_.find(function_key(witness.function));
                if (call_owner == functions_.end() || call_owner->second->graph_version != witness.graph_version)
                    continue;
                const auto boundary = std::ranges::find(call_owner->second->call_boundaries, witness.id,
                                                        &GlobalDfgCallBoundary::operation);
                if (boundary != call_owner->second->call_boundaries.end())
                    remember_call_site(std::optional<GlobalDfgCallSiteId>{boundary->id});
            }
            if (*source_width == *destination_width) {
                auto mappings = linear_mappings(current.ranges, 0U, 0U, *source_width,
                                                GlobalDfgValueFlowSemantics::exact_identity,
                                                "Resolved interprocedural path carries selected value bits unchanged",
                                                forward);
                for (auto& mapping : mappings)
                    add_transition(source, destination, std::move(mapping), {}, {},
                                   GlobalDfgValueFlowRole::payload, trace.guard, trace.certainty,
                                   trace.call_chain, pending, trace.witnesses);
            } else {
                for (const auto& range : current.ranges) {
                    Mapping mapping{forward ? GlobalDfgBitRange{std::min(range.begin_bit, *source_width),
                                                                std::min(range.end_bit, *source_width)}
                                            : GlobalDfgBitRange{0U, *source_width},
                                    forward ? GlobalDfgBitRange{0U, *destination_width}
                                            : GlobalDfgBitRange{std::min(range.begin_bit, *destination_width),
                                                                std::min(range.end_bit, *destination_width)},
                                    GlobalDfgValueFlowSemantics::unresolved_dependency,
                                    GlobalDfgValueFlowPrecision::unresolved,
                                    "Call boundary widths differ; no reviewed subrange map is available"};
                    add_transition(source, destination, std::move(mapping), {}, {},
                                   GlobalDfgValueFlowRole::payload, trace.guard, trace.certainty,
                                   trace.call_chain, pending, trace.witnesses);
                }
                result.incomplete = true;
                if (result.incomplete_reason.empty())
                    result.incomplete_reason = "unmapped_call_range";
            }
        }
    }

    if (result.incomplete &&
        !std::ranges::any_of(result.frontiers, [&](const auto& frontier) {
            return frontier.reason == result.incomplete_reason;
        })) {
        // Preserve the legacy first-reason contract without borrowing context from an unrelated nested frontier.
        record_frontier(root_ref, initial_ranges, result.incomplete_reason);
    }

    /// Orders data references deterministically across function revisions and operation/value namespaces.
    /// @param left First stable graph node.
    /// @param right Second stable graph node.
    /// @return True when left sorts before right.
    const auto node_less = [](const GlobalDfgNodeRef& left, const GlobalDfgNodeRef& right) {
        const auto left_function = function_key(left.function);
        const auto right_function = function_key(right.function);
        if (left_function != right_function)
            return left_function < right_function;
        if (left.graph_version != right.graph_version)
            return left.graph_version < right.graph_version;
        if (left.is_operation != right.is_operation)
            return left.is_operation < right.is_operation;
        return left.id < right.id;
    };
    if (checkpoint) {
        checkpoint->last_page_work_items = page_work_items;
        checkpoint->paused_for_page = paused_for_page;
        checkpoint->work_complete = pending.empty();
    } else {
        std::ranges::sort(result.nodes, node_less);
        result.nodes.erase(std::unique(result.nodes.begin(), result.nodes.end()), result.nodes.end());
        std::ranges::sort(result.transitions, [&](const auto& left, const auto& right) {
            if (left.source && right.source && *left.source != *right.source)
                return node_less(*left.source, *right.source);
            if (left.source.has_value() != right.source.has_value())
                return left.source.has_value();
            if (left.destination != right.destination)
                return node_less(left.destination, right.destination);
            const auto range_key = [](const auto& ranges) {
                std::string key;
                for (const auto& range : ranges)
                    key += std::to_string(range.begin_bit) + ":" + std::to_string(range.end_bit) + ";";
                return key;
            };
            if (range_key(left.destination_ranges) != range_key(right.destination_ranges))
                return range_key(left.destination_ranges) < range_key(right.destination_ranges);
            if (left.semantics != right.semantics)
                return left.semantics < right.semantics;
            return left.guard < right.guard;
        });
        std::ranges::stable_sort(result.frontiers, traversal_frontier_less);
    }
    return result;
}

} // namespace recode::services::global_dfg::detail

export namespace recode::services::global_dfg {

/// Implements the standalone type-independent interprocedural Low P-code graph service.
/// @param options Optional service-wide ABI defaults; per-function inputs may override them.
/// @return One service instance with project-local graph, target, and reverse-caller indexes.
[[nodiscard]] std::shared_ptr<recode::core::contracts::IGlobalDataFlowService> make_global_dfg_service(
    recode::core::contracts::GlobalDfgServiceOptions options = {}) {
    return std::make_shared<recode::services::global_dfg::detail::GlobalDataFlowService>(std::move(options));
}

/// Provides a concrete service type for stack allocation and focused service tests.
using GlobalDataFlowService = recode::services::global_dfg::detail::GlobalDataFlowService;

} // namespace recode::services::global_dfg
