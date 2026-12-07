// Module purpose: This module adapts immutable ReCode project snapshots and canonical providers to the native
// decompiler service. It preserves exact candidate body evidence, captures provenance, and returns read-revision-bound
// artifacts to project and RPC callers.
export module recode.service.decompiler;

import std;
import recode.core;
import recode.observability.telemetry;
import decompiler;
import recode.decompiler;

export namespace recode::services::decompiler::detail {

/// Describes whether generated C source signals a bounded short-flow recovery candidate.
struct ShortFallthroughOutputStatus final {
    /// Whether the source contains any marker that can justify short sequential recovery.
    bool needs_recovery{};
    /// Whether the source contains the native missing-block terminator.
    bool has_missing_halt{};
    /// Whether the source reports an out-of-bounds function-flow edge.
    bool has_out_of_bounds_warning{};
};

/// Summarizes source and stack-store evidence from one readonly stack-initializer p-code scan.
struct ReadonlyStackInitializerScanStatistics final {
    /// Direct p-code LOAD/COPY reads examined as possible immutable memory sources.
    std::size_t memory_source_count{};
    /// P-code source reads fully contained in the request's immutable ranges.
    std::size_t immutable_source_count{};
    /// STORE operations whose destination is derived from a stack-base register.
    std::size_t stack_store_count{};
    /// Stack stores whose value is traced to an immutable source read.
    std::size_t initialized_stack_store_count{};
};

/// Selects immutable constant-pool reads that are copied into stack-relative memory by this function.
/// The native readonly-propagation rule can turn untouched data sections into false writes when enabled broadly,
/// so this request-local scan admits only values with a direct stack initializer use.
/// @param instructions Address-ordered p-code snapshots belonging to one function body.
/// @param readonly_ranges Immutable memory ranges already filtered for known dynamic control-flow cells.
/// @param architecture Register storage and address-space metadata for the current native request.
/// @param statistics Optional counters that localize misses without recording addresses or binary contents.
/// @return Exact immutable source byte ranges that feed a stack-relative STORE.
[[nodiscard]] std::vector<recode::decompiler::MemoryRangeDescription> readonly_stack_initializer_ranges(
    std::span<const recode::core::Instruction> instructions,
    std::span<const recode::decompiler::MemoryRangeDescription> readonly_ranges,
    const recode::decompiler::ArchitectureDescription& architecture,
    ReadonlyStackInitializerScanStatistics* statistics = nullptr) {
    if (statistics != nullptr)
        *statistics = {};
    if (instructions.empty() || readonly_ranges.empty())
        return {};
    struct StorageIdentity final {
        std::string_view space;
        std::uint64_t offset{};
        std::uint32_t size{};
        bool operator==(const StorageIdentity&) const = default;
    };
    struct StorageIdentityHash final {
        [[nodiscard]] std::size_t operator()(const StorageIdentity& value) const noexcept {
            std::size_t result = std::hash<std::string_view>{}(value.space);
            result ^= std::hash<std::uint64_t>{}(value.offset) + 0x9e3779b9U + (result << 6U) + (result >> 2U);
            result ^= std::hash<std::uint32_t>{}(value.size) + 0x9e3779b9U + (result << 6U) + (result >> 2U);
            return result;
        }
    };

    const auto identity_of = [](const recode::core::StorageLocation& storage) {
        return StorageIdentity{storage.space.name(), storage.offset, storage.size};
    };
    const auto range_covers = [](const recode::decompiler::MemoryRangeDescription& range,
                                 const recode::decompiler::MemoryRangeDescription& read) {
        if (range.space != read.space || range.size == 0U || read.size == 0U ||
            range.first > std::numeric_limits<std::uint64_t>::max() - range.size ||
            read.first > std::numeric_limits<std::uint64_t>::max() - read.size)
            return false;
        return read.first >= range.first && read.first + read.size <= range.first + range.size;
    };
    const auto immutable_read = [&](std::string_view space, std::uint64_t first,
                                    std::uint32_t size) -> std::optional<recode::decompiler::MemoryRangeDescription> {
        if (size == 0U)
            return std::nullopt;
        recode::decompiler::MemoryRangeDescription read{std::string{space}, first, size};
        if (std::ranges::any_of(readonly_ranges, [&](const auto& range) { return range_covers(range, read); }))
            return read;
        return std::nullopt;
    };

    std::vector<StorageIdentity> stack_registers;
    for (const auto& reg : architecture.registers) {
        const bool stack_base = reg.name == architecture.stack_register || reg.name == "RSP" || reg.name == "ESP" ||
                                reg.name == "SP" || reg.name == "RBP" || reg.name == "EBP" || reg.name == "BP";
        if (stack_base && reg.location.size != 0U)
            stack_registers.push_back(identity_of(reg.location));
    }
    if (stack_registers.empty())
        return {};
    const auto is_stack_address = [&](const StorageIdentity& value,
                                      const auto& propagated_stack_addresses) {
        if (propagated_stack_addresses.contains(value))
            return true;
        return std::ranges::any_of(stack_registers, [&](const StorageIdentity& base) {
            return value.space == base.space && value.offset == base.offset && value.size != 0U &&
                   value.size <= base.size;
        });
    };

    std::unordered_map<StorageIdentity, recode::decompiler::MemoryRangeDescription, StorageIdentityHash> tainted_values;
    std::unordered_set<StorageIdentity, StorageIdentityHash> stack_addresses;
    std::vector<recode::decompiler::MemoryRangeDescription> selected_ranges;
    for (const auto& instruction : instructions) {
        // Native unique-space varnodes are scoped to one machine instruction; architectural registers carry values
        // between instructions and remain in the maps.
        std::erase_if(tainted_values, [](const auto& value) { return value.first.space == "unique"; });
        std::erase_if(stack_addresses, [](const StorageIdentity& value) { return value.space == "unique"; });
        for (const auto& operation : instruction.pcode.operations) {
            const bool has_store_operands = operation.opcode == recode::core::PcodeOpcode::store &&
                                            operation.inputs.size() >= 2U;
            const std::size_t store_address_index = operation.inputs.size() >= 3U ? 1U : 0U;
            const std::size_t store_value_index = operation.inputs.size() >= 3U ? 2U : 1U;
            const bool stack_relative_store =
                has_store_operands && is_stack_address(identity_of(operation.inputs[store_address_index]), stack_addresses);
            if (stack_relative_store) {
                if (statistics != nullptr)
                    ++statistics->stack_store_count;
                const auto value = identity_of(operation.inputs[store_value_index]);
                if (const auto found = tainted_values.find(value); found != tainted_values.end()) {
                    selected_ranges.push_back(found->second);
                    if (statistics != nullptr)
                        ++statistics->initialized_stack_store_count;
                } else if (const auto direct_read = immutable_read(operation.inputs[store_value_index].space.name(),
                                                                   operation.inputs[store_value_index].offset,
                                                                   operation.inputs[store_value_index].size)) {
                    selected_ranges.push_back(*direct_read);
                    if (statistics != nullptr)
                        ++statistics->initialized_stack_store_count;
                }
            }

            std::optional<recode::decompiler::MemoryRangeDescription> value_source;
            if (operation.opcode == recode::core::PcodeOpcode::copy && operation.inputs.size() == 1U) {
                const auto& input = operation.inputs.front();
                if (statistics != nullptr && input.space == "ram")
                    ++statistics->memory_source_count;
                value_source = immutable_read(input.space.name(), input.offset, input.size);
                if (statistics != nullptr && value_source)
                    ++statistics->immutable_source_count;
                if (!value_source) {
                    const auto found = tainted_values.find(identity_of(input));
                    if (found != tainted_values.end())
                        value_source = found->second;
                }
            } else if (operation.opcode == recode::core::PcodeOpcode::load && !operation.inputs.empty() &&
                       operation.memory_space && operation.output) {
                const std::size_t address_index = operation.inputs.size() >= 2U ? 1U : 0U;
                if (statistics != nullptr)
                    ++statistics->memory_source_count;
                if (operation.inputs[address_index].space == "const")
                    value_source = immutable_read(operation.memory_space->name(),
                                                  operation.inputs[address_index].offset,
                                                  operation.output->size);
                if (statistics != nullptr && value_source)
                    ++statistics->immutable_source_count;
            }

            if (operation.output) {
                const auto output = identity_of(*operation.output);
                if (value_source)
                    tainted_values.insert_or_assign(output, *value_source);
                else
                    tainted_values.erase(output);

                const bool derives_stack_address =
                    operation.opcode == recode::core::PcodeOpcode::copy && operation.inputs.size() == 1U &&
                    is_stack_address(identity_of(operation.inputs.front()), stack_addresses);
                const bool computes_stack_address =
                    (operation.opcode == recode::core::PcodeOpcode::int_add ||
                     operation.opcode == recode::core::PcodeOpcode::int_sub ||
                     operation.opcode == recode::core::PcodeOpcode::ptradd ||
                     operation.opcode == recode::core::PcodeOpcode::ptrsub) &&
                    std::ranges::any_of(operation.inputs, [&](const auto& input) {
                        return is_stack_address(identity_of(input), stack_addresses);
                    });
                if (derives_stack_address || computes_stack_address)
                    stack_addresses.insert(output);
                else
                    stack_addresses.erase(output);
            }
        }
    }

    std::ranges::sort(selected_ranges, [](const auto& left, const auto& right) {
        if (left.space != right.space)
            return left.space < right.space;
        if (left.first != right.first)
            return left.first < right.first;
        return left.size < right.size;
    });
    std::vector<recode::decompiler::MemoryRangeDescription> normalized;
    for (auto& range : selected_ranges) {
        if (!normalized.empty() && normalized.back().space == range.space &&
            normalized.back().first <= std::numeric_limits<std::uint64_t>::max() - normalized.back().size &&
            range.first <= normalized.back().first + normalized.back().size) {
            const auto merged_end = std::max(normalized.back().first + normalized.back().size, range.first + range.size);
            normalized.back().size = merged_end - normalized.back().first;
        } else {
            normalized.push_back(std::move(range));
        }
    }
    return normalized;
}

/// Summarizes direct immutable memory operands consumed by floating-point p-code operations.
struct ReadonlyFloatOperandScanStatistics final {
    /// Floating-point p-code operations inspected.
    std::size_t floating_operation_count{};
    /// RAM operands considered as possible immutable floating constants.
    std::size_t memory_operand_count{};
    /// Operands fully covered by a mapped readonly range.
    std::size_t immutable_operand_count{};
};

/// Selects exact immutable RAM operands used directly by floating-point p-code operations.
/// This lets the native constant propagator fold constants such as PE .rdata floats while keeping
/// unrelated immutable dispatch tables and pointer cells outside the propagation set.
/// @param instructions Address-ordered p-code snapshots belonging to one function body.
/// @param readonly_ranges Immutable mapped ranges with dynamic pointer cells already excluded.
/// @param data_space The RAM address-space name used by the architecture.
/// @param statistics Optional counters for bounded request telemetry and focused tests.
/// @return Deduplicated exact operand ranges proven immutable by the mapped memory provider.
[[nodiscard]] std::vector<recode::decompiler::MemoryRangeDescription> readonly_float_operand_ranges(
    std::span<const recode::core::Instruction> instructions,
    std::span<const recode::decompiler::MemoryRangeDescription> readonly_ranges, std::string_view data_space,
    ReadonlyFloatOperandScanStatistics* statistics = nullptr) {
    if (statistics != nullptr)
        *statistics = {};
    if (instructions.empty() || readonly_ranges.empty() || data_space.empty())
        return {};

    const auto is_floating_operation = [](recode::core::PcodeOpcode opcode) {
        using recode::core::PcodeOpcode;
        switch (opcode) {
        case PcodeOpcode::float_equal:
        case PcodeOpcode::float_not_equal:
        case PcodeOpcode::float_less:
        case PcodeOpcode::float_less_equal:
        case PcodeOpcode::float_nan:
        case PcodeOpcode::float_add:
        case PcodeOpcode::float_div:
        case PcodeOpcode::float_mult:
        case PcodeOpcode::float_sub:
        case PcodeOpcode::float_neg:
        case PcodeOpcode::float_abs:
        case PcodeOpcode::float_sqrt:
        case PcodeOpcode::float_int_to_float:
        case PcodeOpcode::float_float_to_float:
        case PcodeOpcode::float_trunc:
        case PcodeOpcode::float_ceil:
        case PcodeOpcode::float_floor:
        case PcodeOpcode::float_round:
            return true;
        default:
            return false;
        }
    };
    const auto immutable_read = [&](const recode::core::StorageLocation& input)
        -> std::optional<recode::decompiler::MemoryRangeDescription> {
        if (input.space.name() != data_space || input.size == 0U ||
            input.offset > std::numeric_limits<std::uint64_t>::max() - input.size)
            return std::nullopt;
        const recode::decompiler::MemoryRangeDescription read{std::string{data_space}, input.offset, input.size};
        const auto covered = std::ranges::find_if(readonly_ranges, [&](const auto& range) {
            return range.space == read.space && range.size != 0U &&
                   range.first <= std::numeric_limits<std::uint64_t>::max() - range.size &&
                   read.first >= range.first && read.first + read.size <= range.first + range.size;
        });
        return covered == readonly_ranges.end() ? std::nullopt
                                                 : std::optional<recode::decompiler::MemoryRangeDescription>{read};
    };

    std::vector<recode::decompiler::MemoryRangeDescription> selected;
    for (const auto& instruction : instructions) {
        for (const auto& operation : instruction.pcode.operations) {
            if (!is_floating_operation(operation.opcode))
                continue;
            if (statistics != nullptr)
                ++statistics->floating_operation_count;
            for (const auto& input : operation.inputs) {
                if (input.space.name() == data_space && statistics != nullptr)
                    ++statistics->memory_operand_count;
                if (const auto read = immutable_read(input)) {
                    selected.push_back(*read);
                    if (statistics != nullptr)
                        ++statistics->immutable_operand_count;
                }
            }
        }
    }
    std::ranges::sort(selected, [](const auto& left, const auto& right) {
        return std::tie(left.space, left.first, left.size) < std::tie(right.space, right.first, right.size);
    });
    selected.erase(std::unique(selected.begin(), selected.end(), [](const auto& left, const auto& right) {
                       return left.space == right.space && left.first == right.first && left.size == right.size;
                   }),
                   selected.end());
    return selected;
}

/// Recognizes missing-halt and out-of-bounds markers emitted for truncated short functions.
/// @param source Native generated source to inspect.
/// @return Marker classification used by the bounded short-fallthrough recovery path.
[[nodiscard]] ShortFallthroughOutputStatus inspect_short_fallthrough_output(std::string_view source) noexcept {
    const bool has_missing_halt = source.find("halt_missing()") != std::string_view::npos;
    const bool has_out_of_bounds_warning =
        source.find("Function flows out of bounds") != std::string_view::npos ||
        source.find("Function flow out of bounds:") != std::string_view::npos;
    return ShortFallthroughOutputStatus{has_missing_halt || has_out_of_bounds_warning,
                                        has_missing_halt,
                                        has_out_of_bounds_warning};
}

/// Decides whether a bounded short-flow retry improves the emitted function enough to replace the first pass.
/// @param original Status and byte length of the source that triggered recovery.
/// @param candidate Status and byte length of the bounded continuation result.
/// @param original_source_bytes Original rendered source size.
/// @param candidate_source_bytes Candidate rendered source size.
/// @return True when the retry removes a missing-flow diagnostic or produces the legacy larger-source improvement.
[[nodiscard]] bool should_use_short_fallthrough_candidate(const ShortFallthroughOutputStatus& original,
                                                           const ShortFallthroughOutputStatus& candidate,
                                                           std::size_t original_source_bytes,
                                                           std::size_t candidate_source_bytes) noexcept {
    if (!original.needs_recovery)
        return false;
    const bool recovered_missing_halt = original.has_missing_halt && !candidate.has_missing_halt;
    const bool recovered_out_of_bounds =
        original.has_out_of_bounds_warning && !candidate.has_out_of_bounds_warning;
    return recovered_missing_halt || recovered_out_of_bounds || candidate_source_bytes > original_source_bytes;
}

} // namespace recode::services::decompiler::detail

export namespace recode::services::decompiler {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;

/// Supplies the processor mode required by the x86-64 SLA for provider reads.
[[nodiscard]] core::ProcessorContext x86_64_processor_context() {
    return core::ProcessorContext{{{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}}};
}

/// Aggregates memory-provider work without recording per-read events or binary contents.
struct MemoryProviderStatistics final {
    /// Number of native memory read requests made through this adapter.
    std::uint64_t read_count{};
    /// Number of bytes requested from immutable project memory.
    std::uint64_t requested_byte_count{};
    /// Number of bytes successfully supplied to native memory reads.
    std::uint64_t returned_byte_count{};
    /// Number of read requests that returned a provider error.
    std::uint64_t failed_read_count{};
    /// Number of volatile ranges returned to the native architecture.
    std::uint64_t volatile_range_count{};
    /// Number of represented bytes across returned volatile ranges.
    std::uint64_t volatile_byte_count{};
};

/// Formats an unsigned function offset for human-readable telemetry without signed narrowing.
/// @param offset Function address offset to render.
/// @return Lowercase `0x`-prefixed hexadecimal address text.
[[nodiscard]] std::string hex_offset(std::uint64_t offset) {
    std::ostringstream text;
    text << "0x" << std::hex << offset;
    return text.str();
}

/// Tracks bounded listing-query work for one exact function body.
struct FunctionInstructionQueryStatistics final {
    /// Exact body ranges submitted to the listing query.
    std::uint64_t body_range_count{};
    /// Sum of requested body-range lengths, saturated instead of wrapping.
    std::uint64_t body_byte_count{};
    /// Bounded listing pages returned while reading the exact body ranges.
    std::uint64_t listing_page_count{};
    /// Candidate rows returned by those pages before effective-publication deduplication.
    std::uint64_t listing_candidate_row_count{};
};

/// Provides bounded-memory exact instruction-start membership for one function snapshot.
/// The common persisted representation is sorted, so a function with many rows avoids linear membership scans.
class FunctionInstructionStartLookup final {
public:
    explicit FunctionInstructionStartLookup(const std::vector<std::uint64_t>& starts)
        : starts_(starts), sorted_(std::ranges::is_sorted(starts_)) {}

    [[nodiscard]] bool contains(std::uint64_t address) const {
        if (sorted_)
            return std::ranges::binary_search(starts_, address);
        return std::ranges::find(starts_, address) != starts_.end();
    }

    [[nodiscard]] bool sorted() const noexcept { return sorted_; }

private:
    std::span<const std::uint64_t> starts_;
    bool sorted_{};
};

/// Checks all authoritative starts against one address-ordered bounded instruction list.
/// @tparam InstructionRange Vector of instruction values or pointers in ascending address order.
/// @param starts Exact function starts to validate against the listing snapshot.
/// @param instructions Address-ordered bounded listing records already selected for the function.
/// @return True when every expected function instruction is present in the snapshot.
template <typename InstructionRange>
[[nodiscard]] bool contains_all_instruction_starts(const std::vector<std::uint64_t>& starts,
                                                   const InstructionRange& instructions) {
    const auto address_of = [](const auto& instruction) -> std::uint64_t {
        if constexpr (std::is_pointer_v<std::remove_reference_t<decltype(instruction)>>)
            return instruction->key.address.offset;
        else
            return instruction.key.address.offset;
    };
    return std::ranges::all_of(starts, [&](std::uint64_t expected) {
        const auto found = std::ranges::lower_bound(instructions, expected, std::ranges::less{}, address_of);
        return found != instructions.end() && address_of(*found) == expected;
    });
}

/// Adds a nonnegative metric without wrapping its aggregate counter.
/// @param total Aggregate destination.
/// @param amount Value to add.
void add_saturated(std::uint64_t& total, std::uint64_t amount) noexcept {
    total = amount > std::numeric_limits<std::uint64_t>::max() - total
                ? std::numeric_limits<std::uint64_t>::max()
                : total + amount;
}

/// Reads the active instruction view through bounded chunk-backed listing pages.
/// @param query Revision-pinned project query whose instruction and candidate rows must agree.
/// @param ranges Exact normalized function ranges that bound this listing scan.
/// @param access Cache policy used for the bounded scope data read.
/// @param statistics Optional aggregate counters for bounded body-query diagnostics.
/// @return Address-ordered instructions with the latest published candidate selected per boundary, or a diagnostic.
[[nodiscard]] core::Result<std::vector<core::Instruction>>
query_instructions_in(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                      const core::AddressRangeSet& ranges,
                      core::contracts::QueryAccessPattern access =
                          core::contracts::QueryAccessPattern::sequential_scan,
                      FunctionInstructionQueryStatistics* statistics = nullptr) {
    if (!query)
        return std::vector<core::Instruction>{};

    std::map<core::Address, std::pair<std::uint64_t, core::Instruction>> selected;
    for (const auto& range : ranges.ranges()) {
        if (statistics != nullptr) {
            add_saturated(statistics->body_range_count, 1U);
            const auto difference = range.end.offset - range.start.offset;
            add_saturated(statistics->body_byte_count,
                          difference == std::numeric_limits<std::uint64_t>::max() ? difference : difference + 1U);
        }
        std::size_t offset{};
        std::optional<std::size_t> expected_total;
        for (;;) {
            const core::contracts::ListingQueryRange request{
                .address_space = range.start.space,
                .start_offset = range.start.offset,
                .end_offset_inclusive = range.end.offset,
                .offset = offset,
                .limit = core::contracts::maximum_listing_query_page_size,
                .direction = core::contracts::ListingQueryDirection::forward,
                // Function body ranges begin at instruction boundaries. Looking for a maximum-sized data record that
                // starts before the function would scan up to 1 MiB of unrelated scopes for every small function.
                .include_instructions_overlapping_start = false,
            };
            const auto page = query->listing_range_page(request, {}, access);
            if (!page)
                return std::unexpected(page.error());
            if (statistics != nullptr) {
                add_saturated(statistics->listing_page_count, 1U);
                add_saturated(statistics->listing_candidate_row_count,
                              static_cast<std::uint64_t>(page->records.size()));
            }
            const auto valid_page = core::contracts::validate_listing_query_page(
                *page, offset, request.limit, expected_total);
            if (!valid_page)
                return std::unexpected(valid_page.error());
            expected_total = page->total_count;

            // Alternative publications share a boundary; the latest sequence is the effective active decode.
            for (const auto& candidate : page->records) {
                auto& current = selected[candidate.instruction.key.address];
                if (candidate.publication_sequence >= current.first)
                    current = {candidate.publication_sequence, candidate.instruction};
            }
            if (!page->has_more || page->records.empty())
                break;
            offset += page->records.size();
        }
    }

    std::vector<core::Instruction> result;
    result.reserve(selected.size());
    for (auto& [address, value] : selected) {
        static_cast<void>(address);
        result.push_back(std::move(value.second));
    }
    return result;
}

/// Records the retained instruction evidence for one synchronous decompilation request.
struct InstructionSnapshotCacheStatistics final {
    /// Successful lookups served from the request-local snapshot map.
    std::uint64_t hit_count{};
    /// Listing queries issued because no retained snapshot existed.
    std::uint64_t query_count{};
    /// Number of bodies retained within the per-request working-set budget.
    std::uint64_t retained_body_count{};
    /// Conservative estimated bytes retained by the request-local cache.
    std::size_t retained_bytes{};
    /// Bodies returned to the current caller but not retained because the budget was full.
    std::uint64_t budget_bypass_count{};
    /// Indexed body-range probes for persisted p-code candidates.
    std::uint64_t pcode_candidate_query_count{};
    /// Body scopes whose complete p-code-candidate result was retained for negative lookup filtering.
    std::uint64_t pcode_candidate_scope_count{};
    /// Candidate addresses retained within the request-local p-code cache budget.
    std::uint64_t pcode_candidate_address_count{};
    /// Successful candidate queries skipped because their scope or address budget was exhausted.
    std::uint64_t pcode_candidate_budget_bypass_count{};
};

/// Decodes one selected function body without opening its surrounding chunk-backed Listing scopes.
/// @param function Function whose exact body ranges bound the fallback work.
/// @param address_space Code space shared by the function and the memory decoder.
/// @param decode Reads one instruction at the requested code address.
/// @return Address-ordered instructions, or an error when a range, decode, or work budget is invalid.
[[nodiscard]] core::Result<std::vector<core::Instruction>> decode_bounded_memory_instruction_snapshot(
    const core::FunctionSnapshot& function, const core::AddressSpaceId& address_space,
    const std::function<core::Result<core::DecodedInstruction>(std::uint64_t)>& decode) {
    constexpr std::uint64_t maximum_body_bytes{64U * 1024U};
    constexpr std::size_t maximum_body_instruction_count{4096U};
    constexpr std::size_t maximum_body_range_count{256U};
    if (!decode || function.body.empty() || function.body.ranges().size() > maximum_body_range_count ||
        function.key.entry.space != address_space)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Function body exceeds the bounded memory-decode scope"));

    std::uint64_t body_bytes{};
    for (const auto& range : function.body.ranges()) {
        if (range.start.space != address_space || range.end.space != address_space ||
            range.end.offset < range.start.offset || range.end.offset == std::numeric_limits<std::uint64_t>::max())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Function body has an invalid memory-decode range"));
        const std::uint64_t range_bytes = range.end.offset - range.start.offset + 1U;
        if (range_bytes > maximum_body_bytes - body_bytes)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Function body exceeds the bounded memory-decode byte budget"));
        body_bytes += range_bytes;
    }
    if (!function.instruction_starts.empty() &&
        function.instruction_starts.size() > maximum_body_instruction_count)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::resource_unavailable,
            "Function body exceeds the bounded memory-decode instruction budget"));

    std::vector<core::Instruction> instructions;
    const std::size_t reserve_count = std::min<std::size_t>(
        function.instruction_starts.empty() ? static_cast<std::size_t>(body_bytes) : function.instruction_starts.size(),
        maximum_body_instruction_count);
    instructions.reserve(reserve_count);
    const auto decode_one = [&](std::uint64_t address, std::uint64_t end_exclusive) -> core::Result<void> {
        if (instructions.size() >= maximum_body_instruction_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Function body exceeds the bounded memory-decode instruction budget"));
        core::Result<core::DecodedInstruction> decoded = [&]() -> core::Result<core::DecodedInstruction> {
            try {
                return decode(address);
            } catch (const std::exception& error) {
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::parse_failure,
                    "Memory instruction decode threw: " + std::string{error.what()}));
            } catch (...) {
                return std::unexpected(core::Error::make(core::DiagnosticCode::parse_failure,
                                                         "Memory instruction decode threw an unknown exception"));
            }
        }();
        if (!decoded)
            return std::unexpected(decoded.error());
        if (decoded->address != address || decoded->length == 0U || decoded->length > 15U ||
            decoded->length > end_exclusive - address || decoded->bytes.size() < decoded->length)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::parse_failure,
                "Memory instruction decode returned an invalid or out-of-range instruction"));
        instructions.push_back(core::materialize_decoded_instruction(
            *decoded, core::Address{address_space, address}));
        return {};
    };

    if (!function.instruction_starts.empty()) {
        std::uint64_t previous_start{};
        for (std::size_t index = 0U; index < function.instruction_starts.size(); ++index) {
            const std::uint64_t address = function.instruction_starts[index];
            if (index != 0U && address <= previous_start)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Function instruction starts are unordered"));
            const auto range = std::ranges::find_if(function.body.ranges(), [&](const auto& candidate) {
                return candidate.start.offset <= address && address <= candidate.end.offset;
            });
            if (range == function.body.ranges().end())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Function instruction start is outside its body ranges"));
            auto decoded = decode_one(address, range->end.offset + 1U);
            if (!decoded)
                return std::unexpected(decoded.error());
            previous_start = address;
        }
        return instructions;
    }

    for (const auto& range : function.body.ranges()) {
        const std::uint64_t end_exclusive = range.end.offset + 1U;
        for (std::uint64_t address = range.start.offset; address < end_exclusive;) {
            auto decoded = decode_one(address, end_exclusive);
            if (!decoded)
                return std::unexpected(decoded.error());
            address += instructions.back().length;
        }
    }
    return instructions;
}

/// Uses memory decoding only for Listing cache pressure, preserving every other query diagnostic.
/// @param listing_result Exact Listing query result that may be incomplete under shared-cache pressure.
/// @param function Function whose exact ranges are passed to the optional bounded fallback.
/// @param fallback Request-scoped decoder installed when immutable memory and Sleigh are available.
/// @param fallback_used Receives whether the fallback replaced a cache-pressure error.
/// @return Listing instructions, bounded fallback instructions, or the applicable original/fallback error.
template <typename Fallback>
[[nodiscard]] core::Result<std::vector<core::Instruction>>
instruction_snapshot_with_bounded_fallback(core::Result<std::vector<core::Instruction>> listing_result,
                                            const core::FunctionSnapshot& function, Fallback&& fallback,
                                            bool& fallback_used) {
    fallback_used = false;
    if (listing_result || listing_result.error().code != core::DiagnosticCode::resource_unavailable)
        return listing_result;
    if constexpr (requires { static_cast<bool>(fallback); }) {
        if (!static_cast<bool>(fallback))
            return listing_result;
    }
    fallback_used = true;
    return std::invoke(std::forward<Fallback>(fallback), function);
}

/// Reuses root and direct-child listing pages across symbol, function, and flow providers for one task.
/// The cache retains at most 1 MiB of estimated instruction data per active decompilation and drops all entries when
/// the synchronous request returns. Oversize bodies remain usable by the caller but are not retained, so memory use
/// does not grow with project size or the number of functions in the project.
class QueryInstructionSnapshotCache final {
public:
    /// Captures the pinned project query used by this task's instruction evidence providers.
    /// @param query Immutable project query that owns the revision-bound listing pages.
    explicit QueryInstructionSnapshotCache(std::shared_ptr<const core::contracts::IProjectQuery> query,
                                           bool cache_pcode_candidates = false)
        : query_(std::move(query)), cache_pcode_candidates_(cache_pcode_candidates) {}

    /// Returns a cached listing snapshot or reads the exact function body once for this request.
    /// @param function Revision-pinned function whose body ranges bound the listing query.
    /// @return Shared immutable instruction records, or the original listing-query diagnostic.
    [[nodiscard]] core::Result<std::shared_ptr<const std::vector<core::Instruction>>>
    instructions_for(const core::FunctionSnapshot& function) {
        const auto cached = instructions_by_entry_.find(function.key.entry);
        if (cached != instructions_by_entry_.end()) {
            ++statistics_.hit_count;
            return cached->second;
        }

        ++statistics_.query_count;
        telemetry::Span query_span{"decompiler.provider.instruction_snapshot", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "decompiler"};
        query_span.attribute("recode.function.id", function.key.entity.value());
        query_span.attribute("recode.function.address", core::format_address(function.key.entry));
        query_span.attribute("recode.decompiler.instruction_snapshot.body_range_count",
                             static_cast<std::int64_t>(std::min<std::size_t>(
                                 function.body.ranges().size(),
                                 static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))));
        FunctionInstructionQueryStatistics query_statistics;
        // Function bodies may contain many discontiguous ranges inside the same listing scope. Retain only scopes
        // admitted by the existing bounded listing LRU while this task reads the body, so each range reuses the
        // verified instruction-chunk object instead of decompressing and deserializing it again. The reader and shared
        // process cache budgets still cap retained scope data; the function DTO cache below remains capped at 1 MiB.
        bool used_bounded_memory_fallback{};
        auto queried = instruction_snapshot_with_bounded_fallback(
            query_instructions_in(query_, function.body, core::contracts::QueryAccessPattern::interactive,
                                  &query_statistics),
            function, bounded_memory_snapshot_fallback_, used_bounded_memory_fallback);
        if (used_bounded_memory_fallback) {
            query_span.attribute("recode.decompiler.instruction_snapshot.memory_fallback_attempted", true);
            if (!queried) {
                query_span.fail(queried.error(), "bounded_memory_fallback");
                return std::unexpected(queried.error());
            }
            query_span.attribute("recode.decompiler.instruction_snapshot.memory_fallback_instruction_count",
                                 static_cast<std::int64_t>(queried->size()));
        }
        query_span.attribute("recode.decompiler.instruction_snapshot.body_byte_count",
                             static_cast<std::int64_t>(std::min<std::uint64_t>(
                                 query_statistics.body_byte_count,
                                 static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        query_span.attribute("recode.decompiler.instruction_snapshot.listing_page_count",
                             static_cast<std::int64_t>(std::min<std::uint64_t>(
                                 query_statistics.listing_page_count,
                                 static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        query_span.attribute("recode.decompiler.instruction_snapshot.listing_candidate_row_count",
                             static_cast<std::int64_t>(std::min<std::uint64_t>(
                                 query_statistics.listing_candidate_row_count,
                                 static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        if (!queried) {
            query_span.fail(queried.error().message);
            return std::unexpected(queried.error());
        }
        auto snapshot = std::make_shared<const std::vector<core::Instruction>>(std::move(*queried));
        query_span.attribute("recode.decompiler.instruction_snapshot.instruction_count",
                             static_cast<std::int64_t>(snapshot->size()));
        prime_pcode_candidates(function);
        query_span.result("body_instructions_loaded");
        query_span.attribute("recode.decompiler.instruction_snapshot.memory_fallback_used",
                             used_bounded_memory_fallback);
        const std::size_t estimated_bytes = estimate_snapshot_bytes(*snapshot);
        if (estimated_bytes <= maximum_retained_bytes - statistics_.retained_bytes) {
            instructions_by_entry_.emplace(function.key.entry, snapshot);
            statistics_.retained_bytes += estimated_bytes;
            ++statistics_.retained_body_count;
        } else {
            ++statistics_.budget_bypass_count;
        }
        return snapshot;
    }

    /// Returns bounded counters used to verify that providers share listing reads without retaining project data.
    /// @return Per-request hit, query, retained-body, and budget-bypass totals.
    [[nodiscard]] InstructionSnapshotCacheStatistics statistics() const noexcept {
        return statistics_;
    }

    /// Installs a request-scoped, byte-bounded decoder used only after Listing chunk-cache admission fails.
    /// @param fallback Decoder that reconstructs one function from its exact body ranges.
    void set_bounded_memory_snapshot_fallback(
        std::function<core::Result<std::vector<core::Instruction>>(const core::FunctionSnapshot&)> fallback) {
        bounded_memory_snapshot_fallback_ = std::move(fallback);
    }

    /// Returns whether an indexed body probe proved persisted p-code impossible for this exact code address.
    /// @param address Code address requested by the native decompiler.
    /// @return True/false for a covered address, or no value when the candidate snapshot is unavailable.
    [[nodiscard]] std::optional<bool> has_pcode_candidate(const core::Address& address) const {
        std::shared_lock lock{pcode_candidate_mutex_};
        if (pcode_candidate_offsets_.contains(address.offset))
            return true;
        if (std::ranges::any_of(pcode_candidate_coverage_,
                                [&](const core::AddressRange& range) { return range.contains(address); }))
            return false;
        return std::nullopt;
    }

private:
    /// Reads and retains a complete indexed p-code-candidate set for a bounded body scope.
    ///
    /// The projection's current instruction address index is range-scanned only inside this function body. A p-code
    /// candidate still goes through the original point lookup, which checks whether a newer compact Listing chunk
    /// shadows the old event. Addresses absent from the candidate query can safely bypass that point lookup.
    /// @param function Function whose already requested body bounds the optional candidate query.
    void prime_pcode_candidates(const core::FunctionSnapshot& function) {
        constexpr std::size_t maximum_candidate_addresses{16'384U};
        constexpr std::size_t maximum_coverage_ranges{256U};
        constexpr std::size_t maximum_candidate_scopes{64U};
        if (!cache_pcode_candidates_ || !query_ || function.body.empty() ||
            function.body.ranges().size() > 256U)
            return;
        {
            std::shared_lock lock{pcode_candidate_mutex_};
            if (pcode_candidate_primed_entries_.contains(function.key.entry.offset) ||
                pcode_candidate_primed_entries_.size() >= maximum_candidate_scopes)
                return;
        }

        ++statistics_.pcode_candidate_query_count;
        telemetry::Span candidate_span{"decompiler.provider.pcode_candidate_snapshot",
                                       telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                       "decompiler"};
        candidate_span.attribute("recode.function.id", function.key.entity.value());
        candidate_span.attribute("recode.function.address", core::format_address(function.key.entry));
        candidate_span.attribute("recode.decompiler.pcode_candidate.range_count",
                                 static_cast<std::int64_t>(function.body.ranges().size()));
        auto candidates = query_->instruction_pcode_candidates_in(function.body);
        if (!candidates) {
            candidate_span.attribute("recode.decompiler.pcode_candidate.snapshot_available", false);
            candidate_span.result(candidates.error().code == core::DiagnosticCode::unsupported
                                      ? "point_lookup_fallback_unsupported"
                                      : "point_lookup_fallback_query_error");
            return;
        }
        candidate_span.attribute("recode.decompiler.pcode_candidate.address_count",
                                 static_cast<std::int64_t>(candidates->size()));

        std::unique_lock lock{pcode_candidate_mutex_};
        if (pcode_candidate_primed_entries_.contains(function.key.entry.offset)) {
            candidate_span.result("candidate_scope_already_primed");
            return;
        }
        if (candidates->size() > maximum_candidate_addresses) {
            pcode_candidate_primed_entries_.insert(function.key.entry.offset);
            ++statistics_.pcode_candidate_budget_bypass_count;
            candidate_span.attribute("recode.decompiler.pcode_candidate.snapshot_available", false);
            candidate_span.result("point_lookup_fallback_candidate_limit");
            return;
        }
        std::vector<std::uint64_t> candidate_offsets;
        candidate_offsets.reserve(std::min(candidates->size(), maximum_candidate_addresses));
        for (const auto& address : *candidates) {
            if (!function.body.contains(address)) {
                candidate_span.fail("Indexed p-code candidates escaped the requested function body");
                return;
            }
            if (address.space == function.key.entry.space)
                candidate_offsets.push_back(address.offset);
        }
        pcode_candidate_primed_entries_.insert(function.key.entry.offset);
        if (candidate_offsets.size() > maximum_candidate_addresses ||
            pcode_candidate_scope_count_ >= maximum_candidate_scopes ||
            pcode_candidate_coverage_.size() + function.body.ranges().size() > maximum_coverage_ranges) {
            ++statistics_.pcode_candidate_budget_bypass_count;
            candidate_span.attribute("recode.decompiler.pcode_candidate.snapshot_available", false);
            candidate_span.result("point_lookup_fallback_budget");
            return;
        }

        std::size_t additional_candidates{};
        for (const auto offset : candidate_offsets) {
            if (!pcode_candidate_offsets_.contains(offset))
                ++additional_candidates;
        }
        if (additional_candidates > maximum_candidate_addresses - pcode_candidate_offsets_.size()) {
            ++statistics_.pcode_candidate_budget_bypass_count;
            candidate_span.attribute("recode.decompiler.pcode_candidate.snapshot_available", false);
            candidate_span.result("point_lookup_fallback_address_budget");
            return;
        }

        for (const auto offset : candidate_offsets)
            pcode_candidate_offsets_.insert(offset);
        for (const auto& range : function.body.ranges())
            if (range.start.space == function.key.entry.space)
                pcode_candidate_coverage_.push_back(range);
        ++pcode_candidate_scope_count_;
        statistics_.pcode_candidate_scope_count = pcode_candidate_scope_count_;
        statistics_.pcode_candidate_address_count = pcode_candidate_offsets_.size();
        candidate_span.attribute("recode.decompiler.pcode_candidate.snapshot_available", true);
        candidate_span.attribute("recode.decompiler.pcode_candidate.retained_scope_count",
                                 static_cast<std::int64_t>(pcode_candidate_scope_count_));
        candidate_span.attribute("recode.decompiler.pcode_candidate.retained_address_count",
                                 static_cast<std::int64_t>(pcode_candidate_offsets_.size()));
        candidate_span.result(candidate_offsets.empty() ? "body_has_no_persisted_pcode" : "indexed_candidates_cached");
    }

    /// Adds a dynamic allocation size while saturating on overflow.
    /// @param total Current estimated snapshot size.
    /// @param amount Additional allocation capacity in bytes.
    static void add_size(std::size_t& total, std::size_t amount) noexcept {
        total = amount > std::numeric_limits<std::size_t>::max() - total
                    ? std::numeric_limits<std::size_t>::max()
                    : total + amount;
    }

    /// Estimates owned vector and string capacity so retained listing DTOs stay inside a concrete RAM budget.
    /// @param instructions Immutable listing records whose dynamic fields contribute to the request cache.
    /// @return Conservative byte estimate including object and map-node overhead.
    [[nodiscard]] static std::size_t estimate_snapshot_bytes(
        const std::vector<core::Instruction>& instructions) noexcept {
        std::size_t bytes = sizeof(std::vector<core::Instruction>) + 512U;
        const auto add_string = [&](const std::string& value) { add_size(bytes, value.capacity()); };
        const auto add_storage = [&](const core::StorageLocation& storage) { add_string(storage.space.name()); };
        const auto add_address = [&](const core::Address& address) { add_string(address.space.name()); };
        const auto add_vector = [&](std::size_t count, std::size_t element_size) {
            if (count > std::numeric_limits<std::size_t>::max() / element_size)
                bytes = std::numeric_limits<std::size_t>::max();
            else
                add_size(bytes, count * element_size);
        };

        add_vector(instructions.capacity(), sizeof(core::Instruction));
        for (const core::Instruction& instruction : instructions) {
            add_string(instruction.key.entity.value());
            add_address(instruction.key.address);
            add_vector(instruction.bytes.values().capacity(), sizeof(core::Byte));
            add_string(instruction.mnemonic);
            add_string(instruction.assembly);
            add_vector(instruction.operands.capacity(), sizeof(core::InstructionOperand));
            add_vector(instruction.instruction_mask.capacity(), sizeof(std::uint8_t));
            add_string(instruction.architecture);
            if (instruction.flow.target)
                add_address(*instruction.flow.target);
            if (instruction.flow.indirect_target)
                add_storage(*instruction.flow.indirect_target);
            add_string(instruction.pcode.instruction.space.name());
            add_vector(instruction.pcode.operations.capacity(), sizeof(core::PcodeOp));
            add_string(instruction.provenance);

            for (const core::InstructionOperand& operand : instruction.operands) {
                add_string(operand.text);
                add_vector(operand.value_mask.capacity(), sizeof(std::uint8_t));
                add_vector(operand.objects.capacity(), sizeof(core::OperandObject));
                if (operand.address)
                    add_address(*operand.address);
                if (operand.register_value) {
                    add_string(operand.register_value->name);
                    add_storage(operand.register_value->storage);
                    add_string(operand.register_value->display_name);
                    if (operand.register_value->parent)
                        add_string(*operand.register_value->parent);
                }
            }

            for (const core::PcodeOp& operation : instruction.pcode.operations) {
                if (operation.output)
                    add_storage(*operation.output);
                add_vector(operation.inputs.capacity(), sizeof(core::StorageLocation));
                for (const core::StorageLocation& input : operation.inputs)
                    add_storage(input);
                if (operation.memory_space)
                    add_string(operation.memory_space->name());
            }
        }
        return bytes;
    }

    /// Immutable query pinned to the task's project revision.
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    /// Candidate preflight is useful only when a p-code provider is active for this decompilation.
    bool cache_pcode_candidates_{};
    /// Memory-backed fallback installed only when this request has an immutable decoder and image provider.
    std::function<core::Result<std::vector<core::Instruction>>(const core::FunctionSnapshot&)>
        bounded_memory_snapshot_fallback_;
    /// Request-local listing bodies keyed by their unique project function entry.
    std::map<core::Address, std::shared_ptr<const std::vector<core::Instruction>>> instructions_by_entry_;
    /// P-code candidate ranges and addresses are shared with provider callbacks within this one request only.
    mutable std::shared_mutex pcode_candidate_mutex_;
    std::vector<core::AddressRange> pcode_candidate_coverage_;
    std::unordered_set<std::uint64_t> pcode_candidate_offsets_;
    std::unordered_set<std::uint64_t> pcode_candidate_primed_entries_;
    std::size_t pcode_candidate_scope_count_{};
    /// Hard ceiling for instruction-vector capacity retained across providers in one request.
    static constexpr std::size_t maximum_retained_bytes = 1U * 1024U * 1024U;
    /// Aggregate request-local cache telemetry updated only by the worker executing this request.
    InstructionSnapshotCacheStatistics statistics_;
};

/// Identifies cache-admission failures that allow bounded providers to omit optional listing-derived evidence.
/// @param error Diagnostic returned by the project listing query.
/// @return True when the shared listing cache could not admit the requested scope.
[[nodiscard]] bool is_listing_cache_pressure(const core::Error& error) noexcept {
    return error.code == core::DiagnosticCode::resource_unavailable;
}

/// Converts an unexpected listing-query failure into the service exception path with operation context.
/// @param operation Short provider operation name used to localize the failed query.
/// @param error Diagnostic returned by the project listing query.
/// @throws std::runtime_error with the operation and query diagnostic.
[[noreturn]] void throw_listing_query_error(std::string_view operation, const core::Error& error) {
    throw std::runtime_error(std::string{operation} + ": " + error.message);
}

/// Returns a short entry range length that is cheap to verify directly from immutable memory.
/// @param function Function snapshot whose range must begin at its entry address.
/// @return Inclusive range length no greater than the x86 instruction limit, or no value for a broader body.
[[nodiscard]] std::optional<std::size_t>
small_function_body_length(const core::FunctionSnapshot& function) noexcept {
    const auto& ranges = function.body.ranges();
    if (ranges.size() != 1U || ranges.front().start != function.key.entry ||
        ranges.front().end.offset < ranges.front().start.offset ||
        ranges.front().end.offset - ranges.front().start.offset >= 15U)
        return std::nullopt;
    return static_cast<std::size_t>(ranges.front().end.offset - ranges.front().start.offset + 1U);
}

/// Describes one exact, bounded adjacent function body that can complete a short sequential-flow recovery.
struct AdjacentFallthroughRecoveryScope final {
    /// Exclusive end used only by the optional native source-rendering pass.
    std::uint64_t end_exclusive{};
    /// Persisted instruction starts admitted for the same exact adjacent body.
    std::vector<std::uint64_t> instruction_starts;
};

/// Accepts a known returning adjacent body when a short root falls through into it but linear recovery hits a branch.
/// The caller must already have observed the root's out-of-bounds/missing-halt warning and exact fallthrough entry.
/// @param root Short original function whose final byte immediately precedes the adjacent function.
/// @param adjacent Persisted function beginning at the exact fallthrough address.
/// @param instructions Bounded address-ordered instruction snapshot for the adjacent body.
/// @param expected_entry Address reached by the root's sequential fallthrough.
/// @return Exact adjacent body extent and starts when it is bounded, returning, contiguous, and fully indexed.
[[nodiscard]] std::optional<AdjacentFallthroughRecoveryScope> inspect_adjacent_fallthrough_recovery_scope(
    const core::FunctionSnapshot& root, const core::FunctionSnapshot& adjacent,
    const std::vector<core::Instruction>& instructions, std::uint64_t expected_entry) {
    constexpr std::uint64_t maximum_body_bytes{4096U};
    constexpr std::size_t maximum_body_instructions{256U};
    const auto& root_ranges = root.body.ranges();
    const auto& adjacent_ranges = adjacent.body.ranges();
    if (root_ranges.size() != 1U || root_ranges.front().start != root.key.entry ||
        root_ranges.front().end.offset == std::numeric_limits<std::uint64_t>::max() ||
        root_ranges.front().end.offset - root_ranges.front().start.offset >= 15U ||
        root.no_return || (root.signature && root.signature->no_return) ||
        adjacent.key.entry.space != root.key.entry.space || adjacent.key.entry.offset != expected_entry ||
        adjacent.no_return || (adjacent.signature && adjacent.signature->no_return) || adjacent_ranges.size() != 1U ||
        adjacent_ranges.front().start != adjacent.key.entry ||
        adjacent_ranges.front().end.offset < adjacent.key.entry.offset ||
        adjacent_ranges.front().end.offset == std::numeric_limits<std::uint64_t>::max() ||
        adjacent_ranges.front().end.offset - adjacent.key.entry.offset >= maximum_body_bytes ||
        instructions.empty() || instructions.size() > maximum_body_instructions)
        return std::nullopt;

    const std::uint64_t end_exclusive = adjacent_ranges.front().end.offset + 1U;
    std::vector<std::uint64_t> instruction_starts = adjacent.instruction_starts;
    if (!instruction_starts.empty()) {
        if (instruction_starts.size() > maximum_body_instructions)
            return std::nullopt;
        std::ranges::sort(instruction_starts);
        instruction_starts.erase(std::unique(instruction_starts.begin(), instruction_starts.end()),
                                 instruction_starts.end());
    } else {
        instruction_starts.reserve(instructions.size());
        for (const auto& instruction : instructions) {
            if (instruction.key.address.space == adjacent.key.entry.space &&
                instruction.key.address.offset >= adjacent.key.entry.offset &&
                instruction.key.address.offset < end_exclusive)
                instruction_starts.push_back(instruction.key.address.offset);
        }
        std::ranges::sort(instruction_starts);
        instruction_starts.erase(std::unique(instruction_starts.begin(), instruction_starts.end()),
                                 instruction_starts.end());
    }
    if (instruction_starts.empty() || instruction_starts.front() != adjacent.key.entry.offset ||
        std::ranges::any_of(instruction_starts, [&](std::uint64_t address) {
            return address < adjacent.key.entry.offset || address >= end_exclusive;
        }) || !contains_all_instruction_starts(instruction_starts, instructions))
        return std::nullopt;

    const FunctionInstructionStartLookup start_lookup{instruction_starts};
    const bool has_return = std::ranges::any_of(instructions, [&](const core::Instruction& instruction) {
        if (instruction.key.address.space != adjacent.key.entry.space ||
            !start_lookup.contains(instruction.key.address.offset))
            return false;
        return instruction.flow.kind == core::FlowKind::return_op ||
               std::ranges::any_of(instruction.pcode.operations, [](const core::PcodeOp& operation) {
                   return operation.opcode == core::PcodeOpcode::return_op;
               });
    });
    if (!has_return)
        return std::nullopt;
    return AdjacentFallthroughRecoveryScope{end_exclusive, std::move(instruction_starts)};
}

/// Reconstructs one exact adjacent body's bounded CFG directly from immutable memory when its listing scope cannot
/// be admitted to the shared cache. This avoids turning cache pressure into a missing-HALT result for short roots.
template <typename DecodeFunction>
[[nodiscard]] std::optional<AdjacentFallthroughRecoveryScope> decode_adjacent_fallthrough_recovery_scope(
    const core::FunctionSnapshot& root, const core::FunctionSnapshot& adjacent, std::uint64_t expected_entry,
    DecodeFunction&& decode) {
    constexpr std::uint64_t maximum_body_bytes{4096U};
    constexpr std::size_t maximum_body_instructions{256U};
    const auto& root_ranges = root.body.ranges();
    const auto& adjacent_ranges = adjacent.body.ranges();
    if (root_ranges.size() != 1U || root_ranges.front().start != root.key.entry ||
        root_ranges.front().end.offset == std::numeric_limits<std::uint64_t>::max() ||
        root_ranges.front().end.offset - root_ranges.front().start.offset >= 15U ||
        root.no_return || (root.signature && root.signature->no_return) ||
        adjacent.key.entry.space != root.key.entry.space || adjacent.key.entry.offset != expected_entry ||
        adjacent.no_return || (adjacent.signature && adjacent.signature->no_return) || adjacent_ranges.size() != 1U ||
        adjacent_ranges.front().start != adjacent.key.entry ||
        adjacent_ranges.front().end.offset < adjacent.key.entry.offset ||
        adjacent_ranges.front().end.offset == std::numeric_limits<std::uint64_t>::max() ||
        adjacent_ranges.front().end.offset - adjacent.key.entry.offset >= maximum_body_bytes)
        return std::nullopt;

    const std::uint64_t end_exclusive = adjacent_ranges.front().end.offset + 1U;
    std::vector<std::uint64_t> indexed_starts = adjacent.instruction_starts;
    std::ranges::sort(indexed_starts);
    indexed_starts.erase(std::unique(indexed_starts.begin(), indexed_starts.end()), indexed_starts.end());
    if (indexed_starts.size() > maximum_body_instructions ||
        (!indexed_starts.empty() &&
         (indexed_starts.front() != expected_entry ||
          std::ranges::any_of(indexed_starts, [&](std::uint64_t address) {
              return address < expected_entry || address >= end_exclusive;
          }))))
        return std::nullopt;

    std::vector<std::uint64_t> pending{expected_entry};
    if (!indexed_starts.empty())
        pending.insert(pending.end(), indexed_starts.begin(), indexed_starts.end());
    std::vector<std::uint64_t> decoded_starts;
    std::vector<std::pair<std::uint64_t, std::uint64_t>> decoded_ranges;
    decoded_starts.reserve(std::min<std::size_t>(maximum_body_instructions,
                                                 indexed_starts.empty() ? 16U : indexed_starts.size()));
    decoded_ranges.reserve(decoded_starts.capacity());
    bool has_return{};

    while (!pending.empty()) {
        std::uint64_t address = pending.back();
        pending.pop_back();
        for (;;) {
            if (address < expected_entry || address >= end_exclusive ||
                (!indexed_starts.empty() && !std::ranges::binary_search(indexed_starts, address)))
                return std::nullopt;
            if (std::ranges::find(decoded_starts, address) != decoded_starts.end())
                break;
            if (decoded_starts.size() >= maximum_body_instructions)
                return std::nullopt;

            auto instruction = decode(address);
            if (!instruction || instruction->length == 0U || instruction->length > 15U ||
                instruction->length > end_exclusive - address)
                return std::nullopt;
            const std::uint64_t instruction_end = address + instruction->length;
            if (std::ranges::any_of(decoded_ranges, [&](const auto& range) {
                    return address < range.second && range.first < instruction_end;
                }))
                return std::nullopt;
            decoded_starts.push_back(address);
            decoded_ranges.emplace_back(address, instruction_end);

            if (instruction->flow.kind == core::FlowKind::return_op) {
                has_return = true;
                break;
            }
            if (instruction->flow.kind == core::FlowKind::indirect_branch)
                return std::nullopt;
            if (instruction->flow.kind == core::FlowKind::branch ||
                instruction->flow.kind == core::FlowKind::conditional_branch) {
                if (!instruction->flow.target || instruction->flow.target->space != adjacent.key.entry.space ||
                    instruction->flow.target->offset < expected_entry ||
                    instruction->flow.target->offset >= end_exclusive ||
                    (!indexed_starts.empty() &&
                     !std::ranges::binary_search(indexed_starts, instruction->flow.target->offset)))
                    return std::nullopt;
                pending.push_back(instruction->flow.target->offset);
                if (instruction->flow.kind == core::FlowKind::branch)
                    break;
            } else if (!instruction->flow.has_fallthrough) {
                return std::nullopt;
            }
            address = instruction_end;
        }
    }

    if (!has_return || (!indexed_starts.empty() && decoded_starts.size() != indexed_starts.size()))
        return std::nullopt;
    std::ranges::sort(decoded_starts);
    return AdjacentFallthroughRecoveryScope{end_exclusive, std::move(decoded_starts)};
}

/// Uses the indexed snapshot when available and falls back to bounded memory CFG decoding only on cache pressure.
template <typename ListingLookup, typename DecodeFunction>
[[nodiscard]] std::optional<AdjacentFallthroughRecoveryScope> recover_adjacent_fallthrough_scope(
    const core::FunctionSnapshot& root, const core::FunctionSnapshot& adjacent, std::uint64_t expected_entry,
    ListingLookup&& listing_lookup, DecodeFunction&& decode, bool& memory_fallback_used) {
    auto adjacent_instructions = listing_lookup(adjacent);
    if (adjacent_instructions)
        return inspect_adjacent_fallthrough_recovery_scope(root, adjacent, **adjacent_instructions, expected_entry);
    if (adjacent_instructions.error().code != core::DiagnosticCode::resource_unavailable)
        return std::nullopt;

    auto scope = decode_adjacent_fallthrough_recovery_scope(root, adjacent, expected_entry,
                                                            std::forward<DecodeFunction>(decode));
    memory_fallback_used = scope.has_value();
    return scope;
}

/// Bridges canonical memory reads to the native decompiler LoadImage contract.
class LegacyMemoryProvider final : public recode::decompiler::MemoryProvider {
public:
    /// Retains immutable image reads and dynamic pointer-cell exclusions for one decompiler task.
    /// @param memory Canonical memory source used by native LoadImage reads.
    /// @param address_space Address space shared by the function body and mapped image.
    /// @param dynamic_pointer_slots Import or indirect-branch cells whose contents must remain symbolic.
    /// @param pointer_size Width of each dynamic cell in bytes.
    /// @param dynamic_branch_slots_complete Whether the function listing scan completed without cache pressure.
    LegacyMemoryProvider(std::shared_ptr<const core::contracts::IMemoryProvider> memory,
                         core::AddressSpaceId address_space, std::vector<std::uint64_t> dynamic_pointer_slots,
                         std::uint32_t pointer_size, bool dynamic_branch_slots_complete = true)
        : memory_(std::move(memory)), address_space_(std::move(address_space)),
          dynamic_pointer_slots_(std::move(dynamic_pointer_slots)), pointer_size_(pointer_size),
          dynamic_branch_slots_complete_(dynamic_branch_slots_complete) {
        std::ranges::sort(dynamic_pointer_slots_);
        dynamic_pointer_slots_.erase(std::unique(dynamic_pointer_slots_.begin(), dynamic_pointer_slots_.end()),
                                     dynamic_pointer_slots_.end());
    }

    /// Limits native constant folding without hiding other immutable bytes from symbol and string analysis.
    void set_readonly_propagation_ranges_override(
        std::vector<recode::decompiler::MemoryRangeDescription> ranges) {
        readonly_propagation_ranges_override_ = std::move(ranges);
    }

    /// Reads a native ram range through the canonical provider.
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, recode::decompiler::ProviderError>
    read(std::uint64_t address, std::size_t size) const override {
        saturating_add(read_count_, 1U);
        saturating_add(requested_byte_count_, static_cast<std::uint64_t>(size));
        auto bytes = memory_->read(core::Address{address_space_, address}, size);
        if (!bytes) {
            saturating_add(failed_read_count_, 1U);
            return std::unexpected(recode::decompiler::ProviderError{bytes.error().message});
        }
        auto values = bytes->values();
        saturating_add(returned_byte_count_, static_cast<std::uint64_t>(values.size()));
        return values;
    }

    /// Promotes canonical volatile ranges into the native memory-provider representation.
    [[nodiscard]] std::vector<recode::decompiler::MemoryRangeDescription> volatile_ranges() const override {
        std::vector<recode::decompiler::MemoryRangeDescription> result;
        for (const auto& range : memory_->volatile_ranges()) {
            if (range.start.space != address_space_)
                continue;
            saturating_add(volatile_range_count_, 1U);
            if (range.end.offset < range.start.offset ||
                range.end.offset - range.start.offset == std::numeric_limits<std::uint64_t>::max())
                throw std::invalid_argument("Provider volatile memory range is empty or not representable");
            const std::uint64_t range_size = range.end.offset - range.start.offset + 1U;
            saturating_add(volatile_byte_count_, range_size);
            result.push_back(recode::decompiler::MemoryRangeDescription{range.start.space.name(), range.start.offset,
                                                                        range_size});
        }
        return result;
    }

    /// Promotes mapped non-writable regions into the native immutable-memory contract.
    /// These ranges inform native symbol and literal recognition. Constant propagation is limited separately by
    /// `readonly_propagation_ranges()` after the bounded stack-initializer scan.
    /// @return Read-only mapped ranges with known dynamic pointer cells excluded.
    [[nodiscard]] std::vector<recode::decompiler::MemoryRangeDescription> readonly_ranges() const override {
        std::vector<recode::decompiler::MemoryRangeDescription> result;
        const auto append_range = [&](std::uint64_t first, std::uint64_t last) {
            if (last < first || last - first == std::numeric_limits<std::uint64_t>::max())
                return;
            result.push_back(recode::decompiler::MemoryRangeDescription{address_space_.name(), first,
                                                                        last - first + 1U});
        };
        for (const auto& region : memory_->regions()) {
            const auto& range = region.range;
            if (range.start.space != address_space_ || range.end.space != address_space_ ||
                !region.permissions.readable || region.permissions.writable || range.end.offset < range.start.offset ||
                range.end.offset - range.start.offset == std::numeric_limits<std::uint64_t>::max())
                continue;
            // Import and known indirect-jump pointer cells share read-only PE regions with constants, but their
            // values describe runtime control flow rather than immutable scalars. Keep those exact cells symbolic.
            std::uint64_t next = range.start.offset;
            bool exhausted = false;
            for (const std::uint64_t pointer_slot : dynamic_pointer_slots_) {
                if (pointer_size_ == 0U ||
                    pointer_slot > std::numeric_limits<std::uint64_t>::max() - (pointer_size_ - 1U))
                    continue;
                const std::uint64_t pointer_end = pointer_slot + pointer_size_ - 1U;
                if (pointer_end < next || pointer_slot > range.end.offset)
                    continue;
                if (pointer_slot > next)
                    append_range(next, std::min(range.end.offset, pointer_slot - 1U));
                if (pointer_end >= range.end.offset) {
                    exhausted = true;
                    break;
                }
                next = std::max(next, pointer_end + 1U);
            }
            if (!exhausted && next <= range.end.offset)
                append_range(next, range.end.offset);
        }
        return result;
    }

    /// Returns the request-local subset eligible for native constant propagation.
    [[nodiscard]] std::optional<std::vector<recode::decompiler::MemoryRangeDescription>>
    readonly_propagation_ranges() const override {
        return readonly_propagation_ranges_override_;
    }

    /// Copies request and volatile-range counters for one completed native pass.
    /// @return Aggregate immutable memory work without any requested bytes or contents.
    [[nodiscard]] MemoryProviderStatistics statistics() const noexcept {
        return MemoryProviderStatistics{read_count_.load(std::memory_order_relaxed),
                                        requested_byte_count_.load(std::memory_order_relaxed),
                                        returned_byte_count_.load(std::memory_order_relaxed),
                                        failed_read_count_.load(std::memory_order_relaxed),
                                        volatile_range_count_.load(std::memory_order_relaxed),
                                        volatile_byte_count_.load(std::memory_order_relaxed)};
    }

private:
    /// Adds a count without wrapping long-lived request statistics at the unsigned limit.
    /// @param counter Aggregate changed by the provider operation.
    /// @param amount Nonnegative increment whose overflow should saturate.
    static void saturating_add(std::atomic<std::uint64_t>& counter, std::uint64_t amount) noexcept {
        std::uint64_t current = counter.load(std::memory_order_relaxed);
        for (;;) {
            const std::uint64_t next = current > std::numeric_limits<std::uint64_t>::max() - amount
                                           ? std::numeric_limits<std::uint64_t>::max()
                                           : current + amount;
            if (counter.compare_exchange_weak(current, next, std::memory_order_relaxed))
                return;
        }
    }

    std::shared_ptr<const core::contracts::IMemoryProvider> memory_;
    core::AddressSpaceId address_space_;
    /// Sorted import and indirect-branch cells omitted from readonly propagation even in non-writable sections.
    std::vector<std::uint64_t> dynamic_pointer_slots_;
    /// Native pointer width used to exclude each exact control-flow pointer cell.
    std::uint32_t pointer_size_{};
    /// Whether all listing ranges were read before this provider exposed immutable memory to native analysis.
    bool dynamic_branch_slots_complete_{true};
    /// Optional request-local subset eligible for native propagation; the complete immutable ranges remain visible.
    std::optional<std::vector<recode::decompiler::MemoryRangeDescription>> readonly_propagation_ranges_override_;
    /// Aggregate immutable memory reads observed during this request.
    mutable std::atomic<std::uint64_t> read_count_{};
    /// Requested bytes are counted without inspecting or exporting their values.
    mutable std::atomic<std::uint64_t> requested_byte_count_{};
    /// Supplied memory byte total after successful immutable provider reads.
    mutable std::atomic<std::uint64_t> returned_byte_count_{};
    /// Failed provider reads that forced native load handling to retain unknown memory.
    mutable std::atomic<std::uint64_t> failed_read_count_{};
    /// Volatile range descriptions installed on the native architecture.
    mutable std::atomic<std::uint64_t> volatile_range_count_{};
    /// Total covered bytes declared volatile by the provider.
    mutable std::atomic<std::uint64_t> volatile_byte_count_{};
};

/// Counts bounded p-code source choices made for one service request.
struct PcodeProviderStatistics final {
    /// Number of native decode requests received by the adapter.
    std::uint64_t decode_request_count{};
    /// Number of instructions reused from a project snapshot with p-code.
    std::uint64_t project_snapshot_hit_count{};
    /// Number of project instructions that were missing or had no p-code.
    std::uint64_t project_snapshot_miss_count{};
    /// Number of per-address project p-code lookups skipped by a complete indexed body candidate snapshot.
    std::uint64_t project_snapshot_negative_cache_hit_count{};
    /// Number of fallback memory reads attempted for decoder input.
    std::uint64_t memory_read_count{};
    /// Number of fallback memory reads that failed.
    std::uint64_t memory_read_failure_count{};
    /// Number of shared-decoder fallbacks attempted after project p-code misses.
    std::uint64_t decoder_fallback_count{};
    /// Number of decoder fallbacks that returned an instruction.
    std::uint64_t decoder_success_count{};
    /// Number of decoder fallbacks that returned a failure.
    std::uint64_t decoder_failure_count{};
    /// Number of successful fallback decodes reused from this request's bounded address cache.
    std::uint64_t decoder_cache_hit_count{};
    /// Number of successful fallback decodes retained when the native pass completed.
    std::uint64_t decoder_cache_entry_count{};
    /// Estimated bytes retained by the request-local fallback cache.
    std::uint64_t decoder_cache_bytes{};
};

/// Adapts the core decoder contract to the native decompiler p-code provider and bounds repeated fallback decoding.
class ContractPcodeProvider final : public recode::decompiler::PcodeProvider {
public:
    /// Retains canonical providers and the address space used by one native task.
    /// @param decoder Canonical instruction decoder used for missing project instructions.
    /// @param memory Immutable bytes used by decoder fallbacks and native memory reads.
    /// @param query Project snapshot used to reuse already decoded instructions.
    /// @param address_space Code address space interpreted by this provider.
    ContractPcodeProvider(std::shared_ptr<const core::contracts::IPCodeDecoder> decoder,
                          std::shared_ptr<const core::contracts::IMemoryProvider> memory,
                          std::shared_ptr<const core::contracts::IProjectQuery> query,
                          std::shared_ptr<const QueryInstructionSnapshotCache> instruction_snapshot_cache,
                          core::AddressSpaceId address_space)
        : decoder_(std::move(decoder)), memory_(std::move(memory)), query_(std::move(query)),
          instruction_snapshot_cache_(std::move(instruction_snapshot_cache)),
          address_space_(std::move(address_space)) {}

    /// Reuses analyzed p-code and falls back to the shared Sleigh decoder for missing instructions.
    /// `address` is a code-space offset; a provider error is returned when memory access or decoding fails.
    /// @param address Code-space byte offset whose p-code instructions are requested.
    /// @return Reused or newly decoded instruction, or a bounded diagnostic when evidence is unavailable.
    [[nodiscard]] std::expected<recode::decompiler::Instruction, recode::decompiler::ProviderError>
    decode(std::uint64_t address) const override {
        decode_request_count_.fetch_add(1U, std::memory_order_relaxed);
        // The first failed legacy-P-code lookup is followed by an immutable memory/SLEIGH fallback cached by address.
        // Reuse that result before probing SQLite again; the query is revision-pinned for this complete request.
        if (auto cached = cached_decoder_instruction(address))
            return std::move(*cached);
        const auto pcode_candidate =
            instruction_snapshot_cache_
                ? instruction_snapshot_cache_->has_pcode_candidate(core::Address{address_space_, address})
                : std::optional<bool>{};
        if (pcode_candidate && !*pcode_candidate) {
            project_snapshot_miss_count_.fetch_add(1U, std::memory_order_relaxed);
            project_snapshot_negative_cache_hit_count_.fetch_add(1U, std::memory_order_relaxed);
            return decode_memory(address);
        }
        if (query_) {
            // Compact listing chunks do not persist p-code, so ask the provider for a p-code-bearing legacy row
            // directly instead of reconstructing a full listing Instruction before the normal memory fallback.
            if (auto instruction = query_->instruction_with_pcode_at(core::Address{address_space_, address});
                instruction) {
                project_snapshot_hit_count_.fetch_add(1U, std::memory_order_relaxed);
                core::DecodedInstruction decoded;
                decoded.address = address;
                decoded.length = instruction->length;
                decoded.bytes = instruction->bytes.values();
                decoded.mnemonic = instruction->mnemonic;
                decoded.assembly = instruction->assembly;
                decoded.is_x86 = instruction->architecture == "x86";
                decoded.pcode = instruction->pcode.operations;
                normalize_memory_selectors(decoded);
                return decoded;
            }
            project_snapshot_miss_count_.fetch_add(1U, std::memory_order_relaxed);
        }
        return decode_memory(address);
    }

    /// Decodes directly from immutable project memory without querying an optional project instruction snapshot.
    /// @param address Code-space byte offset whose instruction is requested.
    /// @return Decoded instruction or provider error when memory or the shared decoder cannot supply it.
    [[nodiscard]] std::expected<recode::decompiler::Instruction, recode::decompiler::ProviderError>
    decode_from_memory(std::uint64_t address) const {
        decode_request_count_.fetch_add(1U, std::memory_order_relaxed);
        return decode_memory(address);
    }

    /// Preserves the language selector table when project p-code crosses into the private native architecture.
    /// @return User-op names supplied by the canonical decoder, or an empty table when unavailable.
    [[nodiscard]] std::vector<std::string> user_operation_names() const override {
        return decoder_ ? decoder_->user_operation_names() : std::vector<std::string>{};
    }

    /// Returns aggregate source and fallback counts after native body decoding completes.
    /// @return A snapshot of project reuse, evidence rejection, memory read, and decoder outcomes.
    [[nodiscard]] PcodeProviderStatistics statistics() const noexcept {
        return PcodeProviderStatistics{
            decode_request_count_.load(std::memory_order_relaxed),
            project_snapshot_hit_count_.load(std::memory_order_relaxed),
            project_snapshot_miss_count_.load(std::memory_order_relaxed),
            project_snapshot_negative_cache_hit_count_.load(std::memory_order_relaxed),
            memory_read_count_.load(std::memory_order_relaxed),
            memory_read_failure_count_.load(std::memory_order_relaxed),
            decoder_fallback_count_.load(std::memory_order_relaxed),
            decoder_success_count_.load(std::memory_order_relaxed),
            decoder_failure_count_.load(std::memory_order_relaxed),
            decoder_cache_hit_count_.load(std::memory_order_relaxed),
            decoder_cache_entry_count_.load(std::memory_order_relaxed),
            decoder_cache_bytes_snapshot_.load(std::memory_order_relaxed),
        };
    }

private:
    /// Stores one decoded fallback together with its conservative heap charge for FIFO eviction.
    struct CachedDecoderInstruction final {
        /// Owned decoded instruction reused by later native provider passes.
        recode::decompiler::Instruction instruction;
        /// Estimated dynamic and container storage retained by the decoded value.
        std::size_t estimated_bytes{};
    };

    /// Estimates nested decoder allocations before admitting one address to the fixed request-local cache.
    /// @param decoded Successful decoder output whose dynamic storage will be retained.
    /// @return Conservative byte estimate including container and map-node overhead.
    [[nodiscard]] static std::size_t estimate_decoded_instruction_bytes(
        const recode::decompiler::Instruction& decoded) noexcept {
        std::size_t bytes = sizeof(decoded) + 128U;
        const auto add = [&bytes](std::size_t amount) {
            bytes = amount > std::numeric_limits<std::size_t>::max() - bytes
                        ? std::numeric_limits<std::size_t>::max()
                        : bytes + amount;
        };
        const auto add_location = [&add](const core::StorageLocation& location) {
            add(location.space.name().capacity() + 1U);
        };
        add(decoded.bytes.capacity());
        add(decoded.mnemonic.capacity() + 1U);
        add(decoded.assembly.capacity() + 1U);
        add(decoded.operands.capacity() * sizeof(core::DecodedOperand));
        for (const auto& operand : decoded.operands) {
            add(operand.text.capacity() + 1U);
            add(operand.value_mask.capacity());
            add(operand.objects.capacity() * sizeof(core::OperandObject));
        }
        add(decoded.instruction_mask.capacity());
        add(decoded.pcode.capacity() * sizeof(core::PcodeOp));
        for (const auto& operation : decoded.pcode) {
            add(operation.inputs.capacity() * sizeof(core::StorageLocation));
            for (const auto& input : operation.inputs)
                add_location(input);
            if (operation.output)
                add_location(*operation.output);
            if (operation.memory_space)
                add(operation.memory_space->name().capacity() + 1U);
        }
        if (decoded.flow.target)
            add_location(*decoded.flow.target);
        return bytes;
    }

    /// Returns a retained fallback instruction without repeating its immutable memory read or Sleigh decode.
    /// @param address Code-space byte offset whose successful fallback may already be cached.
    /// @return A copied decoded instruction on a cache hit, or no value when the address was not retained.
    [[nodiscard]] std::optional<recode::decompiler::Instruction> cached_decoder_instruction(
        std::uint64_t address) const {
        std::scoped_lock lock{decoder_cache_mutex_};
        const auto found = decoder_cache_.find(address);
        if (found == decoder_cache_.end())
            return std::nullopt;
        decoder_cache_hit_count_.fetch_add(1U, std::memory_order_relaxed);
        return found->second.instruction;
    }

    /// Retains one successful fallback while keeping this provider below its explicit one-megabyte cache budget.
    /// @param address Code-space byte offset identifying the decoded machine instruction.
    /// @param decoded Successful decoder output normalized for the private native architecture.
    void remember_decoder_instruction(std::uint64_t address,
                                     const recode::decompiler::Instruction& decoded) const {
        constexpr std::size_t maximum_cache_bytes{1U * 1024U * 1024U};
        constexpr std::size_t maximum_cache_entries{512U};
        const auto estimated_bytes = estimate_decoded_instruction_bytes(decoded);
        if (estimated_bytes > maximum_cache_bytes)
            return;
        std::scoped_lock lock{decoder_cache_mutex_};
        if (decoder_cache_.contains(address))
            return;
        while (!decoder_cache_order_.empty() &&
               (decoder_cache_.size() >= maximum_cache_entries ||
                decoder_cache_bytes_ > maximum_cache_bytes - estimated_bytes)) {
            const auto oldest = decoder_cache_order_.front();
            decoder_cache_order_.pop_front();
            const auto found = decoder_cache_.find(oldest);
            if (found == decoder_cache_.end())
                continue;
            decoder_cache_bytes_ -= found->second.estimated_bytes;
            decoder_cache_.erase(found);
        }
        decoder_cache_order_.push_back(address);
        decoder_cache_.emplace(address, CachedDecoderInstruction{decoded, estimated_bytes});
        decoder_cache_bytes_ += estimated_bytes;
        decoder_cache_entry_count_.fetch_add(1U, std::memory_order_relaxed);
        decoder_cache_bytes_snapshot_.store(decoder_cache_bytes_, std::memory_order_relaxed);
    }

    /// Reads bytes and invokes the shared decoder after a project-row lookup was skipped or missed.
    /// @param address Code-space byte offset whose instruction is requested.
    /// @return Decoded instruction or provider error when memory or the shared decoder cannot supply it.
    [[nodiscard]] std::expected<recode::decompiler::Instruction, recode::decompiler::ProviderError>
    decode_memory(std::uint64_t address) const {
        if (auto cached = cached_decoder_instruction(address))
            return std::move(*cached);
        memory_read_count_.fetch_add(1U, std::memory_order_relaxed);
        constexpr std::size_t maximum_x86_instruction_window{16U};
        std::size_t read_size = maximum_x86_instruction_window;
        // A decoder needs at most fifteen bytes for one x86 instruction, but the immutable image provider
        // requires every read to stay inside a single mapped region. Clip only this missing-row fallback window
        // at the current region end instead of rejecting a valid final instruction because the sixteenth lookahead
        // byte crosses into an unmapped gap. Keep the provider's exact-size read contract unchanged.
        if (const auto region = memory_->region_at(core::Address{address_space_, address});
            region && region->range.end.offset >= address) {
            const auto available_after_first = region->range.end.offset - address;
            if (available_after_first < maximum_x86_instruction_window - 1U)
                read_size = static_cast<std::size_t>(available_after_first + 1U);
        }
        auto bytes = memory_->read(core::Address{address_space_, address}, read_size);
        if (!bytes) {
            memory_read_failure_count_.fetch_add(1U, std::memory_order_relaxed);
            return std::unexpected(recode::decompiler::ProviderError{bytes.error().message});
        }
        core::contracts::DecodeRequest request;
        request.address = core::Address{address_space_, address};
        request.bytes = std::move(*bytes);
        request.context = x86_64_processor_context();
        decoder_fallback_count_.fetch_add(1U, std::memory_order_relaxed);
        auto decoded = decoder_->decode(request);
        if (!decoded) {
            decoder_failure_count_.fetch_add(1U, std::memory_order_relaxed);
            return std::unexpected(recode::decompiler::ProviderError{decoded.error().message});
        }
        decoder_success_count_.fetch_add(1U, std::memory_order_relaxed);
        normalize_memory_selectors(*decoded);
        remember_decoder_instruction(address, *decoded);
        return *decoded;
    }
    /// Removes a selector tied to the shared Sleigh runtime before importing operations into a private architecture.
    static void normalize_memory_selectors(core::DecodedInstruction& decoded) {
        // The Sleigh adapter records LOAD/STORE's legacy address-space selector
        // as a pointer into its own native runtime. That pointer is not valid in
        // the separately constructed decompiler architecture, so retain the
        // canonical space name and let the native adapter create its own selector.
        for (auto& operation : decoded.pcode)
            if (operation.memory_space && !operation.inputs.empty() && operation.inputs.front().space.name() == "const")
                operation.inputs.erase(operation.inputs.begin());
    }

    std::shared_ptr<const core::contracts::IPCodeDecoder> decoder_;
    std::shared_ptr<const core::contracts::IMemoryProvider> memory_;
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    std::shared_ptr<const QueryInstructionSnapshotCache> instruction_snapshot_cache_;
    core::AddressSpaceId address_space_;
    /// Number of p-code requests observed at this provider boundary.
    mutable std::atomic<std::uint64_t> decode_request_count_{};
    /// Number of project p-code snapshots reused without a decoder fallback.
    mutable std::atomic<std::uint64_t> project_snapshot_hit_count_{};
    /// Number of absent or p-code-empty project snapshots.
    mutable std::atomic<std::uint64_t> project_snapshot_miss_count_{};
    /// Per-address queries skipped after one complete indexed function-body candidate read.
    mutable std::atomic<std::uint64_t> project_snapshot_negative_cache_hit_count_{};
    /// Number of memory reads used to seed shared-decoder fallbacks.
    mutable std::atomic<std::uint64_t> memory_read_count_{};
    /// Number of memory reads that could not provide decoder bytes.
    mutable std::atomic<std::uint64_t> memory_read_failure_count_{};
    /// Number of shared-decoder fallbacks attempted after project lookup.
    mutable std::atomic<std::uint64_t> decoder_fallback_count_{};
    /// Number of shared-decoder fallbacks that succeeded.
    mutable std::atomic<std::uint64_t> decoder_success_count_{};
    /// Number of shared-decoder fallbacks that failed.
    mutable std::atomic<std::uint64_t> decoder_failure_count_{};
    /// Successful memory fallback values retained only for the lifetime of this native request.
    mutable std::mutex decoder_cache_mutex_;
    /// Address-indexed values bounded by both byte and entry caps below.
    mutable std::unordered_map<std::uint64_t, CachedDecoderInstruction> decoder_cache_;
    /// Insertion order used to release old values without turning the cache into an unbounded hot set.
    mutable std::deque<std::uint64_t> decoder_cache_order_;
    /// Current conservative cache charge protected by `decoder_cache_mutex_`.
    mutable std::size_t decoder_cache_bytes_{};
    /// Aggregate cache hits observed by this request.
    mutable std::atomic<std::uint64_t> decoder_cache_hit_count_{};
    /// Aggregate successful insertions observed by this request.
    mutable std::atomic<std::uint64_t> decoder_cache_entry_count_{};
    /// Last byte count published outside the cache lock for telemetry snapshots.
    mutable std::atomic<std::uint64_t> decoder_cache_bytes_snapshot_{};
};

/// Bounds and retains only decoded control-transfer instructions from a function body without listing-cache rows.
struct FunctionTransferCandidateScan final {
    /// Decoded branch and call instructions needed by project-derived decompiler providers.
    std::vector<core::Instruction> candidates;
    /// Complete instructions for one fully decoded body no larger than 80 bytes and 16 instructions.
    /// Retained only to classify small wrappers whose listing rows are absent.
    std::vector<core::Instruction> small_body_instructions;
    /// Total body instructions decoded before completion or a safety bound stopped the scan.
    std::size_t decoded_instruction_count{};
    /// Whether every byte in every function range was decoded successfully within the configured limits.
    bool complete{};
};

/// Decodes a bounded function body to recover only branch/call candidates when its listing query returned no rows.
/// @param function Function snapshot whose inclusive ranges bound the fallback scan.
/// @param pcode Provider used for direct immutable-memory decoding without project listing queries.
/// @return Transfer candidates, total successful decodes, and whether the complete body was scanned.
[[nodiscard]] FunctionTransferCandidateScan
decode_function_transfer_candidates(const core::FunctionSnapshot& function,
                                    const std::shared_ptr<ContractPcodeProvider>& pcode) {
    FunctionTransferCandidateScan result;
    if (!pcode || function.body.empty())
        return result;

    constexpr std::uint64_t maximum_fallback_body_bytes{2ULL * 1024ULL * 1024ULL};
    constexpr std::size_t maximum_fallback_instructions{200'000U};
    std::uint64_t scanned_bytes{};
    const auto& ranges = function.body.ranges();
    bool retain_small_body = ranges.size() == 1U && ranges.front().start == function.key.entry &&
                             ranges.front().end.offset >= ranges.front().start.offset &&
                             ranges.front().end.offset - ranges.front().start.offset < 80U;
    if (retain_small_body)
        result.small_body_instructions.reserve(16U);
    result.complete = true;
    for (const auto& range : ranges) {
        std::uint64_t address = range.start.offset;
        for (;;) {
            if (result.decoded_instruction_count >= maximum_fallback_instructions ||
                scanned_bytes >= maximum_fallback_body_bytes) {
                result.complete = false;
                result.small_body_instructions.clear();
                return result;
            }
            const auto remaining_bytes = range.end.offset - address + 1U;
            const auto decoded = pcode->decode_from_memory(address);
            if (!decoded || decoded->length == 0U || decoded->length > remaining_bytes) {
                // Stop this range at the first unknown boundary, then keep independent ranges eligible for recovery.
                result.complete = false;
                break;
            }
            ++result.decoded_instruction_count;
            scanned_bytes += decoded->length;
            const bool has_indirect_transfer = std::ranges::any_of(decoded->pcode, [](const core::PcodeOp& operation) {
                return operation.opcode == core::PcodeOpcode::branch_ind ||
                       operation.opcode == core::PcodeOpcode::call_ind;
            });
            // Conditional direct branches must reach function discovery too: sparse snapshots may lack listing
            // rows, and a Jcc into a known local tail helper needs its exact body for the native flow builder. Calls
            // are kept here for symbol/prototype recovery, but QueryFunctionProvider does not load their bodies.
            const bool has_direct_transfer = decoded->flow.kind == core::FlowKind::branch ||
                                             decoded->flow.kind == core::FlowKind::conditional_branch ||
                                             decoded->flow.kind == core::FlowKind::call ||
                                             decoded->flow.kind == core::FlowKind::conditional_call;
            core::Instruction instruction = core::materialize_decoded_instruction(
                *decoded, core::Address{range.start.space, address});
            // Some SLEIGH decodes retain the exact terminal P-code operation while leaving
            // DecodedInstruction::flow at its default. Restore only an absent indirect-flow classification from
            // that authoritative operation; never replace an explicit listing/decoder classification.
            if (instruction.flow.kind == core::FlowKind::none) {
                const bool has_indirect_branch = std::ranges::any_of(
                    instruction.pcode.operations, [](const core::PcodeOp& operation) {
                        return operation.opcode == core::PcodeOpcode::branch_ind;
                    });
                const bool has_indirect_call = std::ranges::any_of(
                    instruction.pcode.operations, [](const core::PcodeOp& operation) {
                        return operation.opcode == core::PcodeOpcode::call_ind;
                    });
                if (has_indirect_branch != has_indirect_call) {
                    instruction.flow.kind = has_indirect_branch ? core::FlowKind::indirect_branch
                                                                : core::FlowKind::indirect_call;
                    instruction.flow.has_fallthrough = has_indirect_call;
                    instruction.flow.terminal = has_indirect_branch;
                }
            }
            if (retain_small_body) {
                if (result.small_body_instructions.size() < 16U)
                    result.small_body_instructions.push_back(instruction);
                else {
                    result.small_body_instructions.clear();
                    retain_small_body = false;
                }
            }
            if (has_indirect_transfer || has_direct_transfer) {
                result.candidates.push_back(std::move(instruction));
            }
            if (decoded->length == remaining_bytes)
                break;
            address += decoded->length;
        }
    }
    if (!result.complete)
        result.small_body_instructions.clear();
    return result;
}

/// Counts the safety filters applied while discovering direct child bodies.
struct FunctionDiscoveryStatistics final {
    /// Number of root instructions skipped because candidate evidence excluded them.
    std::uint64_t instruction_evidence_excluded_count{};
    /// Number of indirect call or branch targets deliberately left unresolved.
    std::uint64_t indirect_target_skipped_count{};
    /// Number of recursive edges back to the root function skipped.
    std::uint64_t root_recursion_skipped_count{};
    /// Number of direct targets without a known child function.
    std::uint64_t child_function_missing_count{};
    /// Number of child functions with no usable body.
    std::uint64_t child_body_empty_count{};
    /// Number of control-flow targets withheld because they resolve to an interior address, not a function entry.
    std::uint64_t non_entry_target_body_skipped_count{};
    /// Number of one-byte children whose entry decode cannot fit the authoritative body.
    std::uint64_t child_without_complete_instruction_count{};
    /// Number of child bodies rejected because they conflict with candidate instruction evidence.
    std::uint64_t conflicting_evidence_skipped_count{};
    /// Number of child bodies containing an indirect branch and therefore excluded.
    std::uint64_t indirect_dispatcher_skipped_count{};
    /// Number of repeated function targets collapsed into one child body.
    std::uint64_t duplicate_target_count{};
    /// Number of direct calls whose signatures are resolved separately without loading their target bodies.
    std::uint64_t direct_call_target_body_skipped_count{};
    /// Number of child bodies accepted by all discovery filters.
    std::uint64_t child_body_accepted_count{};
    /// Number of accepted snapshots later rejected because native half-open ranges cannot be represented.
    std::uint64_t unsafe_range_skipped_count{};
};

/// Determines whether a persisted instruction spelling names an unconditional x86 jump.
/// The later implementation is shared with imported tail-call handling, where its full diagnostics are documented.
[[nodiscard]] bool is_unconditional_jump_mnemonic(std::string_view mnemonic);

/// Determines whether a transfer can require a child body for cross-function control-flow recovery.
/// Direct calls use the symbol and prototype providers and must not load/decode the callee body.
[[nodiscard]] bool is_function_body_transfer_candidate(const core::Instruction& instruction);

/// Allows a child body only when an out-of-body transfer names that function's exact entry.
/// Local edges stay within the root; an offcut into another function must not import the owner's whole body.
/// @param root Function whose control-flow edge is being resolved.
/// @param target Exact destination recorded for the edge.
/// @param candidate Function that owns the destination according to the project query.
/// @return True when the destination is outside the root and exactly equals the candidate entry.
[[nodiscard]] bool is_exact_out_of_body_function_target(const core::FunctionSnapshot& root,
                                                        core::Address target,
                                                        const core::FunctionSnapshot& candidate) noexcept {
    return target.space == candidate.key.entry.space && target == candidate.key.entry &&
           !root.body.contains(target);
}

/// Reads exact project-computed destinations for one indirect branch without guessing from instruction bytes.
/// @param query Pinned project view that owns the persisted reference index.
/// @param instruction Instruction whose flow metadata identifies an indirect branch.
/// @param code_space Address space containing valid executable targets for the requesting image.
/// @return Sorted unique in-space computed-jump targets, or the reference-query diagnostic.
[[nodiscard]] core::Result<std::vector<core::Address>> project_computed_branch_targets(
    const core::contracts::IProjectQuery& query, const core::Instruction& instruction,
    const core::AddressSpaceId& code_space) {
    std::vector<core::Address> targets;
    // Imported listing facts may preserve the `JMP` spelling and computed edges without flow classification.
    if (instruction.flow.kind != core::FlowKind::indirect_branch &&
        !is_unconditional_jump_mnemonic(instruction.mnemonic))
        return targets;
    const auto references = query.references_from_checked(instruction.key.address);
    if (!references)
        return std::unexpected(references.error());
    for (const auto& reference : *references) {
        if (reference.source != instruction.key.address || !reference.target ||
            (reference.kind != core::ReferenceKind::computed_jump &&
             reference.kind != core::ReferenceKind::conditional_computed_jump) ||
            reference.target->space != code_space)
            continue;
        targets.push_back(*reference.target);
    }
    std::ranges::sort(targets);
    targets.erase(std::unique(targets.begin(), targets.end()), targets.end());
    return targets;
}

/// Counts project-flow override decisions without emitting an event for each instruction.
struct FlowProviderStatistics final {
    /// Direct jump candidates examined for a possible call-return override.
    std::uint64_t direct_jump_candidate_count{};
    /// Call-return overrides accepted for known project functions.
    std::uint64_t accepted_override_count{};
    /// Indirect control-flow operations skipped because their targets are not statically known.
    std::uint64_t indirect_transfer_skipped_count{};
    /// Direct jump candidates that had no recovered target address.
    std::uint64_t missing_target_count{};
    /// Direct jumps to the root function skipped to avoid self-recursion rewrites.
    std::uint64_t root_recursion_skipped_count{};
    /// Direct targets that did not resolve to a project function.
    std::uint64_t unknown_function_target_count{};
    /// Persisted Windows CFG dispatcher edges converted into call-fixup calls.
    std::uint64_t guard_dispatch_noop_callreturn_count{};
    /// Bounded straight-line indirect tail transfers converted into call-return edges.
    std::uint64_t small_terminal_indirect_tail_callreturn_count{};
    /// Exact terminal stack-relay transfers in root functions converted into call-return edges.
    std::uint64_t root_stack_relay_callreturn_count{};
    /// Small child-function indirect tails transferred into the expanded root's flow description.
    std::uint64_t recovered_child_callreturn_override_count{};
};

/// Supplies directly reached function bodies while keeping indirect child dispatchers opaque.
class QueryFunctionProvider final : public recode::decompiler::FunctionProvider {
public:
    /// Captures immutable project facts and the decoder used when instructions are absent from the Listing rows.
    /// @param query Project view used to resolve child functions and instructions.
    /// @param pcode Provider that decodes bounded function bytes when the query has no native listing rows.
    /// @param root Function snapshot whose body defines this decompilation's call-discovery boundary.
    /// @param instruction_cache Request-local listing snapshots shared with symbol and flow providers.
    QueryFunctionProvider(std::shared_ptr<const core::contracts::IProjectQuery> query,
                          std::shared_ptr<ContractPcodeProvider> pcode, core::FunctionSnapshot root,
                          std::shared_ptr<QueryInstructionSnapshotCache> instruction_cache = {})
        : query_(std::move(query)), pcode_(std::move(pcode)), root_(std::move(root)),
          instruction_cache_(instruction_cache ? std::move(instruction_cache)
                                               : std::make_shared<QueryInstructionSnapshotCache>(query_)) {}
    /// Returns directly reached and explicitly referenced computed-branch child bodies with bounded code evidence.
    /// @return Verified child bodies in deterministic function-entry order.
    [[nodiscard]] std::vector<recode::decompiler::FunctionDescription> functions() const override {
        if (!query_ || root_.body.empty())
            return {};
        std::map<core::Address, core::FunctionSnapshot> callees;
        const auto root_instructions = instruction_cache_->instructions_for(root_);
        if (!root_instructions) {
            // Child discovery is optional; the native body decoder can proceed without a cache-resident listing scope.
            if (is_listing_cache_pressure(root_instructions.error()))
                return {};
            throw_listing_query_error("Unable to query decompiler root instructions", root_instructions.error());
        }
        std::vector<core::Instruction> fallback_instructions;
        const auto& cached_root_instructions = **root_instructions;
        const std::vector<core::Instruction>* instructions = std::addressof(cached_root_instructions);
        const FunctionInstructionStartLookup root_instruction_starts{root_.instruction_starts};
        std::set<core::Address> queried_targets;
        if (pcode_ && (cached_root_instructions.empty() || root_.instruction_starts.empty())) {
            // A body without authoritative instruction boundaries uses only bounded decoded transfer facts.
            fallback_instructions = decode_function_transfer_candidates(root_, pcode_).candidates;
            if (!fallback_instructions.empty())
                instructions = std::addressof(fallback_instructions);
        }
        for (const auto& instruction : *instructions) {
            if (!root_.instruction_starts.empty() &&
                !root_instruction_starts.contains(instruction.key.address.offset)) {
                instruction_evidence_excluded_count_.fetch_add(1U, std::memory_order_relaxed);
                continue;
            }
            if (!is_function_body_transfer_candidate(instruction)) {
                if (instruction.flow.kind == core::FlowKind::call ||
                    instruction.flow.kind == core::FlowKind::conditional_call ||
                    instruction.mnemonic.starts_with("CALL") || instruction.mnemonic.starts_with("call"))
                    direct_call_target_body_skipped_count_.fetch_add(1U, std::memory_order_relaxed);
                continue;
            }
            std::vector<core::Address> targets;
            if (instruction.flow.kind == core::FlowKind::indirect_branch ||
                (!instruction.flow.target && is_unconditional_jump_mnemonic(instruction.mnemonic))) {
                const auto computed_targets = project_computed_branch_targets(*query_, instruction,
                                                                               root_.key.entry.space);
                if (!computed_targets)
                    throw_listing_query_error("Unable to query computed branch targets", computed_targets.error());
                targets = std::move(*computed_targets);
                if (targets.empty()) {
                    indirect_target_skipped_count_.fetch_add(1U, std::memory_order_relaxed);
                    continue;
                }
            } else if (instruction.flow.kind == core::FlowKind::indirect_call) {
                indirect_target_skipped_count_.fetch_add(1U, std::memory_order_relaxed);
                continue;
            } else if (instruction.flow.target) {
                targets.push_back(*instruction.flow.target);
            } else {
                continue;
            }
            for (const auto& target : targets) {
                if (target.space != root_.key.entry.space)
                    continue;
                if (target == root_.key.entry) {
                    root_recursion_skipped_count_.fetch_add(1U, std::memory_order_relaxed);
                    continue;
                }
                if (!queried_targets.insert(target).second) {
                    duplicate_target_count_.fetch_add(1U, std::memory_order_relaxed);
                    continue;
                }
                auto child = query_->function_at(target);
                if (!child) {
                    child_function_missing_count_.fetch_add(1U, std::memory_order_relaxed);
                    continue;
                }
                if (!is_exact_out_of_body_function_target(root_, target, *child)) {
                    // A computed JMP may point into a shared block owned by another function. Loading that owner's
                    // complete body makes the native CFG absorb unrelated instructions into this root.
                    non_entry_target_body_skipped_count_.fetch_add(1U, std::memory_order_relaxed);
                    continue;
                }
                if (child->body.empty()) {
                    child_body_empty_count_.fetch_add(1U, std::memory_order_relaxed);
                    continue;
                }
                const auto child_instructions = instruction_cache_->instructions_for(*child);
                if (!child_instructions) {
                    // Without child evidence, no body can be safely added to the root-scoped native function database.
                    if (is_listing_cache_pressure(child_instructions.error()))
                        continue;
                    throw_listing_query_error("Unable to query decompiler child instructions", child_instructions.error());
                }
                const auto child_ranges = child->body.ranges();
                const bool child_is_one_byte_body = child_ranges.size() == 1U &&
                                                    child_ranges.front().start == child->key.entry &&
                                                    child_ranges.front().end == child->key.entry;
                bool child_instruction_fits_body{};
                if (child_is_one_byte_body && (**child_instructions).empty() && pcode_) {
                    // Accept a complete one-byte instruction when a sparse listing omits its row, but never use the
                    // next function's bytes to complete a truncated opcode.
                    const auto decoded_entry = pcode_->decode_from_memory(child->key.entry.offset);
                    child_instruction_fits_body = decoded_entry && decoded_entry->length == 1U;
                }
                if (child_is_one_byte_body && (**child_instructions).empty() && !child_instruction_fits_body) {
                    child_without_complete_instruction_count_.fetch_add(1U, std::memory_order_relaxed);
                    continue;
                }
                // A legacy child body that claims a different instruction inside the pinned root range cannot safely be
                // combined with the candidate; leave that call unresolved instead of borrowing the conflicting bytes.
                if (!root_.instruction_starts.empty() &&
                    std::ranges::any_of(**child_instructions, [&](const auto& child_instruction) {
                        return root_.body.contains(child_instruction.key.address) &&
                               !root_instruction_starts.contains(child_instruction.key.address.offset);
                    })) {
                    conflicting_evidence_skipped_count_.fetch_add(1U, std::memory_order_relaxed);
                    continue;
                }
                auto child_transfer_candidates = std::vector<core::Instruction>{};
                if ((**child_instructions).empty() && pcode_)
                    child_transfer_candidates = decode_function_transfer_candidates(*child, pcode_).candidates;
                const bool child_has_indirect_dispatch =
                    std::ranges::any_of(**child_instructions, [](const auto& candidate) {
                        return candidate.flow.kind == core::FlowKind::indirect_branch;
                    }) ||
                    std::ranges::any_of(child_transfer_candidates, [](const auto& candidate) {
                        return candidate.flow.kind == core::FlowKind::indirect_branch;
                    });
                if (child_has_indirect_dispatch) {
                    indirect_dispatcher_skipped_count_.fetch_add(1U, std::memory_order_relaxed);
                    continue;
                }
                const auto [unused, inserted] = callees.try_emplace(child->key.entry, std::move(*child));
                static_cast<void>(unused);
                if (!inserted)
                    duplicate_target_count_.fetch_add(1U, std::memory_order_relaxed);
                else
                    child_body_accepted_count_.fetch_add(1U, std::memory_order_relaxed);
            }
        }
        // Directly reached bodies can themselves be one-instruction JMP wrappers. Follow only this exact bounded
        // shape, matching Ghidra's ordinary branch flow without recursively importing arbitrary child CFGs.
        constexpr std::size_t maximum_direct_jump_wrapper_chain_bodies{16U};
        std::size_t followed_direct_jump_wrappers{};
        for (auto current = callees.begin(); current != callees.end() &&
                                                  followed_direct_jump_wrappers <
                                                      maximum_direct_jump_wrapper_chain_bodies;
             ++current) {
            const auto& wrapper = current->second;
            const auto& wrapper_ranges = wrapper.body.ranges();
            if (wrapper.external || wrapper_ranges.size() != 1U || wrapper_ranges.front().start != wrapper.key.entry ||
                wrapper_ranges.front().end.offset < wrapper_ranges.front().start.offset ||
                wrapper_ranges.front().end.offset - wrapper_ranges.front().start.offset >= 15U ||
                wrapper.instruction_starts.size() > 1U)
                continue;
            const auto wrapper_instructions = instruction_cache_->instructions_for(wrapper);
            if (!wrapper_instructions || (*wrapper_instructions)->size() != 1U)
                continue;
            const auto& jump = (**wrapper_instructions).front();
            if (jump.key.address != wrapper.key.entry || jump.length != wrapper_ranges.front().end.offset -
                                                                            wrapper_ranges.front().start.offset +
                                                                            1U ||
                jump.flow.kind != core::FlowKind::branch || !is_unconditional_jump_mnemonic(jump.mnemonic) ||
                !jump.flow.target || jump.flow.target->space != root_.key.entry.space ||
                wrapper.body.contains(*jump.flow.target))
                continue;
            const auto next = query_->function_at(*jump.flow.target);
            if (!next || next->external || next->body.empty() ||
                !is_exact_out_of_body_function_target(wrapper, *jump.flow.target, *next) ||
                callees.contains(next->key.entry))
                continue;
            const auto next_instructions = instruction_cache_->instructions_for(*next);
            if (!next_instructions || (*next_instructions)->empty() ||
                std::ranges::any_of(**next_instructions, [](const auto& instruction) {
                    return instruction.flow.kind == core::FlowKind::indirect_branch;
                }))
                continue;
            if (std::ranges::any_of(next->body.ranges(), [&](const auto& next_range) {
                    const auto intersects = [](const core::AddressRange& left, const core::AddressRange& right) {
                        return left.start.space == right.start.space && left.start.offset <= right.end.offset &&
                               right.start.offset <= left.end.offset;
                    };
                    if (std::ranges::any_of(root_.body.ranges(), [&](const auto& root_range) {
                            return intersects(root_range, next_range);
                        }))
                        return true;
                    return std::ranges::any_of(callees, [&](const auto& known) {
                        return known.first != next->key.entry &&
                               std::ranges::any_of(known.second.body.ranges(), [&](const auto& known_range) {
                                   return intersects(known_range, next_range);
                               });
                    });
                }))
                continue;
            const auto [inserted, was_inserted] = callees.try_emplace(next->key.entry, *next);
            static_cast<void>(inserted);
            if (was_inserted) {
                ++followed_direct_jump_wrappers;
                child_body_accepted_count_.fetch_add(1U, std::memory_order_relaxed);
            }
        }
        std::vector<recode::decompiler::FunctionDescription> result;
        result.reserve(callees.size());
        for (const auto& [unused, function] : callees) {
            static_cast<void>(unused);
            const auto maximum = std::ranges::max_element(function.body.ranges(), {},
                                                          [](const auto& range) { return range.end.offset; });
            if (maximum->end.offset == std::numeric_limits<std::uint64_t>::max()) {
                unsafe_range_skipped_count_.fetch_add(1U, std::memory_order_relaxed);
                continue;
            }
            recode::decompiler::FunctionDescription description{function.name, function.key.entry.offset,
                                                                maximum->end.offset + 1U};
            bool ranges_representable = true;
            for (const auto& range : function.body.ranges()) {
                if (range.end.offset == std::numeric_limits<std::uint64_t>::max()) {
                    ranges_representable = false;
                    break;
                }
                description.body_ranges.push_back(
                    recode::decompiler::FunctionCodeRange{range.start.offset, range.end.offset + 1U});
            }
            if (!ranges_representable) {
                unsafe_range_skipped_count_.fetch_add(1U, std::memory_order_relaxed);
                continue;
            }
            description.instruction_starts.reserve(function.instruction_starts.size());
            for (const auto start : function.instruction_starts)
                description.instruction_starts.push_back(start);
            result.push_back(std::move(description));
        }
        return result;
    }

    /// Resolves exact callee identities even when their bodies are not loaded into the root flow graph.
    /// @param address Exact native code-space offset used by a direct call operation.
    /// @return The named project function at that entry, or no result for an offcut or absent function.
    [[nodiscard]] std::optional<recode::decompiler::FunctionDescription>
    function_at(std::uint64_t address) const override {
        if (!query_ || address == std::numeric_limits<std::uint64_t>::max())
            return std::nullopt;
        const core::Address target{root_.key.entry.space, address};
        const auto function = query_->function_at(target);
        if (!function || function->key.entry != target || function->name.empty())
            return std::nullopt;
        recode::decompiler::FunctionDescription description{function->name, address, address + 1U};
        description.namespace_name = function->namespace_name;
        return description;
    }

    /// Returns aggregate discovery decisions after native function inventory setup.
    /// @return Counts of accepted child bodies and each bounded exclusion reason.
    [[nodiscard]] FunctionDiscoveryStatistics statistics() const noexcept {
        return FunctionDiscoveryStatistics{
            instruction_evidence_excluded_count_.load(std::memory_order_relaxed),
            indirect_target_skipped_count_.load(std::memory_order_relaxed),
            root_recursion_skipped_count_.load(std::memory_order_relaxed),
            child_function_missing_count_.load(std::memory_order_relaxed),
            child_body_empty_count_.load(std::memory_order_relaxed),
            non_entry_target_body_skipped_count_.load(std::memory_order_relaxed),
            child_without_complete_instruction_count_.load(std::memory_order_relaxed),
            conflicting_evidence_skipped_count_.load(std::memory_order_relaxed),
            indirect_dispatcher_skipped_count_.load(std::memory_order_relaxed),
            duplicate_target_count_.load(std::memory_order_relaxed),
            direct_call_target_body_skipped_count_.load(std::memory_order_relaxed),
            child_body_accepted_count_.load(std::memory_order_relaxed),
            unsafe_range_skipped_count_.load(std::memory_order_relaxed),
        };
    }

private:
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    std::shared_ptr<ContractPcodeProvider> pcode_;
    core::FunctionSnapshot root_;
    /// Request-local cache that shares chunk-backed listing evidence across providers.
    std::shared_ptr<QueryInstructionSnapshotCache> instruction_cache_;
    /// Number of project instructions outside exact candidate instruction evidence.
    mutable std::atomic<std::uint64_t> instruction_evidence_excluded_count_{};
    /// Number of indirect call or branch targets withheld from body discovery.
    mutable std::atomic<std::uint64_t> indirect_target_skipped_count_{};
    /// Number of calls back to the root function excluded from child inventory.
    mutable std::atomic<std::uint64_t> root_recursion_skipped_count_{};
    /// Number of direct target addresses without a function snapshot.
    mutable std::atomic<std::uint64_t> child_function_missing_count_{};
    /// Number of child function snapshots without a non-empty body.
    mutable std::atomic<std::uint64_t> child_body_empty_count_{};
    /// Number of offcut/local destinations that were not permitted to import an owning function body.
    mutable std::atomic<std::uint64_t> non_entry_target_body_skipped_count_{};
    /// Number of unverified one-byte GZF child bodies withheld from native range recovery.
    mutable std::atomic<std::uint64_t> child_without_complete_instruction_count_{};
    /// Number of child bodies conflicting with exact candidate evidence.
    mutable std::atomic<std::uint64_t> conflicting_evidence_skipped_count_{};
    /// Number of child bodies with unsupported indirect dispatcher branches.
    mutable std::atomic<std::uint64_t> indirect_dispatcher_skipped_count_{};
    /// Number of duplicate function targets collapsed by the ordered map.
    mutable std::atomic<std::uint64_t> duplicate_target_count_{};
    /// Direct call targets whose bodies were correctly omitted in favor of symbol/prototype metadata.
    mutable std::atomic<std::uint64_t> direct_call_target_body_skipped_count_{};
    /// Number of unique child bodies that passed discovery filters.
    mutable std::atomic<std::uint64_t> child_body_accepted_count_{};
    /// Number of child bodies whose inclusive ranges cannot become native half-open intervals.
    mutable std::atomic<std::uint64_t> unsafe_range_skipped_count_{};
};

/// Identifies one bounded tail jump that targets a named PE import-address-table slot.
struct ImportedTailCallTarget {
    /// Instruction address whose indirect branch transfers control to the import slot.
    std::uint64_t call_address{};
    /// Project import symbol whose address identifies the exact IAT slot.
    core::Symbol imported_symbol;
    /// Whether an exact project reference or the terminal owner-function fact proves no-return behavior.
    bool no_return{};
};

/// Compares two ASCII identifiers without locale-dependent case conversion.
[[nodiscard]] bool equals_ascii_case_insensitive(std::string_view left, std::string_view right) noexcept {
    if (left.size() != right.size())
        return false;
    const auto fold = [](unsigned char value) noexcept {
        return value >= 'A' && value <= 'Z' ? static_cast<unsigned char>(value + ('a' - 'A')) : value;
    };
    return std::ranges::equal(left, right, [&](char lhs, char rhs) {
        return fold(static_cast<unsigned char>(lhs)) == fold(static_cast<unsigned char>(rhs));
    });
}

/// Resolves only a verified DLL-qualified ordinal import to a stable API identifier for generated C source.
[[nodiscard]] std::string_view imported_windows_api_display_name(std::string_view imported_name,
                                                                 std::string_view import_module) noexcept {
    if (imported_name == "ordinal-151" && equals_ascii_case_insensitive(import_module, "WS2_32.DLL"))
        return "__WSAFDIsSet";
    return imported_name;
}

/// Finds an exact imported API identity regardless of whether this request reached it through a tail, branch, or call.
/// @param address Native slot address queried by the prototype provider.
/// @param address_space Address space containing the exact imported slot.
/// @param targets One-instruction unconditional import-tail transfers.
/// @param indirect_calls Exact CALLIND-to-IAT references in the root body.
/// @param branch_calls Exact BRANCHIND-to-IAT references in a larger root body.
/// @return The original external import symbol when one of the bounded edges names this exact slot.
[[nodiscard]] const core::Symbol* imported_symbol_for_prototype(
    std::uint64_t address, const core::AddressSpaceId& address_space,
    std::span<const ImportedTailCallTarget> targets,
    std::span<const ImportedTailCallTarget> indirect_calls,
    std::span<const ImportedTailCallTarget> branch_calls) noexcept {
    const auto matches = [&](std::span<const ImportedTailCallTarget> candidates) -> const core::Symbol* {
        const auto found = std::ranges::find_if(candidates, [&](const ImportedTailCallTarget& target) {
            return target.imported_symbol.kind == core::SymbolKind::external &&
                   target.imported_symbol.source == core::SymbolSource::import && target.imported_symbol.address &&
                   target.imported_symbol.address->space == address_space &&
                   target.imported_symbol.address->offset == address;
        });
        return found == candidates.end() ? nullptr : std::addressof(found->imported_symbol);
    };
    if (const auto* symbol = matches(targets))
        return symbol;
    if (const auto* symbol = matches(indirect_calls))
        return symbol;
    return matches(branch_calls);
}

/// Records bounded aggregate evidence used to resolve imported tail branches for one decompilation request.
struct ImportedTailCallEvidence final {
    /// Root instructions examined by the listing or bounded memory fallback.
    std::size_t root_instruction_count{};
    /// Whether import recovery had to decode immutable bytes because the listing query supplied no usable rows.
    bool fallback_scan_used{};
    /// Whether the bounded fallback decoded every byte in the root body successfully.
    bool fallback_scan_complete{};
    /// Root instructions that are indirect unconditional jumps and need target resolution.
    std::size_t candidate_jump_count{};
    /// Candidate jumps successfully decoded through the shared p-code provider.
    std::size_t decoded_jump_count{};
    /// P-code operations returned for candidate jumps by the provider used for native decompilation.
    std::size_t decoded_pcode_operation_count{};
    /// All symbols visible from the project query supplied to this request.
    std::size_t project_symbol_count{};
    /// Project symbols whose provenance is the PE import loader, regardless of their current kind.
    std::size_t import_source_symbol_count{};
    /// Project symbols classified as external, regardless of their current provenance.
    std::size_t external_kind_symbol_count{};
    /// Project symbols that identify named external imports.
    std::size_t imported_symbol_count{};
    /// Named imports addressable in the root's code/data space.
    std::size_t same_space_import_count{};
    /// BRANCHIND operations present in the decoded candidate jumps.
    std::size_t branch_indirect_count{};
    /// BRANCHIND operations whose exact slot matches a named import.
    std::size_t matching_import_slot_count{};
};

/// Determines whether a persisted assembly spelling names an unconditional x86 jump instruction.
/// @param mnemonic Listing mnemonic or full disassembly text captured for one instruction.
/// @return True for an omitted mnemonic or a spelling whose first token is `JMP`.
[[nodiscard]] bool is_unconditional_jump_mnemonic(std::string_view mnemonic) {
    if (mnemonic.empty())
        return true;
    const auto separator = mnemonic.find_first_of(" \t");
    const auto token = mnemonic.substr(0U, separator);
    return token == "JMP" || token == "jmp";
}

/// Keeps function bodies limited to control-flow edges that may cross a function boundary.
/// @param instruction Candidate transfer from the root or another recovered body.
/// @return True for direct/verified computed branches; calls are represented by symbols and prototypes only.
[[nodiscard]] bool is_function_body_transfer_candidate(const core::Instruction& instruction) {
    const auto separator = instruction.mnemonic.find_first_of(" \t");
    const auto mnemonic = std::string_view{instruction.mnemonic}.substr(0U, separator);
    const bool call_mnemonic = mnemonic.starts_with("CALL") || mnemonic.starts_with("call");
    if (call_mnemonic || instruction.flow.kind == core::FlowKind::call ||
        instruction.flow.kind == core::FlowKind::conditional_call ||
        instruction.flow.kind == core::FlowKind::indirect_call ||
        instruction.flow.kind == core::FlowKind::return_op)
        return false;
    if (instruction.flow.kind == core::FlowKind::branch ||
        instruction.flow.kind == core::FlowKind::conditional_branch ||
        instruction.flow.kind == core::FlowKind::indirect_branch)
        return true;
    return instruction.flow.target.has_value() || is_unconditional_jump_mnemonic(instruction.mnemonic);
}

/// Finds one exact direct target from listing flow or a decoded direct CALL/BRANCH operation.
/// @param instruction Project instruction restricted to the selected candidate body.
/// @param code_space Address space whose offsets identify local function entries.
/// @param decoded Decoder result used only when listing flow omitted a direct CALL or JMP target.
/// @return The direct project-space target when its representation is exact; otherwise no target.
[[nodiscard]] std::optional<core::Address> direct_transfer_target(const core::Instruction& instruction,
                                                                  const core::AddressSpaceId& code_space,
                                                                  const core::DecodedInstruction* decoded) {
    // Prefer persisted listing flow because it is already resolved in the project's code space.
    if (instruction.flow.target && instruction.flow.kind != core::FlowKind::indirect_branch &&
        instruction.flow.kind != core::FlowKind::indirect_call) {
        core::Address target = *instruction.flow.target;
        // A few older snapshots preserve a direct target as a constant-space address.
        if (target.space == "const")
            target.space = code_space;
        if (target.space == code_space)
            return target;
    }

    // A computed transfer must not acquire a symbol merely because its p-code input looks numeric.
    if (decoded == nullptr || instruction.flow.kind == core::FlowKind::indirect_branch ||
        instruction.flow.kind == core::FlowKind::indirect_call)
        return std::nullopt;
    const bool direct_call = instruction.flow.kind == core::FlowKind::call ||
                             instruction.flow.kind == core::FlowKind::conditional_call ||
                             (instruction.mnemonic.size() >= 4U &&
                              (instruction.mnemonic.substr(0U, 4U) == "CALL" ||
                               instruction.mnemonic.substr(0U, 4U) == "call"));
    const bool direct_jump = instruction.flow.kind == core::FlowKind::branch || instruction.mnemonic == "JMP" ||
                             instruction.mnemonic == "jmp";
    // Decode only direct transfer mnemonics so a missing listing target cannot turn an indirect JMP into an address.
    if (!direct_call && !direct_jump)
        return std::nullopt;

    // Persisted listing flow can lack a target even when Sleigh retains a direct CALL or BRANCH input. CALLIND and
    // BRANCHIND are deliberately excluded because their first inputs are computed runtime values.
    for (const core::PcodeOp& operation : decoded->pcode) {
        const bool matching_direct_transfer =
            (direct_call && operation.opcode == core::PcodeOpcode::call) ||
            (direct_jump && operation.opcode == core::PcodeOpcode::branch);
        if (!matching_direct_transfer || operation.inputs.empty())
            continue;
        const core::StorageLocation& target_input = operation.inputs.front();
        // Only constant-space offsets and already-resolved code offsets identify a unique local entry.
        if (target_input.space != "const" && target_input.space != code_space)
            continue;
        return core::Address{code_space, target_input.offset};
    }
    return std::nullopt;
}

/// Identifies importer bookkeeping names that preserve a source-row identity without providing a callable name.
/// @param name Raw GZF symbol name or its identifier-normalized spelling.
/// @return True only for the complete placeholder pattern with a decimal row ID.
[[nodiscard]] bool is_unnamed_project_symbol(std::string_view name) noexcept {
    if (name.starts_with("<unnamed symbol ") && name.ends_with('>')) {
        name.remove_prefix(std::string_view{"<unnamed symbol "}.size());
        name.remove_suffix(1U);
    } else if (name.starts_with("_unnamed_symbol_")) {
        name.remove_prefix(std::string_view{"_unnamed_symbol_"}.size());
    } else {
        return false;
    }
    return !name.empty() && std::ranges::all_of(name, [](char digit) { return digit >= '0' && digit <= '9'; });
}

/// Resolves a named function symbol only at its exact project address and code address space.
/// @param symbols Current symbol projection already captured from the pinned project query.
/// @param target Exact direct-transfer target whose project function name is requested.
/// @return A native function symbol description selected by symbol priority, or no match for aliases of another kind.
[[nodiscard]] std::optional<recode::decompiler::SymbolDescription>
project_function_symbol_description(std::span<const core::Symbol> symbols, const core::Address& target) {
    const core::Symbol* selected = nullptr;
    for (const auto& symbol : symbols) {
        // A name-missing GZF row can be primary, but its display placeholder cannot name a C++ call target.
        if (symbol.kind != core::SymbolKind::function || symbol.name.empty() || is_unnamed_project_symbol(symbol.name) ||
            !symbol.address ||
            symbol.address->space != target.space || symbol.address->offset != target.offset)
            continue;
        const bool stronger_symbol =
            selected == nullptr || std::tie(symbol.primary, symbol.source_priority) >
                                       std::tie(selected->primary, selected->source_priority);
        const bool stable_tie_break =
            selected != nullptr && symbol.primary == selected->primary &&
            symbol.source_priority == selected->source_priority &&
            std::tie(symbol.namespace_name, symbol.name) < std::tie(selected->namespace_name, selected->name);
        if (stronger_symbol || stable_tie_break)
            selected = std::addressof(symbol);
    }
    if (selected == nullptr)
        return std::nullopt;
    return recode::decompiler::SymbolDescription{.address = target.offset,
                                                  .name = selected->name,
                                                  .namespace_name = selected->namespace_name,
                                                  .kind = recode::decompiler::SymbolKind::function,
                                                  .space = target.space.name()};
}

/// Converts exact raw function identity metadata into the native symbol used for direct transfers.
/// @param function Raw project function identity, which may be present when body selection is ambiguous.
/// @param target Exact transfer target that must match the stored function entry.
/// @return A named function symbol for an exact nonempty identity, or no match for stale or unrelated metadata.
[[nodiscard]] std::optional<recode::decompiler::SymbolDescription>
project_function_identity_symbol_description(const std::optional<core::FunctionSnapshot>& function,
                                             const core::Address& target) {
    if (!function || function->key.entry != target || function->name.empty())
        return std::nullopt;
    return recode::decompiler::SymbolDescription{.address = target.offset,
                                                  .name = function->name,
                                                  .namespace_name = function->namespace_name,
                                                  .kind = recode::decompiler::SymbolKind::function,
                                                  .space = target.space.name()};
}

/// Recognizes the default address-derived name so exact symbol aliases do not override user-defined names.
/// @param name Function name from the current project snapshot.
/// @param address Exact code-entry offset encoded by the default name.
/// @return True only when the complete hexadecimal suffix equals the entry offset.
[[nodiscard]] bool is_default_function_name_at(std::string_view name, std::uint64_t address) noexcept {
    constexpr std::string_view prefix{"FUN_"};
    if (!name.starts_with(prefix) || name.size() == prefix.size())
        return false;
    std::uint64_t named_address{};
    const auto digits = name.substr(prefix.size());
    const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), named_address, 16);
    return error == std::errc{} && end == digits.data() + digits.size() && named_address == address;
}

/// Builds symbol entries for exact direct transfers while leaving child-body discovery to FunctionProvider.
/// @tparam FunctionResolver Callable that resolves one exact call target to its project function snapshot.
/// @tparam DecodedResolver Callable that returns a cached decode only for direct transfers missing a listing target.
/// @tparam SymbolResolver Callable that resolves an exact target through the pinned project symbol snapshot.
/// @tparam ExactSymbolBatchResolver Callable that loads exact function aliases for selected targets in one batch.
/// @param root_instructions Instructions already restricted to the selected function's candidate body.
/// @param code_space Address space whose call targets can name local project functions.
/// @param resolve_function Lookup that returns the function owning an exact call target, if present.
/// @param resolve_decoded Lookup that decodes a root instruction only when listing flow omitted its exact target.
/// @param resolve_symbol Lookup that supplies the exact project function symbol when no named function row exists.
/// @param resolve_exact_symbols Bounded lookup for aliases of targets with empty or address-derived function names.
/// @return One entry-address-ordered function symbol for each distinct named direct callee or tail target.
template <typename FunctionResolver, typename DecodedResolver, typename SymbolResolver,
          typename ExactSymbolBatchResolver>
[[nodiscard]] std::vector<recode::decompiler::SymbolDescription> direct_callee_symbol_descriptions(
    std::span<const core::Instruction* const> root_instructions, const core::AddressSpaceId& code_space,
    FunctionResolver&& resolve_function, DecodedResolver&& resolve_decoded, SymbolResolver&& resolve_symbol,
    ExactSymbolBatchResolver&& resolve_exact_symbols) {
    std::map<std::uint64_t, core::Address> targets_by_entry;
    for (const core::Instruction* instruction : root_instructions) {
        if (instruction == nullptr || instruction->flow.kind == core::FlowKind::indirect_branch ||
            instruction->flow.kind == core::FlowKind::indirect_call) {
            continue;
        }

        const core::DecodedInstruction* decoded = nullptr;
        auto target = direct_transfer_target(*instruction, code_space, decoded);
        const bool direct_call_candidate = instruction->flow.kind == core::FlowKind::call ||
                                           instruction->flow.kind == core::FlowKind::conditional_call ||
                                           (instruction->mnemonic.size() >= 4U &&
                                            (instruction->mnemonic.substr(0U, 4U) == "CALL" ||
                                             instruction->mnemonic.substr(0U, 4U) == "call"));
        const bool direct_jump_candidate = instruction->flow.kind == core::FlowKind::branch ||
                                           instruction->mnemonic == "JMP" || instruction->mnemonic == "jmp";
        if (!target && (direct_call_candidate || direct_jump_candidate))
            target = direct_transfer_target(*instruction, code_space, std::invoke(resolve_decoded, *instruction));
        if (!target)
            continue;
        targets_by_entry.try_emplace(target->offset, *target);
    }

    // Exact function-entry lookup excludes direct branches into the middle of a function body.
    // Retain only the bounded identity needed by the symbol adapter, not each callee's potentially large body/CFG.
    std::map<std::uint64_t, std::optional<recode::decompiler::SymbolDescription>> functions_by_entry;
    std::vector<core::Address> alias_candidates;
    for (const auto& [entry, target] : targets_by_entry) {
        std::optional<core::FunctionSnapshot> function = std::invoke(resolve_function, target);
        std::optional<recode::decompiler::SymbolDescription> function_symbol;
        if (function && function->key.entry == target) {
            const bool has_callable_name = !function->name.empty() && !is_unnamed_project_symbol(function->name);
            if (!has_callable_name || is_default_function_name_at(function->name, target.offset))
                alias_candidates.push_back(target);
            if (has_callable_name)
                function_symbol.emplace(recode::decompiler::SymbolDescription{
                    .address = target.offset, .name = function->name, .namespace_name = function->namespace_name,
                    .kind = recode::decompiler::SymbolKind::function, .space = target.space.name()});
        }
        functions_by_entry.emplace(entry, std::move(function_symbol));
    }
    // Resolve aliases together; per-callee symbol SQL queries would turn a caller into an N-query request.
    const auto exact_aliases = std::invoke(resolve_exact_symbols, std::span<const core::Address>{alias_candidates});
    std::map<std::uint64_t, recode::decompiler::SymbolDescription> exact_aliases_by_entry;
    for (const auto& symbol : exact_aliases) {
        if (symbol.kind == recode::decompiler::SymbolKind::function && !symbol.name.empty() &&
            !is_unnamed_project_symbol(symbol.name))
            exact_aliases_by_entry.try_emplace(symbol.address, symbol);
    }

    std::map<std::uint64_t, recode::decompiler::SymbolDescription> symbols_by_entry;
    for (const auto& [entry, target] : targets_by_entry) {
        const auto function = functions_by_entry.find(entry);
        const auto exact_alias = exact_aliases_by_entry.find(target.offset);
        const bool has_exact_alias = exact_alias != exact_aliases_by_entry.end() &&
                                     exact_alias->second.space == target.space.name();
        if (function != functions_by_entry.end() && function->second) {
            if (!is_default_function_name_at(function->second->name, target.offset)) {
                symbols_by_entry.insert_or_assign(entry, *function->second);
            } else if (has_exact_alias && !is_default_function_name_at(exact_alias->second.name, target.offset)) {
                symbols_by_entry.insert_or_assign(entry, exact_alias->second);
            } else {
                // Keep the stable address-derived identity if the bounded alias lookup has no named result.
                symbols_by_entry.insert_or_assign(entry, *function->second);
            }
            continue;
        }
        if (has_exact_alias) {
            symbols_by_entry.insert_or_assign(entry, exact_alias->second);
            continue;
        }
        const auto symbol = std::invoke(resolve_symbol, target);
        if (symbol && symbol->address == target.offset && symbol->space == target.space.name() &&
            symbol->kind == recode::decompiler::SymbolKind::function && !symbol->name.empty() &&
            !is_unnamed_project_symbol(symbol->name))
            symbols_by_entry.insert_or_assign(entry, *symbol);
    }

    std::vector<recode::decompiler::SymbolDescription> result;
    result.reserve(symbols_by_entry.size());
    for (auto& [unused, symbol] : symbols_by_entry) {
        static_cast<void>(unused);
        result.push_back(std::move(symbol));
    }
    return result;
}

/// Finds data-space slots whose values feed an unconditional indirect branch.
/// @param instructions Root-body instructions captured from the immutable project query.
/// @param code_space Address space shared by code and statically addressed PE data slots.
/// @return Sorted unique offsets that must stay symbolic during immutable-memory propagation.
[[nodiscard]] std::vector<std::uint64_t>
identify_indirect_branch_storage_slots(std::span<const core::Instruction> instructions,
                                       const core::AddressSpaceId& code_space) {
    std::vector<std::uint64_t> result;
    for (const auto& instruction : instructions) {
        if (instruction.flow.kind == core::FlowKind::indirect_branch && instruction.flow.indirect_target &&
            instruction.flow.indirect_target->space == code_space)
            result.push_back(instruction.flow.indirect_target->offset);

        // Some project snapshots retain BRANCHIND p-code but omit the decoder's indirect-target summary. The p-code
        // operand is still exact evidence for a statically addressed slot, so preserve that cell as dynamic too.
        for (const auto& operation : instruction.pcode.operations) {
            if (operation.opcode != core::PcodeOpcode::branch_ind || operation.inputs.empty() ||
                operation.inputs.front().space != code_space)
                continue;
            result.push_back(operation.inputs.front().offset);
        }
    }
    std::ranges::sort(result);
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}

/// Resolves a migrated IAT cell whose native address and opaque external symbol are stored separately.
/// @param slot Exact RAM cell proven by the decoded indirect jump, not a guessed code address.
/// @param references Complete bounded outgoing reference page for that cell.
/// @param symbols Pinned project symbols, including imports whose addresses are not in native RAM.
/// @return The imported symbol rebound to the cell, or no match for missing or conflicting identities.
[[nodiscard]] std::optional<core::Symbol> migrated_import_symbol_at_slot(
    const core::Address& slot, std::span<const core::Reference> references, std::span<const core::Symbol> symbols) {
    std::optional<core::Address> external_entry;
    for (const auto& reference : references) {
        // GZF stores opaque reference endpoints in ghidra-key, not the ghidra-external prototype index.
        if (reference.source != slot || !reference.external || !reference.target ||
            reference.target->space.name() != "ghidra-key")
            continue;
        // A cell with competing external identities does not prove one import, even if one name is known.
        if (external_entry && *external_entry != *reference.target)
            return std::nullopt;
        external_entry = reference.target;
    }
    if (!external_entry)
        return std::nullopt;
    const auto identity = "ghidra-key:" + hex_offset(external_entry->offset);
    const core::Symbol* match{};
    for (const auto& symbol : symbols) {
        if (symbol.kind != core::SymbolKind::external || symbol.source != core::SymbolSource::import ||
            symbol.name.empty() || symbol.external_identity != identity)
            continue;
        if (match != nullptr && (match->name != symbol.name || match->namespace_name != symbol.namespace_name))
            return std::nullopt;
        match = std::addressof(symbol);
    }
    if (match == nullptr)
        return std::nullopt;
    auto result = *match;
    result.address = slot;
    return result;
}

/// Adapts focused pure-helper callers that have no exact project-symbol batch available.
/// @tparam FunctionResolver Exact function-entry query used during direct-transfer discovery.
/// @tparam DecodedResolver Cached decoder used when listing flow omitted a direct target.
/// @tparam SymbolResolver Exact project symbol lookup when no function row exists.
/// @param root_instructions Instructions already restricted to the selected function body.
/// @param code_space Address space whose direct targets are resolved.
/// @param resolve_function Exact project function-entry query.
/// @param resolve_decoded Optional decode lookup for incomplete listing flow metadata.
/// @param resolve_symbol Exact project symbol lookup for targets without a function row.
/// @return Address-ordered direct callee symbols, without requesting alias pages.
template <typename FunctionResolver, typename DecodedResolver, typename SymbolResolver>
[[nodiscard]] std::vector<recode::decompiler::SymbolDescription> direct_callee_symbol_descriptions(
    std::span<const core::Instruction* const> root_instructions, const core::AddressSpaceId& code_space,
    FunctionResolver&& resolve_function, DecodedResolver&& resolve_decoded, SymbolResolver&& resolve_symbol) {
    const auto no_exact_aliases = [](std::span<const core::Address>) {
        return std::vector<recode::decompiler::SymbolDescription>{};
    };
    return direct_callee_symbol_descriptions(root_instructions, code_space, std::forward<FunctionResolver>(resolve_function),
                                             std::forward<DecodedResolver>(resolve_decoded),
                                             std::forward<SymbolResolver>(resolve_symbol), no_exact_aliases);
}

/// Finds indirect unconditional jumps whose p-code names an exact imported IAT cell.
/// @param instructions Decoded instructions in the root function body.
/// @param symbols Project symbols available in the same pinned query revision.
/// @param code_space Address space containing the root and import-slot offsets.
/// @param evidence Optional aggregate sink that records why a candidate did or did not match an import.
/// @param resolve_migrated_slot Optional bounded lookup for imports lacking a native-addressed symbol.
/// @return One target record per distinct call-site/IAT-slot pair, in instruction order.
[[nodiscard]] std::vector<ImportedTailCallTarget>
identify_imported_tail_calls(std::span<const core::DecodedInstruction> instructions,
                             std::span<const core::Symbol> symbols,
                             const core::AddressSpaceId& code_space,
                             ImportedTailCallEvidence* evidence = nullptr,
                             const std::function<std::optional<core::Symbol>(const core::Address&)>&
                                 resolve_migrated_slot = {}) {
    std::map<std::uint64_t, core::Symbol> imported_symbols_by_slot;
    for (const auto& symbol : symbols) {
        if (evidence != nullptr) {
            ++evidence->project_symbol_count;
            evidence->import_source_symbol_count += symbol.source == core::SymbolSource::import ? 1U : 0U;
            evidence->external_kind_symbol_count += symbol.kind == core::SymbolKind::external ? 1U : 0U;
        }
        if (symbol.kind != core::SymbolKind::external || symbol.source != core::SymbolSource::import)
            continue;
        if (evidence != nullptr)
            ++evidence->imported_symbol_count;
        if (!symbol.address || symbol.name.empty())
            continue;
        if (symbol.address->space != code_space)
            continue;
        if (evidence != nullptr)
            ++evidence->same_space_import_count;
        imported_symbols_by_slot.try_emplace(symbol.address->offset, symbol);
    }
    if (imported_symbols_by_slot.empty() && !resolve_migrated_slot)
        return {};

    std::vector<ImportedTailCallTarget> result;
    std::set<std::pair<std::uint64_t, std::uint64_t>> observed_call_sites;
    for (const auto& instruction : instructions) {
        const bool has_conditional_branch = std::ranges::any_of(instruction.pcode, [](const core::PcodeOp& operation) {
            return operation.opcode == core::PcodeOpcode::cbranch;
        });
        const bool has_indirect_call = std::ranges::any_of(instruction.pcode, [](const core::PcodeOp& operation) {
            return operation.opcode == core::PcodeOpcode::call_ind;
        });
        // P-code is authoritative when persisted listing metadata omits its mnemonic or flow kind. Explicit calls,
        // conditional transfers, and other named instructions still cannot be reinterpreted as a tail jump.
        if (instruction.flow.kind == core::FlowKind::conditional_branch ||
            instruction.flow.kind == core::FlowKind::conditional_call || instruction.flow.kind == core::FlowKind::call ||
            instruction.flow.kind == core::FlowKind::indirect_call || instruction.flow.kind == core::FlowKind::return_op ||
            has_conditional_branch || has_indirect_call || !is_unconditional_jump_mnemonic(instruction.mnemonic))
            continue;
        std::vector<std::pair<core::StorageLocation, core::StorageLocation>> copied_from_ram;
        for (const auto& operation : instruction.pcode) {
            if (operation.output) {
                // SLEIGH can copy the fixed RAM slot into a temporary before BRANCHIND consumes it. Never
                // follow computed values or a stale COPY overwritten by another operation in this instruction.
                std::erase_if(copied_from_ram, [&](const auto& copy) {
                    const auto& previous = copy.first;
                    const auto& write = *operation.output;
                    if (previous.space != write.space || write.size == 0U)
                        return false;
                    return previous.offset <= write.offset ? write.offset - previous.offset < previous.size
                                                           : previous.offset - write.offset < write.size;
                });
                if (operation.opcode == core::PcodeOpcode::copy && operation.inputs.size() == 1U &&
                    operation.inputs.front().space == code_space && operation.inputs.front().size != 0U &&
                    operation.inputs.front().size == operation.output->size)
                    copied_from_ram.emplace_back(*operation.output, operation.inputs.front());
            }
            if (operation.opcode != core::PcodeOpcode::branch_ind || operation.inputs.empty())
                continue;
            if (evidence != nullptr)
                ++evidence->branch_indirect_count;
            const auto& operand = operation.inputs.front();
            const auto copied = std::ranges::find(copied_from_ram, operand,
                                                   &decltype(copied_from_ram)::value_type::first);
            const auto& branch_target = copied == copied_from_ram.end() ? operand : copied->second;
            if (branch_target.space.name() != code_space.name())
                continue;
            if (!observed_call_sites.emplace(instruction.address, branch_target.offset).second)
                continue;
            const auto imported_symbol = imported_symbols_by_slot.find(branch_target.offset);
            if (imported_symbol != imported_symbols_by_slot.end()) {
                result.push_back(ImportedTailCallTarget{instruction.address, imported_symbol->second, false});
            } else if (resolve_migrated_slot) {
                auto migrated_symbol = resolve_migrated_slot(core::Address{code_space, branch_target.offset});
                if (!migrated_symbol)
                    continue;
                result.push_back(ImportedTailCallTarget{instruction.address, std::move(*migrated_symbol), false});
            } else {
                continue;
            }
            if (evidence != nullptr)
                ++evidence->matching_import_slot_count;
        }
    }
    return result;
}

/// Finds named imports reached by unconditional BRANCHIND operations inside multi-instruction functions.
/// @param instructions Root-body instruction snapshots that identify possible unconditional jump sites.
/// @param symbols Project symbols captured from the same revision-pinned query.
/// @param code_space Address space containing both the root body and PE import slots.
/// @param decode_instruction Callback that decodes p-code for one persisted instruction when its snapshot omits it.
/// @return One exact imported target per branch site, excluding computed pointers and ordinary CALLIND operations.
template <typename DecodeInstruction>
[[nodiscard]] std::vector<ImportedTailCallTarget>
identify_imported_branch_calls(std::span<const core::Instruction* const> instructions,
                               std::span<const core::Symbol> symbols,
                               const core::AddressSpaceId& code_space, DecodeInstruction&& decode_instruction) {
    std::map<std::uint64_t, core::Symbol> imported_symbols_by_slot;
    for (const auto& symbol : symbols) {
        if (symbol.kind != core::SymbolKind::external || symbol.source != core::SymbolSource::import ||
            !symbol.address || symbol.address->space != code_space || symbol.name.empty())
            continue;
        imported_symbols_by_slot.try_emplace(symbol.address->offset, symbol);
    }

    std::vector<ImportedTailCallTarget> result;
    std::set<std::pair<std::uint64_t, std::uint64_t>> observed_call_sites;
    for (const core::Instruction* instruction : instructions) {
        if (instruction == nullptr || instruction->flow.kind == core::FlowKind::conditional_branch ||
            instruction->flow.kind == core::FlowKind::conditional_call || instruction->flow.kind == core::FlowKind::call ||
            instruction->flow.kind == core::FlowKind::indirect_call || instruction->flow.kind == core::FlowKind::return_op ||
            !is_unconditional_jump_mnemonic(instruction->mnemonic))
            continue;

        // Durable instruction rows can omit low p-code, so inspect the same decode used by native decompilation
        // before deciding whether the jump reaches a fixed import slot.
        const auto* decoded = std::invoke(decode_instruction, *instruction);
        if (decoded == nullptr || decoded->flow.kind == core::FlowKind::conditional_branch ||
            decoded->flow.kind == core::FlowKind::conditional_call || decoded->flow.kind == core::FlowKind::call ||
            decoded->flow.kind == core::FlowKind::indirect_call || decoded->flow.kind == core::FlowKind::return_op ||
            !is_unconditional_jump_mnemonic(decoded->mnemonic))
            continue;
        const bool has_conditional_branch = std::ranges::any_of(decoded->pcode, [](const core::PcodeOp& operation) {
            return operation.opcode == core::PcodeOpcode::cbranch;
        });
        const bool has_indirect_call = std::ranges::any_of(decoded->pcode, [](const core::PcodeOp& operation) {
            return operation.opcode == core::PcodeOpcode::call_ind;
        });
        if (has_conditional_branch || has_indirect_call)
            continue;

        for (const auto& operation : decoded->pcode) {
            if (operation.opcode != core::PcodeOpcode::branch_ind || operation.inputs.empty())
                continue;
            const auto& branch_target = operation.inputs.front();
            if (branch_target.space != code_space)
                continue;
            const auto imported_symbol = imported_symbols_by_slot.find(branch_target.offset);
            if (imported_symbol == imported_symbols_by_slot.end() ||
                !observed_call_sites.emplace(instruction->key.address.offset, branch_target.offset).second)
                continue;
            result.push_back(ImportedTailCallTarget{decoded->address, imported_symbol->second, false});
        }
    }
    return result;
}

/// Resolves an indirect call only when its CALLIND input is a COPY of an exact imported IAT cell.
/// @param instruction Decoded indirect-call instruction with its ordered p-code operations.
/// @param query Optional pinned project view used to resolve GZF references from an IAT cell to an opaque external key.
/// @param symbols Project symbols whose imported external entries identify PE IAT slots.
/// @param code_space Address space shared by executable code and PE import slots.
/// @return The exact imported slot and symbol, or no value when the call target is not a direct IAT load.
[[nodiscard]] std::optional<ImportedTailCallTarget>
identify_imported_indirect_call(const core::DecodedInstruction& instruction,
                                std::span<const core::Symbol> symbols,
                                const core::AddressSpaceId& code_space,
                                const core::contracts::IProjectQuery* query = nullptr) {
    const bool has_indirect_call = std::ranges::any_of(instruction.pcode, [](const core::PcodeOp& operation) {
        return operation.opcode == core::PcodeOpcode::call_ind;
    });
    if (!has_indirect_call)
        return std::nullopt;

    // CALLIND consumes the pointer value, not the IAT cell address. Follow only an in-instruction COPY
    // definition so register-indirect calls and computed function pointers remain unresolved.
    std::vector<std::pair<core::StorageLocation, core::StorageLocation>> copied_values;
    for (const auto& operation : instruction.pcode) {
        if (operation.opcode == core::PcodeOpcode::copy && operation.output && operation.inputs.size() == 1U)
            copied_values.emplace_back(*operation.output, operation.inputs.front());
        if (operation.opcode != core::PcodeOpcode::call_ind || operation.inputs.size() != 1U)
            continue;
        const auto source = std::ranges::find_if(copied_values.rbegin(), copied_values.rend(), [&](const auto& definition) {
            return definition.first == operation.inputs.front();
        });
        if (source == copied_values.rend() || source->second.space != code_space || source->second.size == 0U ||
            source->second.size != operation.inputs.front().size)
            continue;
        const auto imported_symbol = std::ranges::find_if(symbols, [&](const core::Symbol& symbol) {
            return symbol.kind == core::SymbolKind::external && symbol.source == core::SymbolSource::import &&
                   symbol.address && symbol.address->space == code_space &&
                   symbol.address->offset == source->second.offset && !symbol.name.empty();
        });
        if (imported_symbol != symbols.end())
            return ImportedTailCallTarget{instruction.address, *imported_symbol, false};

        if (query == nullptr)
            continue;
        // GZF keeps the import name as an opaque external symbol and may attach that identity to the call site or
        // the loaded IAT cell. Probe both exact source rows; the retained external key must match the symbol identity.
        const std::array reference_sources{core::Address{code_space, instruction.address},
                                           core::Address{code_space, source->second.offset}};
        for (const auto& reference_source : reference_sources) {
            const auto references = query->references_from_checked(reference_source);
            if (!references)
                throw std::runtime_error("Unable to query imported call references: " + references.error().message);
            for (const auto& reference : *references) {
                // GZF external references retain an address-space key rather than a native entity id or label.
                // Reconstruct its canonical text form so the imported symbol can supply the real API name.
                const std::string external_identity =
                    reference.target && reference.external
                        ? "ghidra-key:" + hex_offset(reference.target->offset)
                        : std::string{};
                const auto external_symbol = std::ranges::find_if(symbols, [&](const core::Symbol& symbol) {
                    return symbol.kind == core::SymbolKind::external && symbol.source == core::SymbolSource::import &&
                           !symbol.name.empty() && !symbol.external_identity.empty() &&
                           (symbol.external_identity == reference.location_name ||
                            symbol.external_identity == external_identity ||
                            (reference.target_entity && *reference.target_entity == symbol.id));
                });
                if (external_symbol == symbols.end())
                    continue;
                auto resolved_symbol = *external_symbol;
                resolved_symbol.address = core::Address{code_space, source->second.offset};
                return ImportedTailCallTarget{instruction.address, std::move(resolved_symbol), false};
            }
        }
    }
    return std::nullopt;
}

/// Tests whether captured project references classify one exact imported call as non-returning.
/// @param references References produced by the candidate call instruction.
/// @param call_address Address of the indirect call instruction.
/// @param imported_slot Exact IAT address resolved from the call's p-code.
/// @param code_space Address space shared by the call and import slot.
/// @param function_no_return Whether the owning function has an authoritative no-return fact.
/// @param terminal_instruction Optional final instruction address in the owning function body.
/// @return True for an exact `call_return` reference or a terminal import call in a no-return function.
[[nodiscard]] bool imported_call_is_non_returning(std::span<const core::Reference> references,
                                                  std::uint64_t call_address, std::uint64_t imported_slot,
                                                  const core::AddressSpaceId& code_space, bool function_no_return,
                                                  std::optional<std::uint64_t> terminal_instruction) {
    const bool explicit_call_fact = std::ranges::any_of(references, [&](const core::Reference& reference) {
        if (reference.source != core::Address{code_space, call_address} || !reference.target ||
            reference.target->space != code_space || reference.target->offset != imported_slot ||
            !reference.flow_override || reference.flow_override->kind != "call_return")
            return false;
        return reference.kind == core::ReferenceKind::conditional_call ||
               reference.kind == core::ReferenceKind::unconditional_call ||
               reference.kind == core::ReferenceKind::computed_call || reference.kind == core::ReferenceKind::external;
    });
    // Some project revisions retain the no-return function flag and clipped body but not the external call edge's
    // override. A final IAT call in that already-authoritative body is the only safe callsite fallback: earlier calls
    // such as GetCurrentProcess inside an exit routine must keep their returning behavior.
    const bool terminal_function_fact = function_no_return && terminal_instruction && call_address == *terminal_instruction;
    return explicit_call_fact || terminal_function_fact;
}

/// Tests whether the project has already classified an exact indirect import call as non-returning.
/// @param query Revision-pinned project view supplying the call's persisted reference facts.
/// @param call_address Address of the indirect call instruction.
/// @param imported_slot Exact IAT address resolved from the call's p-code.
/// @param code_space Address space shared by the call and import slot.
/// @param function_no_return Whether the owning function has an authoritative no-return fact.
/// @param terminal_instruction Optional final instruction address in the owning function body.
/// @return True for an exact `call_return` reference or a terminal import call in a no-return function.
/// @throws std::runtime_error If the SQLite-backed reference query fails, allowing request setup to report failure.
[[nodiscard]] bool imported_call_is_non_returning(const core::contracts::IProjectQuery& query,
                                                  std::uint64_t call_address, std::uint64_t imported_slot,
                                                  const core::AddressSpaceId& code_space, bool function_no_return,
                                                  std::optional<std::uint64_t> terminal_instruction) {
    const auto references = query.references_from_checked(core::Address{code_space, call_address});
    if (!references)
        throw std::runtime_error("Unable to query imported call references: " + references.error().message);
    return imported_call_is_non_returning(*references, call_address, imported_slot, code_space, function_no_return,
                                          terminal_instruction);
}

/// Identifies address-derived global labels so they remain native fallbacks instead of replacing semantic names.
/// @param name Candidate data label supplied by project analysis or the image loader.
/// @return True only for a generated `DAT_<hex-address>` label, false for meaningful export or analysis names.
[[nodiscard]] bool is_generated_data_label(std::string_view name) {
    if (!name.starts_with("DAT_") || name.size() == 4U)
        return false;
    return std::ranges::all_of(name.substr(4U), [](char character) {
        return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f') ||
               (character >= 'A' && character <= 'F');
    });
}

/// Resolves only the canonical type descriptors referenced by active decompilation requests.
struct ProjectTypeSnapshot final {
    /// Counts the bounded descriptor work completed before installing a page of native prototypes.
    struct PrefetchStatistics final {
        std::size_t requested_count{};
        std::size_t loaded_count{};
        std::size_t batch_count{};
        bool limit_reached{};
        bool failed{};
    };

    /// Small seed map retained for focused provider tests and explicitly supplied descriptors.
    mutable std::map<std::string, core::DataTypeDescriptor> by_id;
    /// Exact names already associated with a stable identity, including provider test seeds.
    mutable std::map<std::string, std::string> id_by_name;
    /// LRU order for the bounded descriptor working set; newest identities are at the front.
    mutable std::list<std::string> type_cache_lru;
    /// Direct access to each identity's LRU node for constant-time cache-hit promotion.
    mutable std::unordered_map<std::string, std::list<std::string>::iterator> type_cache_lru_positions;
    /// Estimated bytes retained by canonical name aliases, in addition to the entry-count cap.
    mutable std::size_t cached_type_name_bytes{};
    /// Scalar sizes hydrated in batches for access-scoped project globals.
    mutable std::map<std::string, std::uint64_t> size_by_id;
    /// Guards the bounded descriptor/name caches shared by concurrent queue workers.
    mutable std::mutex cache_mutex;
    /// IDs known to be absent, capped separately so misses cannot grow with arbitrary native spellings.
    mutable std::set<std::string> missing_ids;
    /// Exact names known to be absent, capped separately from successful type descriptors.
    mutable std::set<std::string> missing_names;
    /// Estimated retained descriptor bytes, bounded below eight mebibytes per type-family revision.
    mutable std::size_t cached_descriptor_bytes{};
    /// Largest declared type extent used to bound indexed predecessor-symbol queries.
    std::uint64_t maximum_type_size{1U};
    /// Target pointer width used to size imported pointers and arrays whose descriptors omit computed sizes.
    std::uint32_t pointer_size{8U};
    /// Returns the bounded number of canonical descriptors retained for this type-family revision.
    [[nodiscard]] std::size_t cached_type_count() const {
        std::scoped_lock lock{cache_mutex};
        return by_id.size();
    }

    /// Resolves a descriptor by a previously cached source spelling without querying the project projection.
    [[nodiscard]] std::optional<core::DataTypeDescriptor> cached_type_by_name(std::string_view name) const {
        if (name.empty())
            return std::nullopt;
        const std::string key{name};
        std::scoped_lock lock{cache_mutex};
        const auto alias = id_by_name.find(key);
        if (alias == id_by_name.end())
            return std::nullopt;
        const auto descriptor = by_id.find(alias->second);
        if (descriptor == by_id.end())
            return std::nullopt;
        touch_cached_type_locked(descriptor->first);
        return descriptor->second;
    }

    /// Resolves one canonical descriptor by stable identity, retaining only a small shared working set.
    /// @param id Stable canonical type ID.
    /// @return A descriptor copy, or no value if the query has no such type.
    [[nodiscard]] std::optional<core::DataTypeDescriptor> type_by_id(
        std::string_view id, const core::contracts::IProjectQuery* query) const {
        if (id.empty())
            return std::nullopt;
        const std::string key{id};
        {
            std::scoped_lock lock{cache_mutex};
            if (const auto found = by_id.find(key); found != by_id.end()) {
                touch_cached_type_locked(found->first);
                return found->second;
            }
            if (missing_ids.contains(key))
                return std::nullopt;
        }
        if (query == nullptr)
            return std::nullopt;
        auto loaded = query->data_type(id);
        if (!loaded) {
            std::scoped_lock lock{cache_mutex};
            if (missing_ids.size() < 4096U)
                missing_ids.emplace(key);
            return std::nullopt;
        }
        remember(*loaded);
        return loaded;
    }

    /// Resolves a bounded concrete storage extent for a type whose imported descriptor omits its computed size.
    /// Arrays use their element count and recursively resolved element size; pointer widths come from the target.
    [[nodiscard]] std::optional<std::uint64_t> type_extent_by_id(
        std::string_view type_id, const core::contracts::IProjectQuery* query) const {
        std::set<std::string, std::less<>> active;
        const auto resolve = [&](const auto& self, std::string_view id, std::size_t depth)
            -> std::optional<std::uint64_t> {
            if (id.empty() || depth >= 32U || !active.emplace(id).second)
                return std::nullopt;
            const auto descriptor = type_by_id(id, query);
            if (!descriptor) {
                active.erase(std::string{id});
                return std::nullopt;
            }
            if (descriptor->size != 0U) {
                active.erase(descriptor->id);
                return descriptor->size;
            }
            std::optional<std::uint64_t> extent;
            if (descriptor->kind == core::DataTypeKind::pointer) {
                if (pointer_size != 0U)
                    extent = pointer_size;
            } else if (descriptor->kind == core::DataTypeKind::array && descriptor->element_count != 0U) {
                const auto element_size = self(self, descriptor->element_type, depth + 1U);
                if (element_size &&
                    *element_size <= std::numeric_limits<std::uint64_t>::max() / descriptor->element_count)
                    extent = *element_size * descriptor->element_count;
            } else if (descriptor->kind == core::DataTypeKind::typedef_type && !descriptor->element_type.empty()) {
                extent = self(self, descriptor->element_type, depth + 1U);
            }
            active.erase(descriptor->id);
            if (extent) {
                std::scoped_lock lock{cache_mutex};
                constexpr std::size_t maximum_cached_sizes{4096U};
                if (size_by_id.size() < maximum_cached_sizes || size_by_id.contains(descriptor->id))
                    size_by_id.insert_or_assign(descriptor->id, *extent);
            }
            return extent;
        };
        return resolve(resolve, type_id, 0U);
    }

    /// Resolves bounded scalar type sizes in set-oriented batches and reuses the type-family-local size cache.
    /// @param type_ids Type identities referenced by the current access-scoped project symbols.
    /// @return Existing sizes by canonical type identity; full type events are not loaded by this path.
    [[nodiscard]] std::map<std::string, std::uint64_t, std::less<>>
    type_sizes_by_ids(std::span<const std::string> type_ids,
                      const core::contracts::IProjectQuery* query) const {
        std::vector<std::string> unique_missing;
        std::set<std::string, std::less<>> seen;
        std::map<std::string, std::uint64_t, std::less<>> result;
        {
            std::scoped_lock lock{cache_mutex};
            for (const auto& type_id : type_ids) {
                if (type_id.empty() || !seen.emplace(type_id).second)
                    continue;
                if (const auto descriptor = by_id.find(type_id); descriptor != by_id.end()) {
                    touch_cached_type_locked(descriptor->first);
                    result.emplace(type_id, descriptor->second.size);
                } else if (const auto size = size_by_id.find(type_id); size != size_by_id.end()) {
                    result.emplace(type_id, size->second);
                } else {
                    unique_missing.push_back(type_id);
                }
            }
        }
        constexpr std::size_t batch_size{400U};
        for (std::size_t offset{}; offset < unique_missing.size(); offset += batch_size) {
            const auto count = std::min(batch_size, unique_missing.size() - offset);
            const auto batch = std::span<const std::string>{unique_missing}.subspan(offset, count);
            std::map<std::string, std::uint64_t, std::less<>> loaded_sizes;
            if (query != nullptr) {
                auto loaded = query->data_type_sizes_checked(batch);
                if (loaded) {
                    for (const auto& type_size : *loaded)
                        loaded_sizes.insert_or_assign(type_size.type_id, type_size.size);
                } else if (loaded.error().code == core::DiagnosticCode::unsupported) {
                    // Preserve compatibility with non-SQLite adapters while the production projection uses one batch.
                    for (const auto& type_id : batch)
                        if (const auto descriptor = type_by_id(type_id, query))
                            loaded_sizes.insert_or_assign(type_id, descriptor->size);
                } else {
                    throw std::runtime_error("Unable to batch-resolve project data-type sizes: " +
                                             loaded.error().message);
                }
            } else {
                for (const auto& type_id : batch)
                    if (const auto descriptor = type_by_id(type_id, query))
                        loaded_sizes.insert_or_assign(type_id, descriptor->size);
            }
            {
                std::scoped_lock lock{cache_mutex};
                constexpr std::size_t maximum_cached_sizes{4096U};
                for (const auto& [type_id, size] : loaded_sizes) {
                    result.insert_or_assign(type_id, size);
                    if (size_by_id.size() < maximum_cached_sizes || size_by_id.contains(type_id))
                        size_by_id.insert_or_assign(type_id, size);
                }
            }
        }
        for (const auto& type_id : type_ids) {
            if (type_id.empty())
                continue;
            const auto cached = result.find(type_id);
            if (cached != result.end() && cached->second != 0U)
                continue;
            if (const auto extent = type_extent_by_id(type_id, query))
                result.insert_or_assign(type_id, *extent);
        }
        return result;
    }

    /// Loads the bounded transitive type dependencies of the selected function signatures in event batches.
    /// @param root_type_ids Type identities present directly in the current prototype page.
    /// @param query Revision-pinned project query used for indexed descriptor batches.
    /// @return Counts for tracing; a failed optional prefetch leaves later scalar resolution available.
    [[nodiscard]] PrefetchStatistics prefetch_type_dependencies(
        std::span<const std::string> root_type_ids, const core::contracts::IProjectQuery* query) const {
        PrefetchStatistics statistics;
        statistics.requested_count = root_type_ids.size();
        if (query == nullptr || root_type_ids.empty())
            return statistics;

        // Keep both the transient result vector and the authoritative event read within a small fixed page. The
        // project-revision cache itself remains bounded by remember()'s existing eight-MiB budget.
        constexpr std::size_t maximum_dependency_count{512U};
        constexpr std::size_t descriptor_page_size{64U};
        std::deque<std::string> pending;
        for (const auto& type_id : root_type_ids)
            if (!type_id.empty())
                pending.push_back(type_id);
        std::unordered_set<std::string> visited;
        visited.reserve(std::min(maximum_dependency_count, root_type_ids.size()));

        const auto enqueue_dependencies = [&](const core::DataTypeDescriptor& descriptor) {
            if (!descriptor.element_type.empty())
                pending.push_back(descriptor.element_type);
            for (const auto& field : descriptor.fields)
                if (!field.type_id.empty())
                    pending.push_back(field.type_id);
            if (descriptor.function_signature) {
                if (!descriptor.function_signature->return_type.empty())
                    pending.push_back(descriptor.function_signature->return_type);
                for (const auto& parameter : descriptor.function_signature->parameters)
                    if (!parameter.type_id.empty())
                        pending.push_back(parameter.type_id);
            }
        };

        while (!pending.empty() && visited.size() < maximum_dependency_count) {
            std::vector<std::string> page;
            page.reserve(descriptor_page_size);
            while (!pending.empty() && page.size() < descriptor_page_size &&
                   visited.size() < maximum_dependency_count) {
                std::string type_id = std::move(pending.front());
                pending.pop_front();
                if (type_id.empty() || !visited.emplace(type_id).second)
                    continue;

                std::optional<core::DataTypeDescriptor> cached;
                bool known_missing{};
                {
                    std::scoped_lock lock{cache_mutex};
                    if (const auto found = by_id.find(type_id); found != by_id.end()) {
                        cached = found->second;
                        touch_cached_type_locked(found->first);
                    } else {
                        known_missing = missing_ids.contains(type_id);
                    }
                }
                if (cached) {
                    enqueue_dependencies(*cached);
                } else if (!known_missing) {
                    page.push_back(std::move(type_id));
                }
            }
            if (page.empty())
                continue;

            const auto descriptors = query->data_types_by_identity_checked(page);
            ++statistics.batch_count;
            if (!descriptors) {
                if (descriptors.error().code == core::DiagnosticCode::unsupported) {
                    // Keep non-SQLite adapters compatible; only the production indexed query can batch the graph.
                    for (const auto& type_id : page) {
                        if (const auto descriptor = type_by_id(type_id, query)) {
                            ++statistics.loaded_count;
                            enqueue_dependencies(*descriptor);
                        }
                    }
                    continue;
                }
                statistics.failed = true;
                break;
            }

            std::map<std::string, core::DataTypeDescriptor, std::less<>> loaded_by_id;
            for (const auto& descriptor : *descriptors)
                loaded_by_id.insert_or_assign(descriptor.id, descriptor);
            for (const auto& type_id : page) {
                const auto loaded = loaded_by_id.find(type_id);
                if (loaded == loaded_by_id.end()) {
                    std::scoped_lock lock{cache_mutex};
                    if (missing_ids.size() < 4096U)
                        missing_ids.emplace(type_id);
                    continue;
                }
                ++statistics.loaded_count;
                enqueue_dependencies(loaded->second);
                remember(loaded->second);
            }
        }
        statistics.limit_reached = visited.size() >= maximum_dependency_count && !pending.empty();
        return statistics;
    }

    /// Resolves an exact C++-style name, falling back to the indexed namespace/name query.
    /// @param source_name Unqualified type name or `namespace::type` spelling.
    /// @return The matching descriptor, or no value when no exact type exists.
    [[nodiscard]] std::optional<core::DataTypeDescriptor> type_by_name(
        std::string_view source_name, const core::contracts::IProjectQuery* query) const {
        if (source_name.empty())
            return std::nullopt;
        const std::string key{source_name};
        std::optional<std::string> cached_id;
        {
            std::scoped_lock lock{cache_mutex};
            if (const auto found = id_by_name.find(key); found != id_by_name.end())
                cached_id = found->second;
            if (missing_names.contains(key))
                return std::nullopt;
        }
        if (cached_id)
            return type_by_id(*cached_id, query);
        if (query == nullptr)
            return std::nullopt;
        const auto separator = source_name.rfind("::");
        const auto name_space = separator == std::string_view::npos ? std::string_view{} : source_name.substr(0, separator);
        const auto name = separator == std::string_view::npos ? source_name : source_name.substr(separator + 2U);
        if (name.empty())
            return std::nullopt;
        const auto source_safe_name =
            core::events::source_data_type_identifier(name, core::DataTypeKind::signed_integer);
        auto loaded = query->data_type_by_name(name_space, source_safe_name);
        if (!loaded)
            throw std::runtime_error("Unable to resolve a canonical data type by exact name: " +
                                     loaded.error().message);
        if (!*loaded) {
            std::scoped_lock lock{cache_mutex};
            if (missing_names.size() < 4096U)
                missing_names.emplace(key);
            return std::nullopt;
        }
        remember(**loaded);
        remember_name_alias(key, (**loaded).id);
        return std::move(**loaded);
    }

private:
    /// Marks one retained descriptor as recently used while the caller holds `cache_mutex`.
    void touch_cached_type_locked(const std::string& id) const {
        if (const auto found = type_cache_lru_positions.find(id); found != type_cache_lru_positions.end()) {
            type_cache_lru.splice(type_cache_lru.begin(), type_cache_lru, found->second);
            found->second = type_cache_lru.begin();
            return;
        }
        type_cache_lru.push_front(id);
        type_cache_lru_positions.emplace(id, type_cache_lru.begin());
    }

    /// Evicts the least recently used descriptor and its scalar-size entry under the same cache lock.
    [[nodiscard]] bool evict_oldest_type_locked() const {
        if (by_id.empty())
            return false;
        std::string id;
        if (!type_cache_lru.empty()) {
            id = std::move(type_cache_lru.back());
            type_cache_lru.pop_back();
            type_cache_lru_positions.erase(id);
        } else {
            id = by_id.begin()->first;
        }
        const auto descriptor = by_id.find(id);
        if (descriptor == by_id.end())
            return true;
        const auto bytes = estimate_bytes(descriptor->second);
        cached_descriptor_bytes = bytes <= cached_descriptor_bytes ? cached_descriptor_bytes - bytes : 0U;
        size_by_id.erase(id);
        by_id.erase(descriptor);
        return true;
    }

    /// Adds one exact name-to-ID key while the caller holds `cache_mutex`.
    void remember_name_alias_locked(std::string name, std::string_view id) const {
        constexpr std::size_t maximum_cached_names{4096U};
        constexpr std::size_t maximum_cached_name_bytes{512U * 1024U};
        if (name.empty() || id.empty() || id_by_name.size() >= maximum_cached_names || id_by_name.contains(name))
            return;
        const auto retained_bytes = name.size() + id.size();
        if (retained_bytes > maximum_cached_name_bytes - cached_type_name_bytes)
            return;
        id_by_name.emplace(std::move(name), id);
        cached_type_name_bytes += retained_bytes;
    }

    /// Associates only unambiguous canonical C++ spellings with a cached descriptor.
    void remember_type_name_aliases_locked(const core::DataTypeDescriptor& type) const {
        if (type.name.empty() || type.id.empty())
            return;
        if (type.namespace_name.empty()) {
            remember_name_alias_locked(type.name, type.id);
            if (!type.source_name.empty() && type.source_name != type.name)
                remember_name_alias_locked(type.source_name, type.id);
            return;
        }
        remember_name_alias_locked(type.namespace_name + "::" + type.name, type.id);
        if (!type.source_name.empty() && type.source_name != type.name)
            remember_name_alias_locked(type.namespace_name + "::" + type.source_name, type.id);
    }

    /// Stores a directly queried exact spelling within the same bounded alias cache.
    void remember_name_alias(std::string_view name, std::string_view id) const {
        std::scoped_lock lock{cache_mutex};
        if (!by_id.contains(std::string{id}))
            return;
        remember_name_alias_locked(std::string{name}, id);
    }

    /// Estimates the owned strings and child rows retained for one decoded type descriptor.
    [[nodiscard]] static std::size_t estimate_bytes(const core::DataTypeDescriptor& type) {
        std::size_t bytes = sizeof(type) + type.id.size() + type.path.size() + type.name.size() +
                            type.source_name.size() + type.namespace_name.size() + type.element_type.size() +
                            type.declaration.size() +
                            type.comment.size() + (type.source_archive ? type.source_archive->size() : 0U);
        for (const auto& field : type.fields)
            bytes += sizeof(field) + field.id.size() + field.name.size() + field.type_id.size() + field.comment.size();
        for (const auto& value : type.enum_values)
            bytes += sizeof(value) + value.id.size() + value.name.size() + value.comment.size();
        if (type.function_signature) {
            const auto& signature = *type.function_signature;
            bytes += sizeof(signature) + signature.return_type.size() + signature.calling_convention.size() +
                     signature.return_storage.size();
            for (const auto& parameter : signature.parameters)
                bytes += sizeof(parameter) + parameter.id.size() + parameter.name.size() + parameter.type_id.size() +
                         parameter.storage.size() + parameter.comment.size();
        }
        return bytes;
    }

    /// Adds a descriptor only when it fits the fixed project-revision cache budget.
    void remember(const core::DataTypeDescriptor& type) const {
        constexpr std::size_t maximum_cached_bytes{8U * 1024U * 1024U};
        constexpr std::size_t maximum_cached_types{4096U};
        const auto bytes = estimate_bytes(type);
        if (bytes > maximum_cached_bytes)
            return;
        std::scoped_lock lock{cache_mutex};
        if (const auto found = by_id.find(type.id); found != by_id.end()) {
            touch_cached_type_locked(found->first);
            remember_type_name_aliases_locked(type);
            return;
        }
        while (!by_id.empty() &&
               (by_id.size() >= maximum_cached_types ||
                bytes > maximum_cached_bytes - std::min(cached_descriptor_bytes, maximum_cached_bytes))) {
            if (!evict_oldest_type_locked())
                return;
        }
        if (by_id.size() >= maximum_cached_types || bytes > maximum_cached_bytes - cached_descriptor_bytes)
            return;
        by_id.emplace(type.id, type);
        touch_cached_type_locked(type.id);
        if (size_by_id.size() < maximum_cached_types || size_by_id.contains(type.id))
            size_by_id.insert_or_assign(type.id, type.size);
        cached_descriptor_bytes += bytes;
        remember_type_name_aliases_locked(type);
    }
};

/// Retains the compact project symbol view needed by native decompilation for one symbol-family revision.
struct ProjectSymbolCatalogSnapshot final {
    /// Last symbol-family event sequence represented by this immutable catalog.
    std::uint64_t family_revision{};
    /// Native code/data address space used to select relevant symbols.
    std::string address_space;
    /// Relevant function, global-data, and imported symbol rows from the pinned project snapshot.
    std::vector<core::Symbol> symbols;
    /// Import-address cells that must remain volatile even when the loader has no display name for a symbol.
    std::vector<std::uint64_t> import_slot_addresses;
    /// Deterministic native global descriptions precomputed from the same revision's type and data facts.
    std::vector<recode::decompiler::SymbolDescription> named_data_symbols;
    /// Monotonic maximum end address at each matching data-symbol index for overlap lookup.
    std::vector<std::uint64_t> named_data_symbol_prefix_max_end;
    /// Indices into `symbols`, sorted by function address with the strongest project name first per address.
    std::vector<std::size_t> named_function_symbol_indices_by_address;
    /// Exact Windows CFG dispatcher entries from function symbols.
    std::set<std::uint64_t> guard_dispatch_function_entries;
    /// Number of external import symbols selected through the classification index.
    std::uint64_t import_catalog_symbol_count{};
    /// Import-provenance symbols in the full project symbol catalog.
    std::uint64_t import_source_symbol_count{};
    /// External-kind symbols in the full project symbol catalog.
    std::uint64_t external_kind_symbol_count{};
    /// External symbols whose source is the import loader.
    std::uint64_t imported_symbol_count{};
    /// Named imported external symbols in the selected native address space.
    std::uint64_t same_space_import_count{};
    /// Conservative estimated resident size used by the shared cache budget.
    std::size_t estimated_heap_bytes{};
};

/// Identifies whether a decompiler request reused or rebuilt the shared symbol catalog.
struct ProjectSymbolCatalogAccess final {
    /// Immutable catalog retained for the duration of provider construction.
    std::shared_ptr<const ProjectSymbolCatalogSnapshot> snapshot;
    /// True only when the matching revision and address space were already cached.
    bool cache_hit{};
};

/// Converts named project data symbols into native global symbols without assigning unsupported type identities.
/// @param symbols Revision-pinned project symbols to consider for C output.
/// @param data_types Canonical type descriptors used to supply declared global type and extent.
/// @param data_objects Request-scoped typed extents; selected strings may supply a native symbol even without a project name.
/// @param address_space Address space used by the native decompiler for this image's global storage.
/// @return One deterministic native data symbol per address, preferring the strongest primary project name.
[[nodiscard]] std::vector<recode::decompiler::SymbolDescription> project_data_symbol_descriptions(
    std::span<const core::Symbol> symbols, const ProjectTypeSnapshot& data_types,
    const core::contracts::IProjectQuery* query, std::span<const core::DataObject> data_objects,
    const core::AddressSpaceId& address_space) {
    std::vector<std::string> referenced_type_ids;
    referenced_type_ids.reserve(symbols.size());
    for (const auto& symbol : symbols)
        if (symbol.kind == core::SymbolKind::data && symbol.address && symbol.address->space == address_space &&
            symbol.data_type)
            referenced_type_ids.push_back(symbol.data_type->value());
    for (const auto& data_object : data_objects)
        if (data_object.range.start.space == address_space && data_object.type)
            referenced_type_ids.push_back(data_object.type.value());
    const auto type_sizes = data_types.type_sizes_by_ids(referenced_type_ids, query);

    std::map<std::uint64_t, std::tuple<bool, std::int32_t, recode::decompiler::SymbolDescription>> selected;
    std::map<core::Address, const core::DataObject*> data_objects_by_start;
    for (const auto& data_object : data_objects)
        if (data_object.range.end.space == address_space &&
            data_object.range.end.offset >= data_object.range.start.offset)
            data_objects_by_start.try_emplace(data_object.range.start, std::addressof(data_object));
    for (const auto& symbol : symbols) {
        // PE exports can have source `default_name` while still carrying their real export spelling; discard only
        // address-derived DAT labels so those semantic names survive into native global resolution.
        if ((symbol.kind != core::SymbolKind::data && symbol.kind != core::SymbolKind::label) ||
            symbol.name.empty() || !symbol.address ||
            symbol.address->space != address_space ||
            (symbol.source == core::SymbolSource::default_name && is_generated_data_label(symbol.name)))
            continue;
        const auto data_object = data_objects_by_start.find(*symbol.address);
        // A GZF LABEL is a project global only when an exact typed data object backs it. Code labels and
        // untyped labels remain excluded; imported vtable labels commonly carry their layout on the Data row.
        if (symbol.kind == core::SymbolKind::label && data_object == data_objects_by_start.end())
            continue;

        recode::decompiler::SymbolDescription description;
        description.address = symbol.address->offset;
        description.name = symbol.name;
        description.namespace_name = symbol.namespace_name;
        description.kind = recode::decompiler::SymbolKind::data;
        description.space = symbol.address->space.name();
        // Imported Ghidra/PDB declarations and explicit user types describe the source-level object, so preserve
        // their full type through native recovery. Analyzer-inferred types remain advisory: native union and
        // volatile-load analysis may legitimately select a different view for those symbols.
        const bool has_authoritative_type = symbol.data_type.has_value() ||
            (symbol.kind == core::SymbolKind::label && data_object != data_objects_by_start.end() &&
             data_object->second->type_state == core::FactState::present && data_object->second->type);
        description.type_is_authoritative = has_authoritative_type &&
                                            (symbol.source == core::SymbolSource::import ||
                                             symbol.source == core::SymbolSource::pdb ||
                                             symbol.source == core::SymbolSource::user);
        // A typed symbol gives the native prototype for each reference, but imported GZF symbols can describe only
        // one array element while the matching data object records the complete array. Preserve the larger exact
        // object extent so accesses to interior elements still resolve through the array's canonical name.
        const auto type_id = symbol.data_type ? std::string_view{symbol.data_type->value()}
                              : data_object != data_objects_by_start.end() && data_object->second->type
                                  ? std::string_view{data_object->second->type.value()}
                                  : std::string_view{};
        if (!type_id.empty()) {
            description.type_name = type_id;
            if (const auto type_size = type_sizes.find(type_id); type_size != type_sizes.end())
                description.size = static_cast<std::uint32_t>(std::min<std::uint64_t>(
                    type_size->second, std::numeric_limits<std::uint32_t>::max()));
        }
        // A data object can be wider than a symbol's scalar type (notably an imported pointer to an array). Keep
        // its exact byte range for name lookup while retaining the symbol's type identity for the native prototype.
        if (data_object != data_objects_by_start.end()) {
            const std::uint64_t extent =
                data_object->second->range.end.offset - data_object->second->range.start.offset;
            if (extent < std::numeric_limits<std::uint32_t>::max()) {
                const auto object_size = static_cast<std::uint32_t>(extent + 1U);
                description.size = std::max(description.size, object_size);
            }
            if (description.type_name.empty())
                description.type_name = data_object->second->type.value();
            description.string_data = data_object->second->selection == core::CandidateSelectionState::selected &&
                                      data_object->second->string_value;
        }

        // Prefer the project's primary label, then its source priority; lexical fallback keeps equal aliases deterministic.
        const auto existing = selected.find(description.address);
        const bool stronger_name = existing == selected.end() ||
                                   std::tie(symbol.primary, symbol.source_priority) >
                                       std::tie(std::get<0>(existing->second), std::get<1>(existing->second));
        const bool stable_tie_break =
            existing != selected.end() && symbol.primary == std::get<0>(existing->second) &&
            symbol.source_priority == std::get<1>(existing->second) &&
            std::tie(description.namespace_name, description.name) <
                std::tie(std::get<2>(existing->second).namespace_name, std::get<2>(existing->second).name);
        if (stronger_name || stable_tie_break)
            selected.insert_or_assign(description.address,
                                      std::tuple{symbol.primary, symbol.source_priority, std::move(description)});
    }

    // Selected strings can be valid pointer targets without an independent symbol row. Keep their symbol-map entry
    // request-scoped to the data objects already selected by this function's references or observed data accesses.
    for (const auto& data_object : data_objects) {
        if (!data_object.string_value || data_object.selection != core::CandidateSelectionState::selected ||
            data_object.range.start.space != address_space || data_object.range.end.space != address_space ||
            data_object.range.end.offset < data_object.range.start.offset ||
            selected.contains(data_object.range.start.offset))
            continue;
        const std::uint64_t extent = data_object.range.end.offset - data_object.range.start.offset;
        if (extent >= static_cast<std::uint64_t>(std::numeric_limits<std::int32_t>::max()))
            continue;
        const auto size = static_cast<std::uint32_t>(extent + 1U);

        recode::decompiler::SymbolDescription description;
        description.address = data_object.range.start.offset;
        description.name = "DAT_" + hex_offset(description.address).substr(2U);
        description.kind = recode::decompiler::SymbolKind::data;
        description.size = size;
        description.space = address_space.name();
        description.string_data = true;
        selected.emplace(description.address,
                         std::tuple{false, std::int32_t{}, std::move(description)});
    }

    std::vector<recode::decompiler::SymbolDescription> result;
    result.reserve(selected.size());
    for (auto& [address, candidate] : selected) {
        static_cast<void>(address);
        result.push_back(std::move(std::get<2>(candidate)));
    }
    return result;
}

/// Identifies the native register-indirect CFG target in the original or namespace-projected symbol model.
/// @param name Exact leaf name from the pinned function or symbol snapshot.
/// @param namespace_name Scope associated with the leaf, empty for the original compiler spelling.
/// @return True only for the canonical no-op dispatcher identity.
[[nodiscard]] bool is_guard_dispatch_noop_name(std::string_view name, std::string_view namespace_name) noexcept {
    return (namespace_name.empty() && name == "_guard_dispatch_icall_nop") ||
           (namespace_name == "guard" && name == "dispatch_icall_nop");
}

/// Recognizes the exact Windows CFG compiler intrinsic across raw and source-projected identities.
/// @param name Exact leaf name from the pinned function or symbol snapshot.
/// @param namespace_name Scope associated with the leaf, empty for the original compiler spelling.
/// @return True for a supported dispatcher or its register-indirect target.
[[nodiscard]] bool is_guard_dispatch_function_name(std::string_view name, std::string_view namespace_name) noexcept {
    // Namespace projection splits the CRT prefix. Its collision spelling can also distinguish the
    // function from data in that scope, so preserve both exact projected dispatcher spellings.
    return (namespace_name.empty() && name == "_guard_dispatch_icall") ||
           (namespace_name == "guard" && (name == "dispatch_icall" || name == "dispatch_icall_")) ||
           is_guard_dispatch_noop_name(name, namespace_name);
}

/// Resolves exact function entries carrying the compiler-spec CFG dispatcher identity.
/// @param symbols Current project symbol projection used to recover compiler-spec target names.
/// @param address_space Code address space whose exact dispatcher entries may receive the fixup.
/// @return Sorted entry offsets named `_guard_dispatch_icall` or `_guard_dispatch_icall_nop`.
[[nodiscard]] std::set<std::uint64_t>
guard_dispatch_function_entries(std::span<const core::Symbol> symbols, const core::AddressSpaceId& address_space);

/// Exposes named project data, direct callees, and exact imported transfers proven by a root function.
class QueryImportedTailCallProvider final : public recode::decompiler::SymbolProvider {
public:
    /// Captures named data and direct callees, then resolves root indirect transfers against one pinned query.
    /// @param query Project view that owns the root's instructions and PE import symbols.
    /// @param project_catalog Revision-cached symbol, data, and import facts for this native address space.
    /// @param pcode Provider that reuses project p-code or decodes root bytes from immutable project memory.
    /// @param address_space Code/data address space used by this native x86-64 image.
    /// @param root Function snapshot whose exact body bounds restrict import resolution.
    /// @param exception_stage Bounded request-stage label updated before each project query or recovery phase.
    /// @param instruction_cache Request-local listing snapshots shared with the function and flow providers.
    /// @param data_types Shared type metadata used to determine the extents of queried data symbols.
    /// @param readonly_ranges Mapped immutable sections used for access-scoped default data labels.
    QueryImportedTailCallProvider(std::shared_ptr<const core::contracts::IProjectQuery> query,
                                  std::shared_ptr<const ProjectSymbolCatalogSnapshot> project_catalog,
                                  std::shared_ptr<ContractPcodeProvider> pcode,
                                  core::AddressSpaceId address_space, core::FunctionSnapshot root,
                                  std::string& exception_stage,
                                   std::shared_ptr<QueryInstructionSnapshotCache> instruction_cache = {},
                                   std::shared_ptr<const ProjectTypeSnapshot> data_types = {},
                                   std::vector<recode::decompiler::MemoryRangeDescription> readonly_ranges = {})
        : address_space_(std::move(address_space)),
          query_(query), data_types_(std::move(data_types)),
          readonly_ranges_(std::move(readonly_ranges)),
          instruction_cache_(instruction_cache ? std::move(instruction_cache)
                                               : std::make_shared<QueryInstructionSnapshotCache>(query)),
          root_function_symbol_(root.name.empty()
                                    ? std::nullopt
                                    : std::optional<recode::decompiler::SymbolDescription>{
                                          recode::decompiler::SymbolDescription{
                                              .address = root.key.entry.offset,
                                              .name = root.name,
                                              .namespace_name = root.namespace_name,
                                              .kind = recode::decompiler::SymbolKind::function,
                                              .space = root.key.entry.space.name()}}) {
        if (!query || !project_catalog)
            return;
        // Project-wide names were paged and projected once per revision, rather than copied for every function.
        exception_stage = "imported_symbol_catalog_reuse";
        const auto& project_symbols = project_catalog->symbols;
        guard_dispatch_function_entries_ = project_catalog->guard_dispatch_function_entries;
        project_catalog_ = project_catalog;
        evidence_.project_symbol_count = project_catalog->import_catalog_symbol_count;
        evidence_.import_source_symbol_count = project_catalog->import_source_symbol_count;
        evidence_.external_kind_symbol_count = project_catalog->external_kind_symbol_count;
        evidence_.imported_symbol_count = project_catalog->imported_symbol_count;
        evidence_.same_space_import_count = project_catalog->same_space_import_count;
        // Keep this owned snapshot alive while the pointer view feeds direct-callee and import analysis below.
        // The project query returns instructions by value, so keeping its temporary inside the body query block
        // would leave every pointer dangling before either recovery pass inspects it.
        std::shared_ptr<const std::vector<core::Instruction>> root_body_instructions =
            std::make_shared<const std::vector<core::Instruction>>();
        std::vector<const core::Instruction*> scoped_instructions;
        std::size_t root_instruction_count{};
        if (!root.body.empty()) {
            exception_stage = "imported_root_instruction_query";
            const FunctionInstructionStartLookup root_instruction_starts{root.instruction_starts};
            const auto root_instruction_result = instruction_cache_->instructions_for(root);
            if (root_instruction_result) {
                root_body_instructions = *root_instruction_result;
            } else if (!is_listing_cache_pressure(root_instruction_result.error())) {
                throw_listing_query_error("Unable to query imported-root instructions", root_instruction_result.error());
            }
            for (const auto& instruction : *root_body_instructions) {
                if (!root.instruction_starts.empty() &&
                    !root_instruction_starts.contains(instruction.key.address.offset))
                    continue;
                scoped_instructions.push_back(std::addressof(instruction));
            }
            root_instruction_count = scoped_instructions.size();
            root_instruction_addresses_.reserve(scoped_instructions.size());
            for (const std::uint64_t instruction_start : root.instruction_starts)
                root_instruction_addresses_.emplace_back(root.key.entry.space, instruction_start);
            for (const auto* instruction : scoped_instructions)
                if (instruction != nullptr && instruction->key.address.space == address_space_)
                    root_instruction_addresses_.push_back(instruction->key.address);
            std::ranges::sort(root_instruction_addresses_);
            root_instruction_addresses_.erase(
                std::unique(root_instruction_addresses_.begin(), root_instruction_addresses_.end()),
                root_instruction_addresses_.end());
            const auto short_body_length = small_function_body_length(root);
            const bool instruction_boundaries_missing = root.instruction_starts.empty();
            const bool transient_starts_are_missing = !root.instruction_starts.empty() &&
                !contains_all_instruction_starts(root.instruction_starts, scoped_instructions);
            const bool listing_has_control_transfer = std::ranges::any_of(
                scoped_instructions, [](const core::Instruction* instruction) {
                    return instruction->flow.kind != core::FlowKind::none;
                });
            // A short body with only an ordinary instruction can be a partial cache-backed listing; decode its bounded
            // immutable bytes so an omitted import jump is not mistaken for a complete root.
            if (pcode && (scoped_instructions.empty() || instruction_boundaries_missing ||
                          transient_starts_are_missing ||
                          (short_body_length && !listing_has_control_transfer))) {
                exception_stage = "imported_root_transfer_scan_fallback";
                auto transfer_scan = decode_function_transfer_candidates(root, pcode);
                evidence_.fallback_scan_used = true;
                evidence_.fallback_scan_complete = transfer_scan.complete;
                root_instruction_count = transfer_scan.decoded_instruction_count;
                fallback_small_body_instructions_ = std::move(transfer_scan.small_body_instructions);
                if (!transfer_scan.candidates.empty()) {
                    fallback_transfer_candidates_ = std::move(transfer_scan.candidates);
                    scoped_instructions.clear();
                    scoped_instructions.reserve(fallback_transfer_candidates_.size());
                    for (const auto& instruction : fallback_transfer_candidates_)
                        scoped_instructions.push_back(std::addressof(instruction));
                }
            }
        }
        evidence_.root_instruction_count = root_instruction_count;
        const auto resolve_exact_direct_function_aliases = [&](std::span<const core::Address> addresses) {
            if (addresses.empty())
                return std::vector<recode::decompiler::SymbolDescription>{};
            telemetry::Span alias_span{"decompiler.provider.direct_function_aliases", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "decompiler"};
            alias_span.attribute("recode.decompiler.provider.direct_function_aliases.candidate_count",
                                 static_cast<std::int64_t>(addresses.size()));
            constexpr std::size_t alias_range_batch_size{64U};
            std::vector<recode::decompiler::SymbolDescription> aliases;
            aliases.reserve(addresses.size());
            std::size_t query_batch_count{};
            for (std::size_t batch_start = 0; batch_start < addresses.size(); batch_start += alias_range_batch_size) {
                const std::size_t batch_size = std::min(alias_range_batch_size, addresses.size() - batch_start);
                std::vector<core::AddressRange> exact_ranges;
                exact_ranges.reserve(batch_size);
                for (const core::Address& address : addresses.subspan(batch_start, batch_size))
                    exact_ranges.emplace_back(address, address);
                const auto symbols = query->symbols_of_kind_in_address_ranges(
                    core::SymbolKind::function, std::span<const core::AddressRange>{exact_ranges});
                if (!symbols)
                    throw_listing_query_error("Unable to resolve exact direct-callee symbol aliases", symbols.error());
                ++query_batch_count;
                for (const core::Address& address : addresses.subspan(batch_start, batch_size)) {
                    auto alias = project_function_symbol_description(*symbols, address);
                    // Ordinary calls keep the same canonical name as their generated headers. Only an exact CFG
                    // alias is relevant here because it selects special call lowering, not a general source rename.
                    if (alias && is_guard_dispatch_function_name(alias->name, alias->namespace_name))
                        aliases.push_back(std::move(*alias));
                }
            }
            alias_span.attribute("recode.decompiler.provider.direct_function_aliases.query_batch_count",
                                 static_cast<std::int64_t>(query_batch_count));
            alias_span.attribute("recode.decompiler.provider.direct_function_aliases.resolved_count",
                                 static_cast<std::int64_t>(aliases.size()));
            alias_span.result(aliases.empty() ? "no_named_alias" : "exact_aliases_loaded");
            return aliases;
        };
        if (!pcode || scoped_instructions.empty()) {
            exception_stage = "imported_direct_callee_projection";
            direct_callee_symbols_ = direct_callee_symbol_descriptions(
                std::span<const core::Instruction* const>{scoped_instructions}, address_space_,
                [&](core::Address target) { return query->function_at(std::move(target)); },
                [](const core::Instruction&) -> const core::DecodedInstruction* { return nullptr; },
                [&](core::Address target) { return project_function_symbol_description(project_symbols, target); },
                resolve_exact_direct_function_aliases);
            return;
        }
        std::map<std::uint64_t, std::optional<core::DecodedInstruction>> decoded_instruction_cache;
        const auto decoded_instruction_at = [&](const core::Instruction& instruction)
            -> const core::DecodedInstruction* {
            const auto [cached, inserted] = decoded_instruction_cache.try_emplace(instruction.key.address.offset);
            if (inserted) {
                auto decoded = pcode->decode(instruction.key.address.offset);
                if (decoded) {
                    cached->second = std::move(*decoded);
                    // A cached P-code decode omits listing flow metadata; restore the pinned instruction identity.
                    cached->second->address = instruction.key.address.offset;
                    cached->second->mnemonic = instruction.mnemonic;
                    cached->second->flow.kind = instruction.flow.kind;
                }
            }
            return cached->second ? std::addressof(*cached->second) : nullptr;
        };
        exception_stage = "imported_direct_callee_projection";
        direct_callee_symbols_ = direct_callee_symbol_descriptions(
            std::span<const core::Instruction* const>{scoped_instructions}, address_space_,
            [&](core::Address target) { return query->function_at(std::move(target)); },
            [&](const core::Instruction& instruction) { return decoded_instruction_at(instruction); },
            [&](core::Address target) { return project_function_symbol_description(project_symbols, target); },
            resolve_exact_direct_function_aliases);
        const std::optional<std::uint64_t> terminal_instruction =
            scoped_instructions.empty()
                ? std::nullopt
                : std::optional<std::uint64_t>{scoped_instructions.back()->key.address.offset};
        const auto short_body_length = small_function_body_length(root);
        bool exact_single_instruction_root{};
        if (short_body_length) {
            const auto entry_decode = pcode->decode_from_memory(root.key.entry.offset);
            exact_single_instruction_root = entry_decode && entry_decode->length == *short_body_length;
        }
        if (exact_single_instruction_root && scoped_instructions.size() == 1U) {
            const auto& instruction = *scoped_instructions.front();
            // The root signature is a valid import ABI only for a one-instruction IAT wrapper. Larger routines
            // preserve their independently recovered inputs instead of borrowing the export's prototype.
            std::vector<core::DecodedInstruction> indirect_jumps;
            // A one-instruction body is cheap to decode and can recover BRANCHIND when persisted listing metadata
            // retained the bytes but omitted the mnemonic or indirect-flow classification.
            exception_stage = "imported_tail_jump_decode";
            const auto* decoded = decoded_instruction_at(instruction);
            if (decoded != nullptr) {
                const bool has_branch_indirect = std::ranges::any_of(decoded->pcode, [](const core::PcodeOp& operation) {
                    return operation.opcode == core::PcodeOpcode::branch_ind && !operation.inputs.empty();
                });
                if (has_branch_indirect) {
                    ++evidence_.candidate_jump_count;
                    ++evidence_.decoded_jump_count;
                    evidence_.decoded_pcode_operation_count += decoded->pcode.size();
                    indirect_jumps.push_back(*decoded);
                }
            }
            const auto resolve_migrated_slot = [&](const core::Address& slot) -> std::optional<core::Symbol> {
                // One decoded transfer supplies the exact source key. A truncated page cannot rule out ambiguity.
                constexpr std::size_t reference_limit{16U};
                const std::array slots{slot};
                const auto pages = query->references_from_pages(slots, 0U, reference_limit);
                if (!pages || pages->size() != 1U || !pages->front().total_count_is_exact ||
                    pages->front().total_count != pages->front().references.size())
                    return std::nullopt;
                return migrated_import_symbol_at_slot(slot, pages->front().references, project_symbols);
            };
            targets_ = identify_imported_tail_calls(indirect_jumps, project_symbols, address_space_, &evidence_,
                                                   resolve_migrated_slot);
        }

        // Multi-instruction CRT wrappers can end one control-flow arm in a BRANCHIND to a Windows API import.
        // Their own PDB signature must not replace that target's API prototype, so keep these sites separate from
        // one-instruction wrappers whose exact function signature defines the forwarded tail-call ABI.
        if (!exact_single_instruction_root) {
            branch_calls_ = identify_imported_branch_calls(
                std::span<const core::Instruction* const>{scoped_instructions}, project_symbols, address_space_,
                [&](const core::Instruction& instruction) { return decoded_instruction_at(instruction); });
        }

        // Some compact snapshots preserve CALL mnemonics and p-code without their flow enum, so select candidates by
        // both exact listing flow and the assembly spelling before inspecting for a CALLIND operation.
        for (const auto* instruction : scoped_instructions) {
            if (instruction->flow.kind != core::FlowKind::indirect_call &&
                !instruction->mnemonic.starts_with("CALL") && !instruction->mnemonic.starts_with("call"))
                continue;
            exception_stage = "imported_indirect_call_decode";
            const auto* decoded = decoded_instruction_at(*instruction);
            if (decoded == nullptr)
                continue;
            auto target = identify_imported_indirect_call(*decoded, project_symbols, address_space_, query.get());
            if (!target)
                continue;
            exception_stage = "imported_no_return_reference_query";
            // Windows ExitProcess has a stable no-return contract even when GZF omitted a call-return override and
            // the function body includes padding or an unreachable trailing instruction after its terminal call.
            target->no_return = target->imported_symbol.name == "ExitProcess" || imported_call_is_non_returning(
                *query, instruction->key.address.offset, target->imported_symbol.address->offset, address_space_,
                root.no_return, terminal_instruction);
            indirect_calls_.push_back(std::move(*target));
        }
        // The candidate scanners count only their relevant catalog view; keep the original project-wide evidence.
        evidence_.project_symbol_count = project_catalog->import_catalog_symbol_count;
        evidence_.import_source_symbol_count = project_catalog->import_source_symbol_count;
        evidence_.external_kind_symbol_count = project_catalog->external_kind_symbol_count;
        evidence_.imported_symbol_count = project_catalog->imported_symbol_count;
        evidence_.same_space_import_count = project_catalog->same_space_import_count;
    }

    /// Returns a provider-owned identity at a direct callee, project function entry, or named global.
    /// @param address Native data-space offset queried by the function loader.
    /// @return A named project function/global or verified import, or no symbol for unrelated addresses.
    [[nodiscard]] std::optional<recode::decompiler::SymbolDescription>
    symbol_at(std::uint64_t address) const override {
        // The exact function identity requested for this native run owns its entry symbol. A second address-only
        // query can select another active function alias at the same entry and resurrect that alias's old namespace.
        if (root_function_symbol_ && root_function_symbol_->address == address &&
            root_function_symbol_->space == address_space_.name())
            return root_function_symbol_;
        const auto imported_target = target_at(address);
        if (imported_target)
            return function_symbol(*imported_target);
        const auto call = std::ranges::find_if(indirect_calls_, [&](const ImportedTailCallTarget& candidate) {
            return candidate.imported_symbol.address && candidate.imported_symbol.address->offset == address;
        });
        if (call != indirect_calls_.end())
            return function_symbol(*call);
        const auto branch_call = std::ranges::find_if(branch_calls_, [&](const ImportedTailCallTarget& candidate) {
            return candidate.imported_symbol.address && candidate.imported_symbol.address->offset == address;
        });
        if (branch_call != branch_calls_.end())
            return function_symbol(*branch_call);
        const auto direct_callee =
            std::lower_bound(direct_callee_symbols_.begin(), direct_callee_symbols_.end(), address,
                             [](const auto& candidate, std::uint64_t requested_address) {
                                 return candidate.address < requested_address;
                             });
        if (direct_callee != direct_callee_symbols_.end() && direct_callee->address == address)
            return *direct_callee;
        if (project_catalog_) {
            const auto& function_indices = project_catalog_->named_function_symbol_indices_by_address;
            const auto& project_symbols = project_catalog_->symbols;
            const auto project_function = std::lower_bound(
                function_indices.begin(), function_indices.end(), address,
                [&](std::size_t symbol_index, std::uint64_t requested_address) {
                    return project_symbols[symbol_index].address->offset < requested_address;
                });
            if (project_function != function_indices.end()) {
                const core::Symbol& symbol = project_symbols[*project_function];
                if (symbol.address->offset == address)
                    return recode::decompiler::SymbolDescription{.address = address,
                                                                  .name = symbol.name,
                                                                  .namespace_name = symbol.namespace_name,
                                                                  .kind = recode::decompiler::SymbolKind::function,
                                                                  .space = address_space_.name()};
            }
            const auto& named_data_symbols = project_catalog_->named_data_symbols;
            const auto data_symbol = std::lower_bound(named_data_symbols.begin(), named_data_symbols.end(), address,
                                                      [](const auto& candidate, std::uint64_t requested_address) {
                                                          return candidate.address < requested_address;
                                                      });
            if (data_symbol != named_data_symbols.end() && data_symbol->address == address)
                return *data_symbol;
        }
        const auto scoped_data = std::ranges::find_if(scoped_data_symbols_, [&](const auto& candidate) {
            return candidate.address == address && candidate.space == address_space_.name();
        });
        if (scoped_data != scoped_data_symbols_.end())
            return *scoped_data;
        if (!query_)
            return std::nullopt;
        if (const auto cached = exact_symbol_cache_.find(address); cached != exact_symbol_cache_.end())
            return cached->second;

        const core::Address target{address_space_, address};
        if (auto function = project_function_identity_symbol_description(query_->function_at(target), target)) {
            exact_symbol_cache_.emplace(address, function);
            return function;
        }
        const std::array<core::AddressRange, 1U> exact_range{core::AddressRange{target, target}};
        const auto symbols = query_->symbols_of_kind_in_address_ranges(core::SymbolKind::data, exact_range);
        if (!symbols)
            throw_listing_query_error("Unable to resolve an exact project data symbol", symbols.error());
        std::vector<core::DataObject> data_objects;
        const std::array<core::Address, 1U> exact_address{target};
        const auto objects = query_->data_objects_starting_at(exact_address);
        if (!objects)
            throw_listing_query_error("Unable to resolve an exact project data-object extent", objects.error());
        data_objects = *objects;
        static const ProjectTypeSnapshot empty_types;
        const auto& types = data_types_ ? *data_types_ : empty_types;
        auto descriptions = project_data_symbol_descriptions(
            *symbols, types, query_.get(), data_objects, address_space_);
        const auto selected = std::ranges::find_if(descriptions, [&](const auto& candidate) {
            return candidate.address == address && candidate.space == address_space_.name();
        });
        std::optional<recode::decompiler::SymbolDescription> result;
        if (selected != descriptions.end())
            result = *selected;
        exact_symbol_cache_.emplace(address, result);
        return result;
    }

    /// Returns names for project data, direct callees, and verified import targets.
    /// @return Address-ordered native symbols captured from the pinned project query and root call edges.
    [[nodiscard]] std::vector<recode::decompiler::SymbolDescription> symbols() const override {
        std::vector<recode::decompiler::SymbolDescription> result;
        if (project_catalog_)
            result = project_catalog_->named_data_symbols;
        append_function_symbols(result);
        std::ranges::sort(result, [](const auto& left, const auto& right) {
            return std::tie(left.address, left.kind, left.name) < std::tie(right.address, right.kind, right.name);
        });
        return result;
    }

    /// Selects project globals by P-code storage and address-constant evidence for one native request.
    /// @param accesses Inclusive accesses plus constants whose final memory space is computed indirectly.
    /// @return Relevant data symbols and all direct/imported function symbols in stable address order.
    [[nodiscard]] std::vector<recode::decompiler::SymbolDescription>
    symbols_for_data_accesses(std::span<const recode::decompiler::DataAccessDescription> accesses) const override {
        telemetry::Span span{"decompiler.provider.symbols.data_access_scope", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "decompiler"};
        span.attribute("recode.decompiler.provider.symbols.access_count",
                       static_cast<std::int64_t>(accesses.size()));
        using Access = recode::decompiler::DataAccessDescription;
        std::vector<Access> sorted_accesses;
        sorted_accesses.reserve(accesses.size());
        for (const Access& access : accesses) {
            if ((!access.space.empty() || access.address_space_unresolved) && access.last >= access.first)
                sorted_accesses.push_back(access);
        }
        std::ranges::sort(sorted_accesses, [](const Access& left, const Access& right) {
            return std::tie(left.address_space_unresolved, left.space, left.first, left.last) <
                   std::tie(right.address_space_unresolved, right.space, right.first, right.last);
        });

        // Merging adjacent P-code ranges prevents repeated index probes when adjacent varnodes touch one object.
        std::vector<Access> normalized_accesses;
        normalized_accesses.reserve(sorted_accesses.size());
        for (const Access& access : sorted_accesses) {
            if (!normalized_accesses.empty()) {
                Access& previous = normalized_accesses.back();
                const bool adjacent_or_overlapping =
                    previous.last == std::numeric_limits<std::uint64_t>::max() || access.first <= previous.last + 1U;
                if (previous.address_space_unresolved == access.address_space_unresolved &&
                    previous.space == access.space && adjacent_or_overlapping) {
                    previous.last = std::max(previous.last, access.last);
                    continue;
                }
            }
            normalized_accesses.push_back(access);
        }

        static const std::vector<recode::decompiler::SymbolDescription> empty_symbols;
        static const std::vector<std::uint64_t> empty_prefix;
        const auto& data_symbols = project_catalog_ ? project_catalog_->named_data_symbols : empty_symbols;
        const auto& prefix_max_end = project_catalog_ ? project_catalog_->named_data_symbol_prefix_max_end : empty_prefix;
        std::vector<recode::decompiler::SymbolDescription> matching_data_symbols;
        if (!data_symbols.empty()) {
            std::vector<std::size_t> matching_data_indices;
            for (const Access& access : normalized_accesses) {
                const auto first_candidate = prefix_max_end.size() == data_symbols.size()
                                                 ? static_cast<std::size_t>(std::distance(
                                                       prefix_max_end.begin(),
                                                       std::lower_bound(prefix_max_end.begin(), prefix_max_end.end(),
                                                                        access.first)))
                                                 : 0U;
                for (std::size_t index = first_candidate; index < data_symbols.size(); ++index) {
                    const auto& symbol = data_symbols[index];
                    if (symbol.address > access.last)
                        break;
                    const bool matching_space = access.address_space_unresolved
                                                    ? symbol.space == address_space_.name()
                                                    : symbol.space == access.space;
                    if (!matching_space)
                        continue;
                    const std::uint64_t extent =
                        symbol.size == 0U ? 0U : static_cast<std::uint64_t>(symbol.size - 1U);
                    const std::uint64_t symbol_last = extent > std::numeric_limits<std::uint64_t>::max() - symbol.address
                                                          ? std::numeric_limits<std::uint64_t>::max()
                                                          : symbol.address + extent;
                    if (symbol_last >= access.first)
                        matching_data_indices.push_back(index);
                }
            }
            std::ranges::sort(matching_data_indices);
            matching_data_indices.erase(std::unique(matching_data_indices.begin(), matching_data_indices.end()),
                                        matching_data_indices.end());
            matching_data_symbols.reserve(matching_data_indices.size());
            for (const std::size_t index : matching_data_indices)
                matching_data_symbols.push_back(data_symbols[index]);
        } else if (query_ && data_types_ && !normalized_accesses.empty()) {
            const std::uint64_t lookback = data_types_->maximum_type_size > 0U
                                               ? data_types_->maximum_type_size - 1U
                                               : 0U;
            std::vector<core::AddressRange> ranges;
            ranges.reserve(normalized_accesses.size());
            for (const Access& access : normalized_accesses) {
                const bool matching_space = access.address_space_unresolved
                                                ? true
                                                : access.space == address_space_.name();
                if (!matching_space)
                    continue;
                const auto first = access.first > lookback ? access.first - lookback : 0U;
                if (!ranges.empty() && ranges.back().start.space == address_space_ &&
                    (ranges.back().end.offset == std::numeric_limits<std::uint64_t>::max() ||
                     first <= ranges.back().end.offset + 1U)) {
                    ranges.back().end.offset = std::max(ranges.back().end.offset, access.last);
                } else {
                    ranges.push_back(core::AddressRange{core::Address{address_space_, first},
                                                        core::Address{address_space_, access.last}});
                }
            }
            span.attribute("recode.decompiler.provider.symbols.range_count",
                           static_cast<std::int64_t>(ranges.size()));
            span.attribute("recode.decompiler.provider.symbols.lookback_bytes",
                           static_cast<std::int64_t>(lookback));
            if (!ranges.empty()) {
                const auto selected_symbols = query_->named_data_symbols_in_address_ranges(ranges);
                if (!selected_symbols)
                    throw_listing_query_error("Unable to query access-scoped global symbols", selected_symbols.error());

                auto access_symbols = *selected_symbols;
                std::vector<core::DataObject> exact_data_objects;

                // The symbol may start far before an access when it names an array whose element type is scalar.
                // Resolve covering data-object roots in bounded batches, then query names at those exact root addresses.
                std::vector<core::Address> probe_addresses;
                probe_addresses.reserve(normalized_accesses.size() * 2U);
                for (const Access& access : normalized_accesses) {
                    if (access.address_space_unresolved || access.space != address_space_.name())
                        continue;
                    probe_addresses.emplace_back(address_space_, access.first);
                    if (access.last != access.first)
                        probe_addresses.emplace_back(address_space_, access.last);
                }
                std::ranges::sort(probe_addresses);
                probe_addresses.erase(std::unique(probe_addresses.begin(), probe_addresses.end()), probe_addresses.end());

                std::vector<core::Address> covered_root_addresses;
                constexpr std::size_t data_object_page_size{512U};
                for (std::size_t offset{}; offset < probe_addresses.size(); offset += data_object_page_size) {
                    const auto count = std::min(data_object_page_size, probe_addresses.size() - offset);
                    const auto covering_objects = query_->data_objects_covering_addresses(
                        std::span<const core::Address>{probe_addresses}.subspan(offset, count));
                    if (!covering_objects)
                        throw_listing_query_error("Unable to query data objects covering global accesses",
                                                  covering_objects.error());
                    for (const auto& object : *covering_objects) {
                        covered_root_addresses.push_back(object.range.start);
                        exact_data_objects.push_back(object);
                    }
                }
                std::ranges::sort(covered_root_addresses);
                covered_root_addresses.erase(
                    std::unique(covered_root_addresses.begin(), covered_root_addresses.end()), covered_root_addresses.end());

                std::set<std::string, std::less<>> selected_symbol_ids;
                for (const auto& symbol : access_symbols)
                    selected_symbol_ids.emplace(symbol.id.value());
                constexpr std::size_t symbol_range_page_size{
                    core::contracts::maximum_project_model_symbol_address_ranges};
                for (std::size_t offset{}; offset < covered_root_addresses.size(); offset += symbol_range_page_size) {
                    const auto count = std::min(symbol_range_page_size, covered_root_addresses.size() - offset);
                    std::vector<core::AddressRange> root_ranges;
                    root_ranges.reserve(count);
                    for (const auto& address :
                         std::span<const core::Address>{covered_root_addresses}.subspan(offset, count))
                        root_ranges.emplace_back(address, address);
                    const auto root_symbols = query_->named_data_symbols_in_address_ranges(root_ranges);
                    if (!root_symbols)
                        throw_listing_query_error("Unable to query names for covering global data objects",
                                                  root_symbols.error());
                    for (const auto& symbol : *root_symbols)
                        if (selected_symbol_ids.emplace(symbol.id.value()).second)
                            access_symbols.push_back(symbol);
                    const auto root_labels = query_->symbols_of_kind_in_address_ranges(
                        core::SymbolKind::label, root_ranges);
                    if (!root_labels)
                        throw_listing_query_error("Unable to query labels for typed global data objects",
                                                  root_labels.error());
                    for (const auto& symbol : *root_labels)
                        if (selected_symbol_ids.emplace(symbol.id.value()).second)
                            access_symbols.push_back(symbol);
                }

                // A pointer constant can flow into a STORE without ever being used as a P-code memory address,
                // so ordinary data-access selection misses its global. Imported references retain the address
                // relation at the instruction that formed the pointer; use only references from this root body.
                std::vector<core::Address> referenced_data_targets;
                std::vector<std::string> referenced_symbol_ids;
                constexpr std::size_t reference_batch_size{1024U};
                constexpr std::size_t reference_page_size{64U};
                for (std::size_t batch_offset{}; batch_offset < root_instruction_addresses_.size();
                     batch_offset += reference_batch_size) {
                    const auto batch_count = std::min(reference_batch_size,
                                                      root_instruction_addresses_.size() - batch_offset);
                    const auto source_addresses = std::span<const core::Address>{root_instruction_addresses_}
                                                      .subspan(batch_offset, batch_count);
                    std::size_t reference_offset{};
                    while (true) {
                        const auto reference_pages =
                            query_->references_from_pages(source_addresses, reference_offset, reference_page_size);
                        if (!reference_pages)
                            throw_listing_query_error("Unable to query references for root data symbols",
                                                      reference_pages.error());
                        if (reference_pages->size() != source_addresses.size())
                            throw std::runtime_error("Reference query returned an unaligned source page");
                        std::size_t maximum_total{};
                        for (const auto& page : *reference_pages) {
                            maximum_total = std::max(maximum_total, page.total_count);
                            for (const auto& reference : page.references) {
                                const auto kind = core::effective_reference_kind(reference);
                                const bool data_reference =
                                    kind == core::ReferenceKind::data || kind == core::ReferenceKind::read ||
                                    kind == core::ReferenceKind::write || kind == core::ReferenceKind::read_write ||
                                    kind == core::ReferenceKind::read_indirect ||
                                    kind == core::ReferenceKind::write_indirect ||
                                    kind == core::ReferenceKind::read_write_indirect ||
                                    kind == core::ReferenceKind::data_indirect;
                                if (!data_reference)
                                    continue;
                                if (reference.target && reference.target->space == address_space_)
                                    referenced_data_targets.push_back(*reference.target);
                                else if (reference.target_entity)
                                    referenced_symbol_ids.push_back(reference.target_entity->value());
                            }
                        }
                        if (reference_offset + reference_page_size >= maximum_total)
                            break;
                        reference_offset += reference_page_size;
                    }
                }
                std::ranges::sort(referenced_data_targets);
                referenced_data_targets.erase(
                    std::unique(referenced_data_targets.begin(), referenced_data_targets.end()),
                    referenced_data_targets.end());
                std::ranges::sort(referenced_symbol_ids);
                referenced_symbol_ids.erase(
                    std::unique(referenced_symbol_ids.begin(), referenced_symbol_ids.end()),
                    referenced_symbol_ids.end());
                for (std::size_t offset{}; offset < referenced_symbol_ids.size(); offset += reference_batch_size) {
                    const auto count = std::min(reference_batch_size, referenced_symbol_ids.size() - offset);
                    const auto referenced_symbols = query_->symbols_by_identity_checked(
                        std::span<const std::string>{referenced_symbol_ids}.subspan(offset, count));
                    if (!referenced_symbols)
                        throw_listing_query_error("Unable to resolve reference-targeted global symbols",
                                                  referenced_symbols.error());
                    for (const auto& symbol : *referenced_symbols)
                        if (symbol.address && symbol.address->space == address_space_)
                            referenced_data_targets.push_back(*symbol.address);
                }
                std::ranges::sort(referenced_data_targets);
                referenced_data_targets.erase(
                    std::unique(referenced_data_targets.begin(), referenced_data_targets.end()),
                    referenced_data_targets.end());
                span.attribute("recode.decompiler.provider.symbols.reference_target_count",
                               static_cast<std::int64_t>(referenced_data_targets.size()));
                // GZF can preserve a selected string as a data object without a symbol at its start. Query only
                // exact targets referenced by this function so those strings can participate in pointer recovery.
                for (std::size_t offset{}; offset < referenced_data_targets.size(); offset += data_object_page_size) {
                    const auto count = std::min(data_object_page_size, referenced_data_targets.size() - offset);
                    const auto target_objects = query_->data_objects_starting_at(
                        std::span<const core::Address>{referenced_data_targets}.subspan(offset, count), true);
                    if (!target_objects)
                        throw_listing_query_error("Unable to query reference-targeted string data objects",
                                                  target_objects.error());
                    for (const auto& object : *target_objects)
                        if (object.string_value && object.selection == core::CandidateSelectionState::selected)
                            exact_data_objects.push_back(object);
                }
                for (std::size_t offset{}; offset < referenced_data_targets.size();
                     offset += symbol_range_page_size) {
                    const auto count = std::min(symbol_range_page_size, referenced_data_targets.size() - offset);
                    std::vector<core::AddressRange> target_ranges;
                    target_ranges.reserve(count);
                    for (const auto& target : std::span<const core::Address>{referenced_data_targets}.subspan(offset,
                                                                                                               count))
                        target_ranges.emplace_back(target, target);
                    for (const auto kind : {core::SymbolKind::data, core::SymbolKind::label}) {
                        const auto target_symbols = query_->symbols_of_kind_in_address_ranges(kind, target_ranges);
                        if (!target_symbols)
                            throw_listing_query_error("Unable to query symbols at reference targets",
                                                      target_symbols.error());
                        for (const auto& symbol : *target_symbols)
                            // Address references may point into the middle of a symbol (for example, a
                            // string literal plus an offset). Do not make that containing symbol a
                            // pointer-resolution candidate: only an exact symbol start can stand in
                            // for the referenced address constant.
                            if (symbol.address &&
                                std::ranges::binary_search(referenced_data_targets, *symbol.address) &&
                                selected_symbol_ids.emplace(symbol.id.value()).second)
                                access_symbols.push_back(symbol);
                    }
                }

                std::vector<core::Address> symbol_addresses;
                symbol_addresses.reserve(access_symbols.size());
                for (const auto& symbol : access_symbols)
                    // Typed symbols still need the exact DataObject extent. Imported GZF pointer tables can
                    // carry a scalar pointer type on the symbol while the data object spans the full array.
                    if ((symbol.kind == core::SymbolKind::data || symbol.kind == core::SymbolKind::label) &&
                        symbol.address)
                        symbol_addresses.push_back(*symbol.address);
                std::ranges::sort(symbol_addresses);
                symbol_addresses.erase(std::unique(symbol_addresses.begin(), symbol_addresses.end()),
                                       symbol_addresses.end());

                for (std::size_t offset{}; offset < symbol_addresses.size(); offset += data_object_page_size) {
                    const auto count = std::min(data_object_page_size, symbol_addresses.size() - offset);
                    const auto selected_objects = query_->data_objects_starting_at(
                        std::span<const core::Address>{symbol_addresses}.subspan(offset, count));
                    if (!selected_objects)
                        throw_listing_query_error("Unable to query exact data-object extents", selected_objects.error());
                    exact_data_objects.insert(exact_data_objects.end(), selected_objects->begin(), selected_objects->end());
                }
                std::ranges::sort(exact_data_objects, {}, [](const core::DataObject& object) {
                    return object.id.value();
                });
                exact_data_objects.erase(
                    std::unique(exact_data_objects.begin(), exact_data_objects.end(),
                                [](const core::DataObject& left, const core::DataObject& right) {
                                    return left.id == right.id;
                                }),
                    exact_data_objects.end());
                static const ProjectTypeSnapshot empty_types;
                const auto& types = data_types_ ? *data_types_ : empty_types;
                auto projected_symbols = project_data_symbol_descriptions(
                    access_symbols, types, query_.get(), exact_data_objects, address_space_);

                // LEA constants need not have persisted reference rows. Query selected roots only at observed
                // addresses strictly inside a projected global, where two data interpretations can conflict.
                auto boundary_candidates = referenced_data_targets;
                for (const Access& access : sorted_accesses)
                    if (access.address_space_unresolved && access.first == access.last)
                        boundary_candidates.emplace_back(address_space_, access.first);
                std::ranges::sort(boundary_candidates);
                boundary_candidates.erase(std::unique(boundary_candidates.begin(), boundary_candidates.end()),
                                          boundary_candidates.end());
                auto preceding_symbol = projected_symbols.begin();
                std::uint64_t covering_end{};
                std::size_t boundary_count{};
                for (const auto& candidate : boundary_candidates) {
                    // Both inputs are sorted by address, so all candidate offcuts can be selected in one sweep.
                    while (preceding_symbol != projected_symbols.end() && preceding_symbol->address < candidate.offset) {
                        if (preceding_symbol->size > 1U && !preceding_symbol->type_name.empty()) {
                            const auto size = static_cast<std::uint64_t>(preceding_symbol->size - 1U);
                            covering_end = std::max(covering_end, preceding_symbol->address +
                                std::min(size, std::numeric_limits<std::uint64_t>::max() - preceding_symbol->address));
                        }
                        ++preceding_symbol;
                    }
                    if (covering_end != 0U && candidate.offset <= covering_end)
                        boundary_candidates[boundary_count++] = candidate;
                }
                boundary_candidates.resize(boundary_count);
                std::vector<std::uint64_t> string_starts;
                for (std::size_t offset{}; offset < boundary_candidates.size(); offset += data_object_page_size) {
                    const auto count = std::min(data_object_page_size, boundary_candidates.size() - offset);
                    const auto roots = query_->data_objects_starting_at(
                        std::span<const core::Address>{boundary_candidates}.subspan(offset, count), true);
                    if (!roots)
                        throw_listing_query_error("Unable to query data boundaries inside referenced globals", roots.error());
                    for (const auto& root : *roots)
                        if (root.string_value && root.selection == core::CandidateSelectionState::selected)
                            string_starts.push_back(root.range.start.offset);
                }
                std::ranges::sort(string_starts);
                span.attribute("recode.decompiler.provider.symbols.string_boundary_candidate_count",
                               static_cast<std::int64_t>(boundary_candidates.size()));
                span.attribute("recode.decompiler.provider.symbols.selected_string_boundary_count",
                               static_cast<std::int64_t>(string_starts.size()));

                matching_data_symbols.reserve(projected_symbols.size());
                for (auto& symbol : projected_symbols) {
                    const auto boundary = std::ranges::upper_bound(string_starts, symbol.address);
                    if (boundary != string_starts.end() && *boundary - symbol.address < symbol.size)
                        symbol.array_extent_limit = static_cast<std::uint32_t>(*boundary - symbol.address);
                    const auto symbol_extent = symbol.size == 0U ? 0U : static_cast<std::uint64_t>(symbol.size - 1U);
                    const auto symbol_last = symbol_extent > std::numeric_limits<std::uint64_t>::max() - symbol.address
                                                 ? std::numeric_limits<std::uint64_t>::max()
                                                 : symbol.address + symbol_extent;
                    const bool overlaps = std::ranges::any_of(normalized_accesses, [&](const Access& access) {
                        const bool same_space = access.address_space_unresolved || access.space == symbol.space;
                        return same_space && symbol.address <= access.last && symbol_last >= access.first;
                    });
                    const bool referenced_by_root = std::binary_search(
                        referenced_data_targets.begin(), referenced_data_targets.end(),
                        core::Address{address_space_, symbol.address});
                    if (referenced_by_root)
                        symbol.referenced_data_target = true;
                    if (overlaps || referenced_by_root)
                        matching_data_symbols.push_back(std::move(symbol));
                }
            }
        }
        std::vector<recode::decompiler::SymbolDescription> result;
        result.reserve(matching_data_symbols.size() + sorted_accesses.size() + direct_callee_symbols_.size() +
                       targets_.size() + indirect_calls_.size() + branch_calls_.size());
        result.insert(result.end(), matching_data_symbols.begin(), matching_data_symbols.end());
        append_function_symbols(result);

        // Ghidra creates DAT_<address> labels for referenced memory even when auto-analysis has no typed data
        // object. Preserve that per-address name lock for direct reads in immutable sections; without it, lane
        // splitting can merge register values into a generated global and print writes to the read-only address.
        std::vector<std::pair<std::uint64_t, std::uint64_t>> covered_data_ranges;
        covered_data_ranges.reserve(matching_data_symbols.size());
        for (const auto& symbol : matching_data_symbols) {
            if (symbol.kind != recode::decompiler::SymbolKind::data || symbol.space != address_space_.name())
                continue;
            const std::uint64_t extent = symbol.size == 0U ? 0U : static_cast<std::uint64_t>(symbol.size - 1U);
            const std::uint64_t last = extent > std::numeric_limits<std::uint64_t>::max() - symbol.address
                                           ? std::numeric_limits<std::uint64_t>::max()
                                           : symbol.address + extent;
            covered_data_ranges.emplace_back(symbol.address, last);
        }
        std::ranges::sort(covered_data_ranges);
        std::size_t merged_range_count{};
        for (std::size_t index{}; index < covered_data_ranges.size(); ++index) {
            const auto range = covered_data_ranges[index];
            if (merged_range_count != 0U &&
                (covered_data_ranges[merged_range_count - 1U].second == std::numeric_limits<std::uint64_t>::max() ||
                 range.first <= covered_data_ranges[merged_range_count - 1U].second + 1U)) {
                covered_data_ranges[merged_range_count - 1U].second =
                    std::max(covered_data_ranges[merged_range_count - 1U].second, range.second);
            } else {
                covered_data_ranges[merged_range_count++] = range;
            }
        }
        covered_data_ranges.resize(merged_range_count);
        const auto covered_by_project_symbol = [&](std::uint64_t address) {
            const auto candidate = std::upper_bound(
                covered_data_ranges.begin(), covered_data_ranges.end(), address,
                [](std::uint64_t requested, const auto& range) { return requested < range.first; });
            return candidate != covered_data_ranges.begin() && std::prev(candidate)->second >= address;
        };
        const auto covered_by_readonly_range = [&](const Access& access) {
            return std::ranges::any_of(readonly_ranges_, [&](const auto& range) {
                if (range.space != access.space || range.size == 0U || access.first < range.first)
                    return false;
                const std::uint64_t extent = range.size - 1U;
                const std::uint64_t range_last = extent > std::numeric_limits<std::uint64_t>::max() - range.first
                                                     ? std::numeric_limits<std::uint64_t>::max()
                                                     : range.first + extent;
                return access.first <= range_last && access.last <= range_last;
            });
        };
        std::vector<std::uint64_t> selected_function_addresses;
        for (const auto& symbol : result)
            if (symbol.kind == recode::decompiler::SymbolKind::function && symbol.space == address_space_.name())
                selected_function_addresses.push_back(symbol.address);
        std::ranges::sort(selected_function_addresses);
        std::size_t synthesized_default_count{};
        std::optional<std::uint64_t> previous_synthesized_address;
        for (const Access& access : sorted_accesses) {
            if (access.address_space_unresolved || access.space != address_space_.name() ||
                !covered_by_readonly_range(access) || covered_by_project_symbol(access.first) ||
                (previous_synthesized_address && *previous_synthesized_address == access.first))
                continue;
            if (std::binary_search(selected_function_addresses.begin(), selected_function_addresses.end(),
                                   access.first))
                continue;
            const std::uint64_t address = access.first;
            recode::decompiler::SymbolDescription symbol;
            symbol.address = address;
            symbol.name = "DAT_" + hex_offset(address).substr(2U);
            symbol.kind = recode::decompiler::SymbolKind::data;
            symbol.space = address_space_.name();
            matching_data_symbols.push_back(symbol);
            result.push_back(std::move(symbol));
            previous_synthesized_address = address;
            ++synthesized_default_count;
        }
        scoped_data_symbols_ = matching_data_symbols;
        std::ranges::sort(result, [](const auto& left, const auto& right) {
            return std::tie(left.address, left.kind, left.name) < std::tie(right.address, right.kind, right.name);
        });
        span.attribute("recode.decompiler.provider.symbols.returned_data_count",
                       static_cast<std::int64_t>(matching_data_symbols.size()));
        span.attribute("recode.decompiler.provider.symbols.synthesized_default_count",
                       static_cast<std::int64_t>(synthesized_default_count));
        span.attribute("recode.decompiler.provider.symbols.returned_function_count",
                       static_cast<std::int64_t>(result.size() - matching_data_symbols.size()));
        span.result("access_scoped_symbols_loaded");
        return result;
    }

    /// Returns how many semantic globals are retained by the shared project revision catalog.
    /// @return Number of named data symbols available to access-scoped lookup.
    [[nodiscard]] std::size_t named_data_symbol_count() const noexcept {
        return scoped_data_symbols_.size();
    }

    /// Returns how many distinct named direct callees were captured from the root body.
    /// @return Count of local function symbols independent of child-body acceptance.
    [[nodiscard]] std::size_t direct_callee_symbol_count() const noexcept {
        return direct_callee_symbols_.size();
    }

    /// Checks the request's pinned symbol snapshot for one exact Windows CFG dispatcher entry.
    /// @param address Native code-space offset queried by the prototype provider.
    /// @return True only for an exact CFG dispatcher or its named one-byte no-op target.
    [[nodiscard]] bool is_guard_dispatch_target(std::uint64_t address) const noexcept {
        return guard_dispatch_function_entries_.contains(address) ||
               std::ranges::any_of(direct_callee_symbols_, [&](const auto& symbol) {
                   return symbol.address == address && symbol.space == address_space_.name() &&
                          is_guard_dispatch_function_name(symbol.name, symbol.namespace_name);
               });
    }

    /// Returns the imported-tail target for one IAT slot, if the root proved that call boundary.
    /// @param address Native data-space offset of the queried IAT slot.
    /// @return Stable target owned by this provider, or null when the address is not a verified import.
    [[nodiscard]] const ImportedTailCallTarget* target_at(std::uint64_t address) const noexcept {
        const auto found = std::ranges::find_if(targets_, [&](const ImportedTailCallTarget& target) {
            return target.imported_symbol.address && target.imported_symbol.address->offset == address;
        });
        return found == targets_.end() ? nullptr : std::addressof(*found);
    }

    /// Returns the external import identity whose exact slot can provide a prototype at this address.
    /// @param address Native slot address queried by the prototype provider.
    /// @return The verified import symbol across tail, indirect-call, and larger-body branch edges.
    [[nodiscard]] const core::Symbol* prototype_symbol_at(std::uint64_t address) const noexcept {
        return imported_symbol_for_prototype(address, address_space_, targets_, indirect_calls_, branch_calls_);
    }

    /// Returns all verified call-site to IAT-slot edges for native flow recovery.
    /// @return Immutable instruction/target pairs captured from the pinned project query.
    [[nodiscard]] const std::vector<ImportedTailCallTarget>& targets() const noexcept {
        return targets_;
    }

    /// Returns exact imported CALLIND edges recovered in the root body.
    /// @return Immutable call-site and import-slot mappings with analyzer no-return evidence.
    [[nodiscard]] const std::vector<ImportedTailCallTarget>& indirect_calls() const noexcept {
        return indirect_calls_;
    }

    /// Returns root-scoped BRANCHIND edges that target exact imported IAT slots in multi-instruction bodies.
    /// @return Immutable import mappings whose prototype comes from the imported API rather than the root function.
    [[nodiscard]] const std::vector<ImportedTailCallTarget>& branch_calls() const noexcept {
        return branch_calls_;
    }

    /// Returns an imported branch-call edge for one exact IAT slot.
    /// @param address Native data-space offset of the requested import slot.
    /// @return Stable project import evidence, or null when no root branch targets this slot.
    [[nodiscard]] const ImportedTailCallTarget* branch_call_at(std::uint64_t address) const noexcept {
        const auto found = std::ranges::find_if(branch_calls_, [&](const ImportedTailCallTarget& target) {
            return target.imported_symbol.address && target.imported_symbol.address->offset == address;
        });
        return found == branch_calls_.end() ? nullptr : std::addressof(*found);
    }

    /// Returns the exact imported CALLIND edge whose target is the requested IAT slot.
    /// @param address Native data-space offset queried by the prototype provider.
    /// @return Stable imported call evidence, or null when this request did not call that slot.
    [[nodiscard]] const ImportedTailCallTarget* indirect_call_at(std::uint64_t address) const noexcept {
        const auto found = std::ranges::find_if(indirect_calls_, [&](const ImportedTailCallTarget& target) {
            return target.imported_symbol.address && target.imported_symbol.address->offset == address;
        });
        return found == indirect_calls_.end() ? nullptr : std::addressof(*found);
    }

    /// Checks whether an imported slot has a verified non-returning CALLIND edge in this root.
    /// @param address Native data-space offset of the queried IAT slot.
    /// @return True when a matching imported call has explicit no-return or terminal function evidence.
    [[nodiscard]] bool is_non_returning_import(std::uint64_t address) const noexcept {
        return std::ranges::any_of(indirect_calls_, [&](const ImportedTailCallTarget& target) {
            return target.no_return && target.imported_symbol.address &&
                   target.imported_symbol.address->offset == address;
        });
    }

    /// Returns the imported symbol whose exact CALLIND edge carries no-return evidence.
    /// @param address Native data-space offset of the queried IAT slot.
    /// @return Stable project symbol, or null when the slot has no verified no-return call edge.
    [[nodiscard]] const core::Symbol* non_returning_symbol_at(std::uint64_t address) const noexcept {
        const auto found = std::ranges::find_if(indirect_calls_, [&](const ImportedTailCallTarget& target) {
            return target.no_return && target.imported_symbol.address &&
                   target.imported_symbol.address->offset == address;
        });
        return found == indirect_calls_.end() ? nullptr : std::addressof(found->imported_symbol);
    }

    /// Returns aggregate project evidence used to resolve the current root's imports.
    /// @return Bounded counts for body instructions, candidate decodes, matching imports, and call sites.
    [[nodiscard]] const ImportedTailCallEvidence& evidence() const noexcept {
        return evidence_;
    }

    /// Returns branch and call instructions recovered from immutable bytes when listing evidence was unavailable.
    /// @return Stable root-scoped candidates that can also prove direct tail-call flow overrides.
    [[nodiscard]] std::span<const core::Instruction> fallback_transfer_candidates() const noexcept {
        return fallback_transfer_candidates_;
    }

    /// Returns the complete, tightly bounded body decoded during fallback transfer recovery.
    /// @return At most 16 instructions from a single body of at most 80 bytes, or an empty vector.
    [[nodiscard]] const std::vector<core::Instruction>& fallback_small_body_instructions() const noexcept {
        return fallback_small_body_instructions_;
    }
private:
    /// Appends direct and imported function identities while suppressing duplicate import slots.
    /// @param result Output vector receiving all request-owned function symbols.
    void append_function_symbols(std::vector<recode::decompiler::SymbolDescription>& result) const {
        std::set<std::uint64_t> seen_slots;
        for (const auto& direct_callee : direct_callee_symbols_) {
            seen_slots.insert(direct_callee.address);
            result.push_back(direct_callee);
        }
        const auto append_import = [&](const ImportedTailCallTarget& target) {
            if (!target.imported_symbol.address || !seen_slots.insert(target.imported_symbol.address->offset).second)
                return;
            result.push_back(function_symbol(target));
        };
        for (const auto& target : targets_)
            append_import(target);
        for (const auto& target : indirect_calls_)
            append_import(target);
        for (const auto& target : branch_calls_)
            append_import(target);
    }

    /// Converts a PE import identity into the unqualified external function name expected in C output.
    /// @param target Verified call-site/IAT relation supplying the imported symbol name and slot.
    /// @return Native function symbol description keyed by the IAT slot address.
    [[nodiscard]] static recode::decompiler::SymbolDescription
    function_symbol(const ImportedTailCallTarget& target) {
        return recode::decompiler::SymbolDescription{
            .address = target.imported_symbol.address->offset,
            .name = std::string{imported_windows_api_display_name(target.imported_symbol.name,
                                                                  target.imported_symbol.namespace_name)},
            .kind = recode::decompiler::SymbolKind::function,
            .space = target.imported_symbol.address->space.name(),
        };
    }

    /// Address space shared by the function entry and matching import table slots.
    core::AddressSpaceId address_space_;
    /// Revision-pinned query used for bounded per-function symbol lookups.
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    /// Shared project type facts used to compute extents for only the selected global symbols.
    std::shared_ptr<const ProjectTypeSnapshot> data_types_;
    /// Read-only image sections used for safe, access-scoped default data-label synthesis.
    std::vector<recode::decompiler::MemoryRangeDescription> readonly_ranges_;
    /// Verified call-site/slot mappings, immutable for the native decompilation request.
    std::vector<ImportedTailCallTarget> targets_;
    /// Root-bounded CALLIND targets whose import identity and no-return evidence were resolved independently.
    std::vector<ImportedTailCallTarget> indirect_calls_;
    /// Internal imported BRANCHIND transfers whose call ABI must come from the API, not the root function.
    std::vector<ImportedTailCallTarget> branch_calls_;
    /// Decoded root transfer candidates retained for flow-provider direct-tail resolution.
    std::vector<core::Instruction> fallback_transfer_candidates_;
    /// Full small root body retained from the same bounded scan for terminal indirect-tail classification.
    std::vector<core::Instruction> fallback_small_body_instructions_;
    /// Pins request-local listing pages reused by the function and flow providers.
    std::shared_ptr<QueryInstructionSnapshotCache> instruction_cache_;
    /// Named project functions reached through direct calls, even when their bodies are excluded from native flow.
    std::vector<recode::decompiler::SymbolDescription> direct_callee_symbols_;
    /// Data symbols selected for this function's observed accesses and retained for exact later lookups.
    mutable std::vector<recode::decompiler::SymbolDescription> scoped_data_symbols_;
    /// Addressed instruction records in the root body used to resolve reference-only global pointer constants.
    std::vector<core::Address> root_instruction_addresses_;
    /// One-request exact positive/negative symbol lookups for native providers not covered by the access batch.
    mutable std::unordered_map<std::uint64_t, std::optional<recode::decompiler::SymbolDescription>> exact_symbol_cache_;
    /// Pins the shared global symbol index for the same SQLite revision used by the rest of this request.
    std::shared_ptr<const ProjectSymbolCatalogSnapshot> project_catalog_;
    /// Exact root symbol captured from the selected function identity, avoiding address-only alias selection.
    std::optional<recode::decompiler::SymbolDescription> root_function_symbol_;
    /// Exact CFG dispatcher identities derived from the same pinned project symbol query, avoiding another full copy.
    std::set<std::uint64_t> guard_dispatch_function_entries_;
    /// Aggregate evidence retained to make failed import matches diagnosable without logging binary contents.
    ImportedTailCallEvidence evidence_;
};

/// Converts projected canonical data types into the provider descriptions used by native decompilation.
class QueryTypeProvider final : public recode::decompiler::TypeProvider {
public:
    /// Retains the shared bounded type cache and this request's immutable query for cache misses.
    QueryTypeProvider(std::shared_ptr<const ProjectTypeSnapshot> types,
                      std::shared_ptr<const core::contracts::IProjectQuery> query, std::uint32_t pointer_size = 8U)
        : types_(std::move(types)), query_(std::move(query)), pointer_size_(pointer_size) {}

    /// Resolves a canonical type ID or source name to native type metadata.
    [[nodiscard]] std::optional<recode::decompiler::TypeDescription> type_named(std::string_view name) const override {
        if (!types_)
            return std::nullopt;
        if (name == ghidra_default_data_type_id) {
            // DataType.DEFAULT is a one-byte unknown object when used as a datatype reference. It has no
            // Ghidra datatype table row and must never reach the native factory as a named integer type.
            recode::decompiler::TypeDescription result;
            result.name = "undefined1";
            result.size = 1U;
            result.alignment = 1U;
            result.kind = recode::decompiler::TypeKind::unknown;
            return result;
        }
        if (const auto pointer = synthetic_pointer_type(name))
            return pointer;
        auto found = types_->cached_type_by_name(name);
        if (!found)
            found = types_->type_by_id(name, query_.get());
        if (!found)
            found = type_by_source_name(name);
        if (!found)
            return std::nullopt;
        return describe(*found);
    }

private:
    static constexpr std::string_view ghidra_default_data_type_id{"ghidra.type.0"};

    /// Creates a structural pointer description for receiver spellings that have no stored pointer row.
    /// The underlying class lookup uses the shared bounded type cache and an indexed query only on a cache miss.
    /// @param source_name Qualified C++ type spelling ending in one pointer marker.
    /// @return Pointer metadata, using void as a safe pointee fallback when no class descriptor exists.
    [[nodiscard]] std::optional<recode::decompiler::TypeDescription>
    synthetic_pointer_type(std::string_view source_name) const {
        const auto is_space = [](char value) {
            return value == ' ' || value == '\t' || value == '\r' || value == '\n';
        };
        while (!source_name.empty() && is_space(source_name.back()))
            source_name.remove_suffix(1U);
        if (source_name.empty() || source_name.back() != '*')
            return std::nullopt;
        source_name.remove_suffix(1U);
        while (!source_name.empty() && is_space(source_name.back()))
            source_name.remove_suffix(1U);
        while (!source_name.empty() && is_space(source_name.front()))
            source_name.remove_prefix(1U);
        if (source_name.empty() || source_name.find('*') != std::string_view::npos || pointer_size_ == 0U)
            return std::nullopt;

        std::optional<core::DataTypeDescriptor> pointee;
        if (source_name != "void")
            pointee = type_by_source_name(source_name);
        recode::decompiler::TypeDescription pointer;
        pointer.name = std::string{source_name} + " *";
        pointer.size = pointer_size_;
        pointer.alignment = pointer_size_;
        pointer.kind = recode::decompiler::TypeKind::pointer;
        pointer.element_type = pointee ? qualified_name(*pointee) : "void";
        return pointer;
    }

    /// Produces the source lookup key for a namespaced canonical declaration.
    /// @param type Canonical descriptor whose namespace and basename form its C++ qualified-id.
    /// @return Unqualified name for global declarations, otherwise `namespace::name`.
    [[nodiscard]] std::string qualified_name(const core::DataTypeDescriptor& type) const {
        if (type.namespace_name.empty())
            return type.name;
        return type.namespace_name + "::" + type.name;
    }

    /// Resolves one exact current namespace spelling through the stable namespace-ID-backed query.
    [[nodiscard]] std::optional<core::DataTypeDescriptor> type_by_source_name(std::string_view source_name) const {
        if (source_name.empty())
            return std::nullopt;
        auto found = types_->cached_type_by_name(source_name);
        if (!found)
            found = types_->type_by_name(source_name, query_.get());
        return found;
    }

    /// Resolves a canonical type graph to the C++ spelling consumed by the native decompiler.
    /// Wrapper descriptors keep stable IDs for RPC mutations, but their source spelling must remain
    /// structural so generated function declarations do not reference an undeclared `Ptr_*` alias.
    [[nodiscard]] std::string source_name(std::string_view type_id, std::set<std::string>& active) const {
        if (type_id == ghidra_default_data_type_id)
            return "undefined1";
        if (!types_)
            return std::string{type_id};
        const auto found = types_->type_by_id(type_id, query_.get());
        if (!found)
            return std::string{type_id};
        const auto& type = *found;
        if (!active.insert(type.id).second)
            return qualified_name(type);
        if (type.kind == core::DataTypeKind::pointer) {
            if (type.size != 0U && pointer_size_ != 0U && type.size != pointer_size_) {
                // A provider spelling such as `void_t*` does not carry the stored pointer width. Keep a
                // non-native-width descriptor distinct so the native type resolver cannot alias it to the
                // architecture's ordinary pointer type. The native decompiler then installs the pointer using
                // the descriptor's stored width.
                const auto result = qualified_name(type).empty() ? type.id : qualified_name(type);
                active.erase(type.id);
                return result;
            }
            const auto target = source_name(type.element_type, active);
            active.erase(type.id);
            return target + "*";
        }
        if (type.kind == core::DataTypeKind::array) {
            const auto element = source_name(type.element_type, active);
            active.erase(type.id);
            return element + "[" + std::to_string(type.element_count) + "]";
        }
        const auto result = qualified_name(type);
        active.erase(type.id);
        return result;
    }

    /// Maps a canonical type kind to the native decompiler kind enum.
    [[nodiscard]] static recode::decompiler::TypeKind type_kind(core::DataTypeKind kind) {
        switch (kind) {
            case core::DataTypeKind::void_type:
                return recode::decompiler::TypeKind::void_type;
            case core::DataTypeKind::boolean:
                return recode::decompiler::TypeKind::boolean;
            case core::DataTypeKind::signed_integer:
                return recode::decompiler::TypeKind::signed_integer;
            case core::DataTypeKind::unsigned_integer:
                return recode::decompiler::TypeKind::unsigned_integer;
            case core::DataTypeKind::floating_point:
                return recode::decompiler::TypeKind::floating_point;
            case core::DataTypeKind::pointer:
                return recode::decompiler::TypeKind::pointer;
            case core::DataTypeKind::array:
                return recode::decompiler::TypeKind::array;
            case core::DataTypeKind::structure:
                return recode::decompiler::TypeKind::structure;
            case core::DataTypeKind::union_type:
                return recode::decompiler::TypeKind::union_type;
            case core::DataTypeKind::typedef_type:
                return recode::decompiler::TypeKind::typedef_type;
            case core::DataTypeKind::enumeration:
                return recode::decompiler::TypeKind::enumeration;
            case core::DataTypeKind::unknown:
                return recode::decompiler::TypeKind::unknown;
            case core::DataTypeKind::function_definition:
                return recode::decompiler::TypeKind::function_definition;
        }
        return recode::decompiler::TypeKind::signed_integer;
    }

    /// Converts one canonical descriptor while retaining references and source expressions for recursive lookup.
    [[nodiscard]] recode::decompiler::TypeDescription describe(const core::DataTypeDescriptor& source) const {
        recode::decompiler::TypeDescription result;
        std::set<std::string> active;
        result.name = source_name(source.id, active);
        result.size = source.size;
        result.alignment = source.alignment;
        result.kind = type_kind(source.kind);
        if (source.kind == core::DataTypeKind::pointer && source.size != 0U && pointer_size_ != 0U &&
            source.size != pointer_size_) {
            // Keep the descriptor's pointer kind and stored width. A 32-bit encoded pointer in a 64-bit program
            // is still four bytes in a structure; flattening it to `void*` loses that width during name lookup.
            telemetry::Span width_span{"decompiler.provider.pointer_storage_width",
                                       telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                       "decompiler"};
            width_span.attribute("recode.type.id", source.id);
            width_span.attribute("recode.type.name", result.name);
            width_span.attribute("recode.type.storage_width", static_cast<std::int64_t>(source.size));
            width_span.attribute("recode.type.native_pointer_width", static_cast<std::int64_t>(pointer_size_));
        }
        if (source.kind == core::DataTypeKind::floating_point &&
            (source.size == 4U || source.size == 8U || source.size == 10U || source.size == 16U)) {
            // Native p-code already uses the canonical float4/float8 base types. Reusing those identities keeps a
            // PDB's source spelling from creating a distinct same-width type that forces casts at every operation.
            result.name = "float" + std::to_string(source.size);
        }
        result.signed_value = source.signed_value;
        result.element_type = source.element_type;
        result.element_count = source.element_count;
        result.declaration = source.declaration;
        // CodeView and Ghidra import records both carry authoritative member offsets and sizeof values, including
        // packed layouts that do not match this host compiler's natural member or tail padding.
        const bool has_authoritative_member_layout = source.source_archive == "PDB Universal" ||
                                                     source.source_archive == "ghidra.gzf";
        result.explicit_layout = has_authoritative_member_layout &&
                                 (source.kind == core::DataTypeKind::structure ||
                                  source.kind == core::DataTypeKind::union_type);
        // Imported structs can flatten anonymous-union alternatives into overlapping members. Native TypeStruct
        // cannot represent those alternatives at the same address, but unrelated members remain useful and should
        // still reach the decompiler (for example, fields following an initial union/bitfield cluster).
        std::vector<bool> unrepresentable_overlay_fields(source.fields.size(), false);
        if (source.kind == core::DataTypeKind::structure) {
            for (std::size_t left = 0; left < source.fields.size(); ++left) {
                const auto& left_field = source.fields[left];
                const std::uint64_t left_end = static_cast<std::uint64_t>(left_field.offset) + left_field.length;
                for (std::size_t right = left + 1U; right < source.fields.size(); ++right) {
                    const auto& right_field = source.fields[right];
                    const std::uint64_t right_end = static_cast<std::uint64_t>(right_field.offset) + right_field.length;
                    if (left_field.offset >= right_end || right_field.offset >= left_end)
                        continue;
                    const bool shared_bitfield_storage = left_field.bit_size != 0U && right_field.bit_size != 0U &&
                                                         left_field.offset == right_field.offset &&
                                                         left_field.length == right_field.length &&
                                                         left_field.type_id == right_field.type_id;
                    const std::uint64_t left_bit_end =
                        static_cast<std::uint64_t>(left_field.bit_offset) + left_field.bit_size;
                    const std::uint64_t right_bit_end =
                        static_cast<std::uint64_t>(right_field.bit_offset) + right_field.bit_size;
                    const bool disjoint_bits = shared_bitfield_storage &&
                                               (left_bit_end <= right_field.bit_offset ||
                                                right_bit_end <= left_field.bit_offset);
                    if (!disjoint_bits) {
                        unrepresentable_overlay_fields[left] = true;
                        unrepresentable_overlay_fields[right] = true;
                    }
                }
            }
        }
        std::uint32_t ordinary_field_count = 0;
        for (std::size_t field_index = 0U; field_index < source.fields.size(); ++field_index) {
            const auto& field = source.fields[field_index];
            // Ghidra uses a final zero-length array at sizeof(struct) for variable-length records such as
            // RTTI TypeDescriptor::name. It has no bytes inside the descriptor itself, so omit only this exact
            // flexible-member shape from the native provider while retaining the original field in the project.
            const bool gzf_flexible_tail = source.source_archive == "ghidra.gzf" &&
                                           source.kind == core::DataTypeKind::structure &&
                                           field.length == 0U && field.bit_size == 0U &&
                                           field.offset == source.size && field_index + 1U == source.fields.size();
            if (gzf_flexible_tail || unrepresentable_overlay_fields[field_index])
                continue;
            if (field.bit_size != 0) {
                result.explicit_bitfield_layout = true;
                result.bitfields.push_back({field.name, field.type_id, field.bit_size, ordinary_field_count,
                                            field.offset, field.bit_offset, field.length});
                continue;
            }
            result.fields.push_back({field.name, field.type_id, field.offset});
            ++ordinary_field_count;
        }
        for (const auto& value : source.enum_values)
            result.enum_values.push_back({value.name, value.value});
        // The SDK's generic procedure address is callable only after the caller determines its ABI.
        // The imported FARPROC shorthand describes zero parameters because no specific prototype is
        // available. Preserve the named code type while leaving its native parameter recovery unlocked.
        const bool opaque_windows_procedure = source.kind == core::DataTypeKind::function_definition &&
            source.namespace_name == "WinDef_h::functions" && source.name == "FARPROC" &&
            source.function_signature && source.function_signature->parameters.empty();
        if (source.function_signature && !opaque_windows_procedure) {
            recode::decompiler::TypeFunctionSignatureDescription signature;
            signature.return_type = source_name(source.function_signature->return_type, active);
            signature.calling_convention = source.function_signature->calling_convention;
            signature.variadic = source.function_signature->variadic;
            signature.no_return = source.function_signature->no_return;
            signature.parameters.reserve(source.function_signature->parameters.size());
            for (const auto& parameter : source.function_signature->parameters) {
                signature.parameters.push_back(
                    {parameter.name, source_name(parameter.type_id, active)});
            }
            result.function_signature = std::move(signature);
        }
        return result;
    }

    std::shared_ptr<const ProjectTypeSnapshot> types_;
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    /// Target ABI pointer width used when a qualified receiver pointer must be synthesized.
    std::uint32_t pointer_size_{8U};
};

/// Builds the Windows x64 CFG dispatcher fixup from the processor contract's RAX storage.
/// @param source_architecture PE language and compiler specification selected by the loader, when available.
/// @param native_architecture Register inventory passed to the native decompiler.
/// @return A `guard_dispatch_icall` payload only for Windows x64 with a complete eight-byte RAX register.
[[nodiscard]] std::optional<recode::decompiler::CallFixupDescription> make_guard_dispatch_call_fixup(
    const core::ArchitectureDescription* source_architecture,
    const recode::decompiler::ArchitectureDescription& native_architecture) {
    if (source_architecture == nullptr || source_architecture->compiler_spec_id != "windows" ||
        !source_architecture->language_id.starts_with("x86:LE:64:") || native_architecture.pointer_size != 8U)
        return std::nullopt;

    // Ghidra's x86-64 Windows compiler specification defines this fixup as `call [RAX]`; do not guess a register
    // offset when a supplied architecture omits or narrows RAX.
    const auto rax = std::ranges::find(native_architecture.registers, "RAX",
                                       &recode::decompiler::RegisterDescription::name);
    if (rax == native_architecture.registers.end() || rax->location.size != native_architecture.pointer_size)
        return std::nullopt;

    recode::decompiler::CallFixupDescription fixup;
    fixup.name = "guard_dispatch_icall";
    fixup.operations.push_back(recode::decompiler::InjectionOperation{
        std::to_underlying(core::PcodeOpcode::call_ind), std::nullopt,
        {recode::decompiler::InjectionVarnode{recode::decompiler::InjectionVarnodeKind::storage, rax->location, 0U}}});
    return fixup;
}

/// Builds Ghidra's Windows x64 stack-probe fixup, which removes the return address pushed by the CALL p-code.
/// @param source_architecture PE language and compiler specification selected by the loader, when available.
/// @param native_architecture Register inventory passed to the native decompiler.
/// @return The `alloca_probe` payload only for Windows x64 with a complete eight-byte RSP register.
[[nodiscard]] std::optional<recode::decompiler::CallFixupDescription> make_windows_x64_alloca_probe_call_fixup(
    const core::ArchitectureDescription* source_architecture,
    const recode::decompiler::ArchitectureDescription& native_architecture) {
    if (source_architecture == nullptr || source_architecture->compiler_spec_id != "windows" ||
        !source_architecture->language_id.starts_with("x86:LE:64:") || native_architecture.pointer_size != 8U)
        return std::nullopt;

    // x86-64-win.cspec defines alloca_probe as `RSP = RSP + 8`; the CALL opcode's implicit stack push is undone,
    // preserving RAX so the following `sub RSP, RAX` remains visible to stack-pointer and stack-variable recovery.
    const auto rsp = std::ranges::find(native_architecture.registers, "RSP",
                                       &recode::decompiler::RegisterDescription::name);
    if (rsp == native_architecture.registers.end() || rsp->location.size != native_architecture.pointer_size)
        return std::nullopt;

    recode::decompiler::CallFixupDescription fixup;
    fixup.name = "alloca_probe";
    fixup.operations.push_back(recode::decompiler::InjectionOperation{
        std::to_underlying(core::PcodeOpcode::int_add),
        recode::decompiler::InjectionVarnode{recode::decompiler::InjectionVarnodeKind::storage, rsp->location, 0U},
        {recode::decompiler::InjectionVarnode{recode::decompiler::InjectionVarnodeKind::storage, rsp->location, 0U},
         recode::decompiler::InjectionVarnode{recode::decompiler::InjectionVarnodeKind::storage,
                                              recode::decompiler::Storage{"const", 8U,
                                                                          native_architecture.pointer_size},
                                              0U}}});
    return fixup;
}

/// Recognizes only names that x86-64-win.cspec maps to its `alloca_probe` call-fixup.
[[nodiscard]] bool is_windows_x64_alloca_probe_name(std::string_view name) noexcept {
    return name == "_alloca_probe" || name == "_alloca_probe2" || name == "__chkstk" || name == "__chkstk2" ||
           name == "___chkstk_ms";
}

/// Builds Ghidra's Windows x64 `security_check_cookie` fixup, which keeps the call from clobbering prior outputs.
/// @param source_architecture PE language and compiler specification selected by the loader, when available.
/// @param native_architecture Native processor configuration used for this decompilation request.
/// @return The exact `security_check_cookie` payload only for Windows x64 requests.
[[nodiscard]] std::optional<recode::decompiler::CallFixupDescription>
make_windows_x64_security_check_cookie_call_fixup(const core::ArchitectureDescription* source_architecture,
                                                  const recode::decompiler::ArchitectureDescription& native_architecture) {
    if (source_architecture == nullptr || source_architecture->compiler_spec_id != "windows" ||
        !source_architecture->language_id.starts_with("x86:LE:64:") || native_architecture.pointer_size != 8U)
        return std::nullopt;

    // x86-64-win.cspec emits `tmpzero:4 = 0` instead of a normal call. This unused unique value preserves RAX,
    // which matters when the caller sets a return value immediately before its stack-cookie check.
    recode::decompiler::CallFixupDescription fixup;
    fixup.name = "security_check_cookie";
    fixup.operations.push_back(recode::decompiler::InjectionOperation{
        std::to_underlying(core::PcodeOpcode::copy),
        recode::decompiler::InjectionVarnode{recode::decompiler::InjectionVarnodeKind::storage,
                                             recode::decompiler::Storage{"unique", 0xFFFFFFF0U, 4U}, 0U},
        {recode::decompiler::InjectionVarnode{recode::decompiler::InjectionVarnodeKind::storage,
                                              recode::decompiler::Storage{"const", 0U, 4U}, 0U}}});
    return fixup;
}

/// Recognizes only the exact x86-64 Windows compiler-spec target for the stack-cookie call-fixup.
[[nodiscard]] bool is_windows_x64_security_check_cookie_name(std::string_view name) noexcept {
    return name == "__security_check_cookie";
}

/// Builds a void prototype for a symbol-only stack-cookie target with no projected function record.
/// @param enabled Whether this request registered the Windows x64 cookie call-fixup.
/// @param exact_target Whether the resolved target name is the exact compiler-spec name.
/// @return A call-fixup-only prototype, or no prototype for unrelated targets.
[[nodiscard]] std::optional<recode::decompiler::PrototypeDescription>
make_windows_x64_security_check_cookie_fixup_only_prototype(bool enabled, bool exact_target) {
    if (!enabled || !exact_target)
        return std::nullopt;
    recode::decompiler::PrototypeDescription prototype;
    prototype.return_type = "type.void";
    prototype.call_fixup = "security_check_cookie";
    return prototype;
}

/// Registers provider-owned Windows x64 call-fixups after the native architecture is assembled without a cspec.
class WindowsX64InjectionProvider final : public recode::decompiler::InjectionProvider {
public:
    /// Stores validated call-fixup payloads for one architecture-compatible request.
    /// @param fixups Exact P-code replacements selected from the loaded Windows compiler specification.
    explicit WindowsX64InjectionProvider(std::vector<recode::decompiler::CallFixupDescription> fixups)
        : fixups_(std::move(fixups)) {}

    /// Returns immutable call-fixups before native prototypes are installed.
    /// @return The validated request-specific Windows x64 payloads.
    [[nodiscard]] std::vector<recode::decompiler::CallFixupDescription> call_fixups() const override {
        return fixups_;
    }

private:
    /// Provider-owned p-code replacements for calls to exact compiler-spec intrinsics.
    std::vector<recode::decompiler::CallFixupDescription> fixups_;
};

/// Selects exact Windows CFG dispatcher entries, including the one-byte no-op target and labels without function rows.
/// @param symbols Current project symbol projection used to recover compiler-spec target names.
/// @param address_space Code address space whose exact dispatcher entries may receive the fixup.
/// @return Sorted entry offsets named `_guard_dispatch_icall` or `_guard_dispatch_icall_nop`.
[[nodiscard]] std::set<std::uint64_t>
guard_dispatch_function_entries(std::span<const core::Symbol> symbols, const core::AddressSpaceId& address_space) {
    std::set<std::uint64_t> entries;
    for (const auto& symbol : symbols) {
        if (symbol.kind != core::SymbolKind::function ||
            !is_guard_dispatch_function_name(symbol.name, symbol.namespace_name) ||
            !symbol.address ||
            symbol.address->space != address_space)
            continue;
        entries.insert(symbol.address->offset);
    }
    return entries;
}

/// Builds the forwarding prototype required when the dispatcher symbol has no function snapshot or signature.
/// @param enabled Whether this request registered the architecture-compatible Windows CFG call-fixup.
/// @param exact_target Whether the queried address has the exact dispatcher symbol identity.
/// @return A call-fixup-only variadic prototype, or no provider prototype for unrelated addresses.
[[nodiscard]] std::optional<recode::decompiler::PrototypeDescription>
make_guard_dispatch_fixup_only_prototype(bool enabled, bool exact_target) {
    if (!enabled || !exact_target)
        return std::nullopt;
    recode::decompiler::PrototypeDescription prototype;
    prototype.variadic = true;
    prototype.call_fixup = "guard_dispatch_icall";
    return prototype;
}

/// Builds an intrinsic-only signature for a Windows x64 stack-probe target with no projected function row.
/// @param enabled Whether this request registered the exact Windows x64 `alloca_probe` payload.
/// @param exact_target Whether the target name appears in the x86-64 Windows compiler specification.
/// @return A void call-fixup prototype, or no prototype for unrelated targets.
[[nodiscard]] std::optional<recode::decompiler::PrototypeDescription>
make_windows_x64_alloca_probe_fixup_only_prototype(bool enabled, bool exact_target) {
    if (!enabled || !exact_target)
        return std::nullopt;
    recode::decompiler::PrototypeDescription prototype;
    prototype.return_type = "type.void";
    prototype.call_fixup = "alloca_probe";
    return prototype;
}

/// Supplies fixed Windows x64 prototypes for imported APIs whose argument lists are required by confirmed reports.
/// @param imported_name Exact case-sensitive PE import name captured from the indirect call target.
/// @param import_module PE DLL namespace attached to the exact imported symbol, used to qualify ordinal identities.
/// @return Complete ABI prototype for a supported API, or no value when this provider has no verified contract.
[[nodiscard]] std::optional<recode::decompiler::PrototypeDescription>
imported_windows_api_prototype(std::string_view imported_name, std::string_view import_module = {}) {
    using Parameter = std::pair<std::string_view, std::string_view>;
    struct Entry final {
        std::string_view name;
        std::string_view return_type;
        std::span<const Parameter> parameters;
    };
    const auto make = [](std::string_view return_type, std::span<const Parameter> parameters)
        -> recode::decompiler::PrototypeDescription {
        recode::decompiler::PrototypeDescription prototype;
        prototype.return_type = return_type;
        prototype.parameters.reserve(parameters.size());
        for (const auto& [name, type] : parameters)
            prototype.parameters.push_back({std::string{name}, std::string{type}});
        return prototype;
    };
    static constexpr std::string_view void_type{"type.void"};
    static constexpr std::string_view int32_type{"type.int4"};
    static constexpr std::string_view dword_type{"type.uint4"};
    static constexpr std::string_view pointer_type{"type.pdb.primitive.void_pointer"};
    static constexpr std::string_view size_type{"type.uint8"};

    static constexpr Parameter close_handle[]{{"hObject", pointer_type}};
    static constexpr Parameter co_initialize_security[]{{"pSecDesc", pointer_type},
                                                        {"cAuthSvc", int32_type},
                                                        {"asAuthSvc", pointer_type},
                                                        {"pReserved1", pointer_type},
                                                        {"dwAuthnLevel", dword_type},
                                                        {"dwImpLevel", dword_type},
                                                        {"pAuthList", pointer_type},
                                                        {"dwCapabilities", dword_type},
                                                        {"pReserved3", pointer_type}};
    static constexpr Parameter delete_critical_section[]{{"lpCriticalSection", pointer_type}};
    static constexpr Parameter enum_process_modules[]{{"hProcess", pointer_type},
                                                      {"lphModule", pointer_type},
                                                      {"cb", dword_type},
                                                      {"lpcbNeeded", pointer_type}};
    static constexpr Parameter get_file_version_info_a[]{{"lptstrFilename", pointer_type},
                                                         {"dwHandle", dword_type},
                                                         {"dwLen", dword_type},
                                                         {"lpData", pointer_type}};
    static constexpr Parameter get_file_version_info_w[]{{"lptstrFilename", pointer_type},
                                                         {"dwHandle", dword_type},
                                                         {"dwLen", dword_type},
                                                         {"lpData", pointer_type}};
    static constexpr Parameter get_module_base_name_a[]{{"hProcess", pointer_type},
                                                        {"hModule", pointer_type},
                                                        {"lpBaseName", pointer_type},
                                                        {"nSize", dword_type}};
    static constexpr Parameter get_module_file_name_ex_a[]{{"hProcess", pointer_type},
                                                           {"hModule", pointer_type},
                                                           {"lpFilename", pointer_type},
                                                           {"nSize", dword_type}};
    static constexpr Parameter get_module_information[]{{"hProcess", pointer_type},
                                                        {"hModule", pointer_type},
                                                        {"lpmodinfo", pointer_type},
                                                        {"cb", dword_type}};
    static constexpr Parameter get_system_time_as_file_time[]{{"lpSystemTimeAsFileTime", pointer_type}};
    static constexpr Parameter imm_get_candidate_list_w[]{{"param_1", pointer_type},
                                                          {"deIndex", dword_type},
                                                          {"lpCandList", pointer_type},
                                                          {"dwBufLen", dword_type}};
    static constexpr Parameter imm_get_composition_string_w[]{{"param_1", pointer_type},
                                                              {"param_2", dword_type},
                                                              {"lpBuf", pointer_type},
                                                              {"dwBufLen", dword_type}};
    static constexpr Parameter imm_get_conversion_status[]{{"param_1", pointer_type},
                                                           {"lpfdwConversion", pointer_type},
                                                           {"lpfdwSentence", pointer_type}};
    static constexpr Parameter imm_set_composition_string_w[]{{"param_1", pointer_type},
                                                              {"dwIndex", dword_type},
                                                              {"lpComp", pointer_type},
                                                              {"dwCompLen", dword_type},
                                                              {"lpRead", pointer_type},
                                                              {"dwReadLen", dword_type}};
    static constexpr Parameter imm_set_conversion_status[]{{"param_1", pointer_type},
                                                           {"param_2", dword_type},
                                                           {"param_3", dword_type}};
    static constexpr Parameter load_string_w[]{{"hInstance", pointer_type},
                                               {"uID", dword_type},
                                               {"lpBuffer", pointer_type},
                                               {"cchBufferMax", int32_type}};
    static constexpr Parameter local_alloc[]{{"uFlags", dword_type}, {"uBytes", size_type}};
    static constexpr Parameter mf_create_attributes[]{{"ppMFAttributes", pointer_type},
                                                       {"cInitialSize", dword_type}};
    static constexpr Parameter mf_create_media_type[]{{"ppMFType", pointer_type}};
    static constexpr Parameter mf_create_memory_buffer[]{{"cbMaxLength", dword_type},
                                                         {"ppBuffer", pointer_type}};
    static constexpr Parameter mf_create_sample[]{{"ppIMFSample", pointer_type}};
    static constexpr Parameter mf_init_am_media_type_from_mf_media_type[]{{"pMFType", pointer_type},
                                                                          {"guidFormatBlockType", pointer_type},
                                                                          {"pAMType", pointer_type}};
    static constexpr Parameter mft_enum[]{{"guidCategory", pointer_type},
                                          {"Flags", dword_type},
                                          {"pInputType", pointer_type},
                                          {"pOutputType", pointer_type},
                                          {"pAttributes", pointer_type},
                                          {"ppclsidMFT", pointer_type},
                                          {"pcMFTs", pointer_type}};
    static constexpr Parameter multi_byte_to_wide_char[]{{"CodePage", dword_type},
                                                         {"dwFlags", dword_type},
                                                         {"lpMultiByteStr", pointer_type},
                                                         {"cbMultiByte", int32_type},
                                                         {"lpWideCharStr", pointer_type},
                                                         {"cchWideChar", int32_type}};
    static constexpr Parameter rtl_unwind_ex[]{{"TargetFrame", pointer_type},
                                               {"TargetIp", pointer_type},
                                               {"ExceptionRecord", pointer_type},
                                               {"ReturnValue", pointer_type},
                                               {"ContextRecord", pointer_type},
                                               {"HistoryTable", pointer_type}};
    static constexpr Parameter rtl_virtual_unwind[]{{"HandlerType", dword_type},
                                                    {"ImageBase", size_type},
                                                    {"ControlPc", size_type},
                                                    {"FunctionEntry", pointer_type},
                                                    {"ContextRecord", pointer_type},
                                                    {"HandlerData", pointer_type},
                                                    {"EstablisherFrame", pointer_type},
                                                    {"ContextPointers", pointer_type}};
    static constexpr Parameter set_event[]{{"hEvent", pointer_type}};
    static constexpr Parameter ver_query_value_a[]{{"pBlock", pointer_type},
                                                   {"lpSubBlock", pointer_type},
                                                   {"lplpBuffer", pointer_type},
                                                   {"puLen", pointer_type}};
    static constexpr Parameter ver_query_value_w[]{{"pBlock", pointer_type},
                                                   {"lpSubBlock", pointer_type},
                                                   {"lplpBuffer", pointer_type},
                                                   {"puLen", pointer_type}};
    static constexpr Parameter wt_helper_prov_data_from_state_data[]{{"hStateData", pointer_type}};
    static constexpr Parameter wide_char_to_multi_byte[]{{"CodePage", dword_type},
                                                         {"dwFlags", dword_type},
                                                         {"lpWideCharStr", pointer_type},
                                                         {"cchWideChar", int32_type},
                                                         {"lpMultiByteStr", pointer_type},
                                                         {"cbMultiByte", int32_type},
                                                         {"lpDefaultChar", pointer_type},
                                                         {"lpUsedDefaultChar", pointer_type}};
    static constexpr Parameter win_verify_trust[]{{"hwnd", pointer_type},
                                                  {"pgActionID", pointer_type},
                                                  {"pWVTData", pointer_type}};
    static constexpr Parameter write_file[]{{"hFile", pointer_type},
                                            {"lpBuffer", pointer_type},
                                            {"nNumberOfBytesToWrite", dword_type},
                                            {"lpNumberOfBytesWritten", pointer_type},
                                            {"lpOverlapped", pointer_type}};
    static constexpr Parameter ordinal_151[]{{"s", size_type}, {"set", pointer_type}};

    static constexpr std::array imported_apis{
        Entry{"CloseHandle", int32_type, close_handle},
        Entry{"CoInitializeSecurity", int32_type, co_initialize_security},
        Entry{"DeleteCriticalSection", void_type, delete_critical_section},
        Entry{"EnumProcessModules", int32_type, enum_process_modules},
        Entry{"GetFileVersionInfoA", int32_type, get_file_version_info_a},
        Entry{"GetFileVersionInfoW", int32_type, get_file_version_info_w},
        Entry{"GetModuleBaseNameA", dword_type, get_module_base_name_a},
        Entry{"GetModuleFileNameExA", dword_type, get_module_file_name_ex_a},
        Entry{"GetModuleInformation", int32_type, get_module_information},
        Entry{"GetSystemTimeAsFileTime", void_type, get_system_time_as_file_time},
        Entry{"ImmGetCandidateListW", dword_type, imm_get_candidate_list_w},
        Entry{"ImmGetCompositionStringW", int32_type, imm_get_composition_string_w},
        Entry{"ImmGetConversionStatus", int32_type, imm_get_conversion_status},
        Entry{"ImmSetCompositionStringW", int32_type, imm_set_composition_string_w},
        Entry{"ImmSetConversionStatus", int32_type, imm_set_conversion_status},
        Entry{"LoadStringW", int32_type, load_string_w},
        Entry{"LocalAlloc", pointer_type, local_alloc},
        Entry{"MFCreateAttributes", int32_type, mf_create_attributes},
        Entry{"MFCreateMediaType", int32_type, mf_create_media_type},
        Entry{"MFCreateMemoryBuffer", int32_type, mf_create_memory_buffer},
        Entry{"MFCreateSample", int32_type, mf_create_sample},
        Entry{"MFInitAMMediaTypeFromMFMediaType", int32_type, mf_init_am_media_type_from_mf_media_type},
        Entry{"MFTEnum", int32_type, mft_enum},
        Entry{"MultiByteToWideChar", int32_type, multi_byte_to_wide_char},
        Entry{"RtlUnwindEx", void_type, rtl_unwind_ex},
        Entry{"RtlVirtualUnwind", void_type, rtl_virtual_unwind},
        Entry{"SetEvent", int32_type, set_event},
        Entry{"VerQueryValueA", int32_type, ver_query_value_a},
        Entry{"VerQueryValueW", int32_type, ver_query_value_w},
        Entry{"WTHelperProvDataFromStateData", pointer_type, wt_helper_prov_data_from_state_data},
        Entry{"WideCharToMultiByte", int32_type, wide_char_to_multi_byte},
        Entry{"WinVerifyTrust", int32_type, win_verify_trust},
        Entry{"WriteFile", int32_type, write_file},
    };
    static_assert(std::ranges::is_sorted(imported_apis, {}, &Entry::name));

    // GTA V imports __WSAFDIsSet by ordinal from WS2_32.dll. Ordinals are DLL-local identities; never apply this
    // signature to another module's ordinal 151 or to an unqualified ordinal symbol.
    if (imported_name == "ordinal-151" && equals_ascii_case_insensitive(import_module, "WS2_32.DLL"))
        return make(int32_type, ordinal_151);
    const auto found = std::ranges::lower_bound(imported_apis, imported_name, {}, &Entry::name);
    if (found == imported_apis.end() || found->name != imported_name)
        return std::nullopt;
    return make(found->return_type, found->parameters);
}

/// Identifies the empty, non-authoritative signatures that leave native input recovery open.
/// @param signature Project signature whose ABI facts are evaluated.
/// @return True only when no parameters, return storage, convention, or authoritative provenance are present.
[[nodiscard]] bool is_provisional_empty_signature(const core::FunctionSignature& signature) noexcept {
    const bool unspecified_calling_convention = signature.calling_convention.name.empty() ||
                                                signature.calling_convention.name == "unknown" ||
                                                signature.calling_convention.name == "default";
    return signature.parameters.empty() && signature.return_storage.empty() &&
           unspecified_calling_convention && signature.calling_convention.compiler_spec_id.empty() &&
           !signature.this_call && !signature.variadic && signature.source != "user" && signature.source != "pdb";
}

/// Identifies wrapper signatures that do not describe an ABI and may inherit one from an exact tail target.
/// @param signature Current wrapper signature, if available.
/// @return True when the signature is absent or is the non-authoritative empty/default form.
[[nodiscard]] bool is_provisional_tail_wrapper_signature(
    const std::optional<core::FunctionSignature>& signature) noexcept {
    return !signature || is_provisional_empty_signature(*signature);
}

/// Allows an exact direct-tail target ABI to replace only a missing or provisional empty thunk signature.
/// @param wrapper_signature Current signature stored on the forwarding wrapper.
/// @param target_signature Signature at the exact function entry reached by the wrapper's JMP.
/// @return True when the target carries ABI facts and the wrapper has no authoritative parameters or return storage.
[[nodiscard]] bool direct_tail_target_signature_overrides_wrapper(
    const std::optional<core::FunctionSignature>& wrapper_signature,
    const std::optional<core::FunctionSignature>& target_signature) noexcept {
    if (!target_signature || is_provisional_empty_signature(*target_signature))
        return false;
    return is_provisional_tail_wrapper_signature(wrapper_signature);
}

/// Resolves the exact ABI owner of a direct tail thunk from one bounded prototype page.
/// @param wrapper Prototype facts for the function whose JMP forwards its call ABI.
/// @param candidates Bounded prototype page containing possible direct targets.
/// @param address_space Lookup space of this prototype page, either native code or migrated external entries.
/// @return The exact target prototype only when its ABI can replace the wrapper's weak signature.
[[nodiscard]] std::optional<core::contracts::FunctionPrototypeMetadata> direct_tail_target_prototype(
    const core::contracts::FunctionPrototypeMetadata& wrapper,
    std::span<const core::contracts::FunctionPrototypeMetadata> candidates,
    const core::AddressSpaceId& address_space) {
    if (!wrapper.thunk_target || wrapper.thunk_target->entry.space != address_space ||
        wrapper.thunk_target->entry == wrapper.entry)
        return std::nullopt;
    const bool is_external = address_space.name() == "ghidra-external";
    const auto target = std::ranges::find_if(candidates, [&](const auto& candidate) {
        return candidate.entry == wrapper.thunk_target->entry &&
               (!is_external || (candidate.external && candidate.identity == wrapper.thunk_target->entity));
    });
    if (target == candidates.end() || !direct_tail_target_signature_overrides_wrapper(wrapper.signature, target->signature))
        return std::nullopt;
    return *target;
}

/// Allows a known imported ABI to replace only a provisional empty signature on its exact tail wrapper.
/// @param is_imported_tail_target Whether the queried address is an exact IAT slot reached by this root's tail jump.
/// @param signature Current wrapper signature, if the project has one.
/// @return True when the import's known ABI is stronger than this wrapper's empty inferred signature.
[[nodiscard]] bool imported_api_signature_overrides_tail_wrapper(
    bool is_imported_tail_target, const std::optional<core::FunctionSignature>& signature) noexcept {
    return is_imported_tail_target && signature && is_provisional_empty_signature(*signature);
}

/// Builds the root ABI for an exact one-instruction IAT tail thunk when the import has a verified API signature.
/// @param root Function whose body is already proven to be the exact import thunk by its import provider.
/// @param targets Verified indirect tail edges captured from that root's single-instruction body.
/// @return The imported API ABI marked as return-preserving, unless an authoritative root ABI exists.
[[nodiscard]] std::optional<recode::decompiler::PrototypeDescription> imported_tail_wrapper_prototype(
    const core::FunctionSnapshot& root, std::span<const ImportedTailCallTarget> targets) {
    if (!is_provisional_tail_wrapper_signature(root.signature) || targets.size() != 1U)
        return std::nullopt;
    const auto& imported = targets.front().imported_symbol;
    if (imported.kind != core::SymbolKind::external || imported.source != core::SymbolSource::import ||
        !imported.address || imported.name.empty())
        return std::nullopt;
    auto prototype = imported_windows_api_prototype(imported.name, imported.namespace_name);
    if (!prototype)
        return std::nullopt;
    prototype->direct_tail_thunk = true;
    return prototype;
}

/// Exposes only explicit generated-source local type edits to native stack/register type recovery.
/// Recovered HighSymbols already belong to native analysis; replaying every recovered local as provider metadata can
/// create overlapping forced ranges and changes untouched functions' declarations.
class QueryVariableProvider final : public recode::decompiler::VariableProvider {
public:
    /// Copies representable single-storage overrides from the immutable function snapshot.
    /// @param function Revision-bound function snapshot, including any caller-supplied local type overrides.
    explicit QueryVariableProvider(const core::FunctionSnapshot& function) : entry_(function.key.entry.offset) {
        variables_.reserve(function.variables.size());
        for (const core::VariableDescription& variable : function.variables) {
            // Native recovered symbols can overlap as lifetimes split/merge; only source-selected overlays need a new
            // provider HighSymbol, while replaying ordinary recovered records duplicates native scope state.
            if (variable.source != "generated-source-local-type")
                continue;
            if (variable.storage.pieces.size() != 1U)
                continue;
            const auto& storage = variable.storage.pieces.front();
            variables_.push_back(recode::decompiler::VariableDescription{
                variable.name, variable.type.value(),
                recode::decompiler::Storage{storage.space.name(), storage.offset, storage.size},
                    stable_identity(variable.id.value()), variable.isolated, variable.first_use_address});
        }
    }

    /// Returns the mapped variable records only for the function snapshot that owns them.
    /// @param address Function entry address queried by native scope initialization.
    /// @return Copied source/local descriptors for the matching entry, otherwise an empty list.
    [[nodiscard]] std::vector<recode::decompiler::VariableDescription>
    variables_at(std::uint64_t address) const override {
        return address == entry_ ? variables_ : std::vector<recode::decompiler::VariableDescription>{};
    }

private:
    /// Entry offset that scopes this provider to the root function request.
    std::uint64_t entry_{};
    /// Native-compatible variable descriptors copied from the immutable request.
    std::vector<recode::decompiler::VariableDescription> variables_;

    /// Maps a stable project variable ID to a deterministic nonzero native identity.
    /// @param identity Stable textual project identity supplied with the variable snapshot.
    /// @return FNV-1a identity suitable for native provider metadata.
    [[nodiscard]] static std::uint64_t stable_identity(std::string_view identity) noexcept {
        std::uint64_t value = 14695981039346656037ULL;
        for (const unsigned char byte : identity) {
            value ^= byte;
            value *= 1099511628211ULL;
        }
        return value == 0U ? 1U : value;
    }
};

/// Converts a verified migrated IAT symbol's opaque key to the external function index address.
[[nodiscard]] std::optional<core::Address> migrated_import_prototype_entry(const core::Symbol* symbol) {
    constexpr std::string_view prefix{"ghidra-key:0x"};
    if (symbol == nullptr || symbol->kind != core::SymbolKind::external ||
        symbol->source != core::SymbolSource::import || !symbol->external_identity.starts_with(prefix))
        return std::nullopt;
    const auto digits = std::string_view{symbol->external_identity}.substr(prefix.size());
    std::uint64_t offset{};
    const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), offset, 16);
    if (error != std::errc{} || end != digits.data() + digits.size())
        return std::nullopt;
    return core::Address{core::AddressSpaceId{"ghidra-external"}, offset};
}

/// Exposes projected function signatures as address-keyed native prototypes.
class QueryPrototypeProvider final : public recode::decompiler::PrototypeProvider {
public:
    /// Captures the immutable project query and exact root snapshot for one decompilation task.
    /// @param query Project view used to resolve prototypes for other functions.
    /// @param address_space Code address space interpreted by native decompiler providers.
    /// @param root Function snapshot whose own prototype must not be borrowed from another same-entry body.
    /// @param imported_tail_calls Verified import slots whose ABI is inherited from this one-instruction wrapper.
    /// @param architecture Register inventory and pointer width used to recover omitted Windows x64 float slots.
    /// @param types Canonical type facts used to distinguish floating parameters from integer parameters.
    /// @param guard_dispatch_fixup_enabled Whether this request registered the Windows x64 CFG call-fixup.
    /// @param alloca_probe_fixup_enabled Whether this request registered the Windows x64 stack-probe call-fixup.
    /// @param security_cookie_fixup_enabled Whether this request registered the Windows x64 stack-cookie fix-up.
    QueryPrototypeProvider(std::shared_ptr<const core::contracts::IProjectQuery> query,
                           core::AddressSpaceId address_space, core::FunctionSnapshot root,
                           std::shared_ptr<const QueryImportedTailCallProvider> imported_tail_calls = {},
                           recode::decompiler::ArchitectureDescription architecture =
                               recode::decompiler::make_x86_64_architecture(),
                           std::shared_ptr<const ProjectTypeSnapshot> types = {},
                           bool guard_dispatch_fixup_enabled = false,
                           std::shared_ptr<ContractPcodeProvider> pcode = {},
                           std::shared_ptr<QueryInstructionSnapshotCache> instruction_cache = {},
                           std::function<std::optional<core::FunctionSignature>(
                               const core::FunctionSnapshot&, std::shared_ptr<const core::contracts::IProjectQuery>,
                               std::uint64_t)>
                               recover_existing_signature = {},
                           bool alloca_probe_fixup_enabled = false,
                           bool security_cookie_fixup_enabled = false,
                           std::uint64_t artifact_source_run_id_exclusive_ceiling = 0U)
        : query_(std::move(query)), address_space_(std::move(address_space)), root_(std::move(root)),
          imported_tail_calls_(std::move(imported_tail_calls)), architecture_(std::move(architecture)),
          types_(std::move(types)), guard_dispatch_fixup_enabled_(guard_dispatch_fixup_enabled),
          alloca_probe_fixup_enabled_(alloca_probe_fixup_enabled),
          security_cookie_fixup_enabled_(security_cookie_fixup_enabled),
          artifact_source_run_id_exclusive_ceiling_(artifact_source_run_id_exclusive_ceiling),
          pcode_(std::move(pcode)),
          recover_existing_signature_(std::move(recover_existing_signature)),
          instruction_cache_(instruction_cache ? std::move(instruction_cache)
                                               : std::make_shared<QueryInstructionSnapshotCache>(query_)) {
        forwarded_root_signature_ = single_direct_tail_target_signature();
        if (imported_tail_calls_) {
            const auto& imported_targets = imported_tail_calls_->targets();
            // Prefer the archived ABI over generic builtins, but never replace an authoritative wrapper signature.
            if (query_ && imported_targets.size() == 1U && is_provisional_tail_wrapper_signature(root_.signature)) {
                if (const auto entry = migrated_import_prototype_entry(&imported_targets.front().imported_symbol)) {
                    auto target = query_->function_at(*entry);
                    if (target && target->external && target->key.entry == *entry &&
                        direct_tail_target_signature_overrides_wrapper(root_.signature, target->signature))
                        forwarded_imported_tail_signature_ = std::move(target);
                }
            }
            if (!forwarded_imported_tail_signature_)
                forwarded_imported_tail_prototype_ = imported_tail_wrapper_prototype(root_, imported_targets);
        }
    }

    /// Hydrates only the next bounded call-target page and retains compact ABI facts for prototype installation.
    /// @param addresses Entry offsets collected from the already-decoded native function set.
    void prefetch(std::span<const std::uint64_t> addresses) const override {
        telemetry::Span span{"decompiler.prototype.prefetch", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "decompiler"};
        span.attribute("recode.decompiler.prototype.prefetch.requested_count",
                       static_cast<std::int64_t>(addresses.size()));
        {
            const std::scoped_lock lock{prototype_metadata_batch_mutex_};
            prototype_metadata_batch_cache_.clear();
            forwarded_thunk_prototype_batch_cache_.clear();
        }
        if (addresses.empty() || !query_) {
            span.result(addresses.empty() ? "empty_batch" : "project_query_unavailable");
            return;
        }
        if (addresses.size() > core::contracts::maximum_function_prototype_lookup_batch_size) {
            span.result("batch_limit_exceeded");
            return;
        }

        std::vector<core::Address> entries;
        std::vector<core::Address> imported_entries;
        std::map<std::uint64_t, core::Address> native_slot_entries;
        entries.reserve(addresses.size());
        for (const std::uint64_t address : addresses) {
            if ((root_.key.entry.space == address_space_ && root_.key.entry.offset == address) ||
                (forwarded_root_signature_ && forwarded_root_signature_->key.entry.space == address_space_ &&
                 forwarded_root_signature_->key.entry.offset == address) ||
                (imported_tail_calls_ && imported_tail_calls_->target_at(address)))
                continue;
            const auto* import = imported_tail_calls_ ? imported_tail_calls_->prototype_symbol_at(address) : nullptr;
            const auto imported_entry = migrated_import_prototype_entry(import);
            if (imported_entry) {
                native_slot_entries.try_emplace(address, *imported_entry);
                if (std::ranges::find(imported_entries, *imported_entry) == imported_entries.end())
                    imported_entries.push_back(*imported_entry);
                continue;
            }
            const core::Address entry{address_space_, address};
            if (std::ranges::find(entries, entry) == entries.end())
                entries.push_back(entry);
        }
        // Keep the bounded root-only batch path alive: the root signature is already resident in root_ and may be
        // the only type-bearing prototype in a one-function request.
        std::vector<core::contracts::FunctionPrototypeMetadata> metadata;
        if (!entries.empty()) {
            auto loaded_metadata = query_->function_prototypes_at(entries);
            if (!loaded_metadata) {
                // The existing per-address path remains the compatibility fallback for unsupported batch query providers.
                span.attribute("recode.decompiler.prototype.prefetch.error_code",
                               static_cast<std::int64_t>(loaded_metadata.error().code));
                span.fail(loaded_metadata.error(), "batch_lookup");
                return;
            }
            metadata = std::move(*loaded_metadata);
        }
        // Indexed prototype lookup requires one address space per call. Keep native entries and migrated
        // external keys in separate batches, with at most 64 distinct bodies and imports in total.
        std::vector<core::contracts::FunctionPrototypeMetadata> projected_imports;
        if (!imported_entries.empty()) {
            if (auto loaded_imports = query_->function_prototypes_at(imported_entries)) {
                projected_imports = std::move(*loaded_imports);
            } else {
                span.attribute("recode.decompiler.prototype.prefetch.projected_import_lookup_error_code",
                               static_cast<std::int64_t>(loaded_imports.error().code));
            }
        }

        // A projected thunk can have only `void(void)` while its recorded target has a usable ABI. Keep the
        // native and migrated external address spaces in separate indexed batches so callers inherit that ABI too.
        std::map<std::uint64_t, core::contracts::FunctionPrototypeMetadata> forwarded_thunk_prototypes;
        std::map<std::uint64_t, core::Address> target_by_wrapper;
        std::vector<core::Address> thunk_targets;
        std::vector<core::Address> external_thunk_targets;
        thunk_targets.reserve(metadata.size());
        for (const auto& function : metadata) {
            if (!is_provisional_tail_wrapper_signature(function.signature) ||
                !function.thunk_target || function.thunk_target->entry == function.entry)
                continue;
            const core::Address target = function.thunk_target->entry;
            const bool external = target.space.name() == "ghidra-external";
            if (!external && target.space != address_space_)
                continue;
            target_by_wrapper.insert_or_assign(function.entry.offset, target);
            auto& entries_for_space = external ? external_thunk_targets : thunk_targets;
            if (std::ranges::find(entries_for_space, target) == entries_for_space.end())
                entries_for_space.push_back(target);
        }
        for (const auto* thunk_entries : {&thunk_targets, &external_thunk_targets}) {
            if (thunk_entries->empty())
                continue;
            const auto& target_space = thunk_entries->front().space;
            const auto targets = query_->function_prototypes_at(*thunk_entries);
            if (targets) {
                for (const auto& function : metadata) {
                    const auto target_address = target_by_wrapper.find(function.entry.offset);
                    if (target_address == target_by_wrapper.end() || target_address->second.space != target_space)
                        continue;
                    if (auto target = direct_tail_target_prototype(function, *targets, target_space))
                        forwarded_thunk_prototypes.emplace(function.entry.offset, std::move(*target));
                }
            } else {
                // Forwarding is optional metadata enrichment; a failed second batch must not fail a valid decompile.
                span.attribute("recode.decompiler.prototype.prefetch.forwarded_thunk_lookup_error_code",
                               static_cast<std::int64_t>(targets.error().code));
                span.attribute("recode.decompiler.prototype.prefetch.forwarded_thunk_lookup_failed", true);
            }
        }
        if (!target_by_wrapper.empty())
            span.attribute("recode.decompiler.prototype.prefetch.forwarded_thunk_signature_count",
                           static_cast<std::int64_t>(forwarded_thunk_prototypes.size()));

        std::vector<std::string> signature_type_ids;
        const auto collect_signature_types = [&](const core::FunctionSignature& signature) {
            if (!signature.return_type.value().empty())
                signature_type_ids.push_back(signature.return_type.value());
            for (const core::FunctionParameter& parameter : signature.parameters)
                if (!parameter.type.value().empty())
                    signature_type_ids.push_back(parameter.type.value());
        };
        if (root_.signature)
            collect_signature_types(*root_.signature);
        bool receiver_type_resolved{};
        std::string receiver_type_name;
        if (root_.signature && needs_synthetic_receiver(*root_.signature) && types_) {
            receiver_type_name = receiver_object_type_name(root_);
            if (!receiver_type_name.empty()) {
                if (const auto receiver_type = types_->type_by_name(receiver_type_name, query_.get())) {
                    if (std::ranges::find(signature_type_ids, receiver_type->id) == signature_type_ids.end())
                        signature_type_ids.push_back(receiver_type->id);
                    receiver_type_resolved = true;
                }
            }
        }
        if (forwarded_root_signature_ && forwarded_root_signature_->signature)
            collect_signature_types(*forwarded_root_signature_->signature);
        for (const auto& function : metadata)
            if (function.signature)
                collect_signature_types(*function.signature);
        for (const auto& function : projected_imports)
            if (function.external && function.signature)
                collect_signature_types(*function.signature);
        for (const auto& [unused, function] : forwarded_thunk_prototypes) {
            static_cast<void>(unused);
            if (function.signature)
                collect_signature_types(*function.signature);
        }
        if (forwarded_imported_tail_prototype_) {
            if (!forwarded_imported_tail_prototype_->return_type.empty())
                signature_type_ids.push_back(forwarded_imported_tail_prototype_->return_type);
            for (const auto& parameter : forwarded_imported_tail_prototype_->parameters)
                if (!parameter.type_name.empty())
                    signature_type_ids.push_back(parameter.type_name);
        }
        if (forwarded_imported_tail_signature_)
            collect_signature_types(*forwarded_imported_tail_signature_->signature);
        if (types_) {
            const auto type_prefetch = types_->prefetch_type_dependencies(signature_type_ids, query_.get());
            span.attribute("recode.decompiler.prototype.prefetch.type_dependency_root_count",
                           static_cast<std::int64_t>(type_prefetch.requested_count));
            span.attribute("recode.decompiler.prototype.prefetch.type_dependency_loaded_count",
                           static_cast<std::int64_t>(type_prefetch.loaded_count));
            span.attribute("recode.decompiler.prototype.prefetch.type_dependency_batch_count",
                           static_cast<std::int64_t>(type_prefetch.batch_count));
            span.attribute("recode.decompiler.prototype.prefetch.type_dependency_limit_reached",
                           type_prefetch.limit_reached);
            span.attribute("recode.decompiler.prototype.prefetch.type_dependency_batch_failed",
                           type_prefetch.failed);
            span.attribute("recode.decompiler.prototype.prefetch.receiver_type_resolved", receiver_type_resolved);
            if (receiver_type_resolved)
                span.attribute("recode.decompiler.prototype.prefetch.receiver_type_name",
                               receiver_type_name.substr(0, 256));
        }

        std::map<std::uint64_t, std::optional<core::contracts::FunctionPrototypeMetadata>> loaded;
        for (const core::Address& entry : entries)
            loaded.emplace(entry.offset, std::nullopt);
        for (const auto& function : metadata)
            loaded.insert_or_assign(function.entry.offset, function);
        std::size_t projected_import_count{};
        for (const auto& [slot, entry] : native_slot_entries) {
            const auto function = std::ranges::find(projected_imports, entry,
                                                    &core::contracts::FunctionPrototypeMetadata::entry);
            if (function != projected_imports.end() && function->external && function->signature) {
                loaded.insert_or_assign(slot, *function);
                ++projected_import_count;
            } else {
                loaded.emplace(slot, std::nullopt);
            }
        }
        span.attribute("recode.decompiler.prototype.prefetch.projected_import_count",
                       static_cast<std::int64_t>(projected_import_count));
        {
            const std::scoped_lock lock{prototype_metadata_batch_mutex_};
            prototype_metadata_batch_cache_ = std::move(loaded);
            forwarded_thunk_prototype_batch_cache_ = std::move(forwarded_thunk_prototypes);
        }
        span.attribute("recode.decompiler.prototype.prefetch.forwarded_thunk_target_count",
                       static_cast<std::int64_t>(thunk_targets.size()));
        span.attribute("recode.decompiler.prototype.prefetch.returned_count",
                       static_cast<std::int64_t>(metadata.size()));
        span.result(entries.empty() && imported_entries.empty() ? "root_and_import_targets_only" : "loaded_batch");
    }

    /// Returns the current projected signature for a function entry or a verified imported tail-call target.
    /// @param address Function entry or verified IAT slot queried by the native prototype loader.
    /// @return The revision-bound function ABI, or no prototype when this request has no matching signature.
    [[nodiscard]] std::optional<recode::decompiler::PrototypeDescription>
    prototype_at(std::uint64_t address) const override {
        const bool is_root = root_.key.entry.space == address_space_ && root_.key.entry.offset == address;
        const bool is_forwarded_direct_tail_target =
            forwarded_root_signature_ && forwarded_root_signature_->key.entry.space == address_space_ &&
            forwarded_root_signature_->key.entry.offset == address;
        const bool is_imported_tail_target = imported_tail_calls_ && imported_tail_calls_->target_at(address);
        const bool has_forwarded_import = (is_root || is_imported_tail_target) &&
                                          forwarded_imported_tail_signature_.has_value();
        const bool is_non_returning_import = imported_tail_calls_ && imported_tail_calls_->is_non_returning_import(address);
        const core::Symbol* imported_symbol = imported_tail_calls_
                                                   ? imported_tail_calls_->prototype_symbol_at(address)
                                                   : nullptr;
        const auto imported_entry = migrated_import_prototype_entry(imported_symbol);
        if (is_root && forwarded_imported_tail_prototype_) {
            record_prototype_query(address, *forwarded_imported_tail_prototype_);
            return *forwarded_imported_tail_prototype_;
        }
        // The explicit root snapshot is already revision-bound and remains usable even for standalone callers
        // without a project-wide query service. An import reached only by this root's unconditional tail jump has
        // the wrapper's declared ABI, so reusing that exact signature preserves arguments and return behavior.
        std::optional<core::FunctionSnapshot> found;
        if (has_forwarded_import) {
            found = forwarded_imported_tail_signature_;
        } else if (is_root || is_imported_tail_target) {
            found = root_;
        } else if (is_forwarded_direct_tail_target) {
            found = forwarded_root_signature_;
        } else if (query_) {
            std::optional<core::contracts::FunctionPrototypeMetadata> cached_metadata;
            bool cache_hit{};
            {
                const std::scoped_lock lock{prototype_metadata_batch_mutex_};
                const auto cached = prototype_metadata_batch_cache_.find(address);
                if (cached != prototype_metadata_batch_cache_.end()) {
                    cache_hit = true;
                    cached_metadata = cached->second;
                }
            }
            if (cache_hit && cached_metadata) {
                core::FunctionSnapshot snapshot;
                snapshot.key = core::FunctionKey{cached_metadata->identity, cached_metadata->entry};
                snapshot.name = cached_metadata->name;
                snapshot.namespace_name = cached_metadata->namespace_name;
                snapshot.thunk_target = cached_metadata->thunk_target;
                snapshot.external = cached_metadata->external;
                snapshot.no_return = cached_metadata->no_return;
                snapshot.signature = cached_metadata->signature;
                if (snapshot.signature)
                    snapshot.signature_state = core::FactState::present;
                found = std::move(snapshot);
            } else if (!cache_hit) {
                found = query_->function_at(imported_entry.value_or(core::Address{address_space_, address}));
                if (imported_entry && found && (!found->external || found->key.entry != *imported_entry))
                    found.reset();
            }
        }
        if (is_root && forwarded_root_signature_ && !forwarded_root_result_only_)
            found = forwarded_root_signature_;
        bool has_forwarded_external_callee{};
        if (found && !is_root && !is_imported_tail_target && query_ &&
            is_provisional_tail_wrapper_signature(found->signature)) {
            std::optional<core::contracts::FunctionPrototypeMetadata> forwarded;
            {
                const std::scoped_lock lock{prototype_metadata_batch_mutex_};
                const auto cached = forwarded_thunk_prototype_batch_cache_.find(address);
                if (cached != forwarded_thunk_prototype_batch_cache_.end())
                    forwarded = cached->second;
            }
            if (!forwarded && found->thunk_target &&
                (found->thunk_target->entry.space == address_space_ ||
                 found->thunk_target->entry.space.name() == "ghidra-external")) {
                // Compatibility path for direct provider callers that did not invoke prefetch(). Normal native
                // decompilation resolves all known thunk edges in the bounded batch above.
                if (const auto target = query_->function_at(found->thunk_target->entry); target &&
                    target->key == *found->thunk_target && target->signature &&
                    (target->key.entry.space == address_space_ || target->external) &&
                    direct_tail_target_signature_overrides_wrapper(found->signature, target->signature)) {
                    found->signature = target->signature;
                    found->signature_state = core::FactState::present;
                    found->no_return = found->no_return || target->no_return;
                    has_forwarded_external_callee = target->external;
                }
            } else if (forwarded && found->thunk_target && forwarded->entry == found->thunk_target->entry &&
                       direct_tail_target_signature_overrides_wrapper(found->signature, forwarded->signature)) {
                found->signature = forwarded->signature;
                found->signature_state = core::FactState::present;
                found->no_return = found->no_return || forwarded->no_return;
                has_forwarded_external_callee = forwarded->external;
            }
        }
        // A missing projected signature can still exist in this function's already-published source artifact.
        // Recover only exact, indexed durable artifacts; never enqueue source reconstruction from a call-site query.
        bool has_callee_artifact_signature{};
        if (found && !found->external && !is_root && !is_imported_tail_target &&
            (!found->signature || is_provisional_empty_signature(*found->signature) ||
             weak_void_return(*found->signature))) {
            if (auto recovered = recover_existing_callee_signature(*found)) {
                // A generated `void` header is only a prior decompiler guess when the project has no canonical
                // signature. Preserve its recovered parameters, but keep the platform return register available to
                // this call site; callers can consume EAX/RAX even when no authoritative return datatype was saved.
                if (weak_void_return(*recovered)) {
                    recovered->return_type = core::DataTypeId{inferred_unknown_return_type()};
                    recovered->return_storage.clear();
                }
                if (found->signature && !is_provisional_empty_signature(*found->signature)) {
                    // A partial signature can have valid input storage even when its return is missing.
                    // Recover the output independently instead of discarding the declared input ABI.
                    if (!is_void_return_type(recovered->return_type.value())) {
                        found->signature->return_type = recovered->return_type;
                        found->signature->return_storage = recovered->return_storage;
                    }
                } else {
                    found->signature = std::move(recovered);
                    has_callee_artifact_signature = true;
                }
            }
        }
        // Function symbols can outlive or exist independently from FunctionSnapshot rows. Install the fixup onto
        // the native external placeholder in that case, while keeping its inferred forwarded arguments variadic.
        const bool is_guard_dispatch_target =
            guard_dispatch_fixup_enabled_ &&
            ((found && is_guard_dispatch_function_name(found->name, found->namespace_name)) ||
             (imported_tail_calls_ && imported_tail_calls_->is_guard_dispatch_target(address)));
        const std::string_view target_name = found ? std::string_view{found->name}
                                                   : imported_symbol ? std::string_view{imported_symbol->name}
                                                                     : std::string_view{};
        const bool is_alloca_probe_target =
            alloca_probe_fixup_enabled_ && is_windows_x64_alloca_probe_name(target_name);
        const bool is_security_cookie_target =
            security_cookie_fixup_enabled_ && is_windows_x64_security_check_cookie_name(target_name);
        const auto imported_api = imported_symbol
                                      ? imported_windows_api_prototype(imported_symbol->name,
                                                                       imported_symbol->namespace_name)
                                      : std::nullopt;
        if (imported_api && (imported_api_signature_overrides_tail_wrapper(
                                is_imported_tail_target, found ? found->signature : std::nullopt) ||
                            (imported_entry && found && found->external && found->signature &&
                             is_provisional_empty_signature(*found->signature)))) {
            // A one-instruction import thunk may carry only the previous generated empty/default signature. The
            // exact imported API ABI is stronger evidence for this target and lets native input inference recover
            // the forwarded wrapper parameter. Explicit user/PDB and non-empty wrapper signatures remain intact.
            record_prototype_query(address, *imported_api);
            return imported_api;
        }
        if (!found && !is_non_returning_import && !is_guard_dispatch_target && !is_alloca_probe_target &&
            !is_security_cookie_target && !imported_api) {
            record_prototype_query(address, std::nullopt);
            return std::nullopt;
        }
        if (!found) {
            const auto fixup_only = make_guard_dispatch_fixup_only_prototype(guard_dispatch_fixup_enabled_,
                                                                            is_guard_dispatch_target);
            if (fixup_only) {
                record_prototype_query(address, *fixup_only);
                return fixup_only;
            }
            const auto alloca_probe_fixup_only = make_windows_x64_alloca_probe_fixup_only_prototype(
                alloca_probe_fixup_enabled_, is_alloca_probe_target);
            if (alloca_probe_fixup_only) {
                record_prototype_query(address, *alloca_probe_fixup_only);
                return alloca_probe_fixup_only;
            }
            const auto security_cookie_fixup_only = make_windows_x64_security_check_cookie_fixup_only_prototype(
                security_cookie_fixup_enabled_, is_security_cookie_target);
            if (security_cookie_fixup_only) {
                record_prototype_query(address, *security_cookie_fixup_only);
                return security_cookie_fixup_only;
            }
        }
        recode::decompiler::PrototypeDescription result;
        result.direct_tail_thunk = is_root && (forwarded_root_signature_.has_value() || has_forwarded_import);
        result.no_return = is_non_returning_import || (found && found->no_return);
        // The snapshot name may be a default label; the exact function symbol preserves the compiler-spec identity.
        if (is_guard_dispatch_target)
            result.call_fixup = "guard_dispatch_icall";
        if (is_alloca_probe_target)
            result.call_fixup = "alloca_probe";
        if (is_security_cookie_target)
            result.call_fixup = "security_check_cookie";
        if ((!found || !found->signature) && imported_api) {
            // Unknown IAT calls otherwise have no fixed parameter list, which makes native output drop operands
            // even when the executable's Windows API contract is unambiguous.
            record_prototype_query(address, *imported_api);
            return imported_api;
        }
        // A non-returning analyzer fact remains useful without a full signature.
        if (!found || !found->signature) {
            if (is_guard_dispatch_target) {
                // Keep call-site register inputs available to the injected indirect transfer instead of constraining
                // a compiler thunk with a missing or signature-free project snapshot.
                result.variadic = true;
                record_prototype_query(address, result);
                return result;
            }
            if (is_alloca_probe_target) {
                result.return_type = "type.void";
                record_prototype_query(address, result);
                return result;
            }
            if (is_security_cookie_target) {
                result.return_type = "type.void";
                record_prototype_query(address, result);
                return result;
            }
            if (is_root) {
                // A missing canonical root signature does not describe its inputs, even when analysis already knows
                // the function never returns. Keep inputs unlocked so native analysis can recover the ABI from
                // register and stack use; the no-return fact independently constrains control flow.
                if (forwarded_root_result_only_) {
                    const auto& tail_signature = *forwarded_root_signature_->signature;
                    result.return_type = tail_signature.return_type.value();
                    for (const auto& location : tail_signature.return_storage)
                        result.return_storage_pieces.push_back({location.space.name(), location.offset, location.size});
                    if (result.return_storage_pieces.size() == 1U) {
                        result.return_storage = std::move(result.return_storage_pieces.front());
                        result.return_storage_pieces.clear();
                    }
                } else {
                    result.return_type = inferred_unknown_return_type();
                }
                result.infer_inputs = true;
                record_prototype_query(address, result);
                return result;
            }
            if (!result.no_return) {
                record_prototype_query(address, std::nullopt);
                return std::nullopt;
            }
            // No-return-only import facts do not describe a fixed ABI. Mark their prototype variadic with no fixed
            // parameters so native call analysis retains observed register arguments instead of dropping them.
            result.variadic = is_non_returning_import;
            if (is_non_returning_import && imported_tail_calls_) {
                const auto* imported_symbol = imported_tail_calls_->non_returning_symbol_at(address);
                if (imported_symbol && imported_symbol->name == "ExitProcess") {
                    // ExitProcess has one Windows UINT argument. A precise 32-bit RCX slot matches the Win32 API
                    // contract and avoids widening the observed exit code through an unknown variadic signature.
                    const auto rcx = std::ranges::find(architecture_.registers, "RCX",
                                                       &recode::decompiler::RegisterDescription::name);
                    if (rcx != architecture_.registers.end() && rcx->location.size >= 4U) {
                        result.variadic = false;
                        result.parameters.push_back(recode::decompiler::PrototypeParameterDescription{
                            "uExitCode", "uint4",
                            recode::decompiler::Storage{rcx->location.space, rcx->location.offset, 4U}});
                    }
                }
            }
            record_prototype_query(address, result);
            return result;
        }
        const auto& signature = *found->signature;
        const bool imported_empty_prototype = is_provisional_empty_signature(signature);
        result.calling_convention =
            signature.calling_convention.name.empty() || signature.calling_convention.name == "unknown"
                ? "default"
                : signature.calling_convention.name;
        // Imported empty/default signatures often mean that no parameter prototype was recovered. A non-empty GZF
        // signature can also be partial: an unknown calling convention does not prove that every used ABI register
        // was represented by a formal parameter. Source-recovered signatures with undefined scalar parameters also
        // lack enough type information to select the integer versus XMM register class. Leave those inputs unlocked
        // so native analysis can recover additional registers from the body and call sites.
        const bool generated_signature_has_unclassified_parameters =
            signature.source == "generated_source" &&
            std::ranges::any_of(signature.parameters, [](const core::FunctionParameter& parameter) {
                const auto type_id = parameter.type.value();
                return type_id == "type.undefined1" || type_id == "type.undefined2" || type_id == "type.undefined4" ||
                       type_id == "type.undefined8";
            });
        const bool imported_thunk_has_fixed_parameters = found->thunk_target && !signature.parameters.empty() &&
                                                         signature.source != "generated_source";
        const bool non_authoritative_unknown_abi =
            signature.source != "user" && signature.source != "pdb" &&
            (signature.calling_convention.name.empty() || signature.calling_convention.name == "unknown" ||
             signature.calling_convention.name == "default") && signature.calling_convention.compiler_spec_id.empty();
        // An exact durable native prototype with concrete parameters can retain its inputs at its callers.
        // The architecture's default convention supplies the model when recovery did not name one.
        // A durable generated artifact records its complete formal list, including an intentionally empty list.
        // Re-inferring caller registers for that exact zero-parameter target invents arguments that the callee does
        // not consume and can recursively contaminate the caller's own generated signature.
        const bool has_recovered_fixed_callee_inputs =
            has_callee_artifact_signature && !generated_signature_has_unclassified_parameters;
        const bool projected_import_abi = imported_entry && found->external && found->key.entry == *imported_entry;
        result.infer_inputs = (imported_empty_prototype && !has_callee_artifact_signature) ||
                              generated_signature_has_unclassified_parameters ||
                              (non_authoritative_unknown_abi && !imported_thunk_has_fixed_parameters &&
                               !has_recovered_fixed_callee_inputs);
        if (projected_import_abi || has_forwarded_import || has_forwarded_external_callee)
            result.infer_inputs = false;
        if ((is_root && forwarded_root_signature_ && !forwarded_root_result_only_) ||
            is_forwarded_direct_tail_target) {
            // A direct entry JMP must preserve the exact forwarded target ABI on both sides of the tail transfer.
            // Unlocking either prototype lets native recovery erase the call operands when the wrapper's bounded
            // body also contains detached unreachable JMP ranges; those ABI registers still cross the live edge.
            result.infer_inputs = false;
        }
        result.return_type = signature.return_type.value();
        if (is_root && !found->external && !result.no_return &&
            !has_forwarded_import && !has_forwarded_external_callee && !found->thunk_target &&
            !forwarded_root_signature_ && weak_void_return(signature)) {
            // Return inference is independent of input inference. A known calling convention or a
            // fixed parameter list does not establish that the binary has no return value.
            // Native RETURN analysis remains free to recover a genuine void function.
            result.return_type = inferred_unknown_return_type();
        }
        const auto& return_signature = is_root && forwarded_root_result_only_
            ? *forwarded_root_signature_->signature : signature;
        result.return_type = is_root && forwarded_root_result_only_
            ? return_signature.return_type.value() : result.return_type;
        result.return_storage_pieces.reserve(return_signature.return_storage.size());
        for (const auto& location : return_signature.return_storage)
            result.return_storage_pieces.push_back(
                recode::decompiler::Storage{location.space.name(), location.offset, location.size});
        if (result.return_storage_pieces.size() == 1U) {
            result.return_storage = std::move(result.return_storage_pieces.front());
            result.return_storage_pieces.clear();
        }
        result.no_return = result.no_return || signature.no_return;
        result.inline_function = signature.inline_hint;
        result.variadic = signature.variadic;
        if (needs_synthetic_receiver(signature)) {
            // GZF stores a method receiver outside ordinary parameter rows. Reconstruct it before explicit
            // parameters so Windows x64 ABI assignment places it in RCX and shifts arguments to RDX/R8/R9.
            result.parameters.push_back(recode::decompiler::PrototypeParameterDescription{
                .name = "this",
                .type_name = receiver_pointer_type_name(*found),
                .this_pointer = true,
            });
        }
        for (std::size_t parameter_index = 0; parameter_index < found->signature->parameters.size(); ++parameter_index) {
            const auto& parameter = found->signature->parameters[parameter_index];
            recode::decompiler::PrototypeParameterDescription native_parameter;
            native_parameter.name = parameter.name;
            native_parameter.type_name = parameter.type.value();
            native_parameter.indirect_storage = parameter.indirect;
            native_parameter.this_pointer =
                is_receiver_parameter_name(parameter.name) || (signature.this_call && parameter_index == 0U);
            if (native_parameter.this_pointer && is_void_object_pointer(parameter.type.value()) &&
                has_recovered_receiver_class(*found)) {
                // Some imported signatures persist the implicit receiver as an ordinary `void*` parameter instead
                // of omitting it. Keep that ABI row and its ordinal, but use the class pointer already proven by the
                // function namespace so field accesses can use the same recovered type as synthesized receivers.
                native_parameter.type_name = receiver_pointer_type_name(*found);
            }
            native_parameter.storage_pieces.reserve(parameter.storage.size());
            for (const auto& location : parameter.storage)
                native_parameter.storage_pieces.push_back(
                    recode::decompiler::Storage{location.space.name(), location.offset, location.size});
            if (native_parameter.storage_pieces.size() == 1U) {
                native_parameter.storage = std::move(native_parameter.storage_pieces.front());
                native_parameter.storage_pieces.clear();
            }
            if (!native_parameter.storage && native_parameter.storage_pieces.empty() &&
                !native_parameter.indirect_storage &&
                found->signature->calling_convention.compiler_spec_id == "windows") {
                if (const auto inferred = windows_float_parameter_storage(parameter.type, parameter_index)) {
                    native_parameter.storage = *inferred;
                    inferred_float_parameter_storage_.emplace(address, parameter_index);
                }
            }
            result.parameters.push_back(std::move(native_parameter));
        }
        record_prototype_query(address, result);
        return result;
    }

    /// Copies the unique ordered prototype-query outcomes observed during the native export.
    /// @return Address-ordered immutable observations, or a diagnostic if one address returned conflicting results.
    [[nodiscard]] core::Result<std::vector<core::DecompilationPrototypeQuery>> captured_prototype_assumptions() const {
        std::lock_guard lock{assumptions_mutex_};
        if (conflicting_assumptions_)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_mismatch,
                                  "The immutable prototype provider returned conflicting results for one address"));
        std::vector<core::DecompilationPrototypeQuery> result;
        result.reserve(prototype_assumptions_.size());
        for (const auto& [address, prototype] : prototype_assumptions_)
            result.push_back(core::DecompilationPrototypeQuery{core::Address{address_space_, address}, prototype});
        return result;
    }

    /// Reports distinct float argument slots recovered from the positional Windows x64 XMM assignment.
    /// @return Number of function and parameter pairs assigned explicit XMM storage for this request.
    [[nodiscard]] std::size_t inferred_float_parameter_storage_count() const noexcept {
        return inferred_float_parameter_storage_.size();
    }

    /// Reports whether this exact single-instruction JMP inherited its target's ABI for the current request.
    [[nodiscard]] bool forwarded_direct_tail_prototype() const noexcept {
        return forwarded_root_signature_.has_value();
    }

    /// Reports whether this exact single-instruction IAT thunk inherited a verified imported API prototype.
    [[nodiscard]] bool forwarded_imported_tail_prototype() const noexcept {
        return forwarded_imported_tail_prototype_.has_value() || forwarded_imported_tail_signature_.has_value();
    }

    /// Identifies the bounded reason a direct-tail target signature was or was not inherited.
    /// @return Stable low-cardinality status for one request's root-function analysis.
    [[nodiscard]] std::string_view direct_tail_prototype_status() const noexcept {
        return direct_tail_prototype_status_;
    }

private:
    /// A void spelling may be a canonical primitive, an archive alias, or a typedef of either.
    [[nodiscard]] bool is_void_return_type(std::string_view spelling) const {
        std::string id{spelling};
        for (std::size_t depth{}; depth < 16U && !id.empty(); ++depth) {
            if (id == "type.void" || id == "void" || id == "void_t")
                return true;
            if (!types_)
                return false;
            const auto type = types_->type_by_id(id, query_.get());
            if (!type)
                return false;
            if (type->kind == core::DataTypeKind::void_type)
                return true;
            if (type->kind != core::DataTypeKind::typedef_type || type->element_type == id)
                return false;
            id = type->element_type;
        }
        return false;
    }

    [[nodiscard]] bool weak_void_return(const core::FunctionSignature& signature) const {
        return signature.source != "user" && signature.source != "pdb" &&
               signature.source != "imported" && !signature.no_return &&
               signature.return_storage.empty() && is_void_return_type(signature.return_type.value());
    }

    /// Returns the width-preserving unknown used when GZF omits an authoritative return datatype.
    [[nodiscard]] std::string inferred_unknown_return_type() const {
        return architecture_.pointer_size >= 8U ? "type.undefined8" : "type.undefined4";
    }

    /// Resolves one missing callee ABI from an existing durable artifact within a fixed per-request work budget.
    /// @param function Exact projected callee whose signature is missing from the canonical function row.
    /// @return The parsed durable prototype, or no value when the artifact is absent, invalid, or beyond the budget.
    [[nodiscard]] std::optional<core::FunctionSignature>
    recover_existing_callee_signature(const core::FunctionSnapshot& function) const {
        if (!recover_existing_signature_)
            return std::nullopt;
        constexpr std::size_t maximum_callee_signature_recoveries_per_request{16U};
        const auto address = function.key.entry.offset;
        std::scoped_lock lock{recovered_callee_signatures_mutex_};
        if (const auto cached = recovered_callee_signatures_.find(address);
            cached != recovered_callee_signatures_.end())
            return cached->second;
        if (recovered_callee_signatures_.size() >= maximum_callee_signature_recoveries_per_request)
            return std::nullopt;

        std::optional<core::FunctionSignature> recovered;
        try {
            // Hold the request-local lock so concurrent native prototype queries cannot repeat the same SQLite read.
            auto lookup = function;
            lookup.signature.reset();
            recovered = recover_existing_signature_(lookup, query_, artifact_source_run_id_exclusive_ceiling_);
        } catch (...) {
            // An optional durable ABI must not turn an otherwise valid native decompilation into a failed task.
        }
        recovered_callee_signatures_.emplace(address, recovered);
        return recovered;
    }

    /// Reuses a callee ABI for an entry JMP, or only its return for a bounded straight-line tail wrapper.
    /// @return Exact target with a known signature, or no value when the reachable code does not prove one tail exit.
    [[nodiscard]] std::optional<core::FunctionSnapshot> single_direct_tail_target_signature() {
        if (!query_) {
            direct_tail_prototype_status_ = "missing_project_query";
            return std::nullopt;
        }
        const auto& body_ranges = root_.body.ranges();
        constexpr std::size_t maximum_tail_wrapper_body_ranges{8U};
        constexpr std::size_t maximum_tail_wrapper_body_bytes{128U};
        if (body_ranges.empty() || body_ranges.size() > maximum_tail_wrapper_body_ranges) {
            direct_tail_prototype_status_ = "body_not_small";
            return std::nullopt;
        }
        const auto entry_range = std::ranges::find(body_ranges, root_.key.entry,
                                                   [](const core::AddressRange& range) -> const core::Address& {
                                                       return range.start;
                                                   });
        if (entry_range == body_ranges.end() || entry_range->end.offset < entry_range->start.offset ||
            entry_range->end.offset - entry_range->start.offset >= maximum_tail_wrapper_body_bytes) {
            direct_tail_prototype_status_ = "body_not_small";
            return std::nullopt;
        }
        std::size_t body_bytes{};
        for (const auto& range : body_ranges) {
            if (range.start.space != root_.key.entry.space || range.end.offset < range.start.offset ||
                (std::addressof(range) != std::addressof(*entry_range) && range.end.offset - range.start.offset >= 15U) ||
                (std::addressof(range) != std::addressof(*entry_range) && range.start <= entry_range->end)) {
                direct_tail_prototype_status_ = "body_not_small";
                return std::nullopt;
            }
            const auto range_bytes = static_cast<std::size_t>(range.end.offset - range.start.offset + 1U);
            if (range_bytes > maximum_tail_wrapper_body_bytes - body_bytes) {
                direct_tail_prototype_status_ = "body_not_small";
                return std::nullopt;
            }
            body_bytes += range_bytes;
        }
        if (root_.signature && root_.signature->source == "user") {
            direct_tail_prototype_status_ = "user_signature_authoritative";
            return std::nullopt;
        }
        const auto instructions = instruction_cache_->instructions_for(root_);
        if (!instructions) {
            direct_tail_prototype_status_ = "instruction_snapshot_unavailable";
            return std::nullopt;
        }
        const FunctionInstructionStartLookup root_instruction_starts{root_.instruction_starts};
        const core::Instruction* tail_instruction{};
        auto next_instruction = entry_range->start.offset;
        for (const auto& instruction : **instructions) {
            if (!root_.instruction_starts.empty() &&
                !root_instruction_starts.contains(instruction.key.address.offset))
                continue;
            if (!entry_range->contains(instruction.key.address))
                continue;
            if (tail_instruction || instruction.key.address.offset != next_instruction || instruction.length == 0U ||
                instruction.length - 1U > entry_range->end.offset - next_instruction) {
                direct_tail_prototype_status_ = "instruction_does_not_cover_body";
                return std::nullopt;
            }
            if (instruction.length - 1U == entry_range->end.offset - next_instruction) {
                tail_instruction = std::addressof(instruction);
            } else {
                // Every prefix instruction must fall through to the next listed byte; a second reachable exit
                // would make the target's return an unsafe description of this wrapper.
                if (instruction.flow.kind != core::FlowKind::none || !instruction.flow.has_fallthrough ||
                    instruction.flow.terminal || is_unconditional_jump_mnemonic(instruction.mnemonic)) {
                    direct_tail_prototype_status_ = "nonlinear_tail_wrapper";
                    return std::nullopt;
                }
                next_instruction += instruction.length;
            }
        }
        if (tail_instruction == nullptr) {
            direct_tail_prototype_status_ = "instruction_does_not_cover_body";
            return std::nullopt;
        }
        const bool has_prefix = tail_instruction->key.address != root_.key.entry;
        if (has_prefix && ((root_.signature && !weak_void_return(*root_.signature)) ||
                           root_.no_return || body_ranges.size() != 1U)) {
            direct_tail_prototype_status_ = "tail_result_not_inferable";
            return std::nullopt;
        }
        if (!is_unconditional_jump_mnemonic(tail_instruction->mnemonic)) {
            direct_tail_prototype_status_ = "not_unconditional_jump";
            return std::nullopt;
        }
        // Some imported/native listing snapshots retain the exact JMP mnemonic and target evidence but omit the
        // FlowKind classification. Accept that bounded case; direct_transfer_target still requires an exact direct
        // target from the listing or a decoded BRANCH P-code op, so an indirect JMP cannot inherit an ABI.
        if (tail_instruction->flow.kind != core::FlowKind::branch &&
            tail_instruction->flow.kind != core::FlowKind::none) {
            direct_tail_prototype_status_ = "flow_is_not_direct_branch";
            return std::nullopt;
        }

        auto target = direct_transfer_target(*tail_instruction, address_space_, nullptr);
        std::optional<core::DecodedInstruction> decoded;
        if (!target && pcode_) {
            auto result = pcode_->decode(tail_instruction->key.address.offset);
            if (result) {
                decoded = std::move(*result);
                target = direct_transfer_target(*tail_instruction, address_space_, std::addressof(*decoded));
            }
        }
        if (!target) {
            direct_tail_prototype_status_ = "direct_target_unavailable";
            return std::nullopt;
        }
        if (*target == root_.key.entry) {
            direct_tail_prototype_status_ = "self_target";
            return std::nullopt;
        }
        if (root_.body.contains(*target)) {
            direct_tail_prototype_status_ = "target_inside_body";
            return std::nullopt;
        }
        auto function = query_->function_at(*target);
        if (!function || function->key.entry != *target) {
            direct_tail_prototype_status_ = "target_function_unavailable";
            return std::nullopt;
        }
        if (!function->signature) {
            if (!recover_existing_signature_) {
                direct_tail_prototype_status_ = "target_signature_unavailable";
                return std::nullopt;
            }
            try {
                function->signature = recover_existing_signature_(*function, query_,
                                                                   artifact_source_run_id_exclusive_ceiling_);
            } catch (const std::exception&) {
                direct_tail_prototype_status_ = "target_signature_recovery_failed";
                return std::nullopt;
            } catch (...) {
                direct_tail_prototype_status_ = "target_signature_recovery_failed";
                return std::nullopt;
            }
            if (!function->signature) {
                direct_tail_prototype_status_ = "target_signature_unavailable";
                return std::nullopt;
            }
        }
        if (has_prefix) {
            const auto return_type = function->signature->return_type.value();
            if (function->no_return || function->signature->no_return || return_type.empty() ||
                is_void_return_type(return_type)) {
                direct_tail_prototype_status_ = "tail_result_not_inferable";
                return std::nullopt;
            }
            // The prefix may overwrite or compute outgoing arguments. Keep root inputs unlocked but use the
            // verified terminal callee result, so CALL_RETURN preserves the value returned in the ABI register.
            forwarded_root_result_only_ = true;
        }
        direct_tail_prototype_status_ = has_prefix ? "forwarded_result_only" : "forwarded";
        return function;
    }

    /// Determines whether the signature needs a receiver row reconstructed from its calling convention.
    /// @param signature Projected function signature to inspect.
    /// @return True when the class receiver is missing from ordinary parameter rows.
    [[nodiscard]] static bool needs_synthetic_receiver(const core::FunctionSignature& signature) {
        const bool uses_this_pointer = signature.this_call || signature.calling_convention.name == "__thiscall";
        const bool named_receiver = std::ranges::any_of(signature.parameters, [](const auto& parameter) {
            return is_receiver_parameter_name(parameter.name);
        });
        const bool add_receiver = uses_this_pointer && !named_receiver && !signature.this_call;
        return uses_this_pointer && (signature.parameters.empty() || add_receiver);
    }

    /// Recognizes the implicit `this` name and its C/C++-safe imported spelling `this_`.
    /// @param name Persisted parameter identifier.
    /// @return True when the identifier denotes the method receiver.
    [[nodiscard]] static bool is_receiver_parameter_name(std::string_view name) noexcept {
        return name == "this" || name == "this_";
    }

    /// Identifies a pointer whose pointee resolves through typedefs to the canonical void type.
    /// @param type_id Stable identity of the saved parameter type.
    /// @return True only for a structurally known single pointer to void; incomplete or cyclic types are left alone.
    [[nodiscard]] bool is_void_object_pointer(std::string_view type_id) const {
        if (!types_ || type_id.empty())
            return false;
        std::set<std::string, std::less<>> visited;
        auto type = types_->type_by_id(type_id, query_.get());
        while (type && type->kind == core::DataTypeKind::typedef_type && !type->element_type.empty() &&
               visited.emplace(type->id).second)
            type = types_->type_by_id(type->element_type, query_.get());
        if (!type || type->kind != core::DataTypeKind::pointer || type->element_type.empty() ||
            !visited.emplace(type->id).second)
            return false;
        type = types_->type_by_id(type->element_type, query_.get());
        while (type && type->kind == core::DataTypeKind::typedef_type && !type->element_type.empty() &&
               visited.emplace(type->id).second)
            type = types_->type_by_id(type->element_type, query_.get());
        return type && type->kind == core::DataTypeKind::void_type;
    }

    /// Confirms that the receiver's owning namespace maps to a recovered class datatype.
    /// @param function Function whose first `this` parameter is being considered for type refinement.
    /// @return True only when project type metadata resolves the inferred receiver class.
    [[nodiscard]] bool has_recovered_receiver_class(const core::FunctionSnapshot& function) const {
        return !receiver_object_type_name(function).empty();
    }

    /// Resolves the qualified class type used by the generated Ghidra class datatype, if it exists in this project.
    /// @param function Member function whose namespace identifies its owning class.
    /// @return The exact indexed aggregate datatype name, or an empty string when no receiver type was recovered.
    [[nodiscard]] std::string receiver_object_type_name(const core::FunctionSnapshot& function) const {
        if (function.namespace_name.empty())
            return {};
        if (types_) {
            const auto aggregate_type_name = [&](std::string_view candidate) -> std::optional<std::string> {
                const auto descriptor = types_->type_by_name(candidate, query_.get());
                if (!descriptor || (descriptor->kind != core::DataTypeKind::structure &&
                                    descriptor->kind != core::DataTypeKind::union_type))
                    return std::nullopt;
                return std::string{candidate};
            };
            constexpr std::string_view class_data_types_namespace{"ClassDataTypes::"};
            std::string class_namespace = function.namespace_name;
            if (!class_namespace.starts_with(class_data_types_namespace))
                class_namespace.insert(0, class_data_types_namespace);
            const auto separator = class_namespace.rfind("::");
            if (separator != std::string::npos && separator + 2U < class_namespace.size()) {
                std::string class_type_name = class_namespace;
                class_type_name.append(class_namespace.substr(separator));
                if (const auto resolved = aggregate_type_name(class_type_name))
                    return *resolved;
            }
            if (const auto resolved = aggregate_type_name(class_namespace))
                return *resolved;
            // Imported type names may be collision-renamed when the corresponding function namespace already
            // occupies the unsuffixed spelling (for example, namespace `crt::cached_ptd_host` and aggregate
            // `crt::cached_ptd_host_`). Try that exact sibling aggregate before the unsuffixed spelling.
            const auto namespace_separator = function.namespace_name.rfind("::");
            const auto class_name = namespace_separator == std::string::npos
                                        ? std::string_view{function.namespace_name}
                                        : std::string_view{function.namespace_name}.substr(namespace_separator + 2U);
            if (!class_name.empty()) {
                std::string collision_resolved_type;
                if (namespace_separator != std::string::npos) {
                    collision_resolved_type.assign(function.namespace_name, 0U, namespace_separator + 2U);
                }
                collision_resolved_type.append(class_name);
                collision_resolved_type.push_back('_');
                if (const auto resolved = aggregate_type_name(collision_resolved_type))
                    return *resolved;
            }
            if (const auto resolved = aggregate_type_name(function.namespace_name))
                return *resolved;
        }
        return {};
    }

    /// Produces the receiver pointer spelling, preferring a stored Ghidra class datatype when available.
    /// @param function Member function whose namespace identifies its owning class.
    /// @return A qualified aggregate pointer spelling, or `void *` when no concrete receiver class was recovered.
    [[nodiscard]] std::string receiver_pointer_type_name(const core::FunctionSnapshot& function) const {
        if (const auto receiver_type = constructor_receiver_pointer_type_name(function))
            return *receiver_type;
        const auto object_type = receiver_object_type_name(function);
        return object_type.empty() ? "void *" : object_type + " *";
    }

    /// Uses a constructor's aggregate-pointer return descriptor when the owner namespace has no matching class row.
    /// Imported GZF constructors can store the class datatype under a collision-resolved spelling that differs from
    /// the namespace. The recovered return type still identifies the receiver exactly, so use it before falling back
    /// to a namespace lookup that may otherwise synthesize `void *` in the native decompiler.
    /// @param function Function whose omitted `thiscall` receiver is being reconstructed.
    /// @return The qualified object-pointer spelling for a constructor-like aggregate result, or no value otherwise.
    [[nodiscard]] std::optional<std::string>
    constructor_receiver_pointer_type_name(const core::FunctionSnapshot& function) const {
        if (!types_ || !function.signature || function.name.empty() || function.namespace_name.empty())
            return std::nullopt;
        const auto namespace_separator = function.namespace_name.rfind("::");
        const auto owner_name = namespace_separator == std::string::npos
                                    ? std::string_view{function.namespace_name}
                                    : std::string_view{function.namespace_name}.substr(namespace_separator + 2U);
        if (owner_name != function.name)
            return std::nullopt;

        std::set<std::string, std::less<>> visited;
        auto type_id = function.signature->return_type.value();
        bool saw_pointer{};
        std::optional<core::DataTypeDescriptor> type;
        while (!type_id.empty() && visited.emplace(type_id).second) {
            type = types_->type_by_id(type_id, query_.get());
            if (!type)
                return std::nullopt;
            if (type->kind == core::DataTypeKind::pointer)
                saw_pointer = true;
            if (type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::typedef_type) {
                type_id = type->element_type;
                continue;
            }
            break;
        }
        if (!saw_pointer || !type || type->kind != core::DataTypeKind::structure)
            return std::nullopt;
        if (type->namespace_name.empty())
            return type->name + " *";
        return type->namespace_name + "::" + type->name + " *";
    }

    /// Resolves an omitted Windows x64 scalar-float parameter to its positional XMM argument register.
    /// @param type_id Canonical identity of the parameter's source type.
    /// @param parameter_index Zero-based ABI slot; only the four register-passed slots are considered.
    /// @return Exact scalar storage when the type and architecture prove a usable XMM register.
    [[nodiscard]] std::optional<recode::decompiler::Storage>
    windows_float_parameter_storage(const core::DataTypeId& type_id, std::size_t parameter_index) const {
        if (!types_ || architecture_.pointer_size != 8U || parameter_index >= 4U)
            return std::nullopt;
        std::optional<core::DataTypeDescriptor> type;
        std::set<std::string> visited;
        std::string current_id = type_id.value();
        while (visited.insert(current_id).second) {
            type = types_->type_by_id(current_id, query_.get());
            if (!type)
                return std::nullopt;
            if (type->kind != core::DataTypeKind::typedef_type)
                break;
            current_id = type->element_type;
        }
        if (!type || type->kind != core::DataTypeKind::floating_point ||
            (type->size != 4U && type->size != 8U))
            return std::nullopt;

        const std::string register_name = "XMM" + std::to_string(parameter_index);
        const auto register_description = std::ranges::find(architecture_.registers, register_name,
                                                             &recode::decompiler::RegisterDescription::name);
        if (register_description == architecture_.registers.end() ||
            register_description->location.size < type->size)
            return std::nullopt;
        return recode::decompiler::Storage{register_description->location.space,
                                           register_description->location.offset, type->size};
    }

    /// Records one exact provider outcome and detects impossible same-request query drift.
    /// @param address Function entry queried by the native decompiler.
    /// @param prototype Returned native prototype, or empty when the provider had no prototype.
    void record_prototype_query(std::uint64_t address,
                                const std::optional<recode::decompiler::PrototypeDescription>& prototype) const {
        std::optional<core::DecompilationPrototype> assumption;
        if (prototype) {
            core::DecompilationPrototype captured;
            captured.calling_convention = prototype->calling_convention;
            captured.return_type = prototype->return_type;
            const auto capture_storage = [](const recode::decompiler::Storage& storage) {
                return core::StorageLocation{storage.space, storage.offset, storage.size};
            };
            if (prototype->return_storage)
                captured.return_storage = capture_storage(*prototype->return_storage);
            for (const auto& storage : prototype->return_storage_pieces)
                captured.return_storage_pieces.push_back(capture_storage(storage));
            captured.parameters.reserve(prototype->parameters.size());
            for (const auto& parameter : prototype->parameters) {
                core::DecompilationPrototypeParameter captured_parameter;
                captured_parameter.name = parameter.name;
                captured_parameter.type_name = parameter.type_name;
                captured_parameter.indirect_storage = parameter.indirect_storage;
                captured_parameter.this_pointer = parameter.this_pointer;
                if (parameter.storage)
                    captured_parameter.storage = capture_storage(*parameter.storage);
                for (const auto& storage : parameter.storage_pieces)
                    captured_parameter.storage_pieces.push_back(capture_storage(storage));
                captured.parameters.push_back(std::move(captured_parameter));
            }
            captured.no_return = prototype->no_return;
            captured.inline_function = prototype->inline_function;
            captured.variadic = prototype->variadic;
            captured.infer_inputs = prototype->infer_inputs;
            captured.call_fixup = prototype->call_fixup;
            if (prototype->hidden_return_storage)
                captured.hidden_return_storage = capture_storage(*prototype->hidden_return_storage);
            assumption = std::move(captured);
        }

        std::lock_guard lock{assumptions_mutex_};
        const auto [iterator, inserted] = prototype_assumptions_.emplace(address, assumption);
        if (!inserted && iterator->second != assumption)
            conflicting_assumptions_ = true;
    }

    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    core::AddressSpaceId address_space_;
    core::FunctionSnapshot root_;
    /// Verified import slots whose one-instruction wrapper supplies their call ABI.
    std::shared_ptr<const QueryImportedTailCallProvider> imported_tail_calls_;
    /// Verified API ABI inherited by an exact imported tail thunk with only provisional root signature facts.
    std::optional<recode::decompiler::PrototypeDescription> forwarded_imported_tail_prototype_;
    /// Exact archived import ABI retained only for a single-instruction thunk without an authoritative signature.
    std::optional<core::FunctionSnapshot> forwarded_imported_tail_signature_;
    /// Register map used only when a Windows PDB prototype omits scalar float argument locations.
    recode::decompiler::ArchitectureDescription architecture_;
    /// Revision-bound type facts used to classify and size floating parameters.
    std::shared_ptr<const ProjectTypeSnapshot> types_;
    /// Enables the exact Windows x64 guard-dispatch target only when its payload was registered for this request.
    bool guard_dispatch_fixup_enabled_{};
    /// Enables compiler-spec stack-probe target names only when the exact RSP payload is registered.
    bool alloca_probe_fixup_enabled_{};
    /// Enables the exact Windows x64 stack-cookie target only when its unique-temporary payload is registered.
    bool security_cookie_fixup_enabled_{};
    /// Coordinator run watermark used to exclude sibling artifacts from the current concurrent generation.
    std::uint64_t artifact_source_run_id_exclusive_ceiling_{};
    /// Decoder and shared bounded listing cache used to recognize an exact one-instruction direct tail thunk.
    std::shared_ptr<ContractPcodeProvider> pcode_;
    std::function<std::optional<core::FunctionSignature>(
        const core::FunctionSnapshot&, std::shared_ptr<const core::contracts::IProjectQuery>, std::uint64_t)>
        recover_existing_signature_;
    /// At most 16 recovered callee signatures are retained for one decompilation request; misses count toward the cap.
    mutable std::mutex recovered_callee_signatures_mutex_;
    mutable std::map<std::uint64_t, std::optional<core::FunctionSignature>> recovered_callee_signatures_;
    std::shared_ptr<QueryInstructionSnapshotCache> instruction_cache_;
    /// At most one 64-entry compact function-ABI page is retained while the native installer applies that page.
    mutable std::mutex prototype_metadata_batch_mutex_;
    mutable std::map<std::uint64_t, std::optional<core::contracts::FunctionPrototypeMetadata>>
        prototype_metadata_batch_cache_;
    /// At most 64 direct-thunk target prototypes resolved from the current bounded call-target page.
    mutable std::map<std::uint64_t, core::contracts::FunctionPrototypeMetadata>
        forwarded_thunk_prototype_batch_cache_;
    /// Exact target snapshot whose ABI is forwarded by the root's one-instruction direct JMP, when verified.
    std::optional<core::FunctionSnapshot> forwarded_root_signature_;
    /// A straight-line prefix can change arguments, so only the target's result applies to the root prototype.
    bool forwarded_root_result_only_{};
    /// Bounded diagnostic explaining whether this root's direct JMP inherited its exact callee ABI.
    std::string_view direct_tail_prototype_status_{"not_evaluated"};
    /// Distinct parameter slots inferred from the Windows x64 positional XMM convention.
    mutable std::set<std::pair<std::uint64_t, std::size_t>> inferred_float_parameter_storage_;
    /// Serializes provider callbacks because the native engine may query call prototypes from worker threads.
    mutable std::mutex assumptions_mutex_;
    /// Distinct provider results keyed by address for deterministic fingerprint input.
    mutable std::map<std::uint64_t, std::optional<core::DecompilationPrototype>> prototype_assumptions_;
    /// Records same-address result drift instead of silently fingerprinting only the last observation.
    mutable bool conflicting_assumptions_{};
};

/// Accepts only a complete indirect dispatch whose targets are compatible returning functions outside the root body.
/// @param root Returning function whose control flow contains the dispatch.
/// @param instruction Exact indirect-branch instruction under consideration.
/// @param references Computed-jump edges representing every destination in the dispatch.
/// @param candidate_functions Function snapshots resolved from those edges.
/// @param code_space Address space shared by the root and its code targets.
/// @return True only when every unique destination is a concrete returning function with the same result type.
[[nodiscard]] bool has_compatible_indirect_tail_targets(const core::FunctionSnapshot& root,
                                                        const core::Instruction& instruction,
                                                        std::span<const core::Reference> references,
                                                        std::span<const core::FunctionSnapshot> candidate_functions,
                                                        const core::AddressSpaceId& code_space) {
    if (instruction.key.address.space != code_space || instruction.flow.kind != core::FlowKind::indirect_branch ||
        instruction.mnemonic.empty() || (instruction.mnemonic.front() != 'J' && instruction.mnemonic.front() != 'j') ||
        !root.body.contains(instruction.key.address) || !root.signature || root.no_return ||
        root.signature->no_return)
        return false;

    std::set<std::uint64_t> target_entries;
    for (const auto& reference : references) {
        if (reference.source != instruction.key.address || reference.kind != core::ReferenceKind::computed_jump)
            continue;
        if (!reference.target || reference.target->space != code_space || root.body.contains(*reference.target))
            return false;
        target_entries.insert(reference.target->offset);
    }
    if (target_entries.empty())
        return false;

    for (const std::uint64_t target_entry : target_entries) {
        const core::Address target_address{code_space, target_entry};
        const auto target = std::ranges::find(candidate_functions, target_address,
                                              [](const core::FunctionSnapshot& function) {
                                                  return function.key.entry;
                                              });
        // Borrowing target instructions is safe only when all destinations return through the root's existing ABI.
        if (target == candidate_functions.end() || target->external || target->no_return || target->body.empty() ||
            !target->signature || target->signature->no_return ||
            target->signature->return_type != root.signature->return_type)
            return false;
    }
    return true;
}

/// Resolves recovered table destinations that are separate, compatible returning function bodies.
/// @param query Immutable project snapshot used to resolve the branch instruction and target functions.
/// @param root Function whose first decompilation pass recovered the computed branch table.
/// @param tables Complete jump tables reported by that first pass.
/// @param code_space Address space shared by the function and its code targets.
/// @return Unique target functions whose complete table is safe to include as temporary flow blocks.
[[nodiscard]] std::vector<core::FunctionSnapshot> recovered_tail_dispatch_functions(
    const std::shared_ptr<const core::contracts::IProjectQuery>& query, const core::FunctionSnapshot& root,
    std::span<const recode::decompiler::RecoveredJumpTableDescription> tables,
    const core::AddressSpaceId& code_space) {
    std::vector<core::FunctionSnapshot> result;
    if (!query || root.body.empty() || !root.signature)
        return result;

    const FunctionInstructionStartLookup root_instruction_starts{root.instruction_starts};
    for (const auto& table : tables) {
        const core::Address branch_address{code_space, table.branch_address};
        if (!root.body.contains(branch_address) ||
            (!root.instruction_starts.empty() && !root_instruction_starts.contains(table.branch_address)))
            continue;
        const auto instruction = query->instruction_at(branch_address);
        if (!instruction)
            continue;

        std::set<std::uint64_t> target_entries;
        std::vector<core::Reference> references;
        std::vector<core::FunctionSnapshot> candidate_functions;
        for (const std::uint64_t target_entry : table.target_addresses) {
            if (!target_entries.insert(target_entry).second)
                continue;
            core::Reference reference;
            reference.source = branch_address;
            reference.target = core::Address{code_space, target_entry};
            reference.kind = core::ReferenceKind::computed_jump;
            references.push_back(std::move(reference));
            if (auto target = query->function_at(core::Address{code_space, target_entry}))
                candidate_functions.push_back(std::move(*target));
        }
        // Partial, local, imported, or ABI-incompatible tables must retain the ordinary bounded decompilation.
        if (!has_compatible_indirect_tail_targets(root, *instruction, references, candidate_functions, code_space))
            continue;
        result.insert(result.end(), std::make_move_iterator(candidate_functions.begin()),
                      std::make_move_iterator(candidate_functions.end()));
    }

    std::ranges::sort(result, {}, [](const core::FunctionSnapshot& function) { return function.key.entry; });
    result.erase(std::unique(result.begin(), result.end(), [](const auto& left, const auto& right) {
                     return left.key.entry == right.key.entry;
                 }),
                 result.end());
    return result;
}

/// Identifies the most specific persisted function body that owns a recovered interior block.
struct RecoveredBlockOwner final {
    /// Function snapshot whose range contains the recovered address.
    core::FunctionSnapshot function;
    /// The smallest exact body range containing the address.
    core::AddressRange range;
};

/// Chooses the narrowest indexed function range containing one recovered block address.
/// @param query Pinned project view used to resolve the bounded overlap candidates.
/// @param address Recovered code address whose owner is being resolved.
/// @return The smallest local containing body, or no owner when the query has no supported match.
[[nodiscard]] std::optional<RecoveredBlockOwner>
most_specific_recovered_block_owner(const std::shared_ptr<const core::contracts::IProjectQuery>& query,
                                    core::Address address) {
    if (!query)
        return std::nullopt;
    std::vector<core::FunctionSnapshot> candidates;
    if (auto indexed = query->function_candidates_containing(address); indexed) {
        candidates = std::move(*indexed);
    } else if (const auto fallback = query->function_containing(address); fallback) {
        // Preserve compatibility with query providers that implement only the original singular owner lookup.
        candidates.push_back(*fallback);
    }

    std::optional<RecoveredBlockOwner> selected;
    for (auto& candidate : candidates) {
        if (candidate.external)
            continue;
        for (const auto& range : candidate.body.ranges()) {
            if (!range.contains(address))
                continue;
            const std::uint64_t range_width = range.end.offset - range.start.offset;
            const bool more_specific = !selected || range_width <
                                                              (selected->range.end.offset - selected->range.start.offset) ||
                                       (range_width == selected->range.end.offset - selected->range.start.offset &&
                                        range.start.offset > selected->range.start.offset) ||
                                       (range_width == selected->range.end.offset - selected->range.start.offset &&
                                        range.start == selected->range.start &&
                                        candidate.key.entry > selected->function.key.entry) ||
                                       (range_width == selected->range.end.offset - selected->range.start.offset &&
                                        range.start == selected->range.start &&
                                        candidate.key.entry == selected->function.key.entry &&
                                        candidate.key.entity.value() < selected->function.key.entity.value());
            if (more_specific)
                selected = RecoveredBlockOwner{candidate, range};
        }
    }
    return selected;
}

/// Records an exact child reached by an unconditional branch in a recovered unowned block.
struct RecoveredDirectTailCallSite final {
    /// Decoded branch instruction rewritten as CALL_RETURN in the expanded root.
    std::uint64_t branch_address{};
    /// Exact local callee retained as a call target without expanding its body into the caller.
    core::Address target;
};

/// Records a bounded compiler stack-relay JMP whose dynamic target is preserved as an indirect call.
struct RecoveredStackRelayCallSite final {
    /// Decoded terminal indirect branch rewritten as CALL_RETURN in the expanded root.
    std::uint64_t branch_address{};
};

/// Captures bounded blocks, conditional target bodies, and exact child calls reached by out-of-body branches.
struct CrossEdgeExpansionEvidence final {
    /// Exact local function bodies selected for bounded cross-edge recovery.
    std::vector<core::FunctionSnapshot> functions;
    /// Small exact owners of recovered offcut blocks, retained only for their bounded flow facts.
    std::vector<core::FunctionSnapshot> child_flow_functions;
    /// Complete bounded code blocks decoded at destinations without an exact function entry.
    std::vector<core::AddressRange> decoded_blocks;
    /// Exact instruction starts for the separately decoded destination blocks.
    std::vector<std::uint64_t> decoded_instruction_starts;
    /// Terminal direct jumps in recovered blocks that should remain calls rather than inlining the exact callee.
    std::vector<RecoveredDirectTailCallSite> direct_tail_calls;
    /// Verified stack-relay indirect jumps in recovered blocks that should remain indirect calls.
    std::vector<RecoveredStackRelayCallSite> stack_relay_calls;
    /// Branch destinations examined outside the root-owned body ranges.
    std::size_t candidate_count{};
    /// Sum of selected target-body bytes, bounded independently of project size.
    std::size_t body_bytes{};
    /// Number of decoded instructions in accepted blocks.
    std::size_t decoded_instruction_count{};
    /// Number of root-edge candidates whose bounded recovery was attempted.
    std::size_t attempted_target_count{};
    /// Number of basic blocks visited across accepted and rejected CFGs.
    std::size_t cfg_block_count{};
    /// Number of memory decode attempts that failed or returned invalid instruction lengths.
    std::size_t decode_failure_count{};
    /// Number of candidates rejected because the bounded CFG-block budget was exhausted.
    std::size_t cfg_block_limit_hit_count{};
    /// Number of candidates rejected because the bounded instruction budget was exhausted.
    std::size_t instruction_limit_hit_count{};
    /// Number of unresolved, indirect, or out-of-budget CFG edges.
    std::size_t unresolved_edge_count{};
    /// Number of candidate CFGs rejected after bounded recovery began.
    std::size_t rejected_target_count{};
    /// Number of complete out-of-body root targets accepted.
    std::size_t recovered_target_count{};
    /// Number of unique out-of-body destinations supplied by complete native jump tables.
    std::size_t jump_table_target_candidate_count{};
    /// Number of jump-table destinations whose bounded CFG recovery was attempted.
    std::size_t jump_table_target_attempted_count{};
    /// Number of jump-table destinations covered by accepted decoded blocks.
    std::size_t jump_table_target_recovered_count{};
    /// Number of bounded exact-child listing snapshots inspected for outgoing continuation edges.
    std::size_t nested_function_scan_count{};
    /// Number of instruction rows inspected in those bounded exact-child snapshots.
    std::size_t nested_function_instruction_count{};
    /// Number of additional out-of-body edges queued from exact conditional child bodies.
    std::size_t nested_function_target_count{};
    /// Exact-child scans skipped because their body or instruction list exceeded the local scan budget.
    std::size_t nested_function_scan_budget_skip_count{};
};

/// Recognizes the exact x64 stack-relay tail encoding used by bounded compiler-generated continuation stubs.
/// @param instruction Terminal indirect JMP decoded from the candidate block.
/// @param previous_fallthrough_bytes Bytes of the immediately preceding instruction in the same block.
/// @return True only for `LEA RSP,[RSP+8]; JMP qword ptr [RSP-8]` with the indirect branch at the terminal edge.
[[nodiscard]] bool is_verified_stack_relay_tail(core::FlowKind flow_kind, bool has_fallthrough,
                                                 std::span<const std::uint8_t> instruction_bytes,
                                                 std::span<const std::uint8_t> previous_fallthrough_bytes) noexcept {
    constexpr std::array<std::uint8_t, 5U> stack_restore{0x48U, 0x8DU, 0x64U, 0x24U, 0x08U};
    constexpr std::array<std::uint8_t, 4U> stack_indirect_jump{0xFFU, 0x64U, 0x24U, 0xF8U};
    return flow_kind == core::FlowKind::indirect_branch && !has_fallthrough &&
           std::ranges::equal(previous_fallthrough_bytes, stack_restore) &&
           std::ranges::equal(instruction_bytes, stack_indirect_jump);
}

/// Recognizes the exact stack-indirect JMP used as a standalone continuation thunk target.
/// @param flow_kind Decoded flow kind for the terminal instruction.
/// @param has_fallthrough Whether execution may fall through after the instruction.
/// @param instruction_bytes Exact instruction bytes from the bounded decoder.
/// @return True only for a no-fallthrough `JMP qword ptr [RSP-8]`.
[[nodiscard]] bool is_verified_single_instruction_stack_indirect_tail(
    core::FlowKind flow_kind, bool has_fallthrough, std::span<const std::uint8_t> instruction_bytes) noexcept {
    constexpr std::array<std::uint8_t, 4U> stack_indirect_jump{0xFFU, 0x64U, 0x24U, 0xF8U};
    return flow_kind == core::FlowKind::indirect_branch && !has_fallthrough &&
           std::ranges::equal(instruction_bytes, stack_indirect_jump);
}

/// Converts a malformed or unmapped out-of-body target exception into a recoverable candidate decode failure.
/// @param decode One bounded memory decode for a candidate branch target.
/// @return A decoded instruction or a provider error that rejects only this candidate CFG.
template <typename Decode>
[[nodiscard]] std::expected<recode::decompiler::Instruction, recode::decompiler::ProviderError>
decode_recovered_branch_candidate(Decode&& decode) noexcept {
    try {
        return std::invoke(std::forward<Decode>(decode));
    } catch (const std::exception& error) {
        return std::unexpected(recode::decompiler::ProviderError{
            "Recovered branch candidate could not be decoded: " + std::string{error.what()}});
    } catch (...) {
        return std::unexpected(recode::decompiler::ProviderError{
            "Recovered branch candidate decode threw an unknown exception"});
    }
}

/// Recognizes an exact stack-relay transfer at the end of any root body range, including discontiguous roots.
/// @param root Function whose body range ends at the candidate stack relay.
/// @param instructions Persisted instructions for that function in address order.
/// @param branch Candidate terminal indirect JMP.
/// @return True only when one body range ends with `LEA RSP,[RSP+8]; JMP qword ptr [RSP-8]`.
[[nodiscard]] bool is_terminal_root_stack_relay_call(const core::FunctionSnapshot& root,
                                                     const std::vector<core::Instruction>& instructions,
                                                     const core::Instruction& branch) noexcept {
    const auto& ranges = root.body.ranges();
    const bool persisted_indirect_jump = branch.flow.kind == core::FlowKind::indirect_branch &&
                                         !branch.flow.has_fallthrough;
    const bool unclassified_indirect_jump =
        (branch.flow.kind == core::FlowKind::none || branch.flow.kind == core::FlowKind::branch) &&
        !branch.flow.target && is_unconditional_jump_mnemonic(branch.mnemonic);
    if (ranges.empty() || root.no_return || (root.signature && root.signature->no_return) || instructions.size() < 2U ||
        (!persisted_indirect_jump && !unclassified_indirect_jump) ||
        !is_unconditional_jump_mnemonic(branch.mnemonic) || branch.length == 0U ||
        branch.key.address.space != root.key.entry.space ||
        branch.key.address.offset > std::numeric_limits<std::uint64_t>::max() - (branch.length - 1U))
        return false;

    const auto terminal_range = std::ranges::find_if(ranges, [&](const core::AddressRange& range) {
        return range.start.space == branch.key.address.space && range.end.space == branch.key.address.space &&
               range.contains(branch.key.address) &&
               range.end.offset == branch.key.address.offset + branch.length - 1U;
    });
    if (terminal_range == ranges.end())
        return false;

    const auto branch_position = std::ranges::find_if(instructions, [&](const core::Instruction& instruction) {
        return instruction.key.address == branch.key.address;
    });
    if (branch_position == instructions.end() || branch_position == instructions.begin())
        return false;
    const auto& previous = *std::prev(branch_position);
    if (previous.key.address.space != branch.key.address.space ||
        previous.key.address.offset < terminal_range->start.offset || previous.length == 0U ||
        previous.key.address.offset > std::numeric_limits<std::uint64_t>::max() - previous.length ||
        previous.key.address.offset + previous.length != branch.key.address.offset)
        return false;
    return is_verified_stack_relay_tail(core::FlowKind::indirect_branch, false, branch.bytes.view(),
                                        previous.bytes.view());
}

/// Finds bounded unowned CFG blocks reached by out-of-body branches and preserves their exact tail-call destinations.
/// @param query Pinned project view used to resolve the root listing and exact target functions.
/// @param root Function whose native source pass reported an unresolved body edge.
/// @param instruction_cache Request-local bounded listing cache shared by decompiler providers.
/// @param pcode Memory-backed decoder used only for branch destinations without a function entry.
/// @param recovered_jump_tables Complete native jump-table destinations from the first pass.
/// @return At most 16 root targets, 64 KiB per target, 256 KiB total, 512 CFG blocks, and 64 recovered function bodies.
[[nodiscard]] CrossEdgeExpansionEvidence recovered_out_of_body_branch_functions(
    const std::shared_ptr<const core::contracts::IProjectQuery>& query, const core::FunctionSnapshot& root,
    const std::shared_ptr<QueryInstructionSnapshotCache>& instruction_cache,
    const std::shared_ptr<ContractPcodeProvider>& pcode,
    std::span<const recode::decompiler::RecoveredJumpTableDescription> recovered_jump_tables) {
    constexpr std::size_t maximum_target_count = 16U;
    constexpr std::size_t maximum_target_body_bytes = 64U * 1024U;
    constexpr std::size_t maximum_total_body_bytes = 256U * 1024U;
    constexpr std::size_t maximum_cfg_blocks = 512U;
    constexpr std::size_t maximum_recovered_function_count = 64U;
    constexpr std::size_t maximum_nested_function_body_bytes = 256U;
    constexpr std::size_t maximum_nested_function_instruction_count = 256U;
    constexpr std::size_t maximum_nested_scan_instruction_count = 512U;
    constexpr std::size_t maximum_nested_target_count = 16U;
    CrossEdgeExpansionEvidence evidence;
    constexpr std::size_t maximum_block_instructions = 512U;
    if (!query || !instruction_cache || !pcode || root.body.empty())
        return evidence;
    const auto instructions = instruction_cache->instructions_for(root);
    if (!instructions)
        return evidence;
    const bool allow_short_direct_branch = small_function_body_length(root).has_value();
    struct OutOfBodyTargetCandidate final {
        core::Address target;
        const core::Instruction* instruction{};
        bool from_jump_table{};
    };
    std::vector<OutOfBodyTargetCandidate> candidates;
    std::set<core::Address> candidate_addresses;
    const auto is_terminal_direct_branch = [&](const core::Instruction& instruction) {
        if (instruction.flow.kind != core::FlowKind::branch || instruction.flow.has_fallthrough ||
            instruction.length == 0U || instruction.key.address.offset >
                                              std::numeric_limits<std::uint64_t>::max() - instruction.length)
            return false;
        const std::uint64_t instruction_end_exclusive = instruction.key.address.offset + instruction.length;
        return std::ranges::any_of(root.body.ranges(), [&](const core::AddressRange& range) {
            return range.contains(instruction.key.address) &&
                   range.end.offset != std::numeric_limits<std::uint64_t>::max() &&
                   instruction_end_exclusive == range.end.offset + 1U;
        });
    };

    // A complete native jump table is exact destination evidence. Reuse it only for a small, whole set
    // of out-of-body targets; never turn a partially selected table into a partial source expansion.
    constexpr std::size_t maximum_jump_table_destination_scan_count = 4096U;
    std::size_t scanned_jump_table_destination_count{};
    std::size_t selected_jump_table_target_count{};
    const FunctionInstructionStartLookup root_instruction_starts{root.instruction_starts};
    for (const auto& table : recovered_jump_tables) {
        const core::Address branch_address{root.key.entry.space, table.branch_address};
        if (!root.body.contains(branch_address) ||
            (!root.instruction_starts.empty() && !root_instruction_starts.contains(table.branch_address)))
            continue;
        const auto branch_instruction = std::ranges::find_if(**instructions, [&](const core::Instruction& candidate) {
            return candidate.key.address == branch_address;
        });
        if (branch_instruction == (**instructions).end())
            continue;

        std::vector<core::Address> table_targets;
        bool complete_target_set = true;
        for (const std::uint64_t target_offset : table.target_addresses) {
            if (scanned_jump_table_destination_count >= maximum_jump_table_destination_scan_count) {
                complete_target_set = false;
                break;
            }
            ++scanned_jump_table_destination_count;
            const core::Address target{root.key.entry.space, target_offset};
            if (target == root.key.entry || root.body.contains(target) || candidate_addresses.contains(target) ||
                std::ranges::any_of(table_targets, [&](const core::Address& existing) { return existing == target; }))
                continue;
            table_targets.push_back(target);
            if (table_targets.size() > maximum_target_count) {
                complete_target_set = false;
                break;
            }
        }
        if (!complete_target_set || table_targets.size() > maximum_target_count - selected_jump_table_target_count)
            continue;

        for (const core::Address& target : table_targets) {
            const auto exact_function = query->function_at(target);
            if (exact_function && exact_function->key.entry == target)
                continue; // Exact function entries use the separate ABI-checked tail-dispatch path.
            if (candidate_addresses.insert(target).second) {
                candidates.push_back(OutOfBodyTargetCandidate{target, &*branch_instruction, true});
                ++evidence.jump_table_target_candidate_count;
                ++selected_jump_table_target_count;
            }
        }
    }

    // Preserve direct and conditional recovery, after reserving room for complete recovered-table target sets.
    for (const auto& instruction : **instructions) {
        const bool conditional_edge = instruction.flow.kind == core::FlowKind::conditional_branch;
        std::optional<RecoveredBlockOwner> direct_target_owner;
        const bool direct_target_is_out_of_body =
            instruction.flow.kind == core::FlowKind::branch && instruction.flow.target &&
            instruction.flow.target->space == root.key.entry.space && !root.body.contains(*instruction.flow.target);
        if (direct_target_is_out_of_body)
            direct_target_owner = most_specific_recovered_block_owner(query, *instruction.flow.target);
        const bool direct_edge = instruction.flow.kind == core::FlowKind::branch &&
                                 (allow_short_direct_branch || is_terminal_direct_branch(instruction) ||
                                  (direct_target_owner && !direct_target_owner->function.external));
        if ((!conditional_edge && !direct_edge) || !instruction.flow.target ||
            instruction.flow.target->space != root.key.entry.space || root.body.contains(*instruction.flow.target) ||
            *instruction.flow.target == root.key.entry || candidate_addresses.contains(*instruction.flow.target))
            continue;
        candidates.push_back(OutOfBodyTargetCandidate{*instruction.flow.target, &instruction, false});
        candidate_addresses.insert(*instruction.flow.target);
    }

    std::set<core::Address> selected_entries;
    std::set<core::Address> selected_block_entries;
    for (const auto& candidate : candidates) {
        const core::Instruction& instruction = *candidate.instruction;
        const core::Address& target = candidate.target;
        const bool conditional_edge = !candidate.from_jump_table &&
                                      instruction.flow.kind == core::FlowKind::conditional_branch;
        std::optional<RecoveredBlockOwner> direct_target_owner;
        const bool direct_target_is_out_of_body =
            !candidate.from_jump_table && instruction.flow.kind == core::FlowKind::branch &&
            instruction.flow.target && instruction.flow.target->space == root.key.entry.space &&
            !root.body.contains(*instruction.flow.target);
        if (direct_target_is_out_of_body)
            direct_target_owner = most_specific_recovered_block_owner(query, *instruction.flow.target);
        const bool direct_edge = !candidate.from_jump_table && instruction.flow.kind == core::FlowKind::branch &&
                                 (allow_short_direct_branch || is_terminal_direct_branch(instruction) ||
                                  (direct_target_owner && !direct_target_owner->function.external));
        if (!candidate.from_jump_table && (!conditional_edge && !direct_edge))
            continue;
        // The root flow provider already converts an exact terminal JMP to CALL_RETURN; only unowned blocks need
        // cross-edge recovery to discover the same call boundary after one or more setup stubs.
        if (!candidate.from_jump_table && instruction.flow.kind == core::FlowKind::branch &&
            !instruction.flow.has_fallthrough) {
            if (direct_target_owner && !direct_target_owner->function.external &&
                direct_target_owner->function.key.entry == target)
                continue;
        }
        ++evidence.candidate_count;
        if (evidence.attempted_target_count >= maximum_target_count || selected_entries.contains(target) ||
            selected_block_entries.contains(target))
            continue;
        if (std::ranges::find(evidence.decoded_instruction_starts, target.offset) !=
            evidence.decoded_instruction_starts.end()) {
            if (candidate.from_jump_table)
                ++evidence.jump_table_target_recovered_count;
            continue;
        }
        ++evidence.attempted_target_count;
        if (candidate.from_jump_table)
            ++evidence.jump_table_target_attempted_count;
        // Route unowned blocks and conditional target bodies through one bounded worklist; exact terminal callee
        // transfers found inside those blocks are recorded as calls, not expanded function bodies.
        struct DecodedRange final {
            std::uint64_t start{};
            std::uint64_t end{};
        };
        std::vector<DecodedRange> candidate_ranges;
        std::vector<std::uint64_t> candidate_instruction_starts;
        std::vector<core::FunctionSnapshot> candidate_functions;
        std::vector<core::FunctionSnapshot> candidate_flow_functions;
        std::vector<RecoveredDirectTailCallSite> candidate_direct_tail_calls;
        std::vector<RecoveredStackRelayCallSite> candidate_stack_relay_calls;
        std::set<core::Address> candidate_flow_function_entries;
        std::set<std::uint64_t> candidate_starts;
        std::set<std::uint64_t> queued_starts;
        std::set<std::uint64_t> processed_starts;
        std::vector<std::uint64_t> pending_starts{target.offset};
        queued_starts.insert(target.offset);
        std::set<std::uint64_t> nested_function_target_addresses;
        std::size_t candidate_body_bytes{};
        std::size_t candidate_instruction_count{};
        std::size_t candidate_block_count{};
        std::size_t candidate_nested_scan_instruction_count{};
        bool complete_cfg = true;

        const auto body_contains = [](const core::FunctionSnapshot& function, core::Address address) {
            return std::ranges::any_of(function.body.ranges(), [&](const core::AddressRange& range) {
                return range.contains(address);
            });
        };
        const auto selected_body_contains = [&](core::Address address) {
            if (std::ranges::any_of(evidence.functions, [&](const auto& selected) {
                    return body_contains(selected, address);
                }))
                return true;
            return std::ranges::any_of(candidate_functions, [&](const auto& selected) {
                return body_contains(selected, address);
            });
        };
        const auto already_recovered_start = [&](std::uint64_t address) {
            return std::ranges::find(evidence.decoded_instruction_starts, address) !=
                       evidence.decoded_instruction_starts.end() ||
                   std::ranges::find(candidate_instruction_starts, address) != candidate_instruction_starts.end();
        };
        const auto overlaps_decoded = [&](std::uint64_t address) {
            return std::ranges::any_of(candidate_ranges, [&](const DecodedRange& range) {
                return address >= range.start && address <= range.end;
            });
        };
        const auto enqueue = [&](std::uint64_t address) {
            if (root.body.contains(core::Address{root.key.entry.space, address}) ||
                selected_body_contains(core::Address{root.key.entry.space, address}) ||
                already_recovered_start(address))
                return;
            if (overlaps_decoded(address) && !candidate_starts.contains(address)) {
                complete_cfg = false;
                ++evidence.unresolved_edge_count;
                return;
            }
            if (queued_starts.insert(address).second)
                pending_starts.push_back(address);
        };

        while (complete_cfg && !pending_starts.empty()) {
            if (candidate_block_count >= maximum_cfg_blocks) {
                complete_cfg = false;
                ++evidence.cfg_block_limit_hit_count;
                ++evidence.unresolved_edge_count;
                break;
            }
            const std::uint64_t block_start = pending_starts.back();
            pending_starts.pop_back();
            if (root.body.contains(core::Address{root.key.entry.space, block_start}) ||
                selected_body_contains(core::Address{root.key.entry.space, block_start}) ||
                already_recovered_start(block_start))
                continue;
            if (overlaps_decoded(block_start) && !candidate_starts.contains(block_start)) {
                complete_cfg = false;
                ++evidence.unresolved_edge_count;
                break;
            }

            const core::Address block_address{root.key.entry.space, block_start};
            if (auto exact_function = query->function_at(block_address);
                exact_function && !exact_function->external && exact_function->key.entry == block_address &&
                !exact_function->body.empty()) {
                if (evidence.functions.size() + candidate_functions.size() >= maximum_recovered_function_count) {
                    complete_cfg = false;
                    ++evidence.unresolved_edge_count;
                    break;
                }
                // Conditional edges must retain their branch and enter the selected body; exact terminal JMPs to
                // callees are converted to CALL_RETURN at their branch site before reaching this body-expansion path.
                std::size_t function_bytes{};
                bool valid_ranges = exact_function->body.ranges().size() <= 256U;
                for (const auto& range : exact_function->body.ranges()) {
                    if (!valid_ranges)
                        break;
                    if (range.start.space != root.key.entry.space || range.end.offset < range.start.offset ||
                        range.end.offset == std::numeric_limits<std::uint64_t>::max()) {
                        valid_ranges = false;
                        break;
                    }
                    const std::uint64_t length = range.end.offset - range.start.offset + 1U;
                    if (length > maximum_target_body_bytes - function_bytes) {
                        valid_ranges = false;
                        break;
                    }
                    function_bytes += static_cast<std::size_t>(length);
                }
                if (!valid_ranges || function_bytes == 0U ||
                    function_bytes > maximum_target_body_bytes - candidate_body_bytes) {
                    complete_cfg = false;
                    ++evidence.unresolved_edge_count;
                    break;
                }
                if (!complete_cfg)
                    break;
                candidate_body_bytes += function_bytes;
                candidate_functions.push_back(std::move(*exact_function));
                const auto& recovered_function = candidate_functions.back();
                const bool nested_scan_within_budget =
                    function_bytes <= maximum_nested_function_body_bytes &&
                    (recovered_function.instruction_starts.empty() ||
                     recovered_function.instruction_starts.size() <= maximum_nested_function_instruction_count) &&
                    candidate_nested_scan_instruction_count < maximum_nested_scan_instruction_count;
                if (!nested_scan_within_budget) {
                    ++evidence.nested_function_scan_budget_skip_count;
                    continue;
                }

                // Conditional exact-function targets can be compiler continuation bodies. Inspect only their
                // bounded, indexed instruction snapshot so their own out-of-body edges are included in the same
                // temporary root pass. Any unconditional JMP to an exact local function remains a call boundary,
                // even when another basic block follows it inside the function's declared body range.
                const auto nested_instructions = instruction_cache->instructions_for(recovered_function);
                if (!nested_instructions) {
                    complete_cfg = false;
                    ++evidence.unresolved_edge_count;
                    break;
                }
                if ((*nested_instructions)->size() > maximum_nested_function_instruction_count ||
                    (*nested_instructions)->size() > maximum_nested_scan_instruction_count -
                                                         candidate_nested_scan_instruction_count) {
                    ++evidence.nested_function_scan_budget_skip_count;
                    continue;
                }
                ++evidence.nested_function_scan_count;
                evidence.nested_function_instruction_count += (*nested_instructions)->size();
                candidate_nested_scan_instruction_count += (*nested_instructions)->size();
                std::size_t function_nested_target_count{};
                for (const auto& nested_instruction : **nested_instructions) {
                    const bool nested_conditional_edge =
                        nested_instruction.flow.kind == core::FlowKind::conditional_branch;
                    const bool nested_direct_edge = nested_instruction.flow.kind == core::FlowKind::branch &&
                                                    !nested_instruction.flow.has_fallthrough;
                    if ((!nested_conditional_edge && !nested_direct_edge) ||
                        !nested_instruction.flow.target ||
                        nested_instruction.flow.target->space != root.key.entry.space ||
                        body_contains(recovered_function, *nested_instruction.flow.target) ||
                        root.body.contains(*nested_instruction.flow.target))
                        continue;
                    if (nested_direct_edge) {
                        const auto direct_target = query->function_at(*nested_instruction.flow.target);
                        if (direct_target && !direct_target->external &&
                            direct_target->key.entry == *nested_instruction.flow.target && !direct_target->body.empty()) {
                            if (candidate_direct_tail_calls.size() >= 16U) {
                                complete_cfg = false;
                                ++evidence.unresolved_edge_count;
                                break;
                            }
                            candidate_direct_tail_calls.push_back(RecoveredDirectTailCallSite{
                                nested_instruction.key.address.offset, *nested_instruction.flow.target});
                            continue;
                        }
                    }
                    const std::uint64_t nested_target = nested_instruction.flow.target->offset;
                    if (!nested_function_target_addresses.insert(nested_target).second)
                        continue;
                    if (function_nested_target_count >= maximum_nested_target_count) {
                        complete_cfg = false;
                        ++evidence.unresolved_edge_count;
                        break;
                    }
                    ++function_nested_target_count;
                    ++evidence.nested_function_target_count;
                    enqueue(nested_target);
                    if (!complete_cfg)
                        break;
                }
                if (!complete_cfg)
                    break;
                continue;
            }

            std::optional<core::AddressRange> owner_range;
            if (const auto owner = most_specific_recovered_block_owner(query, block_address); owner) {
                owner_range = owner->range;
                const auto& owner_function = owner->function;
                const auto& owner_ranges = owner_function.body.ranges();
                if (owner_function.key.entry != root.key.entry && !owner_function.no_return &&
                    !(owner_function.signature && owner_function.signature->no_return) && owner_ranges.size() == 1U &&
                    owner_ranges.front().start == owner_function.key.entry &&
                    owner_ranges.front().end.offset >= owner_ranges.front().start.offset &&
                    owner_ranges.front().end.offset - owner_ranges.front().start.offset < 80U &&
                    owner_function.instruction_starts.size() <= 16U &&
                    candidate_flow_functions.size() < 16U &&
                    candidate_flow_function_entries.insert(owner_function.key.entry).second)
                    candidate_flow_functions.push_back(owner_function);
            }

            ++candidate_block_count;
            std::uint64_t current = block_start;
            bool block_complete{};
            std::vector<std::uint8_t> previous_fallthrough_bytes;
            for (std::size_t block_instruction = 0U; block_instruction < maximum_block_instructions;
                 ++block_instruction) {
                if (root.body.contains(core::Address{root.key.entry.space, current}) ||
                    selected_body_contains(core::Address{root.key.entry.space, current}) ||
                    already_recovered_start(current)) {
                    block_complete = true;
                    break;
                }
                if (overlaps_decoded(current) && !candidate_starts.contains(current)) {
                    complete_cfg = false;
                    ++evidence.unresolved_edge_count;
                    break;
                }
                if (current != block_start) {
                    const core::Address current_address{root.key.entry.space, current};
                    const bool outside_current_owner_range =
                        !owner_range || !owner_range->contains(current_address);
                    bool owned_boundary{};
                    if (outside_current_owner_range) {
                        const auto next_owner = most_specific_recovered_block_owner(query, current_address);
                        owned_boundary = next_owner && !next_owner->function.external &&
                                         body_contains(next_owner->function, current_address);
                    } else if (const auto exact_owner = query->function_at(current_address);
                               exact_owner && !exact_owner->external &&
                               exact_owner->key.entry == current_address) {
                        owned_boundary = true;
                    }
                    if (owned_boundary) {
                        // A fallthrough may leave one owned fragment and enter another function's body fragment.
                        // Enqueue the next owned range before enforcing the current owner's range boundary.
                        enqueue(current);
                        block_complete = complete_cfg;
                        break;
                    }
                }
                if (owner_range && !owner_range->contains(core::Address{root.key.entry.space, current})) {
                    complete_cfg = false;
                    ++evidence.unresolved_edge_count;
                    break;
                }
                if (candidate_instruction_count >= maximum_block_instructions) {
                    complete_cfg = false;
                    ++evidence.instruction_limit_hit_count;
                    ++evidence.unresolved_edge_count;
                    break;
                }
                if (candidate_body_bytes >= maximum_target_body_bytes ||
                    current > std::numeric_limits<std::uint64_t>::max() - 15U) {
                    complete_cfg = false;
                    ++evidence.unresolved_edge_count;
                    break;
                }
                const auto decoded = decode_recovered_branch_candidate(
                    [&] { return pcode->decode_from_memory(current); });
                if (!decoded) {
                    complete_cfg = false;
                    ++evidence.decode_failure_count;
                    break;
                }
                if (decoded->length == 0U || decoded->length > 15U ||
                    decoded->length > maximum_target_body_bytes - candidate_body_bytes ||
                    current > std::numeric_limits<std::uint64_t>::max() - decoded->length) {
                    complete_cfg = false;
                    ++evidence.decode_failure_count;
                    break;
                }
                const std::uint64_t end_exclusive = current + decoded->length;
                candidate_starts.insert(current);
                candidate_instruction_starts.push_back(current);
                candidate_ranges.push_back(DecodedRange{current, end_exclusive - 1U});
                candidate_body_bytes += decoded->length;
                ++candidate_instruction_count;

                if (decoded->flow.kind == core::FlowKind::return_op) {
                    block_complete = true;
                    break;
                }
                if (decoded->flow.kind == core::FlowKind::indirect_branch) {
                    const bool exact_stack_relay = is_verified_stack_relay_tail(
                        decoded->flow.kind, decoded->flow.has_fallthrough,
                        std::span<const std::uint8_t>{decoded->bytes}, previous_fallthrough_bytes);
                    const bool exact_single_instruction_stack_thunk =
                        block_instruction == 0U && current == block_start &&
                        is_verified_single_instruction_stack_indirect_tail(
                            decoded->flow.kind, decoded->flow.has_fallthrough,
                            std::span<const std::uint8_t>{decoded->bytes});
                    if (candidate_stack_relay_calls.size() < 16U &&
                        !root.no_return && !(root.signature && root.signature->no_return) &&
                        (exact_stack_relay || exact_single_instruction_stack_thunk)) {
                        candidate_stack_relay_calls.push_back(RecoveredStackRelayCallSite{current});
                        block_complete = true;
                    } else {
                        complete_cfg = false;
                        ++evidence.unresolved_edge_count;
                    }
                    break;
                }
                if (decoded->flow.kind == core::FlowKind::branch ||
                    decoded->flow.kind == core::FlowKind::conditional_branch) {
                    if (!decoded->flow.target || decoded->flow.target->space != root.key.entry.space) {
                        complete_cfg = false;
                        ++evidence.unresolved_edge_count;
                        break;
                    }
                    if (decoded->flow.kind == core::FlowKind::branch && !decoded->flow.has_fallthrough) {
                        const core::Address tail_target{root.key.entry.space, decoded->flow.target->offset};
                        const auto tail_callee = query->function_at(tail_target);
                        if (tail_callee && !tail_callee->external && tail_callee->key.entry == tail_target &&
                            !tail_callee->body.empty()) {
                            candidate_direct_tail_calls.push_back(RecoveredDirectTailCallSite{current, tail_target});
                            // A direct terminal branch to an exact local function is a tail call boundary. Keeping
                            // the target body out of the caller preserves child-call semantics and its own types.
                            block_complete = true;
                            break;
                        }
                    }
                    enqueue(decoded->flow.target->offset);
                    if (complete_cfg && decoded->flow.kind == core::FlowKind::conditional_branch)
                        enqueue(end_exclusive);
                    block_complete = complete_cfg;
                    break;
                }
                if (!decoded->flow.has_fallthrough) {
                    complete_cfg = false;
                    ++evidence.unresolved_edge_count;
                    break;
                }
                previous_fallthrough_bytes = decoded->bytes;
                current = end_exclusive;
            }
            if (complete_cfg && !block_complete) {
                complete_cfg = false;
                ++evidence.unresolved_edge_count;
            }
        }
        evidence.cfg_block_count += candidate_block_count;
        if (!complete_cfg || (candidate_body_bytes == 0U && candidate_functions.empty()) ||
            candidate_body_bytes > maximum_total_body_bytes - evidence.body_bytes ||
            evidence.recovered_target_count >= maximum_target_count) {
            ++evidence.rejected_target_count;
            continue;
        }

        const auto overlaps = [&](const core::AddressRange& candidate, const core::AddressRange& other) {
            return candidate.start.space == other.start.space && candidate.start.offset <= other.end.offset &&
                   other.start.offset <= candidate.end.offset;
        };
        bool has_overlap = std::ranges::any_of(candidate_ranges, [&](const DecodedRange& decoded_range) {
            const core::AddressRange candidate{core::Address{root.key.entry.space, decoded_range.start},
                                               core::Address{root.key.entry.space, decoded_range.end}};
            if (std::ranges::any_of(root.body.ranges(), [&](const auto& range) { return overlaps(candidate, range); }) ||
                std::ranges::any_of(evidence.decoded_blocks,
                                    [&](const auto& range) { return overlaps(candidate, range); }) ||
                std::ranges::any_of(evidence.functions, [&](const auto& function) {
                    return std::ranges::any_of(function.body.ranges(),
                                               [&](const auto& range) { return overlaps(candidate, range); });
                }))
                return true;
            return std::ranges::any_of(candidate_functions, [&](const auto& function) {
                return std::ranges::any_of(function.body.ranges(),
                                           [&](const auto& range) { return overlaps(candidate, range); });
            });
        });
        if (!has_overlap)
            has_overlap = std::ranges::any_of(candidate_functions, [&](const auto& candidate_function) {
                return std::ranges::any_of(candidate_function.body.ranges(), [&](const auto& candidate_range) {
                    if (std::ranges::any_of(root.body.ranges(),
                                            [&](const auto& range) { return overlaps(candidate_range, range); }) ||
                        std::ranges::any_of(evidence.decoded_blocks,
                                            [&](const auto& range) { return overlaps(candidate_range, range); }) ||
                        std::ranges::any_of(evidence.functions, [&](const auto& function) {
                            return std::ranges::any_of(function.body.ranges(),
                                                       [&](const auto& range) { return overlaps(candidate_range, range); });
                        }) ||
                        std::ranges::any_of(candidate_ranges, [&](const DecodedRange& range) {
                            const core::AddressRange decoded{core::Address{root.key.entry.space, range.start},
                                                             core::Address{root.key.entry.space, range.end}};
                            return overlaps(candidate_range, decoded);
                        }))
                        return true;
                    return std::ranges::any_of(candidate_functions, [&](const auto& other_function) {
                        if (other_function.key.entry == candidate_function.key.entry)
                            return false;
                        return std::ranges::any_of(other_function.body.ranges(),
                                                   [&](const auto& range) { return overlaps(candidate_range, range); });
                    });
                });
            });
        if (has_overlap) {
            ++evidence.rejected_target_count;
            continue;
        }

        std::ranges::sort(candidate_ranges, {}, &DecodedRange::start);
        for (const auto& range : candidate_ranges) {
            const core::AddressRange candidate{core::Address{root.key.entry.space, range.start},
                                               core::Address{root.key.entry.space, range.end}};
            evidence.decoded_blocks.push_back(candidate);
        }
        std::ranges::sort(evidence.decoded_blocks, {}, [](const auto& range) { return range.start.offset; });
        std::vector<core::AddressRange> merged_ranges;
        for (const auto& range : evidence.decoded_blocks) {
            if (!merged_ranges.empty() && merged_ranges.back().end.offset != std::numeric_limits<std::uint64_t>::max() &&
                merged_ranges.back().end.offset + 1U >= range.start.offset) {
                if (merged_ranges.back().end.offset < range.end.offset)
                    merged_ranges.back().end = range.end;
            } else {
                merged_ranges.push_back(range);
            }
        }
        evidence.decoded_blocks = std::move(merged_ranges);
        evidence.body_bytes += candidate_body_bytes;
        evidence.decoded_instruction_count += candidate_instruction_count;
        evidence.decoded_instruction_starts.insert(evidence.decoded_instruction_starts.end(),
                                                   candidate_instruction_starts.begin(),
                                                   candidate_instruction_starts.end());
        for (auto& candidate_function : candidate_functions) {
            selected_entries.insert(candidate_function.key.entry);
            evidence.functions.push_back(std::move(candidate_function));
        }
        for (auto& candidate_function : candidate_flow_functions) {
            if (evidence.child_flow_functions.size() >= 16U)
                break;
            if (std::ranges::none_of(evidence.child_flow_functions, [&](const auto& existing) {
                    return existing.key.entry == candidate_function.key.entry;
                }))
                evidence.child_flow_functions.push_back(std::move(candidate_function));
        }
        for (const auto& direct_tail_call : candidate_direct_tail_calls) {
            if (std::ranges::none_of(evidence.direct_tail_calls, [&](const auto& existing) {
                    return existing.branch_address == direct_tail_call.branch_address;
                }))
                evidence.direct_tail_calls.push_back(direct_tail_call);
        }
        for (const auto& stack_relay_call : candidate_stack_relay_calls) {
            if (std::ranges::none_of(evidence.stack_relay_calls, [&](const auto& existing) {
                    return existing.branch_address == stack_relay_call.branch_address;
                }))
                evidence.stack_relay_calls.push_back(stack_relay_call);
        }
        selected_block_entries.insert(target);
        ++evidence.recovered_target_count;
        if (candidate.from_jump_table)
            ++evidence.jump_table_target_recovered_count;
    }
    return evidence;
}

/// Identifies one bounded mask-indexed table of function pointers used by an indirect tail branch.
struct IndexedFunctionPointerTable {
    /// Address of the first pointer-sized table slot.
    std::uint64_t base_address{};
    /// Exact slot count proved by a power-of-two selector mask.
    std::size_t entry_count{};
    /// Address of the indirect branch that consumes one loaded table entry.
    std::uint64_t branch_address{};
    /// Mnemonic of the p-code instruction proving the branch is an indirect jump.
    std::string branch_mnemonic;
};

/// Holds bounded recognition stages so a failed table probe is observable without logging addresses or bytes.
struct IndexedFunctionPointerRecognition {
    /// Number of indirect branch operations found in decoded root instructions.
    std::size_t indirect_branch_count{};
    /// Number of loads proven to feed one of those indirect branches.
    std::size_t branch_loaded_value_count{};
    /// Number of branch-reaching loads whose address depends on a bounded selector mask.
    std::size_t masked_load_count{};
    /// Number of masked loads whose address also depends on a direct LEA table base.
    std::size_t table_base_match_count{};
};

/// Records whether indexed table evidence remained complete through memory reads and function validation.
struct IndexedTailDispatchEvidence {
    /// Recognition stages completed by low-level p-code analysis.
    IndexedFunctionPointerRecognition recognition;
    /// Whether the p-code pattern produced an exact bounded table shape.
    bool table_shape_recognized{};
    /// Whether the exact bounded table byte range was read successfully.
    bool table_memory_read_succeeded{};
    /// Whether the indirect branch address resolved to a persisted instruction snapshot.
    bool branch_instruction_found{};
    /// Bounded number of table entries derived from the selector mask.
    std::size_t table_entry_count{};
    /// Unique table entries resolved to project function snapshots.
    std::size_t target_function_count{};
    /// Whether every unique target passed the returning-function and ABI checks.
    bool complete_compatible_targets{};
    /// Exact slot order, including repeated destinations, used to restore selector arms in the second native pass.
    std::optional<recode::decompiler::JumpTableDescription> verified_table;
};

/// Finds the reaching p-code definition of a value and checks whether it depends on one exact source varnode.
/// @param operations Address-ordered p-code operations within the bounded function body.
/// @param before Exclusive operation position that bounds the backwards search.
/// @param value Current varnode whose reaching definition is followed.
/// @param source Exact value whose dependency is being tested.
/// @param visiting Values already followed on this path, used to stop cyclic register definitions.
/// @return True when the latest definition of `value` depends on `source` before the selected operation.
[[nodiscard]] bool pcode_value_depends_on(std::span<const core::PcodeOp* const> operations, std::size_t before,
                                          const core::StorageLocation& value,
                                          const core::StorageLocation& source,
                                          std::vector<core::StorageLocation>& visiting) {
    if (value == source)
        return true;
    if (std::ranges::find(visiting, value) != visiting.end())
        return false;
    visiting.push_back(value);
    for (std::size_t cursor = before; cursor > 0U; --cursor) {
        const auto& operation = *operations[cursor - 1U];
        if (!operation.output || *operation.output != value)
            continue;
        bool depends_on_source = false;
        for (const auto& input : operation.inputs)
            if (pcode_value_depends_on(operations, cursor - 1U, input, source, visiting)) {
                depends_on_source = true;
                break;
            }
        visiting.pop_back();
        return depends_on_source;
    }
    visiting.pop_back();
    return false;
}

/// Finds a direct table base, bounded index mask, indexed memory load, and consuming indirect branch.
/// @param instructions Decoded root-body instructions emitted by the first native decompilation pass.
/// @param recognition Optional bounded stage counters used to explain why a safe table could not be recovered.
/// @return Exact table shape only when its loaded value reaches an indirect branch and its mask bounds the index.
[[nodiscard]] std::optional<IndexedFunctionPointerTable> identify_indexed_function_pointer_table(
    std::span<const recode::decompiler::Instruction> instructions,
    IndexedFunctionPointerRecognition* recognition = nullptr) {
    std::vector<const core::PcodeOp*> operations;
    std::vector<std::uint64_t> operation_addresses;
    std::vector<const recode::decompiler::Instruction*> operation_instructions;
    std::vector<const recode::decompiler::Instruction*> ordered_instructions;
    ordered_instructions.reserve(instructions.size());
    for (const auto& instruction : instructions)
        ordered_instructions.push_back(std::addressof(instruction));
    std::ranges::sort(ordered_instructions, {}, [](const auto* instruction) { return instruction->address; });
    for (const auto* instruction : ordered_instructions) {
        for (const auto& operation : instruction->pcode) {
            operations.push_back(std::addressof(operation));
            operation_addresses.push_back(instruction->address);
            operation_instructions.push_back(instruction);
        }
    }

    std::vector<std::size_t> branch_operations;
    for (std::size_t index = 0; index < operations.size(); ++index)
        if (operations[index]->opcode == core::PcodeOpcode::branch_ind) {
            // A reused listing p-code snapshot may carry an empty decoded-flow field; BRANCHIND itself is the exact
            // control-transfer proof and survives that projection without guessing from its printed operands.
            branch_operations.push_back(index);
            if (recognition)
                ++recognition->indirect_branch_count;
        }
    if (branch_operations.empty())
        return std::nullopt;

    for (auto branch_iterator = branch_operations.rbegin(); branch_iterator != branch_operations.rend();
         ++branch_iterator) {
        const std::size_t branch_index = *branch_iterator;
        const auto& branch = *operations[branch_index];
        if (branch.inputs.empty())
            continue;
        for (std::size_t load_index = branch_index; load_index > 0U; --load_index) {
            const auto& load = *operations[load_index - 1U];
            if (load.opcode != core::PcodeOpcode::load || !load.output || load.inputs.empty())
                continue;
            std::vector<core::StorageLocation> branch_path;
            if (!pcode_value_depends_on(operations, branch_index, branch.inputs.front(), *load.output, branch_path))
                continue;
            if (recognition)
                ++recognition->branch_loaded_value_count;

            const auto& load_address = load.inputs.back();
            for (std::size_t mask_index = load_index - 1U; mask_index > 0U; --mask_index) {
                const auto& mask = *operations[mask_index - 1U];
                if (mask.opcode != core::PcodeOpcode::int_and || !mask.output || mask.inputs.size() != 2U)
                    continue;
                const auto constant = std::ranges::find_if(mask.inputs, [](const core::StorageLocation& input) {
                    return input.space.name() == "const";
                });
                if (constant == mask.inputs.end() || constant->offset >= 64U)
                    continue;
                const std::uint64_t entry_count = constant->offset + 1U;
                // A bounded mask gives an exact power-of-two extent; cap it to prevent table reads from becoming an
                // unbounded scan when arbitrary arithmetic constants happen to resemble selectors.
                if (entry_count < 2U || entry_count > 64U || !std::has_single_bit(entry_count))
                    continue;
                std::vector<core::StorageLocation> mask_path;
                if (!pcode_value_depends_on(operations, load_index - 1U, load_address, *mask.output, mask_path))
                    continue;
                if (recognition)
                    ++recognition->masked_load_count;

                for (std::size_t lea_index = load_index - 1U; lea_index > 0U; --lea_index) {
                    const auto* instruction = operation_instructions[lea_index - 1U];
                    if (!instruction ||
                        (instruction->mnemonic != "LEA" && instruction->mnemonic != "lea" &&
                         !instruction->assembly.starts_with("LEA ") && !instruction->assembly.starts_with("lea ")))
                        continue;
                    const auto& lea = *operations[lea_index - 1U];
                    if (lea.opcode != core::PcodeOpcode::copy || !lea.output ||
                        lea.output->space.name() != "register" || lea.inputs.size() != 1U ||
                        lea.inputs.front().space.name() != "const")
                        continue;
                    std::vector<core::StorageLocation> base_path;
                    if (!pcode_value_depends_on(operations, load_index - 1U, load_address, *lea.output, base_path))
                        continue;
                    if (recognition)
                        ++recognition->table_base_match_count;
                    return IndexedFunctionPointerTable{lea.inputs.front().offset,
                                                        static_cast<std::size_t>(entry_count),
                                                        operation_addresses[branch_index],
                                                        operation_instructions[branch_index]->mnemonic};
                }
            }
        }
    }
    return std::nullopt;
}

/// Resolves the exact bounded table discovered in p-code to returning function snapshots.
/// @param query Immutable project snapshot used to resolve the branch and table destinations.
/// @param memory Bounded project memory provider used to read the exact indexed table extent.
/// @param root Function whose first pass emitted the table-consuming indirect jump.
/// @param instructions First-pass root instructions used to establish table base, index mask, and data flow.
/// @param code_space Address space containing both the table destinations and function bodies.
/// @param fallback_transfer_candidates Bounded decoded transfers used when a snapshot has no listing rows.
/// @param pointer_size Pointer width in bytes; table decoding rejects widths unsupported by this reader.
/// @param evidence Bounded recognition and resolution stages recorded for request telemetry.
/// @return Complete compatible target functions, or an empty set when any table fact is incomplete or unsafe.
[[nodiscard]] std::vector<core::FunctionSnapshot> indexed_tail_dispatch_functions(
    const std::shared_ptr<const core::contracts::IProjectQuery>& query,
    const std::shared_ptr<const recode::decompiler::MemoryProvider>& memory, const core::FunctionSnapshot& root,
    std::span<const recode::decompiler::Instruction> instructions, const core::AddressSpaceId& code_space,
    std::span<const core::Instruction> fallback_transfer_candidates, std::uint32_t pointer_size,
    IndexedTailDispatchEvidence& evidence) {
    std::vector<core::FunctionSnapshot> result;
    if (!query || !memory || pointer_size == 0U || pointer_size > sizeof(std::uint64_t))
        return result;
    const auto table = identify_indexed_function_pointer_table(instructions, &evidence.recognition);
    if (table) {
        evidence.table_shape_recognized = true;
        evidence.table_entry_count = table->entry_count;
    }
    if (!table || table->entry_count > std::numeric_limits<std::size_t>::max() / pointer_size)
        return result;
    const std::size_t byte_count = table->entry_count * pointer_size;
    if (table->base_address > std::numeric_limits<std::uint64_t>::max() - (byte_count - 1U))
        return result;
    const auto bytes = memory->read(table->base_address, byte_count);
    if (!bytes || bytes->size() != byte_count)
        return result;
    evidence.table_memory_read_succeeded = true;

    const core::Address branch_address{code_space, table->branch_address};
    auto instruction = query->instruction_at(branch_address);
    if (!instruction) {
        const auto fallback_instruction = std::ranges::find(
            fallback_transfer_candidates, branch_address, [](const core::Instruction& candidate) {
                return candidate.key.address;
            });
        if (fallback_instruction != fallback_transfer_candidates.end())
            instruction = *fallback_instruction;
    }
    if (!instruction)
        return result;
    evidence.branch_instruction_found = true;
    // ContractPcodeProvider reuses stored low p-code without reconstructing optional decoded flow metadata, so the
    // proven BRANCHIND needs its flow kind restored only in this temporary validation snapshot.
    instruction->flow.kind = core::FlowKind::indirect_branch;
    if (!table->branch_mnemonic.empty())
        instruction->mnemonic = table->branch_mnemonic;
    std::vector<core::Reference> references;
    std::set<std::uint64_t> target_entries;
    std::vector<std::uint64_t> ordered_target_entries;
    ordered_target_entries.reserve(table->entry_count);
    for (std::size_t index = 0; index < table->entry_count; ++index) {
        std::uint64_t target_entry{};
        for (std::size_t byte = 0; byte < pointer_size; ++byte)
            target_entry |= static_cast<std::uint64_t>((*bytes)[index * pointer_size + byte]) << (byte * 8U);
        // Keep every selector slot in the override; duplicate destinations are distinct cases even though function
        // validation and child-body expansion operate on the unique destination set below.
        ordered_target_entries.push_back(target_entry);
        if (!target_entries.insert(target_entry).second)
            continue;
        core::Reference reference;
        reference.source = branch_address;
        reference.target = core::Address{code_space, target_entry};
        reference.kind = core::ReferenceKind::computed_jump;
        references.push_back(std::move(reference));
        if (auto target = query->function_at(core::Address{code_space, target_entry}))
            result.push_back(std::move(*target));
    }
    evidence.target_function_count = result.size();
    // The mask and bounded memory read prove the selector order, including duplicate slots. That proof is separate
    // from whether the destinations can safely be expanded as child function bodies: keep the exact table for the
    // native switch model even when ABI validation rejects one or more child snapshots.
    evidence.verified_table = recode::decompiler::JumpTableDescription{
        table->branch_address, std::move(ordered_target_entries), std::nullopt, 0U, 0U};
    evidence.complete_compatible_targets =
        has_compatible_indirect_tail_targets(root, *instruction, references, result, code_space);
    if (!evidence.complete_compatible_targets) {
        result.clear();
    }
    return result;
}

/// Determines whether a decoded flow kind can safely receive a Ghidra-style CALL_RETURN override.
/// @param kind Decoded flow classification from the canonical instruction listing.
/// @return True only for an unconditional direct branch, which is the sole direct transfer treated as a tail call.
[[nodiscard]] bool can_apply_direct_tail_call_override(core::FlowKind kind) noexcept {
    return kind == core::FlowKind::branch;
}

/// Identifies a complete one-instruction function whose only operation transfers to another function entry.
/// @param function Function snapshot whose bounded body defines the thunk boundary.
/// @param instruction Candidate transfer from that function.
/// @return True only when exact body metadata proves this is a single direct-JMP wrapper.
[[nodiscard]] bool is_exact_single_instruction_direct_tail_thunk(
    const core::FunctionSnapshot& function, const core::Instruction& instruction) noexcept {
    const auto& ranges = function.body.ranges();
    return ranges.size() == 1U && ranges.front().start == function.key.entry &&
           ranges.front().end.offset >= ranges.front().start.offset &&
           ranges.front().end.offset - ranges.front().start.offset + 1U == instruction.length &&
           function.instruction_starts.size() == 1U &&
           function.instruction_starts.front() == function.key.entry.offset &&
           instruction.key.address == function.key.entry && can_apply_direct_tail_call_override(instruction.flow.kind) &&
           instruction.flow.target.has_value();
}

/// Identifies the CFG no-op thunk whose computed branch should use the registered Windows call-fixup.
/// @param function Project function snapshot reached by one persisted computed-jump edge.
/// @return True only for the exact `_guard_dispatch_icall_nop` target identity.
[[nodiscard]] bool is_guard_dispatch_noop_function(const core::FunctionSnapshot& function) noexcept {
    return is_guard_dispatch_noop_name(function.name, function.namespace_name);
}

/// Checks whether an indirect JMP is the CFG no-op thunk's computed transfer.
/// @param instruction Persisted transfer whose native flow is considered for conversion.
/// @param target Function snapshot resolved at the exact computed destination.
/// @return True only for an unconditional indirect JMP to `_guard_dispatch_icall_nop`.
[[nodiscard]] bool is_guard_dispatch_noop_transfer(const core::Instruction& instruction,
                                                   const core::FunctionSnapshot& target) noexcept {
    return instruction.flow.kind == core::FlowKind::indirect_branch &&
           is_unconditional_jump_mnemonic(instruction.mnemonic) && is_guard_dispatch_noop_function(target);
}

/// Recognizes a small straight-line indirect tail transfer that Ghidra renders as a call.
/// @param root Function whose complete body is bounded to one small contiguous range.
/// @param instructions Bounded instruction snapshot already loaded for the root.
/// @param branch Candidate final indirect jump.
/// @return True only when a bounded linear body ends exactly at its sole indirect JMP.
[[nodiscard]] bool is_small_terminal_indirect_tail_transfer(
    const core::FunctionSnapshot& root, const std::vector<core::Instruction>& instructions,
    const core::Instruction& branch, bool include_non_returning_root = false) noexcept {
    const bool has_memory_indirect_operand =
        branch.mnemonic.find('[') != std::string::npos || branch.assembly.find('[') != std::string::npos ||
        std::ranges::any_of(branch.operands, [](const core::InstructionOperand& operand) {
            return operand.text.find('[') != std::string::npos;
        });
    const auto& ranges = root.body.ranges();
    if (ranges.size() != 1U || ranges.front().start != root.key.entry ||
        (!include_non_returning_root &&
         (root.no_return || (root.signature && root.signature->no_return))) ||
        ranges.front().end.offset < ranges.front().start.offset ||
        ranges.front().end.offset == std::numeric_limits<std::uint64_t>::max() ||
        ranges.front().end.offset - ranges.front().start.offset >= 80U || instructions.empty() ||
        instructions.size() > 16U ||
        instructions.back().key.address != branch.key.address ||
        branch.flow.kind != core::FlowKind::indirect_branch ||
        !is_unconditional_jump_mnemonic(branch.mnemonic) || !has_memory_indirect_operand)
        return false;

    std::uint64_t next_address = ranges.front().start.offset;
    std::size_t body_bytes{};
    for (std::size_t index = 0U; index < instructions.size(); ++index) {
        const auto& instruction = instructions[index];
        if (instruction.key.address.space != root.key.entry.space || instruction.key.address.offset != next_address ||
            instruction.length == 0U || instruction.length > 80U - body_bytes)
            return false;
        const bool returning_call =
            (instruction.flow.kind == core::FlowKind::call || instruction.flow.kind == core::FlowKind::indirect_call) &&
            instruction.flow.has_fallthrough;
        if (index + 1U != instructions.size() && instruction.flow.kind != core::FlowKind::none && !returning_call)
            return false;
        body_bytes += instruction.length;
        next_address += instruction.length;
    }
    const std::size_t declared_body_bytes =
        static_cast<std::size_t>(ranges.front().end.offset - ranges.front().start.offset + 1U);
    return body_bytes == declared_body_bytes && next_address == ranges.front().end.offset + 1U;
}

/// Decodes a positive x64 `SUB/ADD RSP, immediate` in its common short or long encoding.
/// @param instruction Stack-pointer adjustment candidate.
/// @param modrm_extension `0xEC` for SUB or `0xC4` for ADD.
/// @return The positive adjustment, or no value for any other encoding.
[[nodiscard]] std::optional<std::uint32_t> rsp_adjustment_immediate(const core::Instruction& instruction,
                                                                     std::uint8_t modrm_extension) noexcept {
    const auto bytes = instruction.bytes.view();
    if (bytes.size() == 4U && bytes[0] == 0x48U && bytes[1] == 0x83U && bytes[2] == modrm_extension &&
        bytes[3] != 0U && bytes[3] < 0x80U)
        return bytes[3];
    if (bytes.size() == 7U && bytes[0] == 0x48U && bytes[1] == 0x81U && bytes[2] == modrm_extension) {
        const std::uint32_t immediate = static_cast<std::uint32_t>(bytes[3]) |
                                        (static_cast<std::uint32_t>(bytes[4]) << 8U) |
                                        (static_cast<std::uint32_t>(bytes[5]) << 16U) |
                                        (static_cast<std::uint32_t>(bytes[6]) << 24U);
        if (immediate != 0U && immediate <= static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()))
            return immediate;
    }
    return std::nullopt;
}

/// Recognizes a bounded conditional tail call whose branch restores the exact entry stack allocation first.
/// @param root Function whose complete, small body contains both the tail-call path and a returning path.
/// @param instructions Bounded instruction snapshot already loaded for the root.
/// @param branch Candidate memory-indirect unconditional jump.
/// @return True only when a conditional path reaches `ADD RSP,N; JMP [memory]`, paired with entry `SUB RSP,N`,
///         while another path returns.
[[nodiscard]] bool is_epilogue_restored_conditional_indirect_tail_transfer(
    const core::FunctionSnapshot& root, const std::vector<core::Instruction>& instructions,
    const core::Instruction& branch) noexcept {
    const auto& ranges = root.body.ranges();
    if (ranges.size() != 1U || ranges.front().start != root.key.entry || root.no_return ||
        (root.signature && root.signature->no_return) || ranges.front().end.offset < ranges.front().start.offset ||
        ranges.front().end.offset == std::numeric_limits<std::uint64_t>::max() || instructions.size() < 5U ||
        instructions.size() > 16U || ranges.front().end.offset - ranges.front().start.offset >= 80U ||
        branch.flow.kind != core::FlowKind::indirect_branch || branch.flow.has_fallthrough ||
        !is_unconditional_jump_mnemonic(branch.mnemonic))
        return false;

    const bool has_memory_indirect_operand =
        branch.mnemonic.find('[') != std::string::npos || branch.assembly.find('[') != std::string::npos ||
        std::ranges::any_of(branch.operands, [](const core::InstructionOperand& operand) {
            return operand.text.find('[') != std::string::npos;
        });
    if (!has_memory_indirect_operand)
        return false;

    const auto allocation = rsp_adjustment_immediate(instructions.front(), 0xECU);
    if (instructions.front().key.address != root.key.entry || !allocation)
        return false;
    const auto branch_instruction = std::ranges::find(instructions, branch.key.address,
                                                       [](const core::Instruction& instruction) {
                                                           return instruction.key.address;
                                                       });
    if (branch_instruction == instructions.end())
        return false;
    const std::size_t branch_index = static_cast<std::size_t>(std::distance(instructions.begin(), branch_instruction));
    if (branch_index < 2U || branch_index >= instructions.size() - 1U)
        return false;

    std::uint64_t next_address = ranges.front().start.offset;
    std::size_t body_bytes{};
    bool has_conditional_path{};
    bool has_returning_path{};
    for (std::size_t index = 0U; index < instructions.size(); ++index) {
        const auto& instruction = instructions[index];
        if (instruction.key.address.space != root.key.entry.space || instruction.key.address.offset != next_address ||
            instruction.length == 0U || instruction.length > 80U - body_bytes)
            return false;
        if (index < instructions.size() - 1U && instruction.flow.kind == core::FlowKind::return_op)
            return false;
        if (instruction.flow.kind == core::FlowKind::conditional_branch && index < branch_index) {
            if (!instruction.flow.has_fallthrough || !instruction.flow.target ||
                instruction.flow.target->space != root.key.entry.space ||
                instruction.flow.target->offset != instructions[branch_index + 1U].key.address.offset)
                return false;
            has_conditional_path = true;
        } else if (index < branch_index && instruction.flow.kind != core::FlowKind::none &&
                   instruction.flow.kind != core::FlowKind::call &&
                   instruction.flow.kind != core::FlowKind::indirect_call) {
            return false;
        }
        if (instruction.flow.kind == core::FlowKind::return_op && index > branch_index)
            has_returning_path = true;
        if (index > 0U && index + 1U < branch_index) {
            const auto mentions_stack_pointer = [](std::string_view text) noexcept {
                return text.find("RSP") != std::string_view::npos || text.find("rsp") != std::string_view::npos ||
                       text.find("ESP") != std::string_view::npos || text.find("esp") != std::string_view::npos;
            };
            if (mentions_stack_pointer(instruction.mnemonic) || mentions_stack_pointer(instruction.assembly) ||
                std::ranges::any_of(instruction.operands, [&](const core::InstructionOperand& operand) {
                    return mentions_stack_pointer(operand.text);
                }))
                return false;
        }
        if (index != branch_index && instruction.flow.kind == core::FlowKind::indirect_branch)
            return false;
        if (index > branch_index && instruction.flow.kind != core::FlowKind::none &&
            instruction.flow.kind != core::FlowKind::return_op)
            return false;
        body_bytes += instruction.length;
        next_address += instruction.length;
    }
    const std::size_t declared_body_bytes =
        static_cast<std::size_t>(ranges.front().end.offset - ranges.front().start.offset + 1U);
    if (body_bytes != declared_body_bytes || next_address != ranges.front().end.offset + 1U ||
        !has_conditional_path || !has_returning_path ||
        instructions[branch_index - 1U].key.address.offset + instructions[branch_index - 1U].length !=
            branch.key.address.offset)
        return false;
    const auto restored_stack = rsp_adjustment_immediate(instructions[branch_index - 1U], 0xC4U);
    return restored_stack && *restored_stack == *allocation;
}

/// Reuses a fallback-decoded transfer when the persisted listing row lacks decoded flow classification.
/// @param root Function whose complete body is bounded to one small contiguous range.
/// @param listed_instructions Persisted listing rows for the root, when present.
/// @param fallback_instructions Complete small-body decode retained by the existing bounded fallback scan.
/// @param branch Candidate transfer from the persisted listing iteration.
/// @return True only when either representation proves the same terminal indirect tail jump.
[[nodiscard]] bool is_small_terminal_indirect_tail_transfer_with_fallback(
    const core::FunctionSnapshot& root, const std::vector<core::Instruction>& listed_instructions,
    const std::vector<core::Instruction>& fallback_instructions, const core::Instruction& branch,
    bool include_non_returning_root = false) noexcept {
    if (is_small_terminal_indirect_tail_transfer(root, listed_instructions, branch,
                                                 include_non_returning_root) ||
        is_epilogue_restored_conditional_indirect_tail_transfer(root, listed_instructions, branch))
        return true;
    // A fallback scan may fill an absent classification, or repair a direct-branch label that has no
    // concrete target even though the operand is memory-indirect. Do not let it override a conditional/call edge or
    // a direct jump with an exact target.
    const bool missing_flow_classification = branch.flow.kind == core::FlowKind::none;
    const bool has_memory_indirect_operand =
        branch.mnemonic.find('[') != std::string::npos || branch.assembly.find('[') != std::string::npos ||
        std::ranges::any_of(branch.operands, [](const core::InstructionOperand& operand) {
            return operand.text.find('[') != std::string::npos;
        });
    const bool unresolved_memory_jump = branch.flow.kind == core::FlowKind::branch && !branch.flow.target &&
                                        is_unconditional_jump_mnemonic(branch.mnemonic) &&
                                        has_memory_indirect_operand;
    const bool decoded_indirect_candidate = branch.flow.kind == core::FlowKind::indirect_branch &&
                                           is_unconditional_jump_mnemonic(branch.mnemonic) &&
                                           has_memory_indirect_operand;
    if ((!missing_flow_classification && !unresolved_memory_jump && !decoded_indirect_candidate) ||
        fallback_instructions.empty())
        return false;
    const auto decoded_branch = std::ranges::find(fallback_instructions, branch.key.address,
                                                 [](const core::Instruction& instruction) {
                                                     return instruction.key.address;
                                                 });
    return decoded_branch != fallback_instructions.end() &&
           (is_small_terminal_indirect_tail_transfer(root, fallback_instructions, *decoded_branch,
                                                     include_non_returning_root) ||
            is_epilogue_restored_conditional_indirect_tail_transfer(root, fallback_instructions, *decoded_branch));
}

/// Supplies root-scoped CALL_RETURN overrides for exact unconditional tail transfers and verified IAT tail jumps.
/// Conditional branches remain conditional even when their destination is another function entry, because changing
/// their flow class would make the native decompiler apply a call override to a CBRANCH.
class QueryFlowProvider final : public recode::decompiler::FlowProvider {
public:
    /// Retains the immutable query and root-scoped import evidence used to construct overrides.
    /// @param query Project view used to resolve known callees.
    /// @param address_space Code address space interpreted by native decompiler providers.
    /// @param root Function snapshot whose body determines the in-scope flow overrides.
    /// @param imported_tail_calls Root-bounded mappings from indirect jump sites to exact PE import slots.
    /// @param instruction_cache Request-local listing snapshots shared with the symbol and function providers.
    /// @param guard_dispatch_fixup_enabled Whether this request registered the Windows x64 dispatcher call-fixup.
    QueryFlowProvider(std::shared_ptr<const core::contracts::IProjectQuery> query, core::AddressSpaceId address_space,
                      core::FunctionSnapshot root,
                      std::shared_ptr<const QueryImportedTailCallProvider> imported_tail_calls = {},
                      std::shared_ptr<QueryInstructionSnapshotCache> instruction_cache = {},
                      bool guard_dispatch_fixup_enabled = false)
        : query_(std::move(query)), address_space_(std::move(address_space)), root_(std::move(root)),
          imported_tail_calls_(std::move(imported_tail_calls)),
          instruction_cache_(instruction_cache ? std::move(instruction_cache)
                                               : std::make_shared<QueryInstructionSnapshotCache>(query_)),
          guard_dispatch_fixup_enabled_(guard_dispatch_fixup_enabled) {}

    /// Replaces a deduplicated imported-reference table with a complete, bounds-checked selector slot sequence.
    /// @param table Verified table recovered from bounded p-code and project memory for the captured root.
    void set_verified_jump_table(recode::decompiler::JumpTableDescription table) {
        verified_jump_table_ = std::move(table);
    }

    /// Carries a verified small child-function indirect tail into the expanded root's provider description.
    /// @param function Exact child snapshot selected by bounded out-of-body recovery.
    void include_recovered_child_function(const core::FunctionSnapshot& function) {
        constexpr std::size_t maximum_recovered_child_flow_functions = 16U;
        if (!query_ || recovered_child_flow_function_count_ >= maximum_recovered_child_flow_functions ||
            function.external || function.key.entry.space != address_space_ || function.key.entry == root_.key.entry ||
            function.no_return || (function.signature && function.signature->no_return) ||
            recovered_child_flow_function_entries_.contains(function.key.entry))
            return;
        const auto& ranges = function.body.ranges();
        if (ranges.size() != 1U || ranges.front().start != function.key.entry ||
            ranges.front().end.offset < ranges.front().start.offset ||
            ranges.front().end.offset - ranges.front().start.offset >= 80U ||
            function.instruction_starts.size() > 16U)
            return;
        ++recovered_child_flow_function_count_;
        recovered_child_flow_function_entries_.insert(function.key.entry);

        const auto child_flow = flow_at(function.key.entry.offset);
        if (!child_flow)
            return;
        for (const auto& target : child_flow->indirect_call_targets) {
            const bool has_callreturn_override = std::ranges::any_of(
                child_flow->flow_overrides, [&](const auto& flow_override) {
                    return flow_override.address == target.call_address && flow_override.type == "callreturn";
                });
            if (!has_callreturn_override ||
                !ranges.front().contains(core::Address{address_space_, target.call_address}) ||
                std::ranges::any_of(recovered_child_indirect_tails_, [&](const auto& existing) {
                    return existing.call_address == target.call_address;
                }))
                continue;
            recovered_child_indirect_tails_.push_back(target);
            if (std::ranges::none_of(recovered_child_flow_overrides_, [&](const auto& existing) {
                    return existing.address == target.call_address && existing.type == "callreturn";
                })) {
                recovered_child_flow_overrides_.push_back(
                    recode::decompiler::FlowOverrideDescription{target.call_address, "callreturn"});
                recovered_child_callreturn_override_count_.fetch_add(1U, std::memory_order_relaxed);
            }
        }
        for (const auto& flow_override : child_flow->flow_overrides) {
            if (flow_override.type != "callreturn" ||
                !ranges.front().contains(core::Address{address_space_, flow_override.address}) ||
                std::ranges::any_of(child_flow->indirect_call_targets, [&](const auto& target) {
                    return target.call_address == flow_override.address;
                }) ||
                std::ranges::any_of(recovered_child_flow_overrides_, [&](const auto& existing) {
                    return existing.address == flow_override.address && existing.type == "callreturn";
                }))
                continue;
            recovered_child_flow_overrides_.push_back(flow_override);
            recovered_child_callreturn_override_count_.fetch_add(1U, std::memory_order_relaxed);
        }
    }

    /// Marks a recovered JMP as a returning call to its exact project function target.
    /// @param tail_call Verified branch site and exact local target. The site must be present in the native body.
    void include_recovered_direct_tail_call(const RecoveredDirectTailCallSite& tail_call) {
        if (!query_ || tail_call.target.space != address_space_)
            return;
        const auto callee = query_->function_at(tail_call.target);
        if (!callee || callee->external || callee->key.entry != tail_call.target || callee->body.empty() ||
            std::ranges::any_of(recovered_child_flow_overrides_, [&](const auto& existing) {
                return existing.address == tail_call.branch_address && existing.type == "callreturn";
            }))
            return;
        recovered_child_flow_overrides_.push_back(
            recode::decompiler::FlowOverrideDescription{tail_call.branch_address, "callreturn"});
        recovered_child_callreturn_override_count_.fetch_add(1U, std::memory_order_relaxed);
    }

    /// Marks a verified terminal stack-relay branch as an indirect CALL_RETURN in the expanded root.
    /// @param tail_call Bounded cross-edge site matching the exact stack-restore and stack-indirect-jump encoding.
    void include_recovered_stack_relay_call(const RecoveredStackRelayCallSite& tail_call) {
        if (!query_ ||
            std::ranges::any_of(recovered_child_flow_overrides_, [&](const auto& existing) {
                return existing.address == tail_call.branch_address && existing.type == "callreturn";
            }))
            return;
        recovered_child_flow_overrides_.push_back(
            recode::decompiler::FlowOverrideDescription{tail_call.branch_address, "callreturn"});
        recovered_child_callreturn_override_count_.fetch_add(1U, std::memory_order_relaxed);
    }

    /// Returns call corrections and persisted computed-jump tables for one exact function body.
    /// @param address Function entry queried by the native flow loader.
    /// @return Root-scoped call targets and CALL_RETURN overrides, or no value when none apply.
    [[nodiscard]] std::optional<recode::decompiler::FlowDescription> flow_at(std::uint64_t address) const override {
        const bool is_request_root = root_.key.entry.space == address_space_ && root_.key.entry.offset == address;
        const auto root = is_request_root ? std::optional{root_}
                          : query_      ? query_->function_at(core::Address{address_space_, address})
                                        : std::nullopt;
        if (!root)
            return std::nullopt;
        recode::decompiler::FlowDescription description;
        if (query_) {
            const bool root_is_non_returning = root->no_return || (root->signature && root->signature->no_return);
            const std::string_view small_indirect_tail_flow_override =
                root_is_non_returning ? "call" : "callreturn";
            const auto root_instructions = instruction_cache_->instructions_for(*root);
            if (!root_instructions && !is_listing_cache_pressure(root_instructions.error()))
                throw_listing_query_error("Unable to query decompiler flow instructions", root_instructions.error());
            const auto consider_direct_tail = [&](const core::Instruction& instruction) {
                if (instruction.flow.kind == core::FlowKind::indirect_branch ||
                    instruction.flow.kind == core::FlowKind::indirect_call) {
                    indirect_transfer_skipped_count_.fetch_add(1U, std::memory_order_relaxed);
                    return;
                }
                // Preserve Jcc as a conditional edge even when its destination is another function entry.
                if (!can_apply_direct_tail_call_override(instruction.flow.kind))
                    return;
                direct_jump_candidate_count_.fetch_add(1U, std::memory_order_relaxed);
                if (!instruction.flow.target) {
                    missing_target_count_.fetch_add(1U, std::memory_order_relaxed);
                    return;
                }
                if (*instruction.flow.target == root->key.entry) {
                    root_recursion_skipped_count_.fetch_add(1U, std::memory_order_relaxed);
                    return;
                }
                const auto target_function = query_->function_at(*instruction.flow.target);
                if (target_function) {
                    if (!is_exact_single_instruction_direct_tail_thunk(*root, instruction)) {
                        // Keep tail transfers inside ordinary functions as calls. A complete one-instruction local
                        // wrapper is different: Ghidra follows that branch into the exact callee body, so leave the
                        // branch intact and let bounded child-body recovery reproduce the wrapper's expanded body.
                        description.flow_overrides.push_back(recode::decompiler::FlowOverrideDescription{
                            instruction.key.address.offset, "callreturn"});
                        accepted_override_count_.fetch_add(1U, std::memory_order_relaxed);
                    }
                } else {
                    unknown_function_target_count_.fetch_add(1U, std::memory_order_relaxed);
                }
            };
            const auto is_small_indirect_tail = [&](const core::Instruction& instruction) {
                static const std::vector<core::Instruction> no_instructions;
                const auto& listed_body = root_instructions && *root_instructions ? **root_instructions
                                                                                   : no_instructions;
                // The fallback scan belongs only to the original request root. Exact child functions reached while
                // expanding an out-of-body edge use their own persisted listing rows and must not borrow root bytes.
                const auto& fallback_body = is_request_root && imported_tail_calls_
                                                ? imported_tail_calls_->fallback_small_body_instructions()
                                                : no_instructions;
                return is_small_terminal_indirect_tail_transfer_with_fallback(
                    *root, listed_body, fallback_body, instruction, root_is_non_returning);
            };
            const auto append_computed_branch = [&](const core::Instruction& instruction,
                                                    const std::vector<core::Address>& targets) {
                if (guard_dispatch_fixup_enabled_ && targets.size() == 1U) {
                    const auto target = query_->function_at(targets.front());
                    if (target && is_guard_dispatch_noop_transfer(instruction, *target)) {
                        // Ghidra's x86-64 Windows callfixup models this dispatcher JMP as a returning indirect call;
                        // treating the named one-byte no-op target as a jump-table arm creates false out-of-bounds flow.
                        description.indirect_call_targets.push_back(recode::decompiler::IndirectCallTargetDescription{
                            instruction.key.address.offset, targets.front().offset});
                        description.flow_overrides.push_back(recode::decompiler::FlowOverrideDescription{
                            instruction.key.address.offset, "callreturn"});
                        guard_dispatch_noop_callreturn_count_.fetch_add(1U, std::memory_order_relaxed);
                        return;
                    }
                }
                if (targets.size() == 1U && !root->body.contains(targets.front()) &&
                    is_small_indirect_tail(instruction)) {
                    // Ghidra renders a bounded straight-line indirect tail transfer as a call, including inside an
                    // exact child function reached during root expansion. Leaving the target as a one-arm jump table
                    // can make the native second pass absorb that callee body into the root.
                    description.indirect_call_targets.push_back(recode::decompiler::IndirectCallTargetDescription{
                        instruction.key.address.offset, targets.front().offset});
                    description.flow_overrides.push_back(recode::decompiler::FlowOverrideDescription{
                        instruction.key.address.offset, std::string{small_indirect_tail_flow_override}});
                    small_terminal_indirect_tail_callreturn_count_.fetch_add(1U, std::memory_order_relaxed);
                    return;
                }
                std::vector<std::uint64_t> target_offsets;
                target_offsets.reserve(targets.size());
                for (const auto& target : targets)
                    target_offsets.push_back(target.offset);
                description.jump_tables.push_back(recode::decompiler::JumpTableDescription{
                    instruction.key.address.offset, std::move(target_offsets), std::nullopt, 0U, 0U});
            };
            const bool root_has_fallback_transfers =
                is_request_root && imported_tail_calls_ &&
                root->instruction_starts.empty() &&
                !imported_tail_calls_->fallback_transfer_candidates().empty();
            std::vector<std::uint64_t> root_stack_relay_call_sites;
            if (root_has_fallback_transfers && root_instructions && !(*root_instructions)->empty()) {
                // The byte-backed fallback scan supplements a sparse listing, but must not bypass exact terminal
                // stack-relay classification already proven by adjacent persisted instruction bytes.
                const FunctionInstructionStartLookup root_instruction_starts{root->instruction_starts};
                for (const auto& instruction : **root_instructions) {
                    if (!root->instruction_starts.empty() &&
                        !root_instruction_starts.contains(instruction.key.address.offset))
                        continue;
                    if (!is_terminal_root_stack_relay_call(*root, **root_instructions, instruction))
                        continue;
                    description.flow_overrides.push_back(
                        recode::decompiler::FlowOverrideDescription{instruction.key.address.offset, "callreturn"});
                    root_stack_relay_call_sites.push_back(instruction.key.address.offset);
                    root_stack_relay_callreturn_count_.fetch_add(1U, std::memory_order_relaxed);
                }
                std::ranges::sort(root_stack_relay_call_sites);
            }
            if (root_instructions && !(*root_instructions)->empty() && !root_has_fallback_transfers) {
                const FunctionInstructionStartLookup root_instruction_starts{root->instruction_starts};
                for (const auto& instruction : **root_instructions) {
                    if (!root->instruction_starts.empty() &&
                        !root_instruction_starts.contains(instruction.key.address.offset))
                        continue;
                    if (is_terminal_root_stack_relay_call(*root, **root_instructions, instruction)) {
                        // Exact terminal stack relays are opaque returning transfers in Ghidra too. Keep the indirect
                        // call dynamic instead of turning persisted candidate destinations into a switch/jump table.
                        description.flow_overrides.push_back(
                            recode::decompiler::FlowOverrideDescription{instruction.key.address.offset, "callreturn"});
                        root_stack_relay_callreturn_count_.fetch_add(1U, std::memory_order_relaxed);
                        continue;
                    }
                    consider_direct_tail(instruction);
                    if (instruction.flow.kind != core::FlowKind::indirect_branch &&
                        (instruction.flow.target || !is_unconditional_jump_mnemonic(instruction.mnemonic)))
                        continue;
                    const auto targets = project_computed_branch_targets(*query_, instruction, address_space_);
                    if (!targets)
                        throw_listing_query_error("Unable to query computed branch targets", targets.error());
                    if (targets->empty()) {
                        if (is_small_indirect_tail(instruction)) {
                            // A terminal memory-indirect JMP with no persisted target is still an opaque tail call,
                            // including when its small exact body is borrowed by a recovered root.
                            description.flow_overrides.push_back(recode::decompiler::FlowOverrideDescription{
                                instruction.key.address.offset, std::string{small_indirect_tail_flow_override}});
                            small_terminal_indirect_tail_callreturn_count_.fetch_add(1U,
                                                                                     std::memory_order_relaxed);
                        }
                        continue;
                    }
                    append_computed_branch(instruction, *targets);
                }
            } else if (is_request_root && imported_tail_calls_) {
                // Reuse the bounded byte scan when Listing scopes are empty or instruction boundaries are missing.
                // A non-empty partial listing is not authoritative: a
                // truncated UNKNOWN row can hide the exact branch that the bounded byte scan decoded.
                for (const auto& instruction : imported_tail_calls_->fallback_transfer_candidates())
                    consider_direct_tail(instruction);
                for (const auto& instruction : imported_tail_calls_->fallback_transfer_candidates()) {
                    if (std::ranges::binary_search(root_stack_relay_call_sites,
                                                   instruction.key.address.offset))
                        continue;
                    if (instruction.flow.kind != core::FlowKind::indirect_branch &&
                        !is_unconditional_jump_mnemonic(instruction.mnemonic))
                        continue;
                    const auto targets = project_computed_branch_targets(*query_, instruction, address_space_);
                    if (!targets)
                        throw_listing_query_error("Unable to query fallback computed branch targets", targets.error());
                    if (targets->empty()) {
                        if (is_small_indirect_tail(instruction)) {
                            // A no-return wrapper still needs CALLIND semantics, but it must not gain a
                            // synthetic return edge from CALL_RETURN.
                            description.flow_overrides.push_back(recode::decompiler::FlowOverrideDescription{
                                instruction.key.address.offset, std::string{small_indirect_tail_flow_override}});
                            small_terminal_indirect_tail_callreturn_count_.fetch_add(1U,
                                                                                     std::memory_order_relaxed);
                        }
                        continue;
                    }
                    append_computed_branch(instruction, *targets);
                }
            }
        }
        // A JMP through a PE IAT slot is a tail call: converting it to CALL_RETURN gives the native analyzer a
        // returning call edge while preserving the machine-level transfer at the wrapper's end.
        if (is_request_root && imported_tail_calls_) {
            for (const auto& target : imported_tail_calls_->targets()) {
                description.indirect_call_targets.push_back(recode::decompiler::IndirectCallTargetDescription{
                    target.call_address, target.imported_symbol.address->offset});
                description.flow_overrides.push_back(
                    recode::decompiler::FlowOverrideDescription{target.call_address, "callreturn"});
            }
            // CALLIND through an exact imported slot is named without changing its machine flow. In particular,
            // no-return is carried by the prototype provider, while returning calls retain their call-site CFG.
            for (const auto& target : imported_tail_calls_->indirect_calls())
                description.indirect_call_targets.push_back(recode::decompiler::IndirectCallTargetDescription{
                    target.call_address, target.imported_symbol.address->offset});
            // An exact BRANCHIND to an IAT slot is a terminal API transfer for that control-flow arm; restoring its
            // symbol and API ABI lets the printer retain every live argument and the returned value.
            for (const auto& target : imported_tail_calls_->branch_calls()) {
                description.indirect_call_targets.push_back(recode::decompiler::IndirectCallTargetDescription{
                    target.call_address, target.imported_symbol.address->offset});
                description.flow_overrides.push_back(
                    recode::decompiler::FlowOverrideDescription{target.call_address, "callreturn"});
            }
        }
        if (is_request_root && verified_jump_table_) {
            // Persisted references are unique edges, while switch selectors may have repeated table slots. Replace
            // only this branch's approximate table so the native second pass restores every proven selector arm.
            std::erase_if(description.jump_tables, [&](const auto& table) {
                return table.branch_address == verified_jump_table_->branch_address;
            });
            description.jump_tables.push_back(*verified_jump_table_);
        }
        if (is_request_root) {
            for (const auto& target : recovered_child_indirect_tails_) {
                if (std::ranges::none_of(description.indirect_call_targets, [&](const auto& existing) {
                        return existing.call_address == target.call_address;
                    }))
                    description.indirect_call_targets.push_back(target);
                if (std::ranges::none_of(description.flow_overrides, [&](const auto& existing) {
                        return existing.address == target.call_address && existing.type == "callreturn";
                    }))
                    description.flow_overrides.push_back(
                        recode::decompiler::FlowOverrideDescription{target.call_address, "callreturn"});
            }
            for (const auto& flow_override : recovered_child_flow_overrides_)
                if (std::ranges::none_of(description.flow_overrides, [&](const auto& existing) {
                        return existing.address == flow_override.address && existing.type == flow_override.type;
                    }))
                    description.flow_overrides.push_back(flow_override);
        }
        return description.flow_overrides.empty() && description.indirect_call_targets.empty() &&
                       description.jump_tables.empty()
                   ? std::nullopt
                   : std::optional{std::move(description)};
    }

    /// Returns the bounded decisions made while constructing project-derived call-return overrides.
    /// @return Candidate, accepted, and excluded target counts for this request.
    [[nodiscard]] FlowProviderStatistics statistics() const noexcept {
        return FlowProviderStatistics{direct_jump_candidate_count_.load(std::memory_order_relaxed),
                                      accepted_override_count_.load(std::memory_order_relaxed),
                                      indirect_transfer_skipped_count_.load(std::memory_order_relaxed),
                                      missing_target_count_.load(std::memory_order_relaxed),
                                      root_recursion_skipped_count_.load(std::memory_order_relaxed),
                                      unknown_function_target_count_.load(std::memory_order_relaxed),
                                      guard_dispatch_noop_callreturn_count_.load(std::memory_order_relaxed),
                                      small_terminal_indirect_tail_callreturn_count_.load(std::memory_order_relaxed),
                                      root_stack_relay_callreturn_count_.load(std::memory_order_relaxed),
                                      recovered_child_callreturn_override_count_.load(std::memory_order_relaxed)};
    }

private:
    /// Direct jump instructions considered for CALL_RETURN substitution.
    mutable std::atomic<std::uint64_t> direct_jump_candidate_count_{};
    /// Project-known function targets accepted as CALL_RETURN overrides.
    mutable std::atomic<std::uint64_t> accepted_override_count_{};
    /// Indirect transfers excluded before target lookup.
    mutable std::atomic<std::uint64_t> indirect_transfer_skipped_count_{};
    /// Direct jump candidates without a recoverable target.
    mutable std::atomic<std::uint64_t> missing_target_count_{};
    /// Root recursion edges excluded to prevent self-call misclassification.
    mutable std::atomic<std::uint64_t> root_recursion_skipped_count_{};
    /// Direct targets that do not name known project functions.
    mutable std::atomic<std::uint64_t> unknown_function_target_count_{};
    /// Exact CFG no-op branch rewrites accepted by this request.
    mutable std::atomic<std::uint64_t> guard_dispatch_noop_callreturn_count_{};
    /// Exact small indirect tail-wrapper rewrites accepted by this request.
    mutable std::atomic<std::uint64_t> small_terminal_indirect_tail_callreturn_count_{};
    /// Exact terminal root stack-relay indirect jumps rewritten as returning calls.
    mutable std::atomic<std::uint64_t> root_stack_relay_callreturn_count_{};
    /// Small exact child functions checked for call-return flow before the expanded root pass.
    std::size_t recovered_child_flow_function_count_{};
    /// Prevent duplicate owner snapshots from consuming the bounded child-flow inspection budget.
    std::set<core::Address> recovered_child_flow_function_entries_;
    /// Child call targets whose call-return edge belongs to a root's bounded expanded body.
    std::vector<recode::decompiler::IndirectCallTargetDescription> recovered_child_indirect_tails_;
    /// Targetless child call-return edges copied with their recovered small-body provenance.
    std::vector<recode::decompiler::FlowOverrideDescription> recovered_child_flow_overrides_;
    /// Recovered child call-return edges added to the expanded root's flow description.
    mutable std::atomic<std::uint64_t> recovered_child_callreturn_override_count_{};
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    core::AddressSpaceId address_space_;
    core::FunctionSnapshot root_;
    /// Immutable import evidence is only applied to the captured root, never another function's same query.
    std::shared_ptr<const QueryImportedTailCallProvider> imported_tail_calls_;
    /// Request-local cache prevents repeated object-store range reads for one body across providers.
    std::shared_ptr<QueryInstructionSnapshotCache> instruction_cache_;

    /// Exact mask-bounded table slots installed between first and second native decompilation passes.
    std::optional<recode::decompiler::JumpTableDescription> verified_jump_table_;
    /// Gates the Windows-specific CFG rewrite on registration of the matching architecture call-fixup.
    bool guard_dispatch_fixup_enabled_{};
};

/// Adapts project query/memory values to the native decompiler provider frontend.
class DecompilerService final : public core::contracts::IDecompiler {
public:
    /// Constructs a synchronous native decompiler over immutable project providers.
    /// @param sla_path Architecture specification resource required by the native frontend.
    /// @param query Revision-pinned project facts used to resolve immutable native inputs.
    /// @param memory Read-only image memory provider used during flow and SSA analysis.
    /// @param cpp_features_enabled Enables C++-specific native printing for project runtime sources; defaults off.
    DecompilerService(std::filesystem::path sla_path, std::shared_ptr<const core::contracts::IProjectQuery> query,
                      std::shared_ptr<const core::contracts::IMemoryProvider> memory,
                      bool cpp_features_enabled = false)
        : sla_path_(std::move(sla_path)), query_(std::move(query)), memory_(std::move(memory)),
          cpp_features_enabled_(cpp_features_enabled) {
    }

    /// Runs the existing native flow/SSA/C printer pipeline synchronously.
    /// @param request Exact function snapshot and provider overrides captured for this decompilation.
    /// @return Complete native decompilation, listing fallback, or a diagnostic when neither path can run.
    [[nodiscard]] core::Result<core::Decompilation>
    decompile_now(const core::contracts::DecompileRequest& request) override {
        const auto function_id = request.function.key.entity.value();
        const auto function_address = static_cast<std::int64_t>(request.function.key.entry.offset);
        telemetry::Span span{"decompiler.request", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "decompiler"};
        span.attribute("recode.function.id", function_id);
        span.attribute("recode.function.address", function_address);
        span.attribute("recode.function.address_hex", hex_offset(request.function.key.entry.offset));
        span.attribute("recode.function.address_readable",
                       request.function.key.entry.space.name() + ":" + hex_offset(request.function.key.entry.offset));
        span.attribute("recode.decompiler.requested_text", request.include_text);
        span.attribute("recode.decompiler.requested_control_flow", request.include_control_flow);
        span.attribute("recode.decompiler.requested_provenance", true);
        span.attribute("recode.decompiler.requested_markup", true);
        span.attribute("recode.decompiler.requested_signature", false);
        span.attribute("recode.decompiler.body_range_count",
                       static_cast<std::int64_t>(request.function.body.ranges().size()));
        span.attribute("recode.decompiler.instruction_start_count",
                       static_cast<std::int64_t>(request.function.instruction_starts.size()));
        std::uint64_t requested_body_bytes{};
        bool requested_body_bytes_overflow{};
        for (const auto& range : request.function.body.ranges()) {
            if (range.end.offset < range.start.offset) {
                requested_body_bytes_overflow = true;
                continue;
            }
            const std::uint64_t difference = range.end.offset - range.start.offset;
            if (difference == std::numeric_limits<std::uint64_t>::max() ||
                requested_body_bytes > std::numeric_limits<std::uint64_t>::max() - (difference + 1U)) {
                requested_body_bytes = std::numeric_limits<std::uint64_t>::max();
                requested_body_bytes_overflow = true;
            } else if (!requested_body_bytes_overflow) {
                requested_body_bytes += difference + 1U;
            }
        }
        const auto bounded_body_bytes = std::min<std::uint64_t>(
            requested_body_bytes, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()));
        span.attribute("recode.decompiler.body_byte_count", static_cast<std::int64_t>(bounded_body_bytes));
        span.attribute("recode.decompiler.body_byte_count_saturated",
                       requested_body_bytes_overflow || bounded_body_bytes != requested_body_bytes);
        span.attribute("recode.decompiler.provider.memory_present",
                       request.providers.memory != nullptr || memory_ != nullptr);
        span.attribute("recode.decompiler.provider.pcode_present", request.providers.pcode != nullptr);
        span.attribute("recode.decompiler.provider.architecture_present", request.providers.architecture != nullptr);
        span.attribute("recode.decompiler.provider.project_present",
                       request.providers.project != nullptr || query_ != nullptr);
        span.attribute("recode.decompiler.provider.requested_decoder_present", request.providers.pcode != nullptr);
        span.attribute("recode.decompiler.provider.requested_memory_present",
                       request.providers.memory != nullptr || memory_ != nullptr);
        span.attribute("recode.decompiler.provider.requested_project_present",
                       request.providers.project != nullptr || query_ != nullptr);
        span.attribute("recode.decompiler.provider.symbols_via_project_query",
                       request.providers.project != nullptr || query_ != nullptr);
        span.attribute("recode.decompiler.provider.types_via_project_query",
                       request.providers.project != nullptr || query_ != nullptr);
        if (request.providers.architecture) {
            const auto& architecture = *request.providers.architecture;
            span.attribute("recode.decompiler.architecture.language_id", architecture.language_id.substr(0, 128));
            span.attribute("recode.decompiler.architecture.compiler_spec_id",
                           architecture.compiler_spec_id.substr(0, 128));
            span.attribute("recode.decompiler.architecture.architecture_id",
                           architecture.architecture_id.substr(0, 128));
            span.attribute("recode.decompiler.architecture.code_space", architecture.code_space.name());
            span.attribute("recode.decompiler.architecture.data_space", architecture.data_space.name());
            span.attribute("recode.decompiler.architecture.pointer_size",
                           static_cast<std::int64_t>(architecture.pointer_size));
            span.attribute("recode.decompiler.architecture.register_count",
                           static_cast<std::int64_t>(architecture.registers.size()));
            span.attribute("recode.decompiler.architecture.space_count",
                           static_cast<std::int64_t>(architecture.spaces.size()));
            span.attribute("recode.decompiler.architecture.big_endian", architecture.big_endian);
        }
        const bool metric_architecture_selected =
            request.providers.architecture && !request.providers.architecture->registers.empty();
        if (!metric_architecture_selected)
            span.attribute("recode.decompiler.architecture.name", "x86_64");
        span.attribute("recode.decompiler.requested_artifacts",
                       request.include_text ? "c_source,high_pcode,raw_instructions" : "high_pcode,raw_instructions");
        // Keep request validation errors useful without logging binary or provider payloads.
        telemetry::RequiredErrorCaptureScope request_required_error_capture;
        const auto log_failure = [&](std::string_view error_code) {
            telemetry::log_required(telemetry::Severity::error, "decompiler", "Decompilation could not start",
                                    std::array{telemetry::Field{"recode.diagnostic.code", std::string{error_code}},
                                               telemetry::Field{"recode.diagnostic.severity", std::string{"ERROR"}},
                                               telemetry::Field{"recode.function.id", function_id},
                                               telemetry::Field{"recode.function.address_hex",
                                                                hex_offset(request.function.key.entry.offset)}});
        };
        // A returned listing fallback is a degraded domain result, distinct from a failed RPC request.
        std::string exception_stage{"request_setup"};
        std::shared_ptr<const core::contracts::IProjectQuery> provider_project;
        std::shared_ptr<QueryInstructionSnapshotCache> instruction_snapshot_cache;
        const auto fallback_after_native_failure = [&](std::string diagnostic, std::string_view failure_stage,
                                                       std::string_view exception_class) {
            auto result = fallback(request, provider_project, instruction_snapshot_cache, std::move(diagnostic));
            const bool fallback_returned = static_cast<bool>(result);
            span.event("native_decompiler_failed");
            span.attribute("recode.decompiler.failure_stage", failure_stage);
            span.attribute("recode.decompiler.exception_stage", exception_stage);
            span.attribute("recode.decompiler.fallback", fallback_returned);
            if (fallback_returned) {
                span.attribute("recode.decompiler.output_status", "failed");
                span.result("fallback");
            } else {
                span.fail("Native decompilation and listing fallback both failed");
            }
            const bool unexpected_native_failure = failure_stage == "exception" || failure_stage == "unknown";
            const auto severity = fallback_returned && request_required_error_capture.observed()
                                      ? telemetry::Severity::warning
                                      : telemetry::Severity::error;
            const std::string_view message =
                fallback_returned ? (unexpected_native_failure
                                         ? "Unexpected native failure; listing fallback returned with failed status"
                                         : "Native decompilation failed; listing fallback returned with failed status")
                                  : "Native decompilation and listing fallback both failed";
            const std::string user_diagnostic = result && !result->diagnostics.empty()
                                                    ? result->diagnostics.front().message
                                                    : message.data();
            const std::array diagnostic_fields{
                telemetry::Field{"recode.diagnostic.code",
                                 fallback_returned ? std::string{"native_decompilation_failed_with_fallback"}
                                                   : std::string{"native_and_listing_fallback_failed"}},
                telemetry::Field{"recode.diagnostic.message", user_diagnostic},
                telemetry::Field{"recode.diagnostic.scope", std::string{"decompiler_request"}},
                telemetry::Field{"recode.diagnostic.origin", std::string{failure_stage}},
                telemetry::Field{"recode.diagnostic.severity",
                                 severity == telemetry::Severity::warning ? std::string{"WARN"}
                                                                          : std::string{"ERROR"}},
                telemetry::Field{"recode.diagnostic.recoverable", fallback_returned},
                telemetry::Field{"recode.error.exception_class", std::string{exception_class}},
                telemetry::Field{"recode.decompiler.exception_stage", exception_stage},
                telemetry::Field{"recode.function.id", function_id},
                telemetry::Field{"recode.function.address", function_address},
                telemetry::Field{"recode.decompiler.failure_stage", std::string{failure_stage}},
                telemetry::Field{"recode.decompiler.output_status",
                                 fallback_returned ? std::string{"failed"} : std::string{"unavailable"}},
                telemetry::Field{"recode.result", fallback_returned ? std::string{"fallback"}
                                                                      : std::string{"error"}},
            };
            span.event("decompiler.diagnostic", diagnostic_fields);
            telemetry::log_required(severity, "decompiler", message, diagnostic_fields);
            return result;
        };

        try {
            if (request.function.body.ranges().empty()) {
                // Imported declarations without code do not need native analysis providers. Returning this early
                // keeps bodyless functions materializable even when the project has no memory image.
                core::Decompilation result;
                result.function = request.function.key;
                result.read_revision = request.read_revision;
                result.status = core::DecompilationStatus::complete;
                const auto name = request.function.name.empty()
                                      ? core::make_function_identifier(request.function.key.entry.offset)
                                      : request.function.name;
                result.c_source = "/* Compile-only fallback: no imported function body is available. */\nvoid " + name +
                                  "(void) {\n}\n";
                result.diagnostics.push_back(core::Diagnostic{
                    core::Severity::warning, core::DiagnosticCode::unsupported,
                    "The function has no imported body range; generated a compile-only empty function body.",
                    std::nullopt, "Import or recover the missing function body to obtain behavior-preserving source."});
                span.attribute("recode.decompiler.output_status", "compile_only");
                span.attribute("recode.decompiler.compile_only_empty_body", true);
                span.result("compile_only_empty_body_fallback");
                return result;
            }
            exception_stage = "provider_memory_setup";
            const auto provider_memory = request.providers.memory ? request.providers.memory : memory_;
            if (!provider_memory) {
                span.fail("Decompiler memory provider is unavailable");
                log_failure("memory_provider_unavailable");
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Decompiler requires an IMemoryProvider contract"));
            }
            const auto address_space = request.function.key.entry.space;
            const auto source_project = request.providers.project ? request.providers.project : query_;
            // Decompiler helpers issue many semantic queries; sharing one pinned view prevents each lookup from
            // reopening SQLite and ensures symbols, types, functions, and instructions describe one revision.
            provider_project = source_project ? source_project->pinned_snapshot() : nullptr;
            if (source_project && !provider_project) {
                const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project query could not pin an immutable decompiler view");
                span.fail(error, "provider_project_snapshot");
                log_failure("project_query_snapshot_unavailable");
                return std::unexpected(error);
            }
            instruction_snapshot_cache = std::make_shared<QueryInstructionSnapshotCache>(
                provider_project, static_cast<bool>(request.providers.pcode));
            if (provider_project)
                span.attribute("recode.decompiler.provider.project_revision",
                               static_cast<std::int64_t>(provider_project->current_revision().value));
            const auto architecture =
                request.providers.architecture && !request.providers.architecture->registers.empty()
                    ? make_native_architecture(*request.providers.architecture)
                    : default_native_architecture();
            // The symbol catalog is family-revision-cached and page-backed. Reuse its import rows instead of asking
            // the project query to materialize the complete symbol table independently for every active worker.
            exception_stage = "project_type_snapshot";
            const auto project_types = project_type_snapshot(provider_project, architecture.pointer_size);
            exception_stage = "imported_symbol_recovery";
            const auto symbol_catalog =
                project_symbol_catalog(provider_project, project_types, address_space, exception_stage);
            span.attribute("recode.decompiler.provider.symbols.cache_hit", symbol_catalog.cache_hit);
            if (symbol_catalog.snapshot) {
                span.attribute("recode.decompiler.provider.symbols.family_revision",
                               static_cast<std::int64_t>(symbol_catalog.snapshot->family_revision));
                span.attribute("recode.decompiler.provider.symbols.retained_count",
                               static_cast<std::int64_t>(symbol_catalog.snapshot->symbols.size()));
                span.attribute("recode.decompiler.provider.symbols.named_data_count",
                               static_cast<std::int64_t>(symbol_catalog.snapshot->named_data_symbols.size()));
            }
            std::shared_ptr<ContractPcodeProvider> legacy_pcode;
            if (request.providers.pcode)
                legacy_pcode = std::make_shared<ContractPcodeProvider>(
                    request.providers.pcode, provider_memory, provider_project, instruction_snapshot_cache,
                    address_space);
            if (legacy_pcode) {
                // The snapshot cache is retained by ContractPcodeProvider. Capture only a weak reference here so
                // this request-scoped fallback does not create a cache -> callback -> provider -> cache cycle that
                // would keep pinned SQLite readers alive after decompile_now returns.
                const std::weak_ptr<ContractPcodeProvider> weak_legacy_pcode{legacy_pcode};
                instruction_snapshot_cache->set_bounded_memory_snapshot_fallback(
                    [weak_legacy_pcode, address_space](const core::FunctionSnapshot& function) {
                        const auto fallback_pcode = weak_legacy_pcode.lock();
                        if (!fallback_pcode)
                            return core::Result<std::vector<core::Instruction>>{std::unexpected(core::Error::make(
                                core::DiagnosticCode::resource_unavailable,
                                "Request-scoped p-code provider expired before bounded memory fallback"))};
                        return decode_bounded_memory_instruction_snapshot(
                            function, address_space, [fallback_pcode](std::uint64_t address) {
                                auto decoded = fallback_pcode->decode_from_memory(address);
                                if (!decoded)
                                    return core::Result<core::DecodedInstruction>{std::unexpected(core::Error::make(
                                        core::DiagnosticCode::parse_failure, decoded.error().message))};
                                return core::Result<core::DecodedInstruction>{std::move(*decoded)};
                            });
                    });
            }
            std::vector<std::uint64_t> import_slots =
                symbol_catalog.snapshot ? symbol_catalog.snapshot->import_slot_addresses
                                        : std::vector<std::uint64_t>{};
            std::vector<std::uint64_t> indirect_branch_slots;
            bool dynamic_branch_slots_complete{true};
            bool dynamic_branch_slot_fallback_scan_used{};
            std::vector<core::Instruction> scoped_instructions;
            const auto recover_dynamic_branch_slots_from_memory = [&] {
                if (!legacy_pcode) {
                    dynamic_branch_slots_complete = false;
                    return;
                }
                // Sequential memory decoding recovers exact transfer cells when the bounded cache cannot admit rows.
                dynamic_branch_slot_fallback_scan_used = true;
                const auto fallback_scan = decode_function_transfer_candidates(request.function, legacy_pcode);
                dynamic_branch_slots_complete = fallback_scan.complete;
                scoped_instructions.insert(scoped_instructions.end(), fallback_scan.candidates.begin(),
                                           fallback_scan.candidates.end());
            };
            if (provider_project) {
                if (!request.function.body.empty()) {
                    exception_stage = "provider_instruction_snapshot";
                    const auto body_instructions = instruction_snapshot_cache->instructions_for(request.function);
                    if (!body_instructions && is_listing_cache_pressure(body_instructions.error())) {
                        // Recover exact transfer cells from bytes before disabling immutable-memory folding.
                        recover_dynamic_branch_slots_from_memory();
                    } else if (!body_instructions) {
                        throw_listing_query_error("Unable to query decompiler memory-provider instructions",
                                                  body_instructions.error());
                    } else {
                        const FunctionInstructionStartLookup function_instruction_starts{
                            request.function.instruction_starts};
                        scoped_instructions.reserve((*body_instructions)->size());
                        for (const auto& instruction : **body_instructions) {
                            if (!request.function.instruction_starts.empty() &&
                                !function_instruction_starts.contains(instruction.key.address.offset))
                                continue;
                            scoped_instructions.push_back(instruction);
                            // Durable listing events keep the indirect-branch kind but omit its exact operand and p-code.
                            // Decode only those already-classified sites to recover the slot without re-decoding the body.
                            if (instruction.flow.kind == core::FlowKind::indirect_branch &&
                                !instruction.flow.indirect_target && instruction.pcode.operations.empty() &&
                                request.providers.pcode && !instruction.bytes.values().empty()) {
                                core::contracts::DecodeRequest decode_request;
                                decode_request.address = instruction.key.address;
                                decode_request.bytes = instruction.bytes;
                                decode_request.context = x86_64_processor_context();
                                auto decoded = request.providers.pcode->decode(decode_request);
                                if (decoded) {
                                    decoded->address = instruction.key.address.offset;
                                    scoped_instructions.push_back(
                                        core::materialize_decoded_instruction(*decoded, instruction.key.address));
                                }
                            }
                        }
                        const auto short_body_length = small_function_body_length(request.function);
                        const bool transient_starts_are_missing =
                            !request.function.instruction_starts.empty() &&
                            !contains_all_instruction_starts(request.function.instruction_starts, scoped_instructions);
                        const bool has_no_transfer_or_unresolved_short_indirect =
                            short_body_length &&
                            (std::ranges::none_of(scoped_instructions, [](const core::Instruction& instruction) {
                                 return instruction.flow.kind != core::FlowKind::none;
                             }) ||
                             std::ranges::any_of(scoped_instructions, [](const core::Instruction& instruction) {
                                 return instruction.flow.kind == core::FlowKind::indirect_branch;
                             }));
                        indirect_branch_slots =
                            identify_indirect_branch_storage_slots(scoped_instructions, address_space);
                        if (scoped_instructions.empty() || transient_starts_are_missing ||
                            (has_no_transfer_or_unresolved_short_indirect && indirect_branch_slots.empty()))
                            recover_dynamic_branch_slots_from_memory();
                        else
                            dynamic_branch_slots_complete = true;
                    }
                }
            } else if (!request.function.body.empty()) {
                recover_dynamic_branch_slots_from_memory();
            }
            indirect_branch_slots = identify_indirect_branch_storage_slots(scoped_instructions, address_space);
            span.attribute("recode.decompiler.dynamic_branch_slot_scan_complete", dynamic_branch_slots_complete);
            span.attribute("recode.decompiler.dynamic_branch_slot_fallback_scan_used",
                           dynamic_branch_slot_fallback_scan_used);
            // Exact indirect-jump operands are mutable control-flow inputs even when their PE section is read-only.
            // Leaving them symbolic prevents one stored code pointer from becoming a false in-function branch.
            import_slots.insert(import_slots.end(), indirect_branch_slots.begin(), indirect_branch_slots.end());
            std::ranges::sort(import_slots);
            import_slots.erase(std::unique(import_slots.begin(), import_slots.end()), import_slots.end());
            span.attribute("recode.decompiler.indirect_branch_storage_slot_count",
                           static_cast<std::int64_t>(indirect_branch_slots.size()));
            auto legacy_memory = std::make_shared<LegacyMemoryProvider>(provider_memory, address_space,
                                                                        std::move(import_slots),
                                                                        architecture.pointer_size,
                                                                        dynamic_branch_slots_complete);
            if (!legacy_pcode) {
                span.fail("Decompiler p-code provider is unavailable");
                log_failure("pcode_provider_unavailable");
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Decompiler requires an IPCodeDecoder contract"));
            }
            const bool provider_architecture_selected =
                request.providers.architecture && !request.providers.architecture->registers.empty();
            // Keep architecture selection separate from project-backed provider queries; the latter can read many
            // reference events and must not be misreported as loading the compiled SLEIGH language specification.
            telemetry::Span architecture_prepare_span{"decompiler.architecture.prepare",
                                                      telemetry::current_operation_id(),
                                                      telemetry::SpanKind::internal, "decompiler"};
            architecture_prepare_span.attribute("recode.function.address_hex",
                                                  hex_offset(request.function.key.entry.offset));
            architecture_prepare_span.attribute("recode.decompiler.architecture.source",
                                                  provider_architecture_selected ? "provider" : "default_x86_64");
            architecture_prepare_span.attribute("recode.decompiler.architecture.name", architecture.name);
            architecture_prepare_span.attribute("recode.decompiler.architecture.code_space", architecture.code_space);
            architecture_prepare_span.attribute("recode.decompiler.architecture.data_space", architecture.data_space);
            architecture_prepare_span.attribute("recode.decompiler.architecture.pointer_size",
                                                  static_cast<std::int64_t>(architecture.pointer_size));
            architecture_prepare_span.attribute("recode.decompiler.architecture.calling_convention",
                                                  architecture.default_calling_convention);
            architecture_prepare_span.attribute("recode.decompiler.architecture.space_count",
                                                  static_cast<std::int64_t>(architecture.spaces.size()));
            architecture_prepare_span.attribute("recode.decompiler.architecture.register_count",
                                                  static_cast<std::int64_t>(architecture.registers.size()));
            architecture_prepare_span.result(provider_architecture_selected ? "provider_selected"
                                                                             : "default_selected");
            architecture_prepare_span.end();
            recode::decompiler::ProviderContext native_context;
            std::shared_ptr<QueryPrototypeProvider> prototype_provider;
            std::shared_ptr<QueryFunctionProvider> function_provider;
            std::shared_ptr<QueryFlowProvider> flow_provider;
            // The project context stage owns only project-backed symbol, type, prototype, function, and flow reads;
            // ending it here keeps native decompilation and result materialization in their own measured stages.
            telemetry::Span project_context_prepare_span{"decompiler.project_context.prepare",
                                                         telemetry::current_operation_id(),
                                                         telemetry::SpanKind::internal, "decompiler"};
            project_context_prepare_span.attribute("recode.function.address_hex",
                                                   hex_offset(request.function.key.entry.offset));
            exception_stage = "imported_tail_call_provider_setup";
            auto readonly_ranges = legacy_memory->readonly_ranges();
            std::size_t readonly_initializer_pcode_enriched_instruction_count{};
            // Immutable ranges remain available to the printer even when the listing scan is incomplete. They are
            // not safe evidence for constant propagation in that case because omitted instructions could clobber
            // a value tracked by the bounded stack-initializer scan.
            const std::span<const recode::decompiler::MemoryRangeDescription> initializer_scan_ranges =
                dynamic_branch_slots_complete ? std::span<const recode::decompiler::MemoryRangeDescription>{readonly_ranges}
                                              : std::span<const recode::decompiler::MemoryRangeDescription>{};
            // Listing chunks intentionally omit p-code. For a small function, ask the same request-scoped provider
            // the native engine uses to fill those snapshots; its bounded fallback cache then serves the native pass
            // without repeating decoder work. Skip this prepass when a body could exceed that cache's 512 entries.
            constexpr std::size_t maximum_readonly_initializer_scan_instructions{512U};
            if (!initializer_scan_ranges.empty() &&
                scoped_instructions.size() <= maximum_readonly_initializer_scan_instructions) {
                for (auto& instruction : scoped_instructions) {
                    if (!instruction.pcode.operations.empty())
                        continue;
                    const auto decoded = legacy_pcode->decode(instruction.key.address.offset);
                    if (!decoded || decoded->pcode.empty())
                        continue;
                    instruction.pcode.instruction = instruction.key.address;
                    instruction.pcode.operations = decoded->pcode;
                    ++readonly_initializer_pcode_enriched_instruction_count;
                }
            }
            detail::ReadonlyStackInitializerScanStatistics readonly_initializer_scan_statistics;
            const auto stack_initializer_ranges = detail::readonly_stack_initializer_ranges(
                scoped_instructions, initializer_scan_ranges, architecture, &readonly_initializer_scan_statistics);
            detail::ReadonlyFloatOperandScanStatistics readonly_float_operand_scan_statistics;
            const auto float_operand_ranges = detail::readonly_float_operand_ranges(
                scoped_instructions, initializer_scan_ranges, architecture.data_space,
                &readonly_float_operand_scan_statistics);
            // Broad readonly propagation creates false writes for immutable dispatch tables. Fold only constants
            // that either initialize stack-relative storage or feed a floating-point operation directly.
            auto readonly_propagation_ranges = stack_initializer_ranges;
            readonly_propagation_ranges.insert(readonly_propagation_ranges.end(), float_operand_ranges.begin(),
                                               float_operand_ranges.end());
            std::ranges::sort(readonly_propagation_ranges, [](const auto& left, const auto& right) {
                return std::tie(left.space, left.first, left.size) < std::tie(right.space, right.first, right.size);
            });
            readonly_propagation_ranges.erase(std::unique(readonly_propagation_ranges.begin(),
                                                          readonly_propagation_ranges.end(), [](const auto& left,
                                                                                                const auto& right) {
                                                              return left.space == right.space &&
                                                                     left.first == right.first &&
                                                                     left.size == right.size;
                                                          }),
                                              readonly_propagation_ranges.end());
            const bool readonly_propagate = !readonly_propagation_ranges.empty();
            const std::size_t readonly_range_count = readonly_ranges.size();
            const auto imported_tail_calls = std::make_shared<QueryImportedTailCallProvider>(
                provider_project, symbol_catalog.snapshot, legacy_pcode, address_space, request.function,
                exception_stage, instruction_snapshot_cache, project_types, readonly_ranges);
            legacy_memory->set_readonly_propagation_ranges_override(std::move(readonly_propagation_ranges));
            exception_stage = "imported_symbol_evidence_accounting";
            span.attribute("recode.decompiler.named_project_data_symbol_count",
                           static_cast<std::int64_t>(imported_tail_calls->named_data_symbol_count()));
            span.attribute("recode.decompiler.direct_callee_symbol_count",
                           static_cast<std::int64_t>(imported_tail_calls->direct_callee_symbol_count()));
            span.attribute("recode.decompiler.imported_tail_targets",
                           static_cast<std::int64_t>(imported_tail_calls->targets().size()));
            span.attribute("recode.decompiler.imported_indirect_call_target_count",
                           static_cast<std::int64_t>(imported_tail_calls->indirect_calls().size() +
                                                     imported_tail_calls->branch_calls().size()));
            span.attribute("recode.decompiler.imported_indirect_branch_call_target_count",
                           static_cast<std::int64_t>(imported_tail_calls->branch_calls().size()));
            // Report aggregate counts so imported call addresses do not become high-cardinality span attributes.
            const auto imported_no_return_call_count = std::ranges::count_if(
                imported_tail_calls->indirect_calls(), [](const ImportedTailCallTarget& target) {
                    return target.no_return;
                });
            span.attribute("recode.decompiler.imported_indirect_no_return_call_count",
                           static_cast<std::int64_t>(imported_no_return_call_count));
            const auto& imported_tail_evidence = imported_tail_calls->evidence();
            span.attribute("recode.decompiler.imported_tail_root_instruction_count",
                           static_cast<std::int64_t>(imported_tail_evidence.root_instruction_count));
            span.attribute("recode.decompiler.imported_tail_fallback_scan_used",
                           imported_tail_evidence.fallback_scan_used);
            span.attribute("recode.decompiler.imported_tail_fallback_scan_complete",
                           imported_tail_evidence.fallback_scan_complete);
            span.attribute("recode.decompiler.imported_tail_fallback_small_body_instruction_count",
                           static_cast<std::int64_t>(imported_tail_calls->fallback_small_body_instructions().size()));
            span.attribute("recode.decompiler.imported_tail_candidate_jump_count",
                           static_cast<std::int64_t>(imported_tail_evidence.candidate_jump_count));
            span.attribute("recode.decompiler.imported_tail_decoded_jump_count",
                           static_cast<std::int64_t>(imported_tail_evidence.decoded_jump_count));
            span.attribute("recode.decompiler.imported_tail_decoded_pcode_operation_count",
                           static_cast<std::int64_t>(imported_tail_evidence.decoded_pcode_operation_count));
            span.attribute("recode.decompiler.imported_tail_catalog_symbol_count",
                           static_cast<std::int64_t>(imported_tail_evidence.project_symbol_count));
            span.attribute("recode.decompiler.imported_tail_import_source_symbol_count",
                           static_cast<std::int64_t>(imported_tail_evidence.import_source_symbol_count));
            span.attribute("recode.decompiler.imported_tail_external_kind_symbol_count",
                           static_cast<std::int64_t>(imported_tail_evidence.external_kind_symbol_count));
            span.attribute("recode.decompiler.imported_tail_import_symbol_count",
                           static_cast<std::int64_t>(imported_tail_evidence.imported_symbol_count));
            span.attribute("recode.decompiler.imported_tail_same_space_import_count",
                           static_cast<std::int64_t>(imported_tail_evidence.same_space_import_count));
            span.attribute("recode.decompiler.imported_tail_branch_indirect_count",
                           static_cast<std::int64_t>(imported_tail_evidence.branch_indirect_count));
            span.attribute("recode.decompiler.imported_tail_matching_slot_count",
                           static_cast<std::int64_t>(imported_tail_evidence.matching_import_slot_count));
            native_context.pcode = legacy_pcode;
            native_context.memory = legacy_memory;
            native_context.analysis_options.readonly_propagate = readonly_propagate;
            native_context.analysis_options.cpp_features_enabled =
                cpp_features_enabled_ || native_context.analysis_options.cpp_features_enabled;
            span.attribute("recode.decompiler.readonly_range_count", static_cast<std::int64_t>(readonly_range_count));
            span.attribute("recode.decompiler.readonly_initializer_pcode_enriched_instruction_count",
                           static_cast<std::int64_t>(readonly_initializer_pcode_enriched_instruction_count));
            span.attribute("recode.decompiler.readonly_stack_initializer_range_count",
                           static_cast<std::int64_t>(stack_initializer_ranges.size()));
            span.attribute("recode.decompiler.readonly_initializer_memory_source_count",
                           static_cast<std::int64_t>(readonly_initializer_scan_statistics.memory_source_count));
            span.attribute("recode.decompiler.readonly_initializer_immutable_source_count",
                           static_cast<std::int64_t>(readonly_initializer_scan_statistics.immutable_source_count));
            span.attribute("recode.decompiler.readonly_initializer_stack_store_count",
                           static_cast<std::int64_t>(readonly_initializer_scan_statistics.stack_store_count));
            span.attribute("recode.decompiler.readonly_initializer_stack_store_hit_count",
                           static_cast<std::int64_t>(readonly_initializer_scan_statistics.initialized_stack_store_count));
            span.attribute("recode.decompiler.readonly_float_operation_count",
                           static_cast<std::int64_t>(readonly_float_operand_scan_statistics.floating_operation_count));
            span.attribute("recode.decompiler.readonly_float_memory_operand_count",
                           static_cast<std::int64_t>(readonly_float_operand_scan_statistics.memory_operand_count));
            span.attribute("recode.decompiler.readonly_float_immutable_operand_count",
                           static_cast<std::int64_t>(readonly_float_operand_scan_statistics.immutable_operand_count));
            span.attribute("recode.decompiler.readonly_float_operand_range_count",
                           static_cast<std::int64_t>(float_operand_ranges.size()));
            span.attribute("recode.decompiler.readonly_propagate", readonly_propagate);
            native_context.symbols = imported_tail_calls;
                native_context.types = std::make_shared<QueryTypeProvider>(project_types, provider_project,
                                                                           architecture.pointer_size);
            auto guard_dispatch_fixup = make_guard_dispatch_call_fixup(request.providers.architecture.get(), architecture);
            auto alloca_probe_fixup =
                make_windows_x64_alloca_probe_call_fixup(request.providers.architecture.get(), architecture);
            auto security_cookie_fixup = make_windows_x64_security_check_cookie_call_fixup(
                request.providers.architecture.get(), architecture);
            const bool guard_dispatch_fixup_enabled = guard_dispatch_fixup.has_value();
            const bool alloca_probe_fixup_enabled = alloca_probe_fixup.has_value();
            const bool security_cookie_fixup_enabled = security_cookie_fixup.has_value();
            span.attribute("recode.decompiler.guard_dispatch_callfixup_enabled", guard_dispatch_fixup_enabled);
            span.attribute("recode.decompiler.alloca_probe_callfixup_enabled", alloca_probe_fixup_enabled);
            span.attribute("recode.decompiler.security_cookie_callfixup_enabled", security_cookie_fixup_enabled);
            std::vector<recode::decompiler::CallFixupDescription> windows_x64_fixups;
            if (guard_dispatch_fixup)
                windows_x64_fixups.push_back(std::move(*guard_dispatch_fixup));
            if (alloca_probe_fixup)
                windows_x64_fixups.push_back(std::move(*alloca_probe_fixup));
            if (security_cookie_fixup)
                windows_x64_fixups.push_back(std::move(*security_cookie_fixup));
            native_context.variables = std::make_shared<QueryVariableProvider>(request.function);
            prototype_provider = std::make_shared<QueryPrototypeProvider>(
                provider_project, address_space, request.function, imported_tail_calls, architecture, project_types,
                guard_dispatch_fixup_enabled, legacy_pcode, instruction_snapshot_cache,
                request.providers.recover_existing_function_signature, alloca_probe_fixup_enabled,
                security_cookie_fixup_enabled, request.providers.artifact_source_run_id_exclusive_ceiling);
            span.attribute("recode.decompiler.direct_tail_prototype_forwarded",
                           prototype_provider->forwarded_direct_tail_prototype());
            span.attribute("recode.decompiler.imported_tail_prototype_forwarded",
                           prototype_provider->forwarded_imported_tail_prototype());
            span.attribute("recode.decompiler.direct_tail_prototype_status",
                           prototype_provider->direct_tail_prototype_status());
            native_context.prototypes = prototype_provider;
            if (!windows_x64_fixups.empty())
                native_context.injections =
                    std::make_shared<WindowsX64InjectionProvider>(std::move(windows_x64_fixups));
            exception_stage = "function_and_flow_provider_setup";
            function_provider = std::make_shared<QueryFunctionProvider>(
                provider_project, legacy_pcode, request.function, instruction_snapshot_cache);
            native_context.functions = function_provider;
            flow_provider = std::make_shared<QueryFlowProvider>(provider_project, address_space, request.function,
                                                                imported_tail_calls, instruction_snapshot_cache,
                                                                guard_dispatch_fixup_enabled);
            native_context.flow = flow_provider;
            project_context_prepare_span.result("providers_ready");
            project_context_prepare_span.end();
            // Each request owns its Architecture and Funcdata; mutable identifier registries use call_once and
            // rendering counters are thread-local, so independent native pipelines need no process-wide lock.
            exception_stage = "native_architecture_initialization";
            telemetry::Span architecture_initialize_span{"decompiler.architecture.initialize",
                                                        telemetry::current_operation_id(),
                                                        telemetry::SpanKind::internal, "decompiler"};
            architecture_initialize_span.attribute("recode.decompiler.architecture.name", architecture.name);
            architecture_initialize_span.attribute("recode.decompiler.architecture.selection",
                                                   provider_architecture_selected ? "provider" : "default_x86_64");
            recode::decompiler::Decompiler native{architecture, native_context};
            architecture_initialize_span.result("initialized");
            architecture_initialize_span.end();
            exception_stage = "native_function_range_setup";
            const auto ranges = request.function.body.ranges();
            if (ranges.empty()) {
                span.fail("Function body is empty");
                log_failure("empty_function_body");
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Cannot decompile a function with an empty body"));
            }
            const auto body_end =
                std::ranges::max_element(ranges, {}, [](const auto& range) { return range.end.offset; });
            if (body_end->end.offset == std::numeric_limits<std::uint64_t>::max()) {
                span.fail("Function body exceeds the native address range");
                log_failure("function_body_address_overflow");
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Function body is too close to the address-space limit"));
            }
            // The native FunctionDescription range is exclusive and is bounded
            // to the decoded function body so neighboring exports are not read.
            const auto native_end = body_end->end.offset + 1U;
            recode::decompiler::FunctionDescription native_function{
                request.function.name, request.function.key.entry.offset, native_end, true};
            // Keep the exact disjoint ownership ranges on the root description. Passing only the outer start/end
            // makes native decode_body walk every byte in large gaps between Ghidra body blocks, which both decodes
            // unrelated functions and can hit invalid instruction boundaries before reaching a later block.
            native_function.body_ranges.reserve(ranges.size());
            for (const auto& range : ranges) {
                if (range.start.space != request.function.key.entry.space ||
                    range.end.offset == std::numeric_limits<std::uint64_t>::max()) {
                    span.fail("Function body range cannot be represented by the native code-space contract");
                    log_failure("function_body_range_unrepresentable");
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "Function body range is outside the native function address space"));
                }
                native_function.body_ranges.push_back(
                    recode::decompiler::FunctionCodeRange{range.start.offset, range.end.offset + 1U});
            }
            native_function.instruction_starts = request.function.instruction_starts;
            exception_stage = "native_function_decompilation";
            auto result = native.decompile(native_function);
            exception_stage = "post_decompilation_recovery";
            std::vector<core::FunctionSnapshot> tail_dispatch_functions;
            IndexedTailDispatchEvidence indexed_tail_evidence;
            tail_dispatch_functions = recovered_tail_dispatch_functions(
                provider_project, request.function, result.recovered_jump_tables, address_space);
            const bool without_instruction_boundaries = request.function.instruction_starts.empty();
            if (tail_dispatch_functions.empty() || without_instruction_boundaries) {
                const std::span<const core::Instruction> fallback_transfers =
                    imported_tail_calls ? imported_tail_calls->fallback_transfer_candidates()
                                        : std::span<const core::Instruction>{};
                auto indexed_targets = indexed_tail_dispatch_functions(
                    provider_project, legacy_memory, request.function, result.raw_instructions, address_space,
                    fallback_transfers, architecture.pointer_size, indexed_tail_evidence);
                if (indexed_tail_evidence.verified_table)
                    flow_provider->set_verified_jump_table(*indexed_tail_evidence.verified_table);
                if (!indexed_targets.empty()) {
                    // The native table may already expose unique child functions, while the indexed reader proves
                    // additional targets or repeated selector slots; merge child bodies without duplicating entries.
                    tail_dispatch_functions.insert(tail_dispatch_functions.end(),
                                                   std::make_move_iterator(indexed_targets.begin()),
                                                   std::make_move_iterator(indexed_targets.end()));
                    std::ranges::sort(tail_dispatch_functions, {}, [](const core::FunctionSnapshot& function) {
                        return function.key.entry;
                    });
                    tail_dispatch_functions.erase(
                        std::unique(tail_dispatch_functions.begin(), tail_dispatch_functions.end(),
                                    [](const auto& left, const auto& right) {
                                        return left.key.entry == right.key.entry;
                                    }),
                        tail_dispatch_functions.end());
                }
            }
            const bool initial_output_has_missing_halt = result.c_source.find("halt_missing()") != std::string::npos;
            CrossEdgeExpansionEvidence cross_edge_evidence;
            // Keep bounded cross-edge work in its own span so Grafana exposes recursion and budget decisions even
            // when the root request's attribute budget is already occupied by provider and architecture metrics.
            telemetry::Span cross_edge_recovery_span{"decompiler.cross_edge.recovery",
                                                     telemetry::current_operation_id(),
                                                     telemetry::SpanKind::internal, "decompiler"};
            cross_edge_recovery_span.attribute("recode.function.entry_address",
                                               static_cast<std::int64_t>(request.function.key.entry.offset));
            cross_edge_recovery_span.attribute("recode.decompiler.initial_missing_halt",
                                               initial_output_has_missing_halt);
            if (initial_output_has_missing_halt)
                cross_edge_evidence = recovered_out_of_body_branch_functions(
                    provider_project, request.function, instruction_snapshot_cache, legacy_pcode,
                    result.recovered_jump_tables);
            cross_edge_recovery_span.attribute("recode.decompiler.root_candidate_count",
                                               static_cast<std::int64_t>(cross_edge_evidence.candidate_count));
            cross_edge_recovery_span.attribute("recode.decompiler.attempted_target_count",
                                               static_cast<std::int64_t>(cross_edge_evidence.attempted_target_count));
            cross_edge_recovery_span.attribute("recode.decompiler.recovered_target_count",
                                               static_cast<std::int64_t>(cross_edge_evidence.recovered_target_count));
            cross_edge_recovery_span.attribute(
                "recode.decompiler.jump_table_target_candidate_count",
                static_cast<std::int64_t>(cross_edge_evidence.jump_table_target_candidate_count));
            cross_edge_recovery_span.attribute(
                "recode.decompiler.jump_table_target_attempted_count",
                static_cast<std::int64_t>(cross_edge_evidence.jump_table_target_attempted_count));
            cross_edge_recovery_span.attribute(
                "recode.decompiler.jump_table_target_recovered_count",
                static_cast<std::int64_t>(cross_edge_evidence.jump_table_target_recovered_count));
            cross_edge_recovery_span.attribute("recode.decompiler.nested_function_scan_count",
                                               static_cast<std::int64_t>(cross_edge_evidence.nested_function_scan_count));
            cross_edge_recovery_span.attribute("recode.decompiler.nested_function_instruction_count",
                                               static_cast<std::int64_t>(
                                                   cross_edge_evidence.nested_function_instruction_count));
            cross_edge_recovery_span.attribute("recode.decompiler.nested_function_target_count",
                                               static_cast<std::int64_t>(
                                                   cross_edge_evidence.nested_function_target_count));
            cross_edge_recovery_span.attribute("recode.decompiler.nested_function_scan_budget_skip_count",
                                               static_cast<std::int64_t>(
                                                   cross_edge_evidence.nested_function_scan_budget_skip_count));
            cross_edge_recovery_span.attribute("recode.decompiler.decoded_block_count",
                                               static_cast<std::int64_t>(cross_edge_evidence.decoded_blocks.size()));
            cross_edge_recovery_span.attribute("recode.decompiler.direct_tail_call_site_count",
                                               static_cast<std::int64_t>(cross_edge_evidence.direct_tail_calls.size()));
            cross_edge_recovery_span.attribute("recode.decompiler.stack_relay_call_site_count",
                                               static_cast<std::int64_t>(cross_edge_evidence.stack_relay_calls.size()));
            cross_edge_recovery_span.attribute("recode.decompiler.cfg_block_limit_hit_count",
                                               static_cast<std::int64_t>(cross_edge_evidence.cfg_block_limit_hit_count));
            cross_edge_recovery_span.attribute("recode.decompiler.instruction_limit_hit_count",
                                               static_cast<std::int64_t>(cross_edge_evidence.instruction_limit_hit_count));
            cross_edge_recovery_span.attribute("recode.decompiler.unresolved_edge_count",
                                               static_cast<std::int64_t>(cross_edge_evidence.unresolved_edge_count));
            cross_edge_recovery_span.result(
                cross_edge_evidence.recovered_target_count != 0U || !cross_edge_evidence.decoded_blocks.empty() ||
                        !cross_edge_evidence.direct_tail_calls.empty() ||
                        !cross_edge_evidence.stack_relay_calls.empty() ||
                        cross_edge_evidence.nested_function_target_count != 0U
                    ? "expanded"
                    : (cross_edge_evidence.attempted_target_count != 0U ? "recovery_rejected" : "not_needed"));
            cross_edge_recovery_span.end();
            // Snapshot only the original root's decision. Child-flow inspection below may discover an independent
            // wrapper override, which must not suppress the expanded root pass.
            const auto initial_flow_statistics = flow_provider->statistics();
            const bool indirect_tail_callreturn_transfer_rewritten =
                initial_flow_statistics.small_terminal_indirect_tail_callreturn_count != 0U ||
                initial_flow_statistics.root_stack_relay_callreturn_count != 0U;
            for (const auto& child : cross_edge_evidence.functions)
                flow_provider->include_recovered_child_function(child);
            for (const auto& child : cross_edge_evidence.child_flow_functions)
                flow_provider->include_recovered_child_function(child);
            for (const auto& direct_tail_call : cross_edge_evidence.direct_tail_calls)
                flow_provider->include_recovered_direct_tail_call(direct_tail_call);
            for (const auto& stack_relay_call : cross_edge_evidence.stack_relay_calls)
                flow_provider->include_recovered_stack_relay_call(stack_relay_call);
            std::vector<core::FunctionSnapshot> cross_target_functions = tail_dispatch_functions;
            cross_target_functions.insert(cross_target_functions.end(),
                                          std::make_move_iterator(cross_edge_evidence.functions.begin()),
                                          std::make_move_iterator(cross_edge_evidence.functions.end()));
            std::ranges::sort(cross_target_functions, {}, [](const core::FunctionSnapshot& function) {
                return function.key.entry;
            });
            cross_target_functions.erase(
                std::unique(cross_target_functions.begin(), cross_target_functions.end(),
                            [](const auto& left, const auto& right) {
                                return left.key.entry == right.key.entry;
                            }),
                cross_target_functions.end());
            span.attribute("recode.decompiler.recovered_tail_dispatch_target_count",
                           static_cast<std::int64_t>(tail_dispatch_functions.size()));
            span.attribute("recode.decompiler.recovered_out_of_body_branch_target_candidate_count",
                           static_cast<std::int64_t>(cross_edge_evidence.candidate_count));
            span.attribute("recode.decompiler.recovered_out_of_body_branch_target_count",
                           static_cast<std::int64_t>(cross_edge_evidence.recovered_target_count));
            span.attribute("recode.decompiler.recovered_out_of_body_branch_attempted_target_count",
                           static_cast<std::int64_t>(cross_edge_evidence.attempted_target_count));
            span.attribute("recode.decompiler.recovered_out_of_body_branch_rejected_target_count",
                           static_cast<std::int64_t>(cross_edge_evidence.rejected_target_count));
            span.attribute("recode.decompiler.recovered_out_of_body_branch_target_body_bytes",
                           static_cast<std::int64_t>(cross_edge_evidence.body_bytes));
            span.attribute("recode.decompiler.recovered_out_of_body_branch_cfg_block_count",
                           static_cast<std::int64_t>(cross_edge_evidence.cfg_block_count));
            span.attribute("recode.decompiler.recovered_out_of_body_branch_decode_failure_count",
                           static_cast<std::int64_t>(cross_edge_evidence.decode_failure_count));
            span.attribute("recode.decompiler.recovered_out_of_body_branch_cfg_block_limit_hit_count",
                           static_cast<std::int64_t>(cross_edge_evidence.cfg_block_limit_hit_count));
            span.attribute("recode.decompiler.recovered_out_of_body_branch_instruction_limit_hit_count",
                           static_cast<std::int64_t>(cross_edge_evidence.instruction_limit_hit_count));
            span.attribute("recode.decompiler.recovered_out_of_body_branch_unresolved_edge_count",
                           static_cast<std::int64_t>(cross_edge_evidence.unresolved_edge_count));
            span.attribute("recode.decompiler.recovered_out_of_body_branch_decoded_block_count",
                           static_cast<std::int64_t>(cross_edge_evidence.decoded_blocks.size()));
            span.attribute("recode.decompiler.recovered_out_of_body_branch_decoded_instruction_count",
                           static_cast<std::int64_t>(cross_edge_evidence.decoded_instruction_count));
            span.attribute("recode.decompiler.recovered_out_of_body_branch_child_flow_function_count",
                           static_cast<std::int64_t>(cross_edge_evidence.child_flow_functions.size()));
            span.attribute("recode.decompiler.recovered_out_of_body_branch_direct_tail_call_site_count",
                           static_cast<std::int64_t>(cross_edge_evidence.direct_tail_calls.size()));
            span.attribute("recode.decompiler.indexed_tail_indirect_branch_count",
                           static_cast<std::int64_t>(indexed_tail_evidence.recognition.indirect_branch_count));
            span.attribute("recode.decompiler.indexed_tail_branch_loaded_value_count",
                           static_cast<std::int64_t>(indexed_tail_evidence.recognition.branch_loaded_value_count));
            span.attribute("recode.decompiler.indexed_tail_masked_load_count",
                           static_cast<std::int64_t>(indexed_tail_evidence.recognition.masked_load_count));
            span.attribute("recode.decompiler.indexed_tail_table_base_match_count",
                           static_cast<std::int64_t>(indexed_tail_evidence.recognition.table_base_match_count));
            span.attribute("recode.decompiler.indexed_tail_table_shape_recognized",
                           static_cast<std::int64_t>(indexed_tail_evidence.table_shape_recognized));
            span.attribute("recode.decompiler.indexed_tail_table_memory_read_succeeded",
                           static_cast<std::int64_t>(indexed_tail_evidence.table_memory_read_succeeded));
            span.attribute("recode.decompiler.indexed_tail_branch_instruction_found",
                           static_cast<std::int64_t>(indexed_tail_evidence.branch_instruction_found));
            span.attribute("recode.decompiler.indexed_tail_table_entry_count",
                           static_cast<std::int64_t>(indexed_tail_evidence.table_entry_count));
            span.attribute("recode.decompiler.indexed_tail_target_function_count",
                           static_cast<std::int64_t>(indexed_tail_evidence.target_function_count));
            span.attribute("recode.decompiler.indexed_tail_complete_compatible_targets",
                           static_cast<std::int64_t>(indexed_tail_evidence.complete_compatible_targets));
            std::size_t expanded_tail_body_range_count{};
            if ((!cross_target_functions.empty() || !cross_edge_evidence.decoded_blocks.empty() ||
                 indexed_tail_evidence.verified_table) &&
                !indirect_tail_callreturn_transfer_rewritten) {
                auto expanded_function = native_function;
                std::vector<recode::decompiler::FunctionCodeRange> expanded_ranges;
                std::vector<std::uint64_t> expanded_instruction_starts;
                bool all_instruction_starts_exact = !request.function.instruction_starts.empty();
                const auto append_snapshot_ranges = [&](const core::FunctionSnapshot& function) {
                    for (const auto& range : function.body.ranges()) {
                        if (range.end.offset == std::numeric_limits<std::uint64_t>::max())
                            return false;
                        expanded_ranges.push_back(
                            recode::decompiler::FunctionCodeRange{range.start.offset, range.end.offset + 1U});
                    }
                    if (function.instruction_starts.empty()) {
                        all_instruction_starts_exact = false;
                    } else {
                        expanded_instruction_starts.insert(expanded_instruction_starts.end(),
                                                           function.instruction_starts.begin(),
                                                           function.instruction_starts.end());
                    }
                    return !function.body.empty();
                };

                bool ranges_valid = append_snapshot_ranges(request.function);
                for (const auto& target : cross_target_functions)
                    ranges_valid = append_snapshot_ranges(target) && ranges_valid;
                for (const auto& block : cross_edge_evidence.decoded_blocks) {
                    if (block.end.offset == std::numeric_limits<std::uint64_t>::max()) {
                        ranges_valid = false;
                        continue;
                    }
                    expanded_ranges.push_back(recode::decompiler::FunctionCodeRange{
                        block.start.offset, block.end.offset + 1U});
                }
                std::ranges::sort(expanded_ranges, {}, &recode::decompiler::FunctionCodeRange::start);
                for (std::size_t index = 0; index < expanded_ranges.size(); ++index) {
                    const auto& range = expanded_ranges[index];
                    ranges_valid = range.start < range.end_exclusive &&
                                   (index == 0U || expanded_ranges[index - 1U].end_exclusive <= range.start) &&
                                   ranges_valid;
                }
                if (ranges_valid && !expanded_ranges.empty()) {
                    expanded_function.end = expanded_ranges.back().end_exclusive;
                    expanded_function.body_ranges = std::move(expanded_ranges);
                    if (all_instruction_starts_exact) {
                        expanded_instruction_starts.insert(
                            expanded_instruction_starts.end(),
                            cross_edge_evidence.decoded_instruction_starts.begin(),
                            cross_edge_evidence.decoded_instruction_starts.end());
                        std::ranges::sort(expanded_instruction_starts);
                        expanded_instruction_starts.erase(
                            std::unique(expanded_instruction_starts.begin(), expanded_instruction_starts.end()),
                            expanded_instruction_starts.end());
                        expanded_function.instruction_starts = std::move(expanded_instruction_starts);
                    } else {
                        expanded_function.instruction_starts.clear();
                    }
                    expanded_tail_body_range_count = expanded_function.body_ranges.size() -
                                                     request.function.body.ranges().size();
                    // The second pass starts at the original entry but permits exact callback ranges as switch
                    // blocks, matching Ghidra's recovered tail-dispatch flow without changing saved body ownership.
                    recode::decompiler::Decompiler expanded_native{architecture, native_context};
                    auto expanded_result = expanded_native.decompile(expanded_function);
                    // Only source rendering borrows callback bodies. Keep provenance, CFG, and graph evidence from the
                    // first pass so the root candidate remains exactly bounded to its own persisted body.
                    result.c_source = std::move(expanded_result.c_source);
                }
            }
            // A single entry JMP has no intervening work. If following the target's body still ends at a
            // missing edge, retain the exact call boundary instead. This does not expand the saved root or
            // require every later callee to be eligible for inlining.
            if (provider_project && initial_output_has_missing_halt &&
                result.c_source.find("halt_missing()") != std::string::npos && legacy_pcode &&
                small_function_body_length(request.function)) {
                const auto entry = request.function.key.entry;
                const auto decoded = legacy_pcode->decode_from_memory(entry.offset);
                if (decoded && decoded->address == entry.offset) {
                    const auto branch = core::materialize_decoded_instruction(*decoded, entry);
                    if (is_exact_single_instruction_direct_tail_thunk(request.function, branch) &&
                        branch.flow.target->space == entry.space && !request.function.body.contains(*branch.flow.target)) {
                        const auto callee = provider_project->function_at(*branch.flow.target);
                        if (callee && callee->key.entry == *branch.flow.target && !callee->external &&
                            !callee->body.empty()) {
                            flow_provider->include_recovered_direct_tail_call(
                                RecoveredDirectTailCallSite{entry.offset, *branch.flow.target});
                            recode::decompiler::Decompiler fallback_native{architecture, native_context};
                            auto fallback_result = fallback_native.decompile(native_function);
                            const bool accepted = !fallback_result.c_source.empty() &&
                                fallback_result.c_source.find("halt_missing()") == std::string::npos;
                            span.attribute("recode.decompiler.exact_tail_call_fallback_accepted", accepted);
                            if (accepted)
                                result = std::move(fallback_result);
                        }
                    }
                }
            }
            std::size_t short_fallthrough_instruction_count{};
            std::size_t short_fallthrough_byte_count{};
            std::size_t short_fallthrough_adjacent_body_bytes{};
            std::size_t short_fallthrough_adjacent_body_instruction_count{};
            bool short_fallthrough_adjacent_body_used{};
            bool short_fallthrough_adjacent_body_memory_fallback_used{};
            bool short_fallthrough_reached_return{};
            bool short_fallthrough_redecompile_applied{};
            bool short_fallthrough_redecompile_failed{};
            std::size_t short_fallthrough_candidate_output_bytes{};
            bool short_fallthrough_candidate_has_missing_halt{};
            bool short_fallthrough_candidate_has_out_of_bounds_warning{};
            const auto short_fallthrough_output =
                small_function_body_length(request.function) && provider_project
                    ? detail::inspect_short_fallthrough_output(result.c_source)
                    : detail::ShortFallthroughOutputStatus{};
            if (short_fallthrough_output.needs_recovery) {
                const auto& root_ranges = request.function.body.ranges();
                if (root_ranges.size() == 1U &&
                    root_ranges.front().end.offset != std::numeric_limits<std::uint64_t>::max()) {
                    constexpr std::size_t maximum_continuation_bytes = 4096U;
                    constexpr std::size_t maximum_continuation_instructions = 256U;
                    std::uint64_t next_address = root_ranges.front().end.offset + 1U;
                    std::uint64_t continuation_end_exclusive = next_address;
                    std::vector<std::uint64_t> continuation_instruction_starts =
                        request.function.instruction_starts;
                    if (continuation_instruction_starts.empty())
                        continuation_instruction_starts.push_back(request.function.key.entry.offset);
                    const bool root_has_sequential_fallthrough =
                        result.raw_instructions.size() == 1U &&
                        result.raw_instructions.front().address == request.function.key.entry.offset &&
                        result.raw_instructions.front().flow.kind == core::FlowKind::none &&
                        result.raw_instructions.front().flow.has_fallthrough &&
                        !result.raw_instructions.front().flow.terminal;
                    std::optional<std::uint64_t> adjacent_function_end_exclusive;
                    std::optional<core::FunctionSnapshot> exact_adjacent_function;
                    if (root_has_sequential_fallthrough) {
                        // A short function entry may be a fallthrough prefix for the next exact function entry.
                        // Ghidra follows this contiguous code; permit only that one adjacent, single-range body so
                        // an unrelated neighboring function still cannot be absorbed by sequential recovery.
                        const auto adjacent_function =
                            provider_project->function_at(core::Address{address_space, next_address});
                        if (adjacent_function && adjacent_function->key.entry.offset == next_address) {
                            const auto& adjacent_ranges = adjacent_function->body.ranges();
                            if (adjacent_ranges.size() == 1U && adjacent_ranges.front().start.space == address_space &&
                                adjacent_ranges.front().start.offset == next_address &&
                                adjacent_ranges.front().end.offset != std::numeric_limits<std::uint64_t>::max()) {
                                const std::uint64_t adjacent_end = adjacent_ranges.front().end.offset + 1U;
                                if (adjacent_end > next_address &&
                                    adjacent_end - next_address <= maximum_continuation_bytes) {
                                    adjacent_function_end_exclusive = adjacent_end;
                                    exact_adjacent_function = *adjacent_function;
                                }
                            }
                        }
                    }
                    for (std::size_t index = 0U; index < maximum_continuation_instructions &&
                                                  short_fallthrough_byte_count < maximum_continuation_bytes;
                         ++index) {
                        if (adjacent_function_end_exclusive && next_address >= *adjacent_function_end_exclusive)
                            break;
                        if (const auto next_function =
                                provider_project->function_at(core::Address{address_space, next_address})) {
                            const bool inside_exact_adjacent_body =
                                adjacent_function_end_exclusive &&
                                next_function->key.entry.offset == root_ranges.front().end.offset + 1U &&
                                next_address < *adjacent_function_end_exclusive;
                            if (!inside_exact_adjacent_body)
                                break;
                        }
                        const auto decoded = legacy_pcode->decode_from_memory(next_address);
                        if (!decoded || decoded->length == 0U || decoded->length > 15U ||
                            decoded->length > maximum_continuation_bytes - short_fallthrough_byte_count ||
                            next_address > std::numeric_limits<std::uint64_t>::max() - decoded->length)
                            break;
                        continuation_instruction_starts.push_back(next_address);
                        short_fallthrough_byte_count += decoded->length;
                        continuation_end_exclusive = next_address + decoded->length;
                        ++short_fallthrough_instruction_count;
                        if (decoded->flow.kind == core::FlowKind::return_op) {
                            short_fallthrough_reached_return = true;
                            break;
                        }
                        if (decoded->flow.kind == core::FlowKind::branch ||
                            decoded->flow.kind == core::FlowKind::indirect_branch ||
                            !decoded->flow.has_fallthrough)
                            break;
                        next_address = continuation_end_exclusive;
                    }
                    std::optional<AdjacentFallthroughRecoveryScope> adjacent_recovery_scope;
                    if (exact_adjacent_function && instruction_snapshot_cache) {
                        adjacent_recovery_scope = recover_adjacent_fallthrough_scope(
                            request.function, *exact_adjacent_function, root_ranges.front().end.offset + 1U,
                            [&](const core::FunctionSnapshot& function) {
                                return instruction_snapshot_cache->instructions_for(function);
                            },
                            [&](std::uint64_t address) { return legacy_pcode->decode_from_memory(address); },
                            short_fallthrough_adjacent_body_memory_fallback_used);
                    }
                    if (adjacent_recovery_scope) {
                        short_fallthrough_adjacent_body_bytes = static_cast<std::size_t>(
                            adjacent_recovery_scope->end_exclusive - (root_ranges.front().end.offset + 1U));
                        short_fallthrough_adjacent_body_instruction_count =
                            adjacent_recovery_scope->instruction_starts.size();
                        short_fallthrough_adjacent_body_used = true;
                    }
                    const bool can_recover_adjacent_body =
                        adjacent_recovery_scope.has_value() && short_fallthrough_instruction_count != 0U;
                    if ((short_fallthrough_reached_return || can_recover_adjacent_body) &&
                        short_fallthrough_instruction_count != 0U) {
                        auto expanded_function = native_function;
                        const std::uint64_t recovered_end_exclusive = adjacent_recovery_scope
                            ? adjacent_recovery_scope->end_exclusive
                            : continuation_end_exclusive;
                        expanded_function.end = recovered_end_exclusive;
                        expanded_function.body_ranges.front().end_exclusive = recovered_end_exclusive;
                        if (adjacent_recovery_scope) {
                            continuation_instruction_starts.insert(
                                continuation_instruction_starts.end(),
                                adjacent_recovery_scope->instruction_starts.begin(),
                                adjacent_recovery_scope->instruction_starts.end());
                        }
                        std::ranges::sort(continuation_instruction_starts);
                        continuation_instruction_starts.erase(
                            std::unique(continuation_instruction_starts.begin(), continuation_instruction_starts.end()),
                            continuation_instruction_starts.end());
                        expanded_function.instruction_starts = std::move(continuation_instruction_starts);
                        try {
                            recode::decompiler::Decompiler continuation_native{architecture, native_context};
                            auto expanded_result = continuation_native.decompile(expanded_function);
                            const auto expanded_output_status =
                                detail::inspect_short_fallthrough_output(expanded_result.c_source);
                            short_fallthrough_candidate_output_bytes = expanded_result.c_source.size();
                            short_fallthrough_candidate_has_missing_halt = expanded_output_status.has_missing_halt;
                            short_fallthrough_candidate_has_out_of_bounds_warning =
                                expanded_output_status.has_out_of_bounds_warning;
                            if (detail::should_use_short_fallthrough_candidate(
                                    short_fallthrough_output, expanded_output_status, result.c_source.size(),
                                    expanded_result.c_source.size())) {
                                result.c_source = std::move(expanded_result.c_source);
                                short_fallthrough_redecompile_applied = true;
                            }
                        } catch (const std::exception&) {
                            // Keep the successful bounded source if this optional continuation pass cannot complete.
                            short_fallthrough_redecompile_failed = true;
                        }
                    }
                }
            }
            span.attribute("recode.decompiler.recovered_tail_body_range_count",
                           static_cast<std::int64_t>(expanded_tail_body_range_count));
            span.attribute("recode.decompiler.tail_dispatch_expansion_skipped_for_indirect_wrapper",
                           indirect_tail_callreturn_transfer_rewritten);
            span.attribute("recode.decompiler.short_fallthrough_recovery_instruction_count",
                           static_cast<std::int64_t>(short_fallthrough_instruction_count));
            span.attribute("recode.decompiler.short_fallthrough_recovery_byte_count",
                           static_cast<std::int64_t>(short_fallthrough_byte_count));
            span.attribute("recode.decompiler.short_fallthrough_recovery_reached_return",
                           short_fallthrough_reached_return);
            span.attribute("recode.decompiler.short_fallthrough_recovery_applied",
                           short_fallthrough_redecompile_applied);
            span.attribute("recode.decompiler.short_fallthrough_recovery_failed",
                           short_fallthrough_redecompile_failed);
            span.attribute("recode.decompiler.short_fallthrough_candidate_output_bytes",
                           static_cast<std::int64_t>(short_fallthrough_candidate_output_bytes));
            span.attribute("recode.decompiler.short_fallthrough_candidate_has_missing_halt",
                           short_fallthrough_candidate_has_missing_halt);
            span.attribute("recode.decompiler.short_fallthrough_candidate_has_out_of_bounds_warning",
                           short_fallthrough_candidate_has_out_of_bounds_warning);
            span.attribute("recode.decompiler.short_fallthrough_candidate_selected",
                           short_fallthrough_redecompile_applied);
            span.attribute("recode.decompiler.short_fallthrough_adjacent_body_bytes",
                           static_cast<std::int64_t>(short_fallthrough_adjacent_body_bytes));
            span.attribute("recode.decompiler.short_fallthrough_adjacent_body_instruction_count",
                           static_cast<std::int64_t>(short_fallthrough_adjacent_body_instruction_count));
            span.attribute("recode.decompiler.short_fallthrough_adjacent_body_used",
                           short_fallthrough_adjacent_body_used);
            span.attribute("recode.decompiler.short_fallthrough_adjacent_body_memory_fallback_used",
                           short_fallthrough_adjacent_body_memory_fallback_used);
            span.attribute("recode.decompiler.short_fallthrough_recovery_triggered_by_out_of_bounds_warning",
                           short_fallthrough_output.has_out_of_bounds_warning);
            const PcodeProviderStatistics pcode_statistics = legacy_pcode->statistics();
            const FunctionDiscoveryStatistics function_statistics = function_provider->statistics();
            const FlowProviderStatistics flow_statistics = flow_provider->statistics();
            const MemoryProviderStatistics memory_statistics = legacy_memory->statistics();
            const InstructionSnapshotCacheStatistics instruction_cache_statistics =
                instruction_snapshot_cache->statistics();
            span.attribute("recode.decompiler.provider.instruction_snapshot.hit_count",
                           static_cast<std::int64_t>(instruction_cache_statistics.hit_count));
            span.attribute("recode.decompiler.provider.instruction_snapshot.query_count",
                           static_cast<std::int64_t>(instruction_cache_statistics.query_count));
            span.attribute("recode.decompiler.provider.instruction_snapshot.retained_body_count",
                           static_cast<std::int64_t>(instruction_cache_statistics.retained_body_count));
            span.attribute("recode.decompiler.provider.instruction_snapshot.retained_bytes",
                           static_cast<std::int64_t>(instruction_cache_statistics.retained_bytes));
            span.attribute("recode.decompiler.provider.instruction_snapshot.budget_bypass_count",
                           static_cast<std::int64_t>(instruction_cache_statistics.budget_bypass_count));
            span.attribute("recode.decompiler.provider.pcode_candidate_snapshot.query_count",
                           static_cast<std::int64_t>(instruction_cache_statistics.pcode_candidate_query_count));
            span.attribute("recode.decompiler.provider.pcode_candidate_snapshot.scope_count",
                           static_cast<std::int64_t>(instruction_cache_statistics.pcode_candidate_scope_count));
            span.attribute("recode.decompiler.provider.pcode_candidate_snapshot.address_count",
                           static_cast<std::int64_t>(instruction_cache_statistics.pcode_candidate_address_count));
            span.attribute("recode.decompiler.provider.pcode_candidate_snapshot.budget_bypass_count",
                           static_cast<std::int64_t>(instruction_cache_statistics.pcode_candidate_budget_bypass_count));
            span.attribute("recode.decompiler.provider.decode_request_count",
                           static_cast<std::int64_t>(pcode_statistics.decode_request_count));
            span.attribute("recode.decompiler.provider.project_snapshot_hit_count",
                           static_cast<std::int64_t>(pcode_statistics.project_snapshot_hit_count));
            span.attribute("recode.decompiler.provider.project_snapshot_miss_count",
                           static_cast<std::int64_t>(pcode_statistics.project_snapshot_miss_count));
            span.attribute("recode.decompiler.provider.project_snapshot_negative_cache_hit_count",
                           static_cast<std::int64_t>(pcode_statistics.project_snapshot_negative_cache_hit_count));
            span.attribute("recode.decompiler.provider.memory_read_count",
                           static_cast<std::int64_t>(pcode_statistics.memory_read_count));
            span.attribute("recode.decompiler.provider.memory_read_failure_count",
                           static_cast<std::int64_t>(pcode_statistics.memory_read_failure_count));
            span.attribute("recode.decompiler.provider.decoder_fallback_count",
                           static_cast<std::int64_t>(pcode_statistics.decoder_fallback_count));
            span.attribute("recode.decompiler.provider.decoder_success_count",
                           static_cast<std::int64_t>(pcode_statistics.decoder_success_count));
            span.attribute("recode.decompiler.provider.decoder_failure_count",
                           static_cast<std::int64_t>(pcode_statistics.decoder_failure_count));
            span.attribute("recode.decompiler.provider.decoder_cache_hit_count",
                           static_cast<std::int64_t>(pcode_statistics.decoder_cache_hit_count));
            span.attribute("recode.decompiler.provider.decoder_cache_entry_count",
                           static_cast<std::int64_t>(pcode_statistics.decoder_cache_entry_count));
            span.attribute("recode.decompiler.provider.decoder_cache_bytes",
                           static_cast<std::int64_t>(pcode_statistics.decoder_cache_bytes));
            span.attribute("recode.decompiler.provider.child_instruction_evidence_excluded_count",
                           static_cast<std::int64_t>(function_statistics.instruction_evidence_excluded_count));
            span.attribute("recode.decompiler.provider.indirect_target_skipped_count",
                           static_cast<std::int64_t>(function_statistics.indirect_target_skipped_count));
            span.attribute("recode.decompiler.provider.root_recursion_skipped_count",
                           static_cast<std::int64_t>(function_statistics.root_recursion_skipped_count));
            span.attribute("recode.decompiler.provider.child_function_missing_count",
                           static_cast<std::int64_t>(function_statistics.child_function_missing_count));
            span.attribute("recode.decompiler.provider.child_body_empty_count",
                           static_cast<std::int64_t>(function_statistics.child_body_empty_count));
            span.attribute("recode.decompiler.provider.non_entry_target_body_skipped_count",
                           static_cast<std::int64_t>(function_statistics.non_entry_target_body_skipped_count));
            span.attribute("recode.decompiler.provider.child_without_complete_instruction_count",
                           static_cast<std::int64_t>(function_statistics.child_without_complete_instruction_count));
            span.attribute("recode.decompiler.provider.conflicting_evidence_skipped_count",
                           static_cast<std::int64_t>(function_statistics.conflicting_evidence_skipped_count));
            span.attribute("recode.decompiler.provider.indirect_dispatcher_skipped_count",
                           static_cast<std::int64_t>(function_statistics.indirect_dispatcher_skipped_count));
            span.attribute("recode.decompiler.provider.duplicate_target_count",
                           static_cast<std::int64_t>(function_statistics.duplicate_target_count));
            span.attribute("recode.decompiler.provider.direct_call_target_body_skipped_count",
                           static_cast<std::int64_t>(function_statistics.direct_call_target_body_skipped_count));
            span.attribute("recode.decompiler.provider.child_body_accepted_count",
                           static_cast<std::int64_t>(function_statistics.child_body_accepted_count));
            span.attribute("recode.decompiler.provider.unsafe_range_skipped_count",
                           static_cast<std::int64_t>(function_statistics.unsafe_range_skipped_count));
            span.attribute("recode.decompiler.provider.flow.direct_jump_candidate_count",
                           static_cast<std::int64_t>(flow_statistics.direct_jump_candidate_count));
            span.attribute("recode.decompiler.provider.flow.accepted_callreturn_override_count",
                           static_cast<std::int64_t>(flow_statistics.accepted_override_count));
            span.attribute("recode.decompiler.provider.flow.indirect_transfer_skipped_count",
                           static_cast<std::int64_t>(flow_statistics.indirect_transfer_skipped_count));
            span.attribute("recode.decompiler.provider.flow.missing_target_count",
                           static_cast<std::int64_t>(flow_statistics.missing_target_count));
            span.attribute("recode.decompiler.provider.flow.root_recursion_skipped_count",
                           static_cast<std::int64_t>(flow_statistics.root_recursion_skipped_count));
            span.attribute("recode.decompiler.provider.flow.unknown_function_target_count",
                           static_cast<std::int64_t>(flow_statistics.unknown_function_target_count));
            span.attribute("recode.decompiler.provider.flow.guard_dispatch_noop_callreturn_count",
                           static_cast<std::int64_t>(flow_statistics.guard_dispatch_noop_callreturn_count));
            span.attribute("recode.decompiler.provider.flow.small_terminal_indirect_tail_callreturn_count",
                           static_cast<std::int64_t>(
                               flow_statistics.small_terminal_indirect_tail_callreturn_count));
            span.attribute("recode.decompiler.provider.flow.root_stack_relay_callreturn_count",
                           static_cast<std::int64_t>(flow_statistics.root_stack_relay_callreturn_count));
            span.attribute("recode.decompiler.provider.flow.recovered_child_callreturn_override_count",
                           static_cast<std::int64_t>(
                               flow_statistics.recovered_child_callreturn_override_count));
            span.attribute("recode.decompiler.provider.memory.read_count",
                           static_cast<std::int64_t>(memory_statistics.read_count));
            span.attribute("recode.decompiler.provider.memory.requested_byte_count",
                           static_cast<std::int64_t>(memory_statistics.requested_byte_count));
            span.attribute("recode.decompiler.provider.memory.returned_byte_count",
                           static_cast<std::int64_t>(memory_statistics.returned_byte_count));
            span.attribute("recode.decompiler.provider.memory.failed_read_count",
                           static_cast<std::int64_t>(memory_statistics.failed_read_count));
            span.attribute("recode.decompiler.provider.memory.volatile_range_count",
                           static_cast<std::int64_t>(memory_statistics.volatile_range_count));
            span.attribute("recode.decompiler.provider.memory.volatile_byte_count",
                           static_cast<std::int64_t>(memory_statistics.volatile_byte_count));
            span.attribute("recode.decompiler.provider.source",
                           pcode_statistics.decoder_fallback_count == 0U ? "project_snapshot"
                           : pcode_statistics.project_snapshot_hit_count == 0U ? "shared_decoder"
                                                                               : "mixed_project_and_decoder");
            telemetry::Span prototype_capture_span{"decompiler.prototype.assumptions.capture",
                                                   telemetry::current_operation_id(),
                                                   telemetry::SpanKind::internal, "decompiler"};
            prototype_capture_span.attribute("recode.function.address_hex",
                                              hex_offset(request.function.key.entry.offset));
            const auto prototype_assumptions = prototype_provider->captured_prototype_assumptions();
            if (!prototype_assumptions) {
                prototype_capture_span.attribute("recode.decompiler.prototype.capture_result", "conflicting_provider_answers");
                prototype_capture_span.fail("Prototype assumptions changed during one immutable decompilation request");
                span.fail("Prototype assumptions changed during one immutable decompilation request");
                log_failure("prototype_assumption_conflict");
                return std::unexpected(prototype_assumptions.error());
            }
            std::uint64_t supplied_prototype_count{};
            std::uint64_t root_prototype_count{};
            std::uint64_t callee_prototype_count{};
            std::uint64_t prototype_parameter_count{};
            std::uint64_t split_parameter_storage_count{};
            std::uint64_t no_return_prototype_count{};
            std::uint64_t inline_prototype_count{};
            std::uint64_t variadic_prototype_count{};
            std::string root_calling_convention{"unavailable"};
            for (const auto& assumption : *prototype_assumptions) {
                const bool is_root = assumption.function_address.space == request.function.key.entry.space &&
                                     assumption.function_address.offset == request.function.key.entry.offset;
                if (is_root)
                    ++root_prototype_count;
                else
                    ++callee_prototype_count;
                if (!assumption.prototype)
                    continue;
                ++supplied_prototype_count;
                prototype_parameter_count += assumption.prototype->parameters.size();
                split_parameter_storage_count += static_cast<std::uint64_t>(std::ranges::count_if(
                    assumption.prototype->parameters, [](const auto& parameter) {
                        return parameter.storage_pieces.size() > 1U;
                    }));
                no_return_prototype_count += static_cast<std::uint64_t>(assumption.prototype->no_return);
                inline_prototype_count += static_cast<std::uint64_t>(assumption.prototype->inline_function);
                variadic_prototype_count += static_cast<std::uint64_t>(assumption.prototype->variadic);
                if (is_root)
                    root_calling_convention = assumption.prototype->calling_convention.substr(0, 128);
            }
            prototype_capture_span.attribute("recode.decompiler.prototype.query_count",
                                             static_cast<std::int64_t>(prototype_assumptions->size()));
            prototype_capture_span.attribute("recode.decompiler.prototype.supplied_count",
                                             static_cast<std::int64_t>(supplied_prototype_count));
            prototype_capture_span.attribute("recode.decompiler.prototype.root_query_count",
                                             static_cast<std::int64_t>(root_prototype_count));
            prototype_capture_span.attribute("recode.decompiler.prototype.callee_query_count",
                                             static_cast<std::int64_t>(callee_prototype_count));
            prototype_capture_span.attribute("recode.decompiler.prototype.parameter_count",
                                             static_cast<std::int64_t>(prototype_parameter_count));
            prototype_capture_span.attribute("recode.decompiler.prototype.split_storage_parameter_count",
                                             static_cast<std::int64_t>(split_parameter_storage_count));
            prototype_capture_span.attribute("recode.decompiler.prototype.no_return_count",
                                             static_cast<std::int64_t>(no_return_prototype_count));
            prototype_capture_span.attribute("recode.decompiler.prototype.inline_count",
                                             static_cast<std::int64_t>(inline_prototype_count));
            prototype_capture_span.attribute("recode.decompiler.prototype.variadic_count",
                                             static_cast<std::int64_t>(variadic_prototype_count));
            prototype_capture_span.attribute("recode.decompiler.prototype.root_calling_convention",
                                             root_calling_convention);
            prototype_capture_span.result("captured");
            span.attribute("recode.decompiler.inferred_float_parameter_storage_count",
                           static_cast<std::int64_t>(prototype_provider->inferred_float_parameter_storage_count()));
            core::Decompilation decompilation;
            {
            telemetry::Span materialize_span{"decompiler.result_materialize", telemetry::current_operation_id(),
                                              telemetry::SpanKind::internal, "decompiler"};
            materialize_span.attribute("recode.function.address_hex", hex_offset(request.function.key.entry.offset));
            materialize_span.attribute("recode.decompiler.native_instruction_count",
                                       static_cast<std::int64_t>(result.raw_instructions.size()));
            decompilation.function = request.function.key;
            decompilation.prototype_assumptions = *prototype_assumptions;
            decompilation.read_revision = request.read_revision;
            decompilation.status = core::DecompilationStatus::complete;
            decompilation.has_hidden_return_parameter =
                std::ranges::any_of(result.recovered_prototype.parameters,
                                    [](const recode::decompiler::RecoveredParameterDescription& parameter) {
                                        return parameter.hidden_return;
                                    });
            if (const auto hidden_parameter = std::ranges::find_if(
                    result.recovered_prototype.parameters,
                    [](const recode::decompiler::RecoveredParameterDescription& parameter) {
                        return parameter.hidden_return;
                    });
                hidden_parameter != result.recovered_prototype.parameters.end())
                decompilation.hidden_return_parameter_name = hidden_parameter->name;
            if (request.include_text)
                decompilation.c_source = result.c_source;
            decompilation.high_pcode = result.high_pcode;
            if (request.include_control_flow)
                decompilation.control_flow_text = result.control_flow;
            // Retain the exact decoded snapshots fed to native Translate. The project listing can contain older
            // rows without provider Low P-Code and can cover gaps between candidate body ranges.
            {
                telemetry::Span raw_instruction_span{"decompiler.materialize.raw_instructions",
                                                     telemetry::current_operation_id(),
                                                     telemetry::SpanKind::internal, "decompiler"};
                std::uint64_t instruction_byte_count{};
                std::uint64_t provider_pcode_operation_count{};
                for (const auto& instruction : result.raw_instructions) {
                    const core::Address address{request.function.key.entry.space, instruction.address};
                    decompilation.raw_instructions.push_back(
                        core::materialize_decoded_instruction(instruction, address));
                    instruction_byte_count += instruction.length;
                    provider_pcode_operation_count += instruction.pcode.size();
                }
                raw_instruction_span.attribute("recode.decompiler.input_instruction_count",
                                               static_cast<std::int64_t>(result.raw_instructions.size()));
                raw_instruction_span.attribute("recode.decompiler.output_instruction_count",
                                               static_cast<std::int64_t>(decompilation.raw_instructions.size()));
                raw_instruction_span.attribute("recode.decompiler.instruction_byte_count",
                                               static_cast<std::int64_t>(instruction_byte_count));
                raw_instruction_span.attribute("recode.decompiler.provider_pcode_operation_count",
                                               static_cast<std::int64_t>(provider_pcode_operation_count));
                raw_instruction_span.result("complete");
            }
            {
                telemetry::Span markup_node_span{"decompiler.materialize.markup_nodes",
                                                 telemetry::current_operation_id(),
                                                 telemetry::SpanKind::internal, "decompiler"};
                for (const auto& node : result.clang_nodes) {
                    core::DecompilationMarkupNode snapshot;
                    snapshot.id = node.id;
                    snapshot.element = node.element;
                    snapshot.content = node.content;
                    snapshot.selectable = node.selectable;
                    snapshot.parent_id = node.parent_id;
                    snapshot.statement_id = node.statement_id;
                    snapshot.varnode_ref = node.varnode_ref;
                    snapshot.field_offset = node.field_offset;
                    snapshot.primary_operation_ref = node.primary_operation_ref;
                    snapshot.operation_refs = node.operation_refs;
                    snapshot.originating_addresses = node.originating_addresses;
                    decompilation.markup_nodes.push_back(std::move(snapshot));
                }
                markup_node_span.attribute("recode.decompiler.input_markup_node_count",
                                           static_cast<std::int64_t>(result.clang_nodes.size()));
                markup_node_span.attribute("recode.decompiler.output_markup_node_count",
                                           static_cast<std::int64_t>(decompilation.markup_nodes.size()));
                markup_node_span.result("complete");
            }
            {
                telemetry::Span provenance_span{"decompiler.materialize.provenance",
                                                telemetry::current_operation_id(),
                                                telemetry::SpanKind::internal, "decompiler"};
                std::uint64_t phi_input_count{};
                std::uint64_t operation_input_reference_count{};
                for (const auto& varnode : result.varnode_provenance) {
                    decompilation.varnode_provenance.push_back(core::DecompilationVarnodeProvenance{
                        varnode.create_index,
                        varnode.space,
                        varnode.offset,
                        varnode.size,
                        varnode.defining_op,
                        varnode.high_variable_name,
                        varnode.clang_node_ids,
                        varnode.referenced_operation,
                        varnode.stable_symbol_identity,
                        varnode.symbol_first_use_address,
                    });
                }
                decompilation.recovered_variables = result.recovered_variables;
                for (const auto& operation : result.pcode_provenance) {
                    core::DecompilationPcodeOperationProvenance snapshot{
                        operation.sequence,       operation.opcode,
                        operation.opcode_value,   operation.address_space,
                        operation.address,        operation.output_varnode,
                        operation.input_varnodes, operation.clang_node_ids,
                        operation.parent_block,   {},
                        operation.memory_space,   operation.call_target_space,
                        operation.call_target_address,
                    };
                    snapshot.phi_inputs.reserve(operation.phi_inputs.size());
                    phi_input_count += operation.phi_inputs.size();
                    operation_input_reference_count += operation.input_varnodes.size();
                    for (const auto& phi_input : operation.phi_inputs)
                        snapshot.phi_inputs.push_back(core::DecompilationPhiInputProvenance{
                            phi_input.operand_ordinal,
                            phi_input.predecessor_block,
                            phi_input.predecessor_outgoing_ordinal,
                            phi_input.incoming_ordinal,
                        });
                    decompilation.pcode_provenance.push_back(std::move(snapshot));
                }
                provenance_span.attribute("recode.decompiler.input_varnode_provenance_count",
                                          static_cast<std::int64_t>(result.varnode_provenance.size()));
                provenance_span.attribute("recode.decompiler.output_varnode_provenance_count",
                                          static_cast<std::int64_t>(decompilation.varnode_provenance.size()));
                provenance_span.attribute("recode.decompiler.output_recovered_local_symbol_count",
                                          static_cast<std::int64_t>(decompilation.recovered_variables.size()));
                provenance_span.attribute("recode.decompiler.input_pcode_provenance_count",
                                          static_cast<std::int64_t>(result.pcode_provenance.size()));
                provenance_span.attribute("recode.decompiler.output_pcode_provenance_count",
                                          static_cast<std::int64_t>(decompilation.pcode_provenance.size()));
                provenance_span.attribute("recode.decompiler.provenance.operation_input_reference_count",
                                          static_cast<std::int64_t>(operation_input_reference_count));
                provenance_span.attribute("recode.decompiler.provenance.phi_input_count",
                                          static_cast<std::int64_t>(phi_input_count));
                provenance_span.result("complete");
            }
            {
                telemetry::Span cfg_span{"decompiler.materialize.high_cfg", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "decompiler"};
                std::uint64_t back_edge_count{};
                std::uint64_t goto_edge_count{};
                std::uint64_t irreducible_edge_count{};
                std::uint64_t switch_default_edge_count{};
                for (const auto& block : result.high_control_flow_blocks) {
                    decompilation.high_control_flow_blocks.push_back(
                        core::DecompilationHighControlFlowBlock{block.id, block.address_space, block.entry_address});
                }
                for (const auto& edge : result.high_control_flow_edges) {
                    back_edge_count += static_cast<std::uint64_t>(edge.back_edge);
                    goto_edge_count += static_cast<std::uint64_t>(edge.goto_edge);
                    irreducible_edge_count += static_cast<std::uint64_t>(edge.irreducible);
                    switch_default_edge_count += static_cast<std::uint64_t>(edge.default_switch);
                    decompilation.high_control_flow_edges.push_back(core::DecompilationHighControlFlowEdge{
                        edge.source_block,
                        edge.target_block,
                        edge.outgoing_ordinal,
                        edge.incoming_ordinal,
                        edge.back_edge,
                        edge.loop_edge,
                        edge.irreducible,
                        edge.goto_edge,
                        edge.loop_exit,
                        edge.default_switch,
                        edge.condition_state,
                        edge.branch_condition_value,
                        edge.native_true_edge,
                        edge.condition_boolean_flip,
                        edge.fallthrough_when_true,
                    });
                }
                cfg_span.attribute("recode.decompiler.cfg.input_block_count",
                                   static_cast<std::int64_t>(result.high_control_flow_blocks.size()));
                cfg_span.attribute("recode.decompiler.cfg.output_block_count",
                                   static_cast<std::int64_t>(decompilation.high_control_flow_blocks.size()));
                cfg_span.attribute("recode.decompiler.cfg.input_edge_count",
                                   static_cast<std::int64_t>(result.high_control_flow_edges.size()));
                cfg_span.attribute("recode.decompiler.cfg.output_edge_count",
                                   static_cast<std::int64_t>(decompilation.high_control_flow_edges.size()));
                cfg_span.attribute("recode.decompiler.cfg.back_edge_count", static_cast<std::int64_t>(back_edge_count));
                cfg_span.attribute("recode.decompiler.cfg.goto_edge_count", static_cast<std::int64_t>(goto_edge_count));
                cfg_span.attribute("recode.decompiler.cfg.irreducible_edge_count",
                                   static_cast<std::int64_t>(irreducible_edge_count));
                cfg_span.attribute("recode.decompiler.cfg.switch_default_edge_count",
                                   static_cast<std::int64_t>(switch_default_edge_count));
                cfg_span.result("complete");
            }
            {
                telemetry::Span instruction_map_span{"decompiler.materialize.instruction_provenance",
                                                     telemetry::current_operation_id(),
                                                     telemetry::SpanKind::internal, "decompiler"};
                std::uint64_t exact_operation_link_count{};
                std::uint64_t exact_markup_link_count{};
                std::array<std::uint64_t, 3> debug_mapping_kinds{};
                for (const auto& instruction : result.instruction_provenance) {
                    exact_operation_link_count += instruction.pcode_operations.size();
                    exact_markup_link_count += instruction.clang_node_ids.size();
                    decompilation.instruction_provenance.push_back(core::DecompilationInstructionProvenance{
                        instruction.address_space,
                        instruction.address,
                        instruction.length,
                        instruction.pcode_operations,
                        instruction.clang_node_ids,
                    });
                }
                decompilation.debug_instruction_mappings = result.debug_instruction_mappings;
                for (const auto& mapping : decompilation.debug_instruction_mappings)
                    ++debug_mapping_kinds.at(static_cast<std::size_t>(mapping.kind));
                instruction_map_span.attribute("recode.decompiler.input_instruction_provenance_count",
                                               static_cast<std::int64_t>(result.instruction_provenance.size()));
                instruction_map_span.attribute("recode.decompiler.output_instruction_provenance_count",
                                               static_cast<std::int64_t>(decompilation.instruction_provenance.size()));
                instruction_map_span.attribute("recode.decompiler.provenance.exact_operation_link_count",
                                               static_cast<std::int64_t>(exact_operation_link_count));
                instruction_map_span.attribute("recode.decompiler.provenance.exact_markup_link_count",
                                               static_cast<std::int64_t>(exact_markup_link_count));
                instruction_map_span.attribute("recode.decompiler.input_debug_mapping_count",
                                               static_cast<std::int64_t>(result.debug_instruction_mappings.size()));
                instruction_map_span.attribute("recode.decompiler.debug_mapping.semantic_count",
                                               static_cast<std::int64_t>(debug_mapping_kinds[0]));
                instruction_map_span.attribute("recode.decompiler.debug_mapping.data_flow_count",
                                               static_cast<std::int64_t>(debug_mapping_kinds[1]));
                instruction_map_span.attribute("recode.decompiler.debug_mapping.coverage_count",
                                               static_cast<std::int64_t>(debug_mapping_kinds[2]));
                instruction_map_span.result("complete");
            }
            decompilation.output_warning_record_count = result.output_warning_record_count;
            decompilation.output_warning_comment_count = result.output_warning_comment_count;
            decompilation.output_error_count = result.output_error_count;
            decompilation.warning_capture_failure_count = result.warning_capture_failure_count;
            decompilation.duplicate_warning_comment_count = result.duplicate_warning_comment_count;
            decompilation.rendered_warning_comment_count = result.rendered_warning_comment_count;
            decompilation.diagnostic_reconciliation_mismatch_count =
                result.diagnostic_reconciliation_mismatch_count;
            materialize_span.attribute("recode.decompiler.output_warning_record_count",
                                       static_cast<std::int64_t>(decompilation.output_warning_record_count));
            materialize_span.attribute("recode.decompiler.output_warning_comment_count",
                                       static_cast<std::int64_t>(decompilation.output_warning_comment_count));
            materialize_span.attribute("recode.decompiler.output_error_count",
                                       static_cast<std::int64_t>(decompilation.output_error_count));
            materialize_span.attribute("recode.decompiler.warning_capture_failure_count",
                                       static_cast<std::int64_t>(decompilation.warning_capture_failure_count));
            materialize_span.attribute("recode.decompiler.rendered_warning_comment_count",
                                       static_cast<std::int64_t>(decompilation.rendered_warning_comment_count));
            materialize_span.attribute("recode.decompiler.diagnostic_reconciliation_mismatch_count",
                                       static_cast<std::int64_t>(decompilation.diagnostic_reconciliation_mismatch_count));
            materialize_span.attribute("recode.decompiler.instruction_count",
                                       static_cast<std::int64_t>(decompilation.raw_instructions.size()));
            materialize_span.result(decompilation.diagnostic_reconciliation_mismatch_count != 0U
                                        ? "completed_with_telemetry_mismatch"
                                        : decompilation.output_error_count != 0U ? "completed_with_output_errors"
                                        : decompilation.output_warning_comment_count != 0U ? "completed_with_warnings"
                                                                                           : "complete");
            }
            span.attribute("recode.decompiler.raw_instruction_count",
                           static_cast<std::int64_t>(decompilation.raw_instructions.size()));
            span.attribute("recode.decompiler.high_pcode_bytes",
                           static_cast<std::int64_t>(decompilation.high_pcode.size()));
            span.attribute("recode.decompiler.markup_node_count",
                           static_cast<std::int64_t>(decompilation.markup_nodes.size()));
            span.attribute("recode.decompiler.pcode_operation_count",
                           static_cast<std::int64_t>(decompilation.pcode_provenance.size()));
            span.attribute("recode.decompiler.output_bytes", static_cast<std::int64_t>(decompilation.c_source.size()));
            span.attribute("recode.decompiler.output_warning_record_count",
                           static_cast<std::int64_t>(decompilation.output_warning_record_count));
            span.attribute("recode.decompiler.output_warning_comment_count",
                           static_cast<std::int64_t>(decompilation.output_warning_comment_count));
            span.attribute("recode.decompiler.output_error_count",
                           static_cast<std::int64_t>(decompilation.output_error_count));
            span.attribute("recode.decompiler.rendered_warning_comment_count",
                           static_cast<std::int64_t>(decompilation.rendered_warning_comment_count));
            span.attribute("recode.decompiler.has_output_warning",
                           decompilation.rendered_warning_comment_count != 0U);
            span.attribute("recode.decompiler.has_output_error", decompilation.output_error_count != 0U);
            span.result(decompilation.diagnostic_reconciliation_mismatch_count != 0U
                            ? "completed_with_telemetry_mismatch"
                            : decompilation.output_error_count != 0U ? "completed_with_output_errors"
                            : decompilation.output_warning_comment_count != 0U ? "completed_with_warnings"
                                                                               : "complete");
            const auto completion_flow_statistics = flow_provider
                                                        ? flow_provider->statistics()
                                                        : FlowProviderStatistics{};
            telemetry::log(
                telemetry::Severity::debug, "decompiler", "Decompilation completed",
                std::array{telemetry::Field{"recode.function.id", function_id},
                           telemetry::Field{"recode.function.address", function_address},
                           telemetry::Field{"recode.decompiler.imported_tail_fallback_scan_used",
                                            imported_tail_evidence.fallback_scan_used},
                           telemetry::Field{"recode.decompiler.imported_tail_fallback_scan_complete",
                                            imported_tail_evidence.fallback_scan_complete},
                           telemetry::Field{"recode.decompiler.imported_tail_fallback_small_body_instruction_count",
                                            static_cast<std::int64_t>(
                                                imported_tail_calls->fallback_small_body_instructions().size())},
                           telemetry::Field{"recode.decompiler.provider.flow.small_terminal_indirect_tail_callreturn_count",
                                            static_cast<std::int64_t>(
                                                completion_flow_statistics.small_terminal_indirect_tail_callreturn_count)},
                           telemetry::Field{"recode.decompiler.provider.flow.root_stack_relay_callreturn_count",
                                            static_cast<std::int64_t>(
                                                completion_flow_statistics.root_stack_relay_callreturn_count)},
                           telemetry::Field{"recode.decompiler.provider.flow.recovered_child_callreturn_override_count",
                                            static_cast<std::int64_t>(
                                                completion_flow_statistics.recovered_child_callreturn_override_count)},
                           telemetry::Field{"recode.decompiler.provider.flow.accepted_callreturn_override_count",
                                            static_cast<std::int64_t>(
                                                completion_flow_statistics.accepted_override_count)},
                           telemetry::Field{"recode.decompiler.tail_dispatch_expansion_skipped_for_indirect_wrapper",
                                            indirect_tail_callreturn_transfer_rewritten},
                           telemetry::Field{"recode.decompiler.short_fallthrough_recovery_applied",
                                            short_fallthrough_redecompile_applied},
                           telemetry::Field{"recode.decompiler.short_fallthrough_recovery_instruction_count",
                                            static_cast<std::int64_t>(short_fallthrough_instruction_count)},
                           telemetry::Field{"recode.decompiler.short_fallthrough_recovery_byte_count",
                                            static_cast<std::int64_t>(short_fallthrough_byte_count)},
                           telemetry::Field{"recode.decompiler.short_fallthrough_recovery_reached_return",
                                            short_fallthrough_reached_return},
                           telemetry::Field{"recode.decompiler.short_fallthrough_recovery_failed",
                                            short_fallthrough_redecompile_failed},
                           telemetry::Field{"recode.decompiler.short_fallthrough_candidate_output_bytes",
                                            static_cast<std::int64_t>(short_fallthrough_candidate_output_bytes)},
                           telemetry::Field{"recode.decompiler.short_fallthrough_candidate_has_missing_halt",
                                            short_fallthrough_candidate_has_missing_halt},
                           telemetry::Field{"recode.decompiler.short_fallthrough_candidate_has_out_of_bounds_warning",
                                            short_fallthrough_candidate_has_out_of_bounds_warning},
                           telemetry::Field{"recode.decompiler.short_fallthrough_candidate_selected",
                                            short_fallthrough_redecompile_applied},
                           telemetry::Field{"recode.decompiler.short_fallthrough_adjacent_body_used",
                                            short_fallthrough_adjacent_body_used},
                           telemetry::Field{"recode.decompiler.short_fallthrough_adjacent_body_memory_fallback_used",
                                            short_fallthrough_adjacent_body_memory_fallback_used},
                           telemetry::Field{"recode.decompiler.short_fallthrough_adjacent_body_bytes",
                                            static_cast<std::int64_t>(short_fallthrough_adjacent_body_bytes)},
                           telemetry::Field{"recode.decompiler.short_fallthrough_adjacent_body_instruction_count",
                                            static_cast<std::int64_t>(
                                                short_fallthrough_adjacent_body_instruction_count)},
                           telemetry::Field{"recode.decompiler.raw_instruction_count",
                                            static_cast<std::int64_t>(decompilation.raw_instructions.size())},
                           telemetry::Field{"recode.decompiler.pcode_operation_count",
                                            static_cast<std::int64_t>(decompilation.pcode_provenance.size())},
                           telemetry::Field{"recode.decompiler.output_bytes",
                                            static_cast<std::int64_t>(decompilation.c_source.size())},
                           telemetry::Field{"recode.decompiler.output_warning_comment_count",
                                            static_cast<std::int64_t>(decompilation.output_warning_comment_count)},
                           telemetry::Field{"recode.decompiler.output_error_count",
                                            static_cast<std::int64_t>(decompilation.output_error_count)}});
            return decompilation;
        } catch (const ghidra::DecoderError& error) {
            return fallback_after_native_failure(std::string("Native decompiler decoder failure: ") + error.explain,
                                                 "decoder", "DecoderError");
        } catch (const ghidra::LowlevelError& error) {
            return fallback_after_native_failure(std::string("Native decompiler failure: ") + error.explain,
                                                 "native_analysis", "LowlevelError");
        } catch (const std::exception& error) {
            return fallback_after_native_failure(std::string("Native decompiler range recovery used: ") + error.what(),
                                                 "exception", "std::exception");
        } catch (...) {
            return fallback_after_native_failure(
                "Native decompiler range recovery used after an unknown native exception", "unknown", "unknown");
        }
    }

private:
    /// Builds or reuses a compact symbol catalog so concurrent functions do not replay project-wide SQLite pages.
    /// @param project_query Revision-pinned project view supplying symbols and exact typed-data extents.
    /// @param types Revision-cached type index used to size typed global symbols.
    /// @param address_space Native code/data space whose symbol aliases can affect this decompilation.
    /// @param exception_stage Bounded stage label updated before each storage phase for failure diagnostics.
    /// @return Shared catalog plus a hit marker; unrelated function artifact revisions do not invalidate it.
    [[nodiscard]] ProjectSymbolCatalogAccess project_symbol_catalog(
        const std::shared_ptr<const core::contracts::IProjectQuery>& project_query,
        const std::shared_ptr<const ProjectTypeSnapshot>& types, const core::AddressSpaceId& address_space,
        std::string& exception_stage) const {
        static_cast<void>(types); // Data types are used only after a function's data accesses are known.
        constexpr std::size_t maximum_shared_catalog_bytes{64U * 1024U * 1024U};
        constexpr std::size_t maximum_import_catalog_rows{16'384U};
        telemetry::Span span{"decompiler.provider.symbols.snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "decompiler"};
        if (!project_query) {
            span.result("provider_unavailable");
            return {};
        }
        const auto family_revision = project_query->project_model_family_revision(
            core::contracts::ProjectModelFamily::symbols);
        const auto revision = family_revision ? *family_revision : project_query->current_revision().value;
        const auto address_name = address_space.name();
        span.attribute("recode.decompiler.provider.symbols.family_revision", static_cast<std::int64_t>(revision));
        span.attribute("recode.decompiler.provider.symbols.family_revision_fallback", !family_revision.has_value());
        span.attribute("recode.decompiler.provider.symbols.catalog_kind", "external_import_symbols");
        std::scoped_lock cache_lock{project_symbol_catalog_mutex_};
        if (project_symbol_catalog_ && project_symbol_catalog_->family_revision == revision &&
            project_symbol_catalog_->address_space == address_name) {
            span.attribute("recode.decompiler.provider.symbols.cache_hit", true);
            span.attribute("recode.decompiler.provider.symbols.import_count",
                           static_cast<std::int64_t>(project_symbol_catalog_->symbols.size()));
            span.attribute("recode.decompiler.provider.symbols.retained_bytes",
                           static_cast<std::int64_t>(project_symbol_catalog_->estimated_heap_bytes));
            span.result("cache_hit");
            return ProjectSymbolCatalogAccess{project_symbol_catalog_, true};
        }

        project_symbol_catalog_.reset();
        auto catalog = std::make_shared<ProjectSymbolCatalogSnapshot>();
        catalog->family_revision = revision;
        catalog->address_space = address_name;
        using EnumerationKind = core::contracts::ProjectModelEnumerationKind;
        constexpr auto page_size = core::contracts::maximum_project_model_enumeration_page_size;
        exception_stage = "project_import_symbol_query";
        std::size_t symbol_offset{};
        std::size_t symbol_page_count{};
        std::optional<std::size_t> symbol_total;
        while (!symbol_total || symbol_offset < *symbol_total) {
            const auto page = project_query->project_symbol_classification_page(
                core::SymbolKind::external, core::SymbolSource::import, symbol_offset, page_size);
            if (!page) {
                span.fail(page.error(), "read_import_symbol_page");
                throw std::runtime_error("Unable to read indexed imported symbol page: " + page.error().message);
            }
            if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                    *page, EnumerationKind::symbols, symbol_offset, page_size, symbol_total);
                !valid) {
                span.fail(valid.error(), "validate_import_symbol_page");
                throw std::runtime_error("Invalid indexed imported symbol page: " + valid.error().message);
            }
            ++symbol_page_count;
            const auto* rows = std::get_if<std::vector<core::Symbol>>(&page->rows);
            if (rows == nullptr)
                throw std::runtime_error("Imported symbol page returned a different row family");
            symbol_total = page->total_count;
            if (*symbol_total > maximum_import_catalog_rows) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Imported symbol catalog exceeds the 16,384-row bounded decompiler metadata limit");
                span.fail(error, "validate_import_catalog_size");
                throw std::runtime_error(error.message);
            }
            for (const auto& symbol : *rows) {
                if (symbol.kind != core::SymbolKind::external || symbol.source != core::SymbolSource::import)
                    continue;
                ++catalog->import_source_symbol_count;
                ++catalog->external_kind_symbol_count;
                ++catalog->imported_symbol_count;
                if (symbol.address && symbol.address->space == address_space) {
                    ++catalog->same_space_import_count;
                    catalog->import_slot_addresses.push_back(symbol.address->offset);
                }
                // Opaque GZF external identities need their retained import spelling even when no native slot address
                // exists on the symbol row. Address-only slots are kept separately for memory volatility handling.
                if (!symbol.name.empty() &&
                    ((symbol.address && symbol.address->space == address_space) ||
                     !symbol.external_identity.empty()))
                    catalog->symbols.push_back(symbol);
            }
            if (rows->empty())
                break;
            symbol_offset += rows->size();
        }
        catalog->import_catalog_symbol_count = symbol_total.value_or(0U);
        span.attribute("recode.decompiler.provider.symbols.page_count", static_cast<std::int64_t>(symbol_page_count));
        span.attribute("recode.decompiler.provider.symbols.page_size", static_cast<std::int64_t>(page_size));
        span.attribute("recode.decompiler.provider.symbols.page_mode", "symbols_by_classification_index");
        std::ranges::sort(catalog->import_slot_addresses);
        catalog->import_slot_addresses.erase(
            std::unique(catalog->import_slot_addresses.begin(), catalog->import_slot_addresses.end()),
            catalog->import_slot_addresses.end());

        std::size_t estimated_bytes = sizeof(ProjectSymbolCatalogSnapshot) +
                                      catalog->symbols.capacity() * sizeof(core::Symbol) +
                                      catalog->import_slot_addresses.capacity() * sizeof(std::uint64_t);
        const auto add_estimate = [&estimated_bytes](std::size_t amount) {
            estimated_bytes = amount > std::numeric_limits<std::size_t>::max() - estimated_bytes
                                  ? std::numeric_limits<std::size_t>::max()
                                  : estimated_bytes + amount;
        };
        for (const auto& symbol : catalog->symbols) {
            add_estimate(symbol.id.value().capacity() + symbol.external_identity.capacity() + symbol.name.capacity() +
                         symbol.namespace_name.capacity() + 4U * sizeof(void*));
            if (symbol.data_type)
                add_estimate(symbol.data_type->value().capacity());
        }
        catalog->estimated_heap_bytes = estimated_bytes;
        span.attribute("recode.decompiler.provider.symbols.cache_hit", false);
        span.attribute("recode.decompiler.provider.symbols.import_count",
                       static_cast<std::int64_t>(catalog->import_catalog_symbol_count));
        span.attribute("recode.decompiler.provider.symbols.retained_count",
                       static_cast<std::int64_t>(catalog->symbols.size()));
        span.attribute("recode.decompiler.provider.symbols.estimated_bytes",
                       static_cast<std::int64_t>(std::min<std::size_t>(
                           estimated_bytes, static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))));
        if (estimated_bytes <= maximum_shared_catalog_bytes) {
            project_symbol_catalog_ = catalog;
            span.result("indexed_import_catalog_cached");
        } else {
            span.result("indexed_import_catalog_over_budget");
        }
        return ProjectSymbolCatalogAccess{std::move(catalog), false};
    }

    /// Builds or reuses a lightweight resolver for one type-family revision without enumerating all types.
    /// @param project_query Immutable project view shared by all queries in this decompilation, or null when no
    /// project metadata provider is available.
    /// @return Immutable bounded type cache, or an empty pointer when project metadata is unavailable.
    [[nodiscard]] std::shared_ptr<const ProjectTypeSnapshot> project_type_snapshot(
        const std::shared_ptr<const core::contracts::IProjectQuery>& project_query,
        std::uint32_t pointer_size = 8U) const {
        telemetry::Span snapshot_span{"decompiler.provider.types.snapshot", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "decompiler"};
        snapshot_span.attribute("recode.decompiler.provider.types.available", project_query != nullptr);
        if (!project_query) {
            snapshot_span.result("provider_unavailable");
            return {};
        }
        const auto family_revision = project_query->project_model_family_revision(
            core::contracts::ProjectModelFamily::types);
        const auto revision = family_revision ? *family_revision : project_query->current_revision().value;
        snapshot_span.attribute("recode.decompiler.provider.types.family_revision",
                                static_cast<std::int64_t>(revision));
        snapshot_span.attribute("recode.decompiler.provider.types.family_revision_fallback", !family_revision);
        std::scoped_lock lock(type_snapshot_mutex_);
        if (type_snapshot_ && type_snapshot_family_revision_ == revision &&
            type_snapshot_->pointer_size == pointer_size) {
            snapshot_span.attribute("recode.decompiler.provider.types.source", "type_family_revision_cache");
            snapshot_span.attribute("recode.decompiler.provider.types.cached_type_count",
                                    static_cast<std::int64_t>(type_snapshot_->cached_type_count()));
            snapshot_span.attribute("recode.decompiler.provider.types.type_family_revision",
                                    static_cast<std::int64_t>(revision));
            snapshot_span.result("cache_hit");
            return type_snapshot_;
        }
        auto snapshot = std::make_shared<ProjectTypeSnapshot>();
        snapshot->pointer_size = pointer_size;
        if (const auto maximum_size = project_query->maximum_data_type_size_checked(); maximum_size) {
            snapshot->maximum_type_size = std::max<std::uint64_t>(1U, *maximum_size);
        } else if (maximum_size.error().code != core::DiagnosticCode::unsupported) {
            snapshot_span.fail(maximum_size.error(), "read_maximum_type_size");
            throw std::runtime_error("Unable to read indexed maximum type size: " + maximum_size.error().message);
        }
        const auto validated_family_revision = project_query->project_model_family_revision(
            core::contracts::ProjectModelFamily::types);
        const bool family_revision_changed = family_revision
                                                 ? (!validated_family_revision ||
                                                    *validated_family_revision != revision)
                                                 : project_query->current_revision().value != revision;
        if (family_revision_changed) {
            const auto error = core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Pinned project type-family resolver changed revision during setup");
            snapshot_span.fail(error, "validate_project_revision");
            throw std::runtime_error(error.message);
        }
        type_snapshot_family_revision_ = revision;
        type_snapshot_ = std::move(snapshot);
        snapshot_span.attribute("recode.decompiler.provider.types.source", "lazy_indexed_family_resolver");
        snapshot_span.attribute("recode.decompiler.provider.types.type_family_revision",
                                static_cast<std::int64_t>(revision));
        snapshot_span.attribute("recode.decompiler.provider.types.maximum_size",
                                static_cast<std::int64_t>(type_snapshot_->maximum_type_size));
        snapshot_span.attribute("recode.decompiler.provider.types.cache_budget_bytes",
                                static_cast<std::int64_t>(8U * 1024U * 1024U));
        snapshot_span.result("resolver_ready");
        return type_snapshot_;
    }

    /// Converts canonical architecture facts into the native frontend description without inventing x86 metadata.
    [[nodiscard]] static recode::decompiler::ArchitectureDescription
    make_native_architecture(const core::ArchitectureDescription& source) {
        recode::decompiler::ArchitectureDescription result;
        result.name = source.architecture_id.empty() ? source.language_id : source.architecture_id;
        result.code_space = source.code_space.name();
        result.data_space = source.data_space.name();
        result.pointer_size = source.pointer_size;
        result.calling_convention = source.calling_conventions.empty() ? "default" : source.calling_conventions.front();
        for (std::size_t index = 0; index < source.spaces.size(); ++index) {
            const auto& space = source.spaces[index];
            result.spaces.push_back(recode::decompiler::SpaceDescription{
                space.id.name(), std::max<std::uint32_t>(1, space.address_bits / 8), space.addressable_unit_size,
                space.big_endian, static_cast<std::int32_t>(index), 0, space.physical});
        }
        for (const auto& register_description : source.registers)
            result.registers.push_back(
                recode::decompiler::RegisterDescription{register_description.name, register_description.storage});
        const auto stack = std::ranges::find_if(result.registers, [](const auto& register_description) {
            return register_description.name == "RSP" || register_description.name == "SP";
        });
        if (stack != result.registers.end())
            result.stack_register = stack->name;
        return result;
    }

    /// Provides the explicit compatibility architecture for callers that have no architecture contract yet.
    [[nodiscard]] static recode::decompiler::ArchitectureDescription default_native_architecture() {
        // Keep the provider's tested native space identifiers and register indexes.
        // A hand-written two-space approximation assigns the RAM id zero and
        // collides with the native processor-space conventions.
        return recode::decompiler::make_x86_64_architecture();
    }

    /// Produces a revision-stamped listing-backed C artifact when native flow discovers an unbounded target.
    /// This preserves a usable decompilation result for loader entry stubs while retaining the native diagnostic.
    /// @param request Exact function snapshot and revision captured for the decompilation.
    /// @param project_query Immutable query view shared by the failed native path, or null when no project view exists.
    /// @param diagnostic User-facing explanation retained with the listing fallback.
    /// @return A failed-status decompilation containing bounded listing text and the diagnostic.
    [[nodiscard]] core::Result<core::Decompilation> fallback(
        const core::contracts::DecompileRequest& request,
        const std::shared_ptr<const core::contracts::IProjectQuery>& project_query,
        const std::shared_ptr<QueryInstructionSnapshotCache>& instruction_snapshot_cache,
        std::string diagnostic) const {
        core::Decompilation result;
        result.function = request.function.key;
        result.read_revision = request.read_revision;
        result.status = core::DecompilationStatus::failed;
        result.c_source =
            "void " + (request.function.name.empty() ? std::string("entry") : request.function.name) + "() {\n";
        telemetry::Span fallback_span{"decompiler.listing_fallback", telemetry::current_operation_id(),
                                      telemetry::SpanKind::internal, "decompiler"};
        fallback_span.attribute("recode.function.id", request.function.key.entity.value());
        fallback_span.attribute("recode.function.address", core::format_address(request.function.key.entry));
        fallback_span.attribute("recode.decompiler.fallback.body_range_count",
                                static_cast<std::int64_t>(request.function.body.ranges().size()));
        bool have_cached_snapshot{};
        if (instruction_snapshot_cache) {
            const auto cached = instruction_snapshot_cache->instructions_for(request.function);
            if (cached) {
                have_cached_snapshot = true;
                fallback_span.attribute("recode.decompiler.fallback.instruction_source", "request_snapshot");
                for (const auto& instruction : **cached) {
                    result.raw_instructions.push_back(instruction);
                    result.c_source += "  /* " + instruction.assembly + " */\n";
                }
            }
        }
        if (!have_cached_snapshot && project_query) {
            // Fallback output is for one function, so resolve only its indexed body ranges. Calling instructions()
            // here silently materialized the complete project listing (6.3M candidates in a GTA5 trace) after a
            // native failure, adding seconds to the failed task and walking unrelated functions.
            fallback_span.attribute("recode.decompiler.fallback.instruction_source", "project_query_range");
            for (const auto& instruction : project_query->instructions_in(request.function.body)) {
                result.raw_instructions.push_back(instruction);
                result.c_source += "  /* " + instruction.assembly + " */\n";
            }
        }
        result.c_source += "}\n";
        fallback_span.attribute("recode.decompiler.fallback.instruction_count",
                                static_cast<std::int64_t>(result.raw_instructions.size()));
        fallback_span.result("returned");
        result.diagnostics.push_back(
            core::Diagnostic{core::Severity::warning, core::DiagnosticCode::parse_failure, std::move(diagnostic),
                             std::nullopt, "Refine the function body or provide complete architecture metadata."});
        return result;
    }

    std::filesystem::path sla_path_;
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    std::shared_ptr<const core::contracts::IMemoryProvider> memory_;
    /// Runtime source projects are C++; standalone consumers and tests keep the default C-printer behavior.
    bool cpp_features_enabled_{};
    mutable std::mutex type_snapshot_mutex_;
    mutable std::optional<std::uint64_t> type_snapshot_family_revision_;
    mutable std::shared_ptr<const ProjectTypeSnapshot> type_snapshot_;
    /// Serializes the bounded cold symbol-page walk and protects the single-revision native global catalog.
    mutable std::mutex project_symbol_catalog_mutex_;
    /// At most one address-space-specific symbol snapshot is retained, capped at 64 MiB.
    mutable std::shared_ptr<const ProjectSymbolCatalogSnapshot> project_symbol_catalog_;
};

} // namespace recode::services::decompiler
