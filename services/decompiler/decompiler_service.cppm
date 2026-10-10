// Module purpose: This module adapts immutable ReCode project snapshots and canonical providers to the native
// decompiler service. It preserves exact candidate body evidence, captures provenance, and returns read-revision-bound
// artifacts to project and RPC callers.
export module recode.service.decompiler;

import std;
import recode.core;
import recode.runtime.telemetry;
import recode.runtime.workers.pool;
import decompiler;
import recode.decompiler;

export namespace recode::services::decompiler {

namespace core = recode::core;
namespace telemetry = recode::runtime::telemetry;
namespace runtime = recode::runtime;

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

/// Bridges canonical memory reads to the native decompiler LoadImage contract.
class LegacyMemoryProvider final : public recode::decompiler::MemoryProvider {
public:
    /// Retains a non-owning shared provider for the duration of a decompiler task.
    LegacyMemoryProvider(std::shared_ptr<const core::contracts::IMemoryProvider> memory,
                         core::AddressSpaceId address_space)
        : memory_(std::move(memory)), address_space_(std::move(address_space)) {}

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
    /// Number of requests rejected because candidate evidence did not include the address.
    std::uint64_t candidate_evidence_rejected_count{};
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
};

/// Adapts the core decoder contract to the native decompiler p-code provider.
class ContractPcodeProvider final : public recode::decompiler::PcodeProvider {
public:
    /// Retains canonical decoder, memory, and optional exact candidate-body evidence for one native task.
    /// @param decoder Canonical instruction decoder used for missing project instructions.
    /// @param memory Immutable bytes used by decoder fallbacks and native memory reads.
    /// @param query Project snapshot used to reuse already decoded instructions.
    /// @param address_space Code address space interpreted by this provider.
    /// @param candidate_body_ranges Exact candidate intervals guarded against unrecorded instruction starts.
    /// @param candidate_instruction_starts Starts whose immutable decode evidence belongs to the candidate.
    ContractPcodeProvider(std::shared_ptr<const core::contracts::IPCodeDecoder> decoder,
                          std::shared_ptr<const core::contracts::IMemoryProvider> memory,
                          std::shared_ptr<const core::contracts::IProjectQuery> query,
                          core::AddressSpaceId address_space,
                          std::vector<recode::decompiler::FunctionCodeRange> candidate_body_ranges = {},
                          std::vector<std::uint64_t> candidate_instruction_starts = {})
        : decoder_(std::move(decoder)), memory_(std::move(memory)), query_(std::move(query)),
          address_space_(std::move(address_space)), candidate_body_ranges_(std::move(candidate_body_ranges)),
          candidate_instruction_starts_(std::move(candidate_instruction_starts)) {}

    /// Reuses analyzed p-code and falls back to the shared Sleigh decoder for missing instructions.
    /// `address` is a code-space offset; a provider error is returned when memory access or decoding fails.
    /// @param address Code-space byte offset whose p-code instructions are requested.
    /// @return Reused or newly decoded instruction, or a bounded diagnostic when evidence is unavailable.
    [[nodiscard]] std::expected<recode::decompiler::Instruction, recode::decompiler::ProviderError>
    decode(std::uint64_t address) const override {
        decode_request_count_.fetch_add(1U, std::memory_order_relaxed);
        for (const auto& range : candidate_body_ranges_)
            if (range.start <= address && address < range.end_exclusive &&
                !std::ranges::binary_search(candidate_instruction_starts_, address)) {
                candidate_evidence_rejected_count_.fetch_add(1U, std::memory_order_relaxed);
                return std::unexpected(recode::decompiler::ProviderError{
                    "Candidate decompilation requested an instruction without captured body evidence"});
            }
        if (query_) {
            if (auto instruction = query_->instruction_at(core::Address{address_space_, address});
                instruction && !instruction->pcode.operations.empty()) {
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
        memory_read_count_.fetch_add(1U, std::memory_order_relaxed);
        auto bytes = memory_->read(core::Address{address_space_, address}, 16);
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
        return *decoded;
    }

    /// Returns aggregate source and fallback counts after native body decoding completes.
    /// @return A snapshot of project reuse, evidence rejection, memory read, and decoder outcomes.
    [[nodiscard]] PcodeProviderStatistics statistics() const noexcept {
        return PcodeProviderStatistics{
            decode_request_count_.load(std::memory_order_relaxed),
            project_snapshot_hit_count_.load(std::memory_order_relaxed),
            project_snapshot_miss_count_.load(std::memory_order_relaxed),
            candidate_evidence_rejected_count_.load(std::memory_order_relaxed),
            memory_read_count_.load(std::memory_order_relaxed),
            memory_read_failure_count_.load(std::memory_order_relaxed),
            decoder_fallback_count_.load(std::memory_order_relaxed),
            decoder_success_count_.load(std::memory_order_relaxed),
            decoder_failure_count_.load(std::memory_order_relaxed),
        };
    }

private:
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
    core::AddressSpaceId address_space_;
    /// Exact candidate intervals containing no unrecorded instruction addresses.
    std::vector<recode::decompiler::FunctionCodeRange> candidate_body_ranges_;
    /// Sorted instruction starts captured as immutable evidence for the candidate body.
    std::vector<std::uint64_t> candidate_instruction_starts_;
    /// Number of p-code requests observed at this provider boundary.
    mutable std::atomic<std::uint64_t> decode_request_count_{};
    /// Number of project p-code snapshots reused without a decoder fallback.
    mutable std::atomic<std::uint64_t> project_snapshot_hit_count_{};
    /// Number of absent or p-code-empty project snapshots.
    mutable std::atomic<std::uint64_t> project_snapshot_miss_count_{};
    /// Number of requests blocked by exact candidate instruction evidence.
    mutable std::atomic<std::uint64_t> candidate_evidence_rejected_count_{};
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
};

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
    /// Number of child bodies rejected because they conflict with candidate instruction evidence.
    std::uint64_t conflicting_evidence_skipped_count{};
    /// Number of child bodies containing an indirect branch and therefore excluded.
    std::uint64_t indirect_dispatcher_skipped_count{};
    /// Number of repeated function targets collapsed into one child body.
    std::uint64_t duplicate_target_count{};
    /// Number of child bodies accepted by all discovery filters.
    std::uint64_t child_body_accepted_count{};
    /// Number of accepted snapshots later rejected because native half-open ranges cannot be represented.
    std::uint64_t unsafe_range_skipped_count{};
};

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
};

/// Supplies directly called function bodies while keeping indirect child dispatchers opaque.
class QueryFunctionProvider final : public recode::decompiler::FunctionProvider {
public:
    /// Captures the immutable query and exact root body used for bounded function discovery.
    /// @param query Project view used to resolve child functions and instructions.
    /// @param root Function snapshot whose body defines this decompilation's call-discovery boundary.
    QueryFunctionProvider(std::shared_ptr<const core::contracts::IProjectQuery> query, core::FunctionSnapshot root)
        : query_(std::move(query)), root_(std::move(root)) {}

    /// Returns direct child bodies whose bounded code can be decoded independently.
    [[nodiscard]] std::vector<recode::decompiler::FunctionDescription> functions() const override {
        if (!query_ || root_.body.empty())
            return {};
        std::map<core::Address, core::FunctionSnapshot> callees;
        for (const auto& instruction : query_->instructions_in(root_.body)) {
            if (!root_.instruction_starts.empty() &&
                std::ranges::find(root_.instruction_starts, instruction.key.address.offset) ==
                    root_.instruction_starts.end()) {
                instruction_evidence_excluded_count_.fetch_add(1U, std::memory_order_relaxed);
                continue;
            }
            if (!instruction.flow.target || instruction.flow.kind == core::FlowKind::indirect_branch ||
                instruction.flow.kind == core::FlowKind::indirect_call || *instruction.flow.target == root_.key.entry) {
                if (instruction.flow.kind == core::FlowKind::indirect_branch ||
                    instruction.flow.kind == core::FlowKind::indirect_call)
                    indirect_target_skipped_count_.fetch_add(1U, std::memory_order_relaxed);
                else if (instruction.flow.target && *instruction.flow.target == root_.key.entry)
                    root_recursion_skipped_count_.fetch_add(1U, std::memory_order_relaxed);
                continue;
            }
            auto child = query_->function_at(*instruction.flow.target);
            if (!child) {
                child_function_missing_count_.fetch_add(1U, std::memory_order_relaxed);
                continue;
            }
            if (child->body.empty()) {
                child_body_empty_count_.fetch_add(1U, std::memory_order_relaxed);
                continue;
            }
            const auto child_instructions = query_->instructions_in(child->body);
            // A legacy child body that claims a different instruction inside the pinned root range cannot safely be
            // combined with the candidate; leave that call unresolved instead of borrowing the conflicting bytes.
            if (!root_.instruction_starts.empty() &&
                std::ranges::any_of(child_instructions, [&](const auto& child_instruction) {
                    return root_.body.contains(child_instruction.key.address) &&
                           std::ranges::find(root_.instruction_starts, child_instruction.key.address.offset) ==
                               root_.instruction_starts.end();
                })) {
                conflicting_evidence_skipped_count_.fetch_add(1U, std::memory_order_relaxed);
                continue;
            }
            if (std::ranges::any_of(child_instructions, [](const auto& candidate) {
                    return candidate.flow.kind == core::FlowKind::indirect_branch;
                })) {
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

    /// Returns aggregate discovery decisions after native function inventory setup.
    /// @return Counts of accepted child bodies and each bounded exclusion reason.
    [[nodiscard]] FunctionDiscoveryStatistics statistics() const noexcept {
        return FunctionDiscoveryStatistics{
            instruction_evidence_excluded_count_.load(std::memory_order_relaxed),
            indirect_target_skipped_count_.load(std::memory_order_relaxed),
            root_recursion_skipped_count_.load(std::memory_order_relaxed),
            child_function_missing_count_.load(std::memory_order_relaxed),
            child_body_empty_count_.load(std::memory_order_relaxed),
            conflicting_evidence_skipped_count_.load(std::memory_order_relaxed),
            indirect_dispatcher_skipped_count_.load(std::memory_order_relaxed),
            duplicate_target_count_.load(std::memory_order_relaxed),
            child_body_accepted_count_.load(std::memory_order_relaxed),
            unsafe_range_skipped_count_.load(std::memory_order_relaxed),
        };
    }

private:
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    core::FunctionSnapshot root_;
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
    /// Number of child bodies conflicting with exact candidate evidence.
    mutable std::atomic<std::uint64_t> conflicting_evidence_skipped_count_{};
    /// Number of child bodies with unsupported indirect dispatcher branches.
    mutable std::atomic<std::uint64_t> indirect_dispatcher_skipped_count_{};
    /// Number of duplicate function targets collapsed by the ordered map.
    mutable std::atomic<std::uint64_t> duplicate_target_count_{};
    /// Number of unique child bodies that passed discovery filters.
    mutable std::atomic<std::uint64_t> child_body_accepted_count_{};
    /// Number of child bodies whose inclusive ranges cannot become native half-open intervals.
    mutable std::atomic<std::uint64_t> unsafe_range_skipped_count_{};
};

/// Owns one revision's type descriptors and direct lookup indexes, built once and shared read-only by requests.
struct ProjectTypeSnapshot final {
    std::map<std::string, core::DataTypeDescriptor> by_id;
    std::map<std::string, std::string> id_by_name;
};

/// Converts projected canonical data types into the provider descriptions used by native decompilation.
class QueryTypeProvider final : public recode::decompiler::TypeProvider {
public:
    /// Retains the immutable type snapshot shared by every function in the current project revision.
    explicit QueryTypeProvider(std::shared_ptr<const ProjectTypeSnapshot> types) : types_(std::move(types)) {}

    /// Resolves a canonical type ID or source name to native type metadata.
    [[nodiscard]] std::optional<recode::decompiler::TypeDescription> type_named(std::string_view name) const override {
        if (!types_)
            return std::nullopt;
        auto found = types_->by_id.find(std::string{name});
        if (found == types_->by_id.end()) {
            const auto named_id = types_->id_by_name.find(std::string{name});
            if (named_id == types_->id_by_name.end())
                return std::nullopt;
            found = types_->by_id.find(named_id->second);
        }
        if (found == types_->by_id.end())
            return std::nullopt;
        return describe(found->second);
    }

private:
    /// Resolves a canonical type graph to the C++ spelling consumed by the native decompiler.
    /// Wrapper descriptors keep stable IDs for RPC mutations, but their source spelling must remain
    /// structural so generated function declarations do not reference an undeclared `Ptr_*` alias.
    [[nodiscard]] std::string source_name(std::string_view type_id, std::set<std::string>& active) const {
        if (!types_)
            return std::string{type_id};
        const auto found = types_->by_id.find(std::string{type_id});
        if (found == types_->by_id.end())
            return std::string{type_id};
        const auto& type = found->second;
        if (!active.insert(type.id).second)
            return type.name;
        if (type.kind == core::DataTypeKind::pointer) {
            const auto target = source_name(type.element_type, active);
            active.erase(type.id);
            return target + "*";
        }
        if (type.kind == core::DataTypeKind::array) {
            const auto element = source_name(type.element_type, active);
            active.erase(type.id);
            return element + "[" + std::to_string(type.element_count) + "]";
        }
        const auto result = type.name;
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
                return recode::decompiler::TypeKind::signed_integer;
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
        result.signed_value = source.signed_value;
        result.element_type = source.element_type;
        result.element_count = source.element_count;
        result.declaration = source.declaration;
        std::uint32_t ordinary_field_count = 0;
        for (const auto& field : source.fields) {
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
        return result;
    }

    std::shared_ptr<const ProjectTypeSnapshot> types_;
};

/// Exposes projected function signatures as address-keyed native prototypes.
class QueryPrototypeProvider final : public recode::decompiler::PrototypeProvider {
public:
    /// Captures the immutable project query and exact root snapshot for one decompilation task.
    /// @param query Project view used to resolve prototypes for other functions.
    /// @param address_space Code address space interpreted by native decompiler providers.
    /// @param root Function snapshot whose own prototype must not be borrowed from another same-entry body.
    QueryPrototypeProvider(std::shared_ptr<const core::contracts::IProjectQuery> query,
                           core::AddressSpaceId address_space, core::FunctionSnapshot root)
        : query_(std::move(query)), address_space_(std::move(address_space)), root_(std::move(root)) {}

    /// Returns the current projected signature for a function entry.
    [[nodiscard]] std::optional<recode::decompiler::PrototypeDescription>
    prototype_at(std::uint64_t address) const override {
        const bool is_root = root_.key.entry.space == address_space_ && root_.key.entry.offset == address;
        // The explicit root snapshot is already revision-bound and remains usable even for standalone callers
        // without a project-wide query service.
        const auto found = is_root  ? std::optional{root_}
                           : query_ ? query_->function_at(core::Address{address_space_, address})
                                    : std::nullopt;
        if (!found) {
            record_prototype_query(address, std::nullopt);
            return std::nullopt;
        }
        recode::decompiler::PrototypeDescription result;
        result.no_return = found->no_return;
        // A non-returning analyzer fact remains useful without a full signature.
        if (!found->signature) {
            if (!result.no_return) {
                record_prototype_query(address, std::nullopt);
                return std::nullopt;
            }
            record_prototype_query(address, result);
            return result;
        }
        result.calling_convention =
            found->signature->calling_convention.name.empty() ? "default" : found->signature->calling_convention.name;
        result.return_type = found->signature->return_type.value();
        result.return_storage_pieces.reserve(found->signature->return_storage.size());
        for (const auto& location : found->signature->return_storage)
            result.return_storage_pieces.push_back(
                recode::decompiler::Storage{location.space.name(), location.offset, location.size});
        if (result.return_storage_pieces.size() == 1U) {
            result.return_storage = std::move(result.return_storage_pieces.front());
            result.return_storage_pieces.clear();
        }
        result.no_return = result.no_return || found->signature->no_return;
        result.inline_function = found->signature->inline_hint;
        result.variadic = found->signature->variadic;
        for (const auto& parameter : found->signature->parameters) {
            recode::decompiler::PrototypeParameterDescription native_parameter;
            native_parameter.name = parameter.name;
            native_parameter.type_name = parameter.type.value();
            native_parameter.indirect_storage = parameter.indirect;
            native_parameter.storage_pieces.reserve(parameter.storage.size());
            for (const auto& location : parameter.storage)
                native_parameter.storage_pieces.push_back(
                    recode::decompiler::Storage{location.space.name(), location.offset, location.size});
            if (native_parameter.storage_pieces.size() == 1U) {
                native_parameter.storage = std::move(native_parameter.storage_pieces.front());
                native_parameter.storage_pieces.clear();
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

private:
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
                if (parameter.storage)
                    captured_parameter.storage = capture_storage(*parameter.storage);
                for (const auto& storage : parameter.storage_pieces)
                    captured_parameter.storage_pieces.push_back(capture_storage(storage));
                captured.parameters.push_back(std::move(captured_parameter));
            }
            captured.no_return = prototype->no_return;
            captured.inline_function = prototype->inline_function;
            captured.variadic = prototype->variadic;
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
    /// Serializes provider callbacks because the native engine may query call prototypes from worker threads.
    mutable std::mutex assumptions_mutex_;
    /// Distinct provider results keyed by address for deterministic fingerprint input.
    mutable std::map<std::uint64_t, std::optional<core::DecompilationPrototype>> prototype_assumptions_;
    /// Records same-address result drift instead of silently fingerprinting only the last observation.
    mutable bool conflicting_assumptions_{};
};

/// Marks direct jumps into known function entries as bounded tail calls for native flow analysis.
class QueryFlowProvider final : public recode::decompiler::FlowProvider {
public:
    /// Retains the immutable query and exact root body used to construct overrides.
    /// @param query Project view used to resolve known callees.
    /// @param address_space Code address space interpreted by native decompiler providers.
    /// @param root Function snapshot whose body determines the in-scope flow overrides.
    QueryFlowProvider(std::shared_ptr<const core::contracts::IProjectQuery> query, core::AddressSpaceId address_space,
                      core::FunctionSnapshot root)
        : query_(std::move(query)), address_space_(std::move(address_space)), root_(std::move(root)) {}

    /// Returns CALL_RETURN overrides for direct jump destinations that name known functions.
    [[nodiscard]] std::optional<recode::decompiler::FlowDescription> flow_at(std::uint64_t address) const override {
        if (!query_)
            return std::nullopt;
        const auto root = root_.key.entry.space == address_space_ && root_.key.entry.offset == address
                              ? std::optional{root_}
                              : query_->function_at(core::Address{address_space_, address});
        if (!root)
            return std::nullopt;
        recode::decompiler::FlowDescription description;
        for (const auto& instruction : query_->instructions_in(root->body)) {
            if (instruction.flow.kind == core::FlowKind::indirect_branch ||
                instruction.flow.kind == core::FlowKind::indirect_call) {
                indirect_transfer_skipped_count_.fetch_add(1U, std::memory_order_relaxed);
                continue;
            }
            if (instruction.mnemonic.empty() || instruction.mnemonic.front() != 'J')
                continue;
            direct_jump_candidate_count_.fetch_add(1U, std::memory_order_relaxed);
            if (!instruction.flow.target) {
                missing_target_count_.fetch_add(1U, std::memory_order_relaxed);
                continue;
            }
            if (*instruction.flow.target == root->key.entry) {
                root_recursion_skipped_count_.fetch_add(1U, std::memory_order_relaxed);
                continue;
            }
            if (query_->function_at(*instruction.flow.target)) {
                description.flow_overrides.push_back(
                    recode::decompiler::FlowOverrideDescription{instruction.key.address.offset, "callreturn"});
                accepted_override_count_.fetch_add(1U, std::memory_order_relaxed);
            } else {
                unknown_function_target_count_.fetch_add(1U, std::memory_order_relaxed);
            }
        }
        return description.flow_overrides.empty() ? std::nullopt : std::optional{std::move(description)};
    }

    /// Returns the bounded decisions made while constructing project-derived call-return overrides.
    /// @return Candidate, accepted, and excluded target counts for this request.
    [[nodiscard]] FlowProviderStatistics statistics() const noexcept {
        return FlowProviderStatistics{direct_jump_candidate_count_.load(std::memory_order_relaxed),
                                      accepted_override_count_.load(std::memory_order_relaxed),
                                      indirect_transfer_skipped_count_.load(std::memory_order_relaxed),
                                      missing_target_count_.load(std::memory_order_relaxed),
                                      root_recursion_skipped_count_.load(std::memory_order_relaxed),
                                      unknown_function_target_count_.load(std::memory_order_relaxed)};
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
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    core::AddressSpaceId address_space_;
    core::FunctionSnapshot root_;
};

/// Adapts project query/memory values to the native decompiler provider frontend.
class DecompilerService final : public core::contracts::IDecompiler {
public:
    /// Constructs a service with an SLA resource, query provider, memory provider, and shared pool.
    DecompilerService(std::filesystem::path sla_path, std::shared_ptr<const core::contracts::IProjectQuery> query,
                      std::shared_ptr<const core::contracts::IMemoryProvider> memory,
                      std::shared_ptr<runtime::workers::WorkerPool> pool)
        : sla_path_(std::move(sla_path)), query_(std::move(query)), memory_(std::move(memory)), pool_(std::move(pool)) {
    }

    /// Queues one decompilation while capturing only immutable request values.
    [[nodiscard]] core::contracts::Task<core::Result<core::Decompilation>>
    decompile(core::contracts::DecompileRequest request, core::contracts::OperationContext context,
              core::contracts::DecompilationCompletionHandler completion_handler = {}) override {
        return decompile(std::move(request), std::move(context), std::move(completion_handler),
                         core::contracts::WorkPriority::interactive, false);
    }

    /// Queues one decompilation with explicit scheduling and no caller-specific completion work.
    /// @param request Typed request containing the caller's inputs for this operation.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    /// @param priority Scheduling priority assigned to the native pipeline.
    /// @param wait_for_capacity Whether submission waits for bounded queue capacity.
    [[nodiscard]] core::contracts::Task<core::Result<core::Decompilation>>
    decompile(core::contracts::DecompileRequest request, core::contracts::OperationContext context,
              core::contracts::WorkPriority priority, bool wait_for_capacity) {
        return decompile(std::move(request), std::move(context), {}, priority, wait_for_capacity);
    }

    /// Queues one decompilation with explicit batch scheduling and bounded-queue behavior.
    [[nodiscard]] core::contracts::Task<core::Result<core::Decompilation>>
    decompile(core::contracts::DecompileRequest request, core::contracts::OperationContext context,
              core::contracts::DecompilationCompletionHandler completion_handler,
              core::contracts::WorkPriority priority, bool wait_for_capacity) {
        const auto function_id = request.function.key.entity.value();
        const auto function_address = static_cast<std::int64_t>(request.function.key.entry.offset);
        const std::string function_address_hex = hex_offset(request.function.key.entry.offset);
        telemetry::Span span{"decompiler.queue", context.operation_id, telemetry::SpanKind::internal, "decompiler"};
        span.attribute("recode.function.id", function_id);
        span.attribute("recode.function.address", function_address);
        span.attribute("recode.decompiler.request_mode", request.body_hypothesis ? "candidate_body" : "ordinary");
        span.attribute("recode.decompiler.priority", static_cast<std::int64_t>(priority));
        span.attribute("recode.decompiler.wait_for_capacity", wait_for_capacity);
        span.attribute("recode.decompiler.completion_handler_present", completion_handler != nullptr);
        const auto queued_at = std::chrono::steady_clock::now();
        const auto captured_context = telemetry::capture_context(context.operation_id);
        auto submitted = pool_->submit(
            context.project, priority,
            // Queued cancellations are useful lifecycle diagnostics; native hot paths stay aggregate-only.
            [this, request = std::move(request), completion_handler = std::move(completion_handler), function_id,
             function_address, function_address_hex, queued_at](core::contracts::CancellationToken token) mutable {
                telemetry::Span queue_wait_span{"decompiler.queue_wait", telemetry::current_operation_id(),
                                                telemetry::SpanKind::internal, "decompiler"};
                const double queue_wait_ms =
                    std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - queued_at).count();
                queue_wait_span.attribute("recode.decompiler.queue_wait_ms", queue_wait_ms);
                queue_wait_span.attribute("recode.function.id", function_id);
                queue_wait_span.attribute("recode.function.address", function_address);
                queue_wait_span.attribute("recode.function.address_hex", function_address_hex);
                if (token.stop_requested()) {
                    queue_wait_span.result("cancelled_before_start");
                    queue_wait_span.event("decompiler.cancelled", std::array{
                        telemetry::Field{"recode.decompiler.stage", std::string{"queue_wait"}},
                        telemetry::Field{"recode.decompiler.cancellation_observed", true}});
                    telemetry::log(telemetry::Severity::debug, "decompiler",
                                   "Decompilation cancelled before native analysis",
                                   std::array{telemetry::Field{"recode.function.id", function_id},
                                              telemetry::Field{"recode.function.address", function_address}});
                    return core::Result<core::Decompilation>{std::unexpected(core::Error::make(
                        core::DiagnosticCode::cancelled, "Decompilation was cancelled before native analysis"))};
                }
                queue_wait_span.result("ready");
                auto result = decompile_now(request);
                if (token.stop_requested() &&
                    !(result && completion_handler && result->status == core::DecompilationStatus::complete)) {
                    telemetry::Span cancellation_span{"decompiler.cancellation", telemetry::current_operation_id(),
                                                      telemetry::SpanKind::internal, "decompiler"};
                    cancellation_span.attribute("recode.function.id", function_id);
                    cancellation_span.attribute("recode.function.address", function_address);
                    cancellation_span.attribute("recode.decompiler.stage", "after_native_execution");
                    cancellation_span.attribute("recode.decompiler.native_result_available", static_cast<bool>(result));
                    cancellation_span.event("decompiler.cancelled", std::array{
                        telemetry::Field{"recode.decompiler.stage", std::string{"after_native_execution"}},
                        telemetry::Field{"recode.decompiler.cancellation_observed", true},
                        telemetry::Field{"recode.decompiler.result_preserved", true}});
                    cancellation_span.result(result ? "observed_after_result_preserved" : "observed_after_native_error");
                    telemetry::log(telemetry::Severity::debug, "decompiler",
                                   "Cancellation arrived after native decompilation completed",
                                   std::array{telemetry::Field{"recode.function.id", function_id},
                                              telemetry::Field{"recode.function.address", function_address},
                                              telemetry::Field{"recode.decompiler.stage",
                                                               std::string{"after_native_execution"}},
                                              telemetry::Field{"recode.decompiler.result_preserved", true}});
                }
                if (!result || !completion_handler || result->status != core::DecompilationStatus::complete)
                    return result;

                // This callback runs on the existing bounded decompiler worker so durable publication is part of the
                // same task and cannot race a detached continuation against project shutdown.
                telemetry::Span completion_span{"decompiler.completion", telemetry::current_operation_id(),
                                                telemetry::SpanKind::internal, "decompiler"};
                completion_span.attribute("recode.hypothesis.candidate_decompile", request.body_hypothesis.has_value());
                completion_span.attribute("recode.decompiler.result_status", "complete");
                if (token.stop_requested()) {
                    completion_span.event("decompiler.cancelled", std::array{
                        telemetry::Field{"recode.decompiler.stage", std::string{"completion_publication"}},
                        telemetry::Field{"recode.decompiler.cancellation_observed", true}});
                    completion_span.result("cancelled");
                    return core::Result<core::Decompilation>{std::unexpected(
                        core::Error::make(core::DiagnosticCode::cancelled,
                                          "Candidate decompilation was cancelled before graph publication"))};
                }
                const auto publication_started_at = std::chrono::steady_clock::now();
                try {
                    const auto published = completion_handler(*result);
                    const double publication_duration_ms = std::chrono::duration<double, std::milli>(
                                                              std::chrono::steady_clock::now() - publication_started_at)
                                                              .count();
                    completion_span.attribute("recode.decompiler.publication_duration_ms", publication_duration_ms);
                    if (!published) {
                        completion_span.attribute("recode.decompiler.publication_result", "rejected");
                        completion_span.fail("Decompilation completion handler rejected the native result");
                        const std::array fields{
                            telemetry::Field{"recode.diagnostic.code", std::string{"completion_publication_failed"}},
                            telemetry::Field{"recode.diagnostic.message",
                                             std::string{"Decompilation completion handler rejected the native result"}},
                            telemetry::Field{"recode.diagnostic.scope", std::string{"completion_publication"}},
                            telemetry::Field{"recode.diagnostic.origin", std::string{"completion_handler"}},
                            telemetry::Field{"recode.diagnostic.severity", std::string{"ERROR"}},
                            telemetry::Field{"recode.error.code",
                                             std::string{core::diagnostic_code_name(published.error().code)}},
                            telemetry::Field{"recode.function.id", function_id},
                            telemetry::Field{"recode.function.address", function_address},
                            telemetry::Field{"recode.decompiler.publication_duration_ms", publication_duration_ms},
                        };
                        completion_span.event("decompiler.diagnostic", fields);
                        telemetry::log_required(telemetry::Severity::error, "decompiler",
                                                "Decompilation completion handler rejected the native result", fields);
                        return core::Result<core::Decompilation>{std::unexpected(published.error())};
                    }
                } catch (const std::exception&) {
                    const double publication_duration_ms = std::chrono::duration<double, std::milli>(
                                                              std::chrono::steady_clock::now() - publication_started_at)
                                                              .count();
                    completion_span.attribute("recode.decompiler.publication_duration_ms", publication_duration_ms);
                    completion_span.attribute("recode.decompiler.publication_result", "exception");
                    const std::array fields{
                        telemetry::Field{"recode.diagnostic.code", std::string{"completion_publication_exception"}},
                        telemetry::Field{"recode.diagnostic.message",
                                         std::string{"Decompilation completion handler raised an exception"}},
                        telemetry::Field{"recode.diagnostic.scope", std::string{"completion_publication"}},
                        telemetry::Field{"recode.diagnostic.origin", std::string{"completion_handler"}},
                        telemetry::Field{"recode.diagnostic.severity", std::string{"ERROR"}},
                        telemetry::Field{"recode.error.exception_class", std::string{"std::exception"}},
                        telemetry::Field{"recode.function.id", function_id},
                        telemetry::Field{"recode.function.address", function_address},
                        telemetry::Field{"recode.decompiler.publication_duration_ms", publication_duration_ms},
                    };
                    completion_span.event("decompiler.diagnostic", fields);
                    completion_span.fail("Decompilation completion handler raised an exception");
                    telemetry::log_required(telemetry::Severity::error, "decompiler",
                                            "Decompilation completion handler raised an exception", fields);
                    return core::Result<core::Decompilation>{std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Decompilation completion handler raised an exception"))};
                } catch (...) {
                    const double publication_duration_ms = std::chrono::duration<double, std::milli>(
                                                              std::chrono::steady_clock::now() - publication_started_at)
                                                              .count();
                    completion_span.attribute("recode.decompiler.publication_duration_ms", publication_duration_ms);
                    completion_span.attribute("recode.decompiler.publication_result", "unknown_exception");
                    const std::array fields{
                        telemetry::Field{"recode.diagnostic.code", std::string{"completion_publication_exception"}},
                        telemetry::Field{"recode.diagnostic.message",
                                         std::string{"Decompilation completion handler raised an unknown exception"}},
                        telemetry::Field{"recode.diagnostic.scope", std::string{"completion_publication"}},
                        telemetry::Field{"recode.diagnostic.origin", std::string{"completion_handler"}},
                        telemetry::Field{"recode.diagnostic.severity", std::string{"ERROR"}},
                        telemetry::Field{"recode.error.exception_class", std::string{"unknown"}},
                        telemetry::Field{"recode.function.id", function_id},
                        telemetry::Field{"recode.function.address", function_address},
                        telemetry::Field{"recode.decompiler.publication_duration_ms", publication_duration_ms},
                    };
                    completion_span.event("decompiler.diagnostic", fields);
                    completion_span.fail("Decompilation completion handler raised an unknown exception");
                    telemetry::log_required(telemetry::Severity::error, "decompiler",
                                            "Decompilation completion handler raised an unknown exception", fields);
                    return core::Result<core::Decompilation>{std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Decompilation completion handler raised an unknown exception"))};
                }
                completion_span.attribute("recode.decompiler.publication_result", "published");
                completion_span.result("completed");
                return result;
            },
            captured_context, wait_for_capacity);
        if (!submitted) {
            span.fail("Decompiler worker queue rejected the request");
            telemetry::log_required(
                telemetry::Severity::error, "decompiler", "Decompiler worker queue rejected the request",
                std::array{telemetry::Field{"recode.diagnostic.code", std::string{"worker_queue_rejected"}},
                           telemetry::Field{"recode.diagnostic.message",
                                            std::string{"Decompiler worker queue rejected the request"}},
                           telemetry::Field{"recode.diagnostic.scope", std::string{"request_queue"}},
                           telemetry::Field{"recode.diagnostic.origin", std::string{"worker_pool"}},
                           telemetry::Field{"recode.diagnostic.severity", std::string{"ERROR"}},
                           telemetry::Field{"recode.function.id", function_id},
                           telemetry::Field{"recode.function.address_hex", function_address_hex}});
            throw std::runtime_error(submitted.error().message);
        }
        span.result("queued");
        return std::move(*submitted);
    }

    /// Runs the existing native flow/SSA/C printer pipeline synchronously.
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
        span.attribute("recode.decompiler.request_mode", request.body_hypothesis ? "candidate_body" : "ordinary");
        span.attribute("recode.decompiler.requested_text", request.include_text);
        span.attribute("recode.decompiler.requested_control_flow", request.include_control_flow);
        span.attribute("recode.decompiler.requested_provenance", true);
        span.attribute("recode.decompiler.requested_markup", true);
        span.attribute("recode.decompiler.requested_signature", false);
        span.attribute("recode.decompiler.requested_candidate_hypothesis", request.body_hypothesis.has_value());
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
        span.attribute("recode.decompiler.exact_candidate_evidence", request.body_hypothesis.has_value());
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
        const auto fallback_after_native_failure = [&](std::string diagnostic, std::string_view failure_stage,
                                                       std::string_view exception_class) {
            auto result = fallback(request, std::move(diagnostic));
            const bool fallback_returned = static_cast<bool>(result);
            span.event("native_decompiler_failed");
            span.attribute("recode.decompiler.failure_stage", failure_stage);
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
            const auto provider_memory = request.providers.memory ? request.providers.memory : memory_;
            if (!provider_memory) {
                span.fail("Decompiler memory provider is unavailable");
                log_failure("memory_provider_unavailable");
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Decompiler requires an IMemoryProvider contract"));
            }
            const auto address_space = request.function.key.entry.space;
            auto legacy_memory = std::make_shared<LegacyMemoryProvider>(provider_memory, address_space);
            if (!request.providers.pcode) {
                span.fail("Decompiler p-code provider is unavailable");
                log_failure("pcode_provider_unavailable");
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Decompiler requires an IPCodeDecoder contract"));
            }
            const auto provider_project = request.providers.project ? request.providers.project : query_;
            std::vector<recode::decompiler::FunctionCodeRange> candidate_body_ranges;
            std::vector<std::uint64_t> candidate_instruction_starts;
            if (request.body_hypothesis) {
                candidate_body_ranges.reserve(request.function.body.ranges().size());
                for (const auto& range : request.function.body.ranges()) {
                    if (range.end.offset == std::numeric_limits<std::uint64_t>::max()) {
                        span.fail("Candidate body range exceeds the native exclusive address bound");
                        log_failure("candidate_body_address_overflow");
                        return std::unexpected(
                            core::Error::make(core::DiagnosticCode::invalid_argument,
                                              "Candidate body range is too close to the native address-space limit"));
                    }
                    candidate_body_ranges.push_back(
                        recode::decompiler::FunctionCodeRange{range.start.offset, range.end.offset + 1U});
                }
                candidate_instruction_starts.reserve(request.function.instruction_starts.size());
                for (const auto start : request.function.instruction_starts)
                    candidate_instruction_starts.push_back(start);
            }
            auto legacy_pcode = std::make_shared<ContractPcodeProvider>(
                request.providers.pcode, provider_memory, provider_project, address_space, candidate_body_ranges,
                candidate_instruction_starts);
            const bool provider_architecture_selected =
                request.providers.architecture && !request.providers.architecture->registers.empty();
            telemetry::Span architecture_prepare_span{"decompiler.architecture.prepare",
                                                      telemetry::current_operation_id(),
                                                      telemetry::SpanKind::internal, "decompiler"};
            architecture_prepare_span.attribute("recode.function.address_hex",
                                                  hex_offset(request.function.key.entry.offset));
            architecture_prepare_span.attribute("recode.decompiler.architecture.source",
                                                  provider_architecture_selected ? "provider" : "default_x86_64");
            auto architecture = provider_architecture_selected
                                    ? make_native_architecture(*request.providers.architecture)
                                    : default_native_architecture();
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
            architecture_prepare_span.result(provider_architecture_selected ? "provider_selected" : "default_selected");
            recode::decompiler::ProviderContext native_context;
            native_context.pcode = legacy_pcode;
            native_context.memory = legacy_memory;
            native_context.types = std::make_shared<QueryTypeProvider>(project_type_snapshot());
            const auto prototype_provider =
                std::make_shared<QueryPrototypeProvider>(provider_project, address_space, request.function);
            native_context.prototypes = prototype_provider;
            const auto function_provider =
                std::make_shared<QueryFunctionProvider>(provider_project, request.function);
            native_context.functions = function_provider;
            const auto flow_provider =
                std::make_shared<QueryFlowProvider>(provider_project, address_space, request.function);
            native_context.flow = flow_provider;
            // Each request owns its Architecture and Funcdata; mutable identifier registries use call_once and
            // rendering counters are thread-local, so independent native pipelines need no process-wide lock.
            telemetry::Span architecture_initialize_span{"decompiler.architecture.initialize",
                                                        telemetry::current_operation_id(),
                                                        telemetry::SpanKind::internal, "decompiler"};
            architecture_initialize_span.attribute("recode.decompiler.architecture.name", architecture.name);
            architecture_initialize_span.attribute("recode.decompiler.architecture.selection",
                                                   provider_architecture_selected ? "provider" : "default_x86_64");
            recode::decompiler::Decompiler native{architecture, std::move(native_context)};
            architecture_initialize_span.result("initialized");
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
            if (request.body_hypothesis) {
                // Candidate output must stay inside its exact typed intervals and decoder evidence; the outer end is
                // retained only for the native symbol's upper bound.
                native_function.body_ranges = candidate_body_ranges;
                native_function.instruction_starts = candidate_instruction_starts;
            }
            const auto result = native.decompile(native_function);
            const PcodeProviderStatistics pcode_statistics = legacy_pcode->statistics();
            const FunctionDiscoveryStatistics function_statistics = function_provider->statistics();
            const FlowProviderStatistics flow_statistics = flow_provider->statistics();
            const MemoryProviderStatistics memory_statistics = legacy_memory->statistics();
            span.attribute("recode.decompiler.provider.decode_request_count",
                           static_cast<std::int64_t>(pcode_statistics.decode_request_count));
            span.attribute("recode.decompiler.provider.project_snapshot_hit_count",
                           static_cast<std::int64_t>(pcode_statistics.project_snapshot_hit_count));
            span.attribute("recode.decompiler.provider.project_snapshot_miss_count",
                           static_cast<std::int64_t>(pcode_statistics.project_snapshot_miss_count));
            span.attribute("recode.decompiler.provider.candidate_evidence_rejected_count",
                           static_cast<std::int64_t>(pcode_statistics.candidate_evidence_rejected_count));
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
            span.attribute("recode.decompiler.provider.conflicting_evidence_skipped_count",
                           static_cast<std::int64_t>(function_statistics.conflicting_evidence_skipped_count));
            span.attribute("recode.decompiler.provider.indirect_dispatcher_skipped_count",
                           static_cast<std::int64_t>(function_statistics.indirect_dispatcher_skipped_count));
            span.attribute("recode.decompiler.provider.duplicate_target_count",
                           static_cast<std::int64_t>(function_statistics.duplicate_target_count));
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
            core::Decompilation decompilation;
            {
            telemetry::Span materialize_span{"decompiler.result_materialize", telemetry::current_operation_id(),
                                              telemetry::SpanKind::internal, "decompiler"};
            materialize_span.attribute("recode.function.address_hex", hex_offset(request.function.key.entry.offset));
            materialize_span.attribute("recode.decompiler.native_instruction_count",
                                       static_cast<std::int64_t>(result.raw_instructions.size()));
            decompilation.function = request.function.key;
            decompilation.body_hypothesis = request.body_hypothesis;
            decompilation.prototype_assumptions = *prototype_assumptions;
            decompilation.read_revision = request.read_revision;
            decompilation.status = core::DecompilationStatus::complete;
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
                    });
                }
                for (const auto& operation : result.pcode_provenance) {
                    core::DecompilationPcodeOperationProvenance snapshot{
                        operation.sequence,       operation.opcode,
                        operation.opcode_value,   operation.address_space,
                        operation.address,        operation.output_varnode,
                        operation.input_varnodes, operation.clang_node_ids,
                        operation.parent_block,   {},
                        operation.memory_space,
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
            telemetry::log(
                telemetry::Severity::debug, "decompiler", "Decompilation completed",
                std::array{telemetry::Field{"recode.function.id", function_id},
                           telemetry::Field{"recode.function.address", function_address},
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
    /// Builds or reuses the immutable type index matching the current project revision.
    [[nodiscard]] std::shared_ptr<const ProjectTypeSnapshot> project_type_snapshot() const {
        telemetry::Span snapshot_span{"decompiler.provider.types.snapshot", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "decompiler"};
        snapshot_span.attribute("recode.decompiler.provider.types.available", query_ != nullptr);
        if (!query_) {
            snapshot_span.result("provider_unavailable");
            return {};
        }
        std::scoped_lock lock(type_snapshot_mutex_);
        std::uint64_t revision_retry_count{};
        for (;;) {
            const auto revision = query_->current_revision().value;
            if (type_snapshot_ && type_snapshot_revision_ == revision) {
                snapshot_span.attribute("recode.decompiler.provider.types.source", "revision_cache");
                snapshot_span.attribute("recode.decompiler.provider.types.type_count",
                                        static_cast<std::int64_t>(type_snapshot_->by_id.size()));
                snapshot_span.attribute("recode.decompiler.provider.types.revision_retry_count",
                                        static_cast<std::int64_t>(revision_retry_count));
                snapshot_span.result("cache_hit");
                return type_snapshot_;
            }
            const auto descriptors = query_->data_types();
            if (query_->current_revision().value != revision) {
                ++revision_retry_count;
                continue;
            }
            auto snapshot = std::make_shared<ProjectTypeSnapshot>();
            for (auto type : descriptors) {
                snapshot->id_by_name.try_emplace(type.name, type.id);
                snapshot->by_id.emplace(type.id, std::move(type));
            }
            type_snapshot_revision_ = revision;
            type_snapshot_ = std::move(snapshot);
            snapshot_span.attribute("recode.decompiler.provider.types.source", "project_revision_snapshot");
            snapshot_span.attribute("recode.decompiler.provider.types.type_count",
                                    static_cast<std::int64_t>(type_snapshot_->by_id.size()));
            snapshot_span.attribute("recode.decompiler.provider.types.revision_retry_count",
                                    static_cast<std::int64_t>(revision_retry_count));
            snapshot_span.result("rebuilt");
            return type_snapshot_;
        }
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
    [[nodiscard]] core::Result<core::Decompilation> fallback(const core::contracts::DecompileRequest& request,
                                                             std::string diagnostic) const {
        core::Decompilation result;
        result.function = request.function.key;
        result.body_hypothesis = request.body_hypothesis;
        result.read_revision = request.read_revision;
        result.status = core::DecompilationStatus::failed;
        result.c_source =
            "void " + (request.function.name.empty() ? std::string("entry") : request.function.name) + "() {\n";
        const auto provider_project = request.providers.project ? request.providers.project : query_;
        if (provider_project) {
            for (const auto& instruction : provider_project->instructions()) {
                const auto ranges = request.function.body.ranges();
                if (ranges.empty() || instruction.key.address.offset < request.function.key.entry.offset ||
                    instruction.key.address.offset > ranges.front().end.offset)
                    continue;
                result.raw_instructions.push_back(instruction);
                result.c_source += "  /* " + instruction.assembly + " */\n";
            }
        }
        result.c_source += "}\n";
        result.diagnostics.push_back(
            core::Diagnostic{core::Severity::warning, core::DiagnosticCode::parse_failure, std::move(diagnostic),
                             std::nullopt, "Refine the function body or provide complete architecture metadata."});
        return result;
    }

    std::filesystem::path sla_path_;
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    std::shared_ptr<const core::contracts::IMemoryProvider> memory_;
    std::shared_ptr<runtime::workers::WorkerPool> pool_;
    mutable std::mutex type_snapshot_mutex_;
    mutable std::optional<std::uint64_t> type_snapshot_revision_;
    mutable std::shared_ptr<const ProjectTypeSnapshot> type_snapshot_;
};

} // namespace recode::services::decompiler
