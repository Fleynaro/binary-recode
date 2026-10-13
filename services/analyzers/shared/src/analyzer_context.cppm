// Module purpose: This module owns PE/Sleigh analysis state and legacy selected-map behavior, while retaining bounded
// discovery proposals at the boundary before duplicate rejection and overlap carving discard alternatives.
export module analyzer_context;

import analyzer_types;
import std;

// MSVC does not emit inline definitions from independently compiled named
// module interfaces unless the owning class is explicitly exported. The
// static library still needs those symbols for importing analyzer modules.
#if defined(_MSC_VER)
#define GHIDRA_ANALYZER_MODULE_EXPORT __declspec(dllexport)
#else
#define GHIDRA_ANALYZER_MODULE_EXPORT
#endif

export namespace recode::analyzer {

class AutoAnalysisManager;
class AnalysisContext;

/// Observes one synchronous state event after its context mutation has committed.
/// @param context Read-only analysis state containing the mutation represented by the event.
/// @param event Event kind, address, sequence, and removal marker emitted by that mutation.
/// @remarks Observers run before the manager dispatches queued work. An exception propagates to the active analyzer
/// callback so diagnostic tools can stop the current run when an invariant fails.
using AnalysisEventObserver = std::function<void(const AnalysisContext&, const AnalysisEvent&)>;

/// Owns PE memory, Sleigh decoding, and all mutable analysis artifacts.
///
/// The implementation follows the observable contracts of Ghidra's
/// `ProgramDB`, `Listing`, `ReferenceManager`, `CreateFunctionCmd`,
/// `BasicBlockModel`, and `SimpleBlockModel` while keeping this native context
/// independent from the Java database layer.
export class GHIDRA_ANALYZER_MODULE_EXPORT AnalysisContext final {
private:
    /// Keeps aggregate counts for one canonical mutation family while excluding individual addresses and payloads.
    struct MutationCounts {
        /// Number of calls reaching this mutation boundary.
        std::size_t attempted{};
        /// Number of calls that changed the selected analysis state.
        std::size_t applied{};
        /// Number of calls that refined an existing relation without adding a second record.
        std::size_t merged{};
        /// Number of calls that found an identical or already-satisfied state.
        std::size_t duplicate_noop{};
        /// Number of calls blocked by a stronger source-priority fact.
        std::size_t superseded_by_priority{};
        /// Number of calls blocked by an existing code or data range.
        std::size_t overlap_rejected{};
        /// Number of calls rejected by validation or missing prerequisites.
        std::size_t rejected{};
    };

    /// Commits exactly one bounded result category when a canonical mutation method exits.
    class MutationScope final {
    public:
        /// Starts an aggregate mutation record for one stable artifact family.
        /// @param context Analysis context whose aggregate counters receive this attempt.
        /// @param family Stable low-cardinality mutation family name.
        MutationScope(AnalysisContext& context, std::string_view family) noexcept : context_(context), family_(family) {}

        /// Records the completed outcome without exposing the mutation's payload or address.
        ~MutationScope() noexcept {
            context_.record_mutation(family_, outcome_);
        }

        /// Prevents a mutation record from being counted twice through scope copying.
        MutationScope(const MutationScope&) = delete;

        /// Prevents a mutation record from being reassigned to another family.
        MutationScope& operator=(const MutationScope&) = delete;

        /// Selects the terminal result category reported when this mutation method returns.
        /// @param outcome Stable result category such as applied, merged, duplicate_noop, or rejected.
        void finish(std::string_view outcome) noexcept {
            outcome_ = outcome;
        }

    private:
        /// Analysis context that owns aggregate mutation totals.
        AnalysisContext& context_;
        /// Static family name identifying the canonical mutation boundary.
        std::string_view family_;
        /// Terminal result used when this scope leaves its mutation method.
        std::string_view outcome_{"rejected"};
    };

    /// Increments aggregate mutation totals and contains allocation failures so telemetry cannot alter analysis.
    /// @param family Stable low-cardinality artifact family name.
    /// @param outcome Terminal result category selected by the mutation boundary.
    void record_mutation(std::string_view family, std::string_view outcome) noexcept {
        try {
            auto& counts = mutation_counts_[std::string{family}];
            ++counts.attempted;
            if (outcome == "applied") {
                ++counts.applied;
            } else if (outcome == "merged") {
                ++counts.merged;
            } else if (outcome == "duplicate_noop") {
                ++counts.duplicate_noop;
            } else if (outcome == "superseded_by_priority") {
                ++counts.superseded_by_priority;
            } else if (outcome == "overlap_rejected") {
                ++counts.overlap_rejected;
            } else {
                ++counts.rejected;
            }
        } catch (...) {
            // Mutation accounting is best-effort and must never change program-analysis behavior.
        }
    }

    /// Aggregate counts are differenced by the manager around each analyzer invocation.
    std::map<std::string, MutationCounts, std::less<>> mutation_counts_;

    /// Builds path-independent provenance from the exact compiled decoder selected by the loaded runtime.
    /// @param decoder Already initialized decoder whose immutable compiled-byte identity produced instructions.
    /// @param machine PE machine value that selects the processor-context mode for this analysis.
    /// @return Stable schema-qualified digest that changes when the decoder bytes or machine mode changes.
    /// @throws std::runtime_error when the decoder did not expose its loaded compiled-byte identity.
    [[nodiscard]] static std::string decoder_identity_for(const sleigh_runtime::Decoder& decoder,
                                                         pe::Machine machine) {
        constexpr std::string_view specification_prefix{"sleigh-spec-sha256-v1-"};
        const auto loaded_specification = decoder.specification_fingerprint();
        if (!loaded_specification.starts_with(specification_prefix) ||
            loaded_specification.size() != specification_prefix.size() + 64U)
            throw std::runtime_error("Loaded Sleigh runtime has no valid compiled-byte identity");

        // Candidate provenance follows the immutable translator selected at construction, even if the file path is
        // replaced after loading; rereading the path here could misidentify the decoder that produced the evidence.
        return "sleigh-sla-sha256-v1:" + loaded_specification.substr(specification_prefix.size()) +
               ":pe-machine:" + std::to_string(static_cast<std::uint16_t>(machine));
    }

    /// Combines access evidence when independent decoders identify the same memory relation.
    /// @param left Access classification already stored on the relation.
    /// @param right New access classification supplied by the current producer.
    /// @return The least restrictive union, preserving a known read or write direction.
    [[nodiscard]] static ReferenceAccess merge_reference_access(ReferenceAccess left, ReferenceAccess right) {
        if (left == ReferenceAccess::unspecified) {
            return right;
        }
        if (right == ReferenceAccess::unspecified || left == right || left == ReferenceAccess::read_write) {
            return left;
        }
        return ReferenceAccess::read_write;
    }

    /// Adds a displacement to an address without allowing wraparound.
    [[nodiscard]] static std::optional<Address> checked_add(Address address, std::uint64_t displacement) {
        if (displacement > std::numeric_limits<Address>::max() - address) {
            return std::nullopt;
        }
        return address + displacement;
    }

    /// Returns the end address of a decoded instruction without permitting an overflowing length.
    [[nodiscard]] static std::optional<Address> instruction_end(Address address, std::size_t length) {
        if (length == 0) {
            return std::nullopt;
        }
        return checked_add(address, static_cast<std::uint64_t>(length - 1));
    }

    /// Identifies listing placeholders that AddressTable.makeTable is allowed to replace with pointer units.
    /// @param type Stored native type spelling for one data object.
    /// @return True when the object models Ghidra undefined data and carries no user-defined interpretation.
    [[nodiscard]] static bool is_undefined_data_type(std::string_view type) noexcept {
        return type == "undefined" || type.starts_with("undefined");
    }

    /// Finds an existing instruction code unit containing an address in
    /// logarithmic time, preserving Listing offcut rejection without scanning
    /// every decoded instruction.
    [[nodiscard]] static bool is_instruction_offcut(const AnalysisContext& context, Address address) {
        const auto iterator = context.instructions_.upper_bound(address);
        if (iterator == context.instructions_.begin()) {
            return false;
        }
        const auto previous = std::prev(iterator);
        if (address == previous->first) {
            return false;
        }
        const auto end = instruction_end(previous->first, previous->second.instruction.length);
        return end && address <= *end;
    }

    /// Formats addresses the same way Ghidra's default function names are printed.
    [[nodiscard]] static std::string address_name(Address address) {
        std::ostringstream stream;
        stream << "FUN_" << std::uppercase << std::hex << address;
        return stream.str();
    }

    /// Maps a decoded flow kind to the reference category used by the listing.
    [[nodiscard]] static std::optional<ReferenceKind> reference_kind(sleigh_runtime::FlowKind kind) {
        switch (kind) {
            case sleigh_runtime::FlowKind::branch:
                return ReferenceKind::unconditional_jump;
            case sleigh_runtime::FlowKind::conditional_branch:
                return ReferenceKind::conditional_jump;
            case sleigh_runtime::FlowKind::conditional_call:
                return ReferenceKind::conditional_call;
            case sleigh_runtime::FlowKind::call:
                return ReferenceKind::unconditional_call;
            case sleigh_runtime::FlowKind::indirect_branch:
                return ReferenceKind::computed_jump;
            case sleigh_runtime::FlowKind::indirect_call:
                return ReferenceKind::computed_call;
            default:
                return std::nullopt;
        }
    }

    /// Returns whether a reference is a call reference.
    [[nodiscard]] static bool is_call_reference(ReferenceKind kind) {
        return kind == ReferenceKind::unconditional_call || kind == ReferenceKind::conditional_call ||
               kind == ReferenceKind::computed_call || kind == ReferenceKind::external;
    }

    /// Returns whether an instruction has a side effect that
    /// CreateThunkFunctionCmd's p-code analysis rejects for automatic thunk
    /// recognition.
    [[nodiscard]] static bool has_thunk_side_effects(const sleigh_runtime::Instruction& instruction) {
        for (const auto& operation : instruction.pcode) {
            if (operation.opcode == sleigh_runtime::PcodeOpcode::store) {
                return true;
            }
            if (operation.output && operation.output->space == "register") {
                return true;
            }
            if (operation.opcode == sleigh_runtime::PcodeOpcode::call ||
                operation.opcode == sleigh_runtime::PcodeOpcode::call_ind ||
                operation.opcode == sleigh_runtime::PcodeOpcode::call_other ||
                operation.opcode == sleigh_runtime::PcodeOpcode::cbranch) {
                return true;
            }
        }
        return false;
    }

    /// Returns whether a reference is a flow reference usable by CFG construction.
    [[nodiscard]] static bool is_flow_reference(ReferenceKind kind) {
        return kind == ReferenceKind::unconditional_jump || kind == ReferenceKind::conditional_jump ||
               kind == ReferenceKind::computed_jump;
    }

    /// Converts a concrete p-code target into a mapped code address.
    [[nodiscard]] static std::optional<Address> concrete_target(const AnalysisContext& context,
                                                                const std::optional<sleigh_runtime::Varnode>& target) {
        if (!target || target->space == "register" || target->space == "const") {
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

    /// Follows direct flow and fall-through references to construct a function body.
    [[nodiscard]] static std::set<Address> follow_function_body(const AnalysisContext& context, Address entry) {
        std::set<Address> body;
        std::deque<Address> work;
        work.push_back(entry);
        while (!work.empty()) {
            const Address address = work.front();
            work.pop_front();
            const auto function = context.function_at(entry);
            if (function && function->provider_end && address > *function->provider_end) {
                continue;
            }
            const auto instruction = context.instructions().find(address);
            if (address != entry) {
                // FollowFlow(..., followIntoFunctions=false) stops at another
                // function *entry* and at a fall-through symbol, not at every
                // byte already owned by another function.  Interior shared
                // code is handled later by CreateFunctionCmd's overlap
                // reconciliation.
                if (const auto containing = context.function_at(address);
                    containing && containing->entry != entry && !context.options().allow_shared_function_body) {
                    continue;
                }
            }
            if (function && function->provider_end && instruction != context.instructions().end()) {
                const auto end = instruction_end(address, instruction->second.instruction.length);
                if (!end || *end > *function->provider_end) {
                    continue;
                }
            }
            if (instruction == context.instructions().end()) {
                continue;
            }
            if (!body.insert(address).second) {
                continue;
            }
            const auto& decoded = instruction->second.instruction;
            const auto next = checked_add(address, decoded.length);
            const bool suppressed_call_return = std::any_of(
                instruction->second.reference_indices.begin(), instruction->second.reference_indices.end(),
                [&](auto index) {
                    const auto& reference = context.references()[index];
                    return is_call_reference(reference.kind) && reference.flow_override == FlowOverride::call_return;
                });
            if (!suppressed_call_return && decoded.flow.has_fallthrough && next &&
                context.instructions().contains(*next)) {
                work.push_back(*next);
            } else if (!suppressed_call_return && decoded.flow.kind == sleigh_runtime::FlowKind::none && next &&
                       context.instructions().contains(*next)) {
                work.push_back(*next);
            }
            for (const auto reference_index : instruction->second.reference_indices) {
                const auto& reference = context.references()[reference_index];
                // CreateFunctionCmd/FollowFlow follows control-flow references only. Data,
                // scalar, stack, and external operand references must not expand a function
                // body merely because their target happens to contain an instruction.
                if (!is_flow_reference(reference.kind)) {
                    continue;
                }
                if (context.instructions().contains(reference.target)) {
                    work.push_back(reference.target);
                }
            }
        }
        return body;
    }

    /// Converts instruction starts into the complete byte AddressSet used by Ghidra bodies.
    [[nodiscard]] static std::vector<AddressRange> build_body_ranges(const AnalysisContext& context,
                                                                     const std::set<Address>& body) {
        std::vector<AddressRange> ranges;
        for (const Address start : body) {
            const auto instruction = context.instructions().find(start);
            const auto length =
                instruction == context.instructions().end() || instruction->second.instruction.length == 0
                    ? 1U
                    : instruction->second.instruction.length;
            const auto end = instruction_end(start, length);
            if (!end) {
                continue;
            }
            const auto adjacent = ranges.empty() ? std::optional<Address>{} : checked_add(ranges.back().end, 1);
            const bool same_listing_range = !ranges.empty() && adjacent && start <= *adjacent;
            if (same_listing_range) {
                ranges.back().end = std::max(ranges.back().end, *end);
            } else {
                ranges.push_back(AddressRange{start, *end});
            }
        }
        return ranges;
    }

    /// Adds an address to a vector only once while preserving deterministic order.
    static void append_unique(std::vector<Address>& values, Address value) {
        if (std::find(values.begin(), values.end(), value) == values.end()) {
            values.push_back(value);
        }
    }

    /// Returns whether an instruction terminates a BasicBlockModel block.
    [[nodiscard]] static bool is_basic_block_terminator(const InstructionRecord& instruction,
                                                        const std::vector<Reference>& references) {
        const auto kind = instruction.instruction.flow.kind;
        if (kind == sleigh_runtime::FlowKind::branch || kind == sleigh_runtime::FlowKind::conditional_branch ||
            kind == sleigh_runtime::FlowKind::indirect_branch || kind == sleigh_runtime::FlowKind::return_op ||
            instruction.instruction.flow.terminal) {
            return true;
        }
        return std::any_of(instruction.reference_indices.begin(), instruction.reference_indices.end(),
                           [&](const auto index) { return is_flow_reference(references[index].kind); });
    }

    /// Builds the SimpleBlockModel view by splitting blocks after calls.
    /// Ported from Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/block/SimpleBlockModel.java
    /// and BasicBlockModel.java block-boundary rules.
    [[nodiscard]] static std::vector<BasicBlock> build_simple_blocks(const AnalysisContext& context,
                                                                     const Function& function,
                                                                     const std::vector<Reference>& references) {
        std::vector<BasicBlock> blocks;
        for (const auto& basic : function.blocks) {
            BasicBlock current;
            for (const Address address : basic.instructions) {
                const auto instruction = context.instructions().find(address);
                if (instruction == context.instructions().end()) {
                    continue;
                }
                if (current.instructions.empty()) {
                    current.start = address;
                }
                current.instructions.push_back(address);
                current.end = instruction_end(address, instruction->second.instruction.length).value_or(address);
                const bool call =
                    instruction->second.instruction.flow.kind == sleigh_runtime::FlowKind::conditional_call ||
                    instruction->second.instruction.flow.kind == sleigh_runtime::FlowKind::call ||
                    instruction->second.instruction.flow.kind == sleigh_runtime::FlowKind::indirect_call;
                if (call) {
                    blocks.push_back(std::move(current));
                    current = BasicBlock{};
                }
            }
            if (!current.instructions.empty()) {
                blocks.push_back(std::move(current));
            }
        }
        std::map<Address, std::size_t> block_by_instruction;
        for (std::size_t index = 0; index < blocks.size(); ++index) {
            for (const Address address : blocks[index].instructions) {
                block_by_instruction.emplace(address, index);
            }
        }
        const auto is_simple_flow = [](ReferenceKind kind) {
            return is_flow_reference(kind) || is_call_reference(kind);
        };
        for (auto& block : blocks) {
            if (block.instructions.empty()) {
                continue;
            }
            const Address last = block.instructions.back();
            const auto instruction = context.instructions().find(last);
            if (instruction == context.instructions().end()) {
                continue;
            }
            for (const auto reference_index : instruction->second.reference_indices) {
                const auto& reference = references[reference_index];
                if (is_simple_flow(reference.kind) && function.instruction_starts.contains(reference.target)) {
                    append_unique(block.successors, reference.target);
                }
            }
            const bool call_return =
                std::any_of(instruction->second.reference_indices.begin(), instruction->second.reference_indices.end(),
                            [&](const auto index) {
                                return is_call_reference(references[index].kind) &&
                                       references[index].flow_override == FlowOverride::call_return;
                            });
            if (!call_return && (instruction->second.instruction.flow.has_fallthrough ||
                                 instruction->second.instruction.flow.kind == sleigh_runtime::FlowKind::none)) {
                if (const auto next = checked_add(last, instruction->second.instruction.length);
                    next && function.instruction_starts.contains(*next)) {
                    append_unique(block.successors, *next);
                }
            }
            for (const Address successor : block.successors) {
                if (const auto target = block_by_instruction.find(successor); target != block_by_instruction.end()) {
                    append_unique(blocks[target->second].predecessors, block.start);
                }
            }
        }
        return blocks;
    }

    /// Inserts every byte in an address range without wrapping at the address-space boundary.
    template <typename Set> static void insert_address_range(Set& addresses, const AddressRange& range) {
        for (Address address = range.start;;) {
            addresses.insert(address);
            if (address == range.end) {
                break;
            }
            ++address;
        }
    }

    /// Rebuilds the byte body and normalized ranges from instruction starts.
    /// CreateFunctionCmd stores byte addresses while FollowFlow discovers
    /// instruction entry points, so both views must remain synchronized.
    static void assign_body_from_starts(const AnalysisContext& context, Function& function, std::set<Address> starts) {
        function.instruction_starts = std::move(starts);
        function.body_ranges = build_body_ranges(context, function.instruction_starts);
        function.body.clear();
        for (const auto& range : function.body_ranges) {
            insert_address_range(function.body, range);
        }
    }

    /// Returns whether an instruction is fully retained by a byte body after
    /// CreateFunctionCmd overlap carving.
    [[nodiscard]] static bool contains_instruction(const AnalysisContext& context, const std::set<Address>& body,
                                                   Address start) {
        const auto instruction = context.instructions_.find(start);
        if (instruction == context.instructions_.end()) {
            return false;
        }
        const auto end = instruction_end(start, instruction->second.instruction.length);
        if (!end) {
            return false;
        }
        for (Address address = start;;) {
            if (!body.contains(address)) {
                return false;
            }
            if (address == *end) {
                return true;
            }
            ++address;
        }
    }

    /// Recognizes the bounded simple thunk flow used by
    /// CreateThunkFunctionCmd.getThunkedAddr().  The native Sleigh provider
    /// does not expose Java p-code register side-effect analysis here, so only
    /// fall-through instructions followed by one resolved unconditional jump
    /// are accepted; unresolved or conditional flows remain ordinary code.
    [[nodiscard]] std::optional<Address> simple_thunk_target(Address entry) const {
        Address cursor = entry;
        std::set<Address> visited;
        for (std::size_t count = 0; count < 8U && visited.insert(cursor).second; ++count) {
            const auto instruction = instructions_.find(cursor);
            if (instruction == instructions_.end()) {
                return std::nullopt;
            }
            if (has_thunk_side_effects(instruction->second.instruction)) {
                return std::nullopt;
            }
            const auto& flow = instruction->second.instruction.flow;
            const auto target = concrete_target(*this, flow.target);
            if ((flow.kind == sleigh_runtime::FlowKind::branch ||
                 flow.kind == sleigh_runtime::FlowKind::indirect_branch ||
                 ((flow.kind == sleigh_runtime::FlowKind::call ||
                   flow.kind == sleigh_runtime::FlowKind::indirect_call) &&
                  flow.terminal)) &&
                target) {
                return *target;
            }
            if (flow.kind != sleigh_runtime::FlowKind::none || !flow.has_fallthrough) {
                return std::nullopt;
            }
            const auto next = checked_add(cursor, instruction->second.instruction.length);
            if (!next) {
                return std::nullopt;
            }
            cursor = *next;
        }
        return std::nullopt;
    }

    /// Appends a state event for the manager and any synchronous observer to consume.
    /// @param kind State family that changed and may schedule dependent analyzers.
    /// @param address Address associated with the mutation; events may later be coalesced by the manager.
    /// @param removed True when the event records removal of an existing state item.
    /// @remarks The optional observer runs synchronously after queue insertion so validators see committed context
    /// state before newly queued analyzer work begins. Observer exceptions deliberately propagate.
    void emit(EventKind kind, Address address, bool removed = false) {
        const AnalysisEvent event{kind, {address}, next_event_sequence_++, removed};
        pending_events_.push_back(event);
        if (event_observer_) {
            event_observer_(*this, event);
        }
    }

    /// Seeds provisional functions from PE exception/unwind metadata.
    void seed_provider_functions() {
        // Index the exact PE rows because chained unwind records name their parent by its complete table tuple.
        const auto& runtime_functions = image_.exception_functions();
        std::map<pe::Rva, const pe::RuntimeFunction*> runtime_by_begin;
        for (const auto& runtime : runtime_functions) {
            runtime_by_begin.try_emplace(runtime.begin_rva, std::addressof(runtime));
        }

        // Resolve each chained fragment to its ultimate non-chained row so the parent placeholder can cover cold
        // blocks without treating those block starts as independent function entries.
        std::map<Address, Address> chained_end_by_root;
        for (const auto& runtime : runtime_functions) {
            if (!runtime.chained_function) {
                continue;
            }
            auto parent_identity = runtime.chained_function;
            std::set<pe::Rva> visited{runtime.begin_rva};
            const pe::RuntimeFunction* root = nullptr;
            while (parent_identity && visited.insert(parent_identity->begin_rva).second) {
                const auto parent = runtime_by_begin.find(parent_identity->begin_rva);
                if (parent == runtime_by_begin.end()) {
                    break;
                }
                const auto& candidate = *parent->second;
                // Matching the full tuple avoids assigning a fragment to a duplicate-begin or stale unwind row.
                if (candidate.begin_rva != parent_identity->begin_rva ||
                    candidate.end_rva != parent_identity->end_rva ||
                    candidate.unwind_info_rva != parent_identity->unwind_info_rva) {
                    break;
                }
                if (!candidate.chained_function) {
                    root = std::addressof(candidate);
                    break;
                }
                parent_identity = candidate.chained_function;
            }
            // An orphan, cycle, or empty fragment cannot safely widen any real function's provider boundary.
            if (!root || root == std::addressof(runtime) || runtime.end_va <= runtime.begin_va) {
                continue;
            }
            const Address fragment_end = runtime.end_va - 1U;
            auto [end, inserted] = chained_end_by_root.emplace(root->begin_va, fragment_end);
            if (!inserted) {
                end->second = std::max(end->second, fragment_end);
            }
        }

        // Ghidra's PE loader marks only non-chained rows as function entries. The root bound is widened to include
        // linked fragments so FollowFlow can recover reachable hot and cold blocks as one function body.
        for (const auto& runtime : runtime_functions) {
            if (runtime.chained_function) {
                continue;
            }
            if (!image_.is_executable(runtime.begin_va) || functions_.contains(runtime.begin_va)) {
                continue;
            }
            std::optional<Address> provider_end;
            if (runtime.end_va > runtime.begin_va) {
                provider_end = runtime.end_va - 1U;
            }
            if (const auto chained_end = chained_end_by_root.find(runtime.begin_va);
                chained_end != chained_end_by_root.end() &&
                (!provider_end || chained_end->second > *provider_end)) {
                provider_end = chained_end->second;
            }
            Function function{runtime.begin_va,
                              address_name(runtime.begin_va),
                              {runtime.begin_va},
                              {},
                              {},
                              false,
                              false,
                              provider_end};
            function.body_ranges = {AddressRange{runtime.begin_va, runtime.begin_va}};
            function.instruction_starts = {runtime.begin_va};
            functions_.emplace(runtime.begin_va, std::move(function));
            emit(EventKind::function_added, runtime.begin_va);
        }
    }

    pe::LoadedPeImage image_;
    mutable sleigh_runtime::Decoder decoder_;
    /// Machine-independent SLA filename retained as a bounded decode-assumption identity for candidate recipes.
    std::string decoder_identity_;
    sleigh_runtime::ProcessorContext processor_context_;
    AnalysisOptions options_;
    /// Optional synchronous observer used by diagnostic tools to verify mutations before later dispatch.
    AnalysisEventObserver event_observer_;
    std::map<Address, InstructionRecord> instructions_;
    std::vector<Reference> references_;
    std::map<Address, DataObject> data_;
    std::map<Address, Function> functions_;
    std::set<Address> function_creation_stack_;
    std::vector<Bookmark> bookmarks_;
    std::vector<ConstantFact> constant_facts_;
    std::vector<ExternalSymbol> external_symbols_;
    std::vector<StringRecord> strings_;
    std::vector<SymbolRecord> symbols_;
    std::vector<DataArchiveRecord> data_archives_;
    std::vector<AddressTableRecord> address_tables_;
    std::vector<EmbeddedMediaRecord> embedded_media_;
    std::vector<PdbSymbolRecord> pdb_symbols_;
    std::vector<PdbTypeRecord> pdb_types_;
    std::set<Address> external_entries_;
    std::map<Address, std::size_t> potential_function_starts_;
    std::map<Address, FunctionStartProperties> potential_function_properties_;
    /// Candidate proposals retained before the legacy function map rejects duplicates or carves overlaps.
    std::vector<FunctionCandidateProposal> function_candidate_proposals_;
    /// Analyzer currently mutating this context; used only to attribute candidate discovery evidence.
    std::string active_analyzer_name_;
    std::vector<AnalysisEvent> pending_events_;
    std::uint64_t next_event_sequence_{1};
    std::size_t total_disassembled_{0};

    friend class AutoAnalysisManager;

public:
    /// Creates a context from an already validated PE image and compiled SLA.
    /// Throws `std::runtime_error` when the decoder cannot load the SLA.
    /// @param image Validated executable contents and PE metadata owned for the analysis lifetime.
    /// @param sla_path Compiled decoder specification path; its content digest and PE machine form proposal provenance.
    AnalysisContext(pe::LoadedPeImage image, std::filesystem::path sla_path)
        : image_(std::move(image)), decoder_(sla_path),
          decoder_identity_(decoder_identity_for(decoder_, image_.coff_header().machine)), processor_context_({}) {
        // Ghidra's x86 language defaults are part of the processor context, not
        // instruction bytes. Keeping them here is required for correct relative
        // CALL/JMP targets and prevents state leakage between decoded instructions.
        if (image_.coff_header().machine == pe::Machine::amd64) {
            processor_context_.values = {{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}};
        }
        for (const auto& descriptor : image_.imports()) {
            for (const auto& symbol : descriptor.symbols) {
                const std::string name =
                    symbol.name.empty() && symbol.ordinal ? "Ordinal_" + std::to_string(*symbol.ordinal) : symbol.name;
                external_symbols_.push_back(
                    ExternalSymbol{descriptor.dll_name, name, symbol.iat_slot_va, symbol.ordinal, false});
                emit(EventKind::external_added, symbol.iat_slot_va);
            }
        }
        for (const auto& descriptor : image_.delay_imports()) {
            for (const auto& symbol : descriptor.symbols) {
                const std::string name =
                    symbol.name.empty() && symbol.ordinal ? "Ordinal_" + std::to_string(*symbol.ordinal) : symbol.name;
                external_symbols_.push_back(
                    ExternalSymbol{descriptor.dll_name, name, symbol.iat_slot_va, symbol.ordinal, true});
                emit(EventKind::external_added, symbol.iat_slot_va);
            }
        }
        // PE exports are the native equivalent of Ghidra's external-entry
        // symbols: they are callable entry points outside the current local
        // call graph and are eligible for ExternalEntryFunctionAnalyzer.
        for (const auto& symbol : image_.exported_symbols()) {
            external_entries_.insert(symbol.address_va);
        }
    }

    /// Prevents copying the owning provider-backed analysis state.
    AnalysisContext(const AnalysisContext&) = delete;

    /// Transfers ownership of the provider-backed analysis state.
    AnalysisContext(AnalysisContext&&) noexcept = default;

    /// Prevents copying assignment of the owning analysis state.
    AnalysisContext& operator=(const AnalysisContext&) = delete;

    /// Transfers provider and listing ownership by move assignment.
    AnalysisContext& operator=(AnalysisContext&&) noexcept = default;

    /// Returns immutable PE metadata and mapped memory.
    [[nodiscard]] const pe::LoadedPeImage& image() const noexcept {
        return image_;
    }

    /// Returns the current analyzer options.
    [[nodiscard]] const AnalysisOptions& options() const noexcept {
        return options_;
    }

    /// Installs a synchronous observer for committed analysis-context events.
    /// @param observer Callback receiving read-only context state and each emitted event; an empty callback disables
    /// observation.
    /// @remarks The callback runs on the analysis thread before queued work is dispatched. It should inspect state
    /// only; throwing aborts the current analyzer invocation and is reported by AutoAnalysisManager.
    void set_event_observer(AnalysisEventObserver observer) {
        event_observer_ = std::move(observer);
    }

    /// Returns mutable options used before a manager run.
    [[nodiscard]] AnalysisOptions& options() noexcept {
        return options_;
    }

    /// Decodes one instruction through the owned Sleigh provider.
    [[nodiscard]] std::expected<sleigh_runtime::Instruction, sleigh_runtime::DecodeError>
    decode(Address address) const {
        const auto region = image_.find_memory_region(address);
        if (!region || (options_.respect_execute_flag && !region->executable)) {
            return std::unexpected(sleigh_runtime::DecodeError{"Address is not in permitted PE memory"});
        }
        const auto offset = address - region->start;
        const auto available = region->size - offset;
        const auto bytes = image_.read_memory(address, std::min<std::uint64_t>(16, available));
        if (!bytes) {
            return std::unexpected(sleigh_runtime::DecodeError{bytes.error().message});
        }
        return decoder_.decode(address, *bytes, processor_context_);
    }

    /// Reports whether the current options permit decoding at an address.
    [[nodiscard]] bool can_disassemble(Address address) const noexcept {
        const auto region = image_.find_memory_region(address);
        return region && (!options_.respect_execute_flag || region->executable);
    }

    /// Decodes and records one instruction if it is valid executable code.
    [[nodiscard]] bool disassemble(Address address) {
        if (instructions_.contains(address)) {
            return false;
        }
        // A Ghidra Listing cannot hold a second instruction start inside an
        // existing code unit.  This guard is required when EntryPointAnalyzer
        // receives a whole newly-added memory range rather than one reachable
        // flow seed.
        if (is_instruction_offcut(*this, address)) {
            return false;
        }
        const auto decoded = decode(address);
        return decoded && define_instruction(*decoded);
    }

    /// Follows direct flow and fall-through edges from a seed instruction.
    /// Calls are recorded as references but are not included in the traversed
    /// function-like code stream, matching CreateFunctionCmd's FollowFlow use.
    [[nodiscard]] std::size_t disassemble_flow(Address seed) {
        std::deque<Address> work{seed};
        std::set<Address> visited;
        std::size_t decoded_count = 0;
        while (!work.empty() && decoded_count < options_.maximum_disassembly_instructions) {
            const Address address = work.front();
            work.pop_front();
            if (!visited.insert(address).second || !can_disassemble(address)) {
                continue;
            }
            const bool was_present = instructions_.contains(address);
            if (total_disassembled_ >= options_.maximum_disassembly_instructions) {
                break;
            }
            if (!was_present && disassemble(address)) {
                ++decoded_count;
                ++total_disassembled_;
            }
            const auto instruction = instructions_.find(address);
            if (instruction == instructions_.end()) {
                continue;
            }
            const auto& flow = instruction->second.instruction.flow;
            if (const auto target = concrete_target(*this, flow.target); target && can_disassemble(*target)) {
                work.push_back(*target);
            }
            if (flow.has_fallthrough || flow.kind == sleigh_runtime::FlowKind::none) {
                if (const auto next = checked_add(address, instruction->second.instruction.length);
                    next && can_disassemble(*next)) {
                    work.push_back(*next);
                }
            }
        }
        return decoded_count;
    }

    /// Adds a decoded instruction supplied by a unit test or an adapter.
    [[nodiscard]] bool define_instruction(sleigh_runtime::Instruction instruction) {
        MutationScope mutation{*this, "instruction"};
        if (instruction.length == 0 || !instruction_end(instruction.address, instruction.length)) {
            return false;
        }
        const Address instruction_end_address = *instruction_end(instruction.address, instruction.length);
        for (const auto& [data_address, data] : data_) {
            const auto data_end = checked_add(data_address, static_cast<std::uint64_t>(data.size - 1U));
            if (data_end && !(instruction_end_address < data_address || instruction.address > *data_end)) {
                mutation.finish("overlap_rejected");
                return false;
            }
        }
        if (instructions_.contains(instruction.address)) {
            mutation.finish("duplicate_noop");
            return false;
        }
        const Address address = instruction.address;
        const auto kind = reference_kind(instruction.flow.kind);
        instructions_.emplace(address, InstructionRecord{std::move(instruction), {}});
        emit(EventKind::code_added, address);
        if (kind) {
            const auto target = concrete_target(*this, instructions_.at(address).instruction.flow.target);
            if (target && can_disassemble(*target)) {
                Reference reference{address, *target, *kind, std::nullopt, std::nullopt, FlowOverride::none, false};
                const auto next = checked_add(address, instructions_.at(address).instruction.length);
                if (is_call_reference(*kind)) {
                    reference.fallthrough = next;
                }
                static_cast<void>(add_reference(std::move(reference)));
            }
            const auto next = checked_add(address, instructions_.at(address).instruction.length);
            if (instructions_.at(address).instruction.flow.has_fallthrough && next && can_disassemble(*next)) {
                Reference fallthrough{
                    address, *next, ReferenceKind::fallthrough, std::nullopt, std::nullopt, FlowOverride::none, false};
                static_cast<void>(add_reference(std::move(fallthrough)));
            }
        }
        mutation.finish("applied");
        return true;
    }

    /// Creates a legacy selected function while retaining its complete proposal before duplicate or overlap loss.
    /// @param entry Entry address being claimed by this function interpretation.
    /// @param name Name observed by the producer; downstream identity treats it as separate from body identity.
    /// @param producer Optional explicit discovery producer; empty uses the active analyzer or direct-call label.
    /// @return True when the legacy selected map accepts a new function; duplicate proposals are retained but return
    /// false.
    [[nodiscard]] bool create_function(Address entry, std::string name = {}, std::string producer = {}) {
        MutationScope mutation{*this, "function"};
        // Ghidra retries thunk/function creation around overlapping-function
        // exceptions.  This guard supplies the equivalent circular-thunk
        // protection for the native recursive target-creation path.
        if (!function_creation_stack_.insert(entry).second) {
            mutation.finish("duplicate_noop");
            return false;
        }
        const auto cleanup_function = [this, entry](void*) { function_creation_stack_.erase(entry); };
        // unique_ptr skips a null pointer's deleter; a borrowed non-null context token guarantees stack cleanup on
        // every return path without taking ownership of the AnalysisContext itself.
        const std::unique_ptr<void, decltype(cleanup_function)> cleanup(this, cleanup_function);

        const bool entry_already_selected = functions_.contains(entry);
        // CreateFunctionCmd refuses an entry in the middle of an existing
        // instruction; accepting it would create an invalid offcut function body.
        if (is_instruction_offcut(*this, entry)) {
            mutation.finish("overlap_rejected");
            return false;
        }
        // CreateFunctionCmd requires a code unit at the requested entry.  The
        // native disassembler may materialize it when this command is used by
        // an entry-point analyzer, but an unresolved call target must not be
        // guessed into a function by this command.
        if (!instructions_.contains(entry) && !can_disassemble(entry)) {
            return false;
        }
        if (!instructions_.contains(entry)) {
            static_cast<void>(disassemble_flow(entry));
        }
        if (!instructions_.contains(entry)) {
            return false;
        }

        const auto thunk_target = simple_thunk_target(entry);
        // An import-address-table slot names an external function but contains no local instruction stream. Ghidra
        // keeps IAT jump wrappers as ordinary local functions, so their creation must not recurse into the slot.
        const bool thunk_target_is_import =
            thunk_target && std::ranges::any_of(external_symbols_, [&](const ExternalSymbol& symbol) {
                return symbol.iat_address == *thunk_target;
            });
        if (thunk_target && *thunk_target != entry && !thunk_target_is_import) {
            if (!instructions_.contains(*thunk_target)) {
                static_cast<void>(disassemble_flow(*thunk_target));
            }
            if (!instructions_.contains(*thunk_target)) {
                return false;
            }
            if (!functions_.contains(*thunk_target) && !create_function(*thunk_target)) {
                return false;
            }
        }

        std::set<Address> discovered =
            thunk_target && *thunk_target != entry ? std::set<Address>{entry} : follow_function_body(*this, entry);
        if (discovered.empty()) {
            discovered.insert(entry);
        }
        std::set<Address> new_body;
        for (const Address start : discovered) {
            const auto instruction = instructions_.find(start);
            if (instruction == instructions_.end()) {
                continue;
            }
            const auto end = instruction_end(start, instruction->second.instruction.length);
            if (!end) {
                continue;
            }
            for (Address address = start;;) {
                new_body.insert(address);
                if (address == *end) {
                    break;
                }
                ++address;
            }
        }
        if (new_body.empty() || !new_body.contains(entry)) {
            mutation.finish("rejected");
            return false;
        }

        // Preserve the uncarved discovery claim first; selected-map overlap reconciliation below is intentionally
        // lossy and cannot be used as a source for candidate-aware migration.
        std::set<Address> proposed_starts;
        for (const Address start : discovered) {
            if (contains_instruction(*this, new_body, start)) {
                proposed_starts.insert(start);
            }
        }
        if (proposed_starts.empty()) {
            return false;
        }
        const auto proposal_ranges = build_body_ranges(*this, proposed_starts);
        const auto proposal_producer =
            producer.empty() ? (active_analyzer_name_.empty() ? "direct-create-function" : active_analyzer_name_)
                             : std::move(producer);
        const auto proposal_name = name.empty() ? address_name(entry) : name;
        const std::vector<Address> proposal_instruction_starts(proposed_starts.begin(), proposed_starts.end());
        std::vector<recode::core::FunctionInstructionEvidence> proposal_instruction_evidence;
        proposal_instruction_evidence.reserve(proposal_instruction_starts.size());
        bool complete_instruction_evidence = true;
        for (const auto start : proposal_instruction_starts) {
            const auto decoded = instructions_.find(start);
            if (decoded == instructions_.end() || decoded->second.instruction.length == 0U ||
                decoded->second.instruction.bytes.size() != decoded->second.instruction.length) {
                complete_instruction_evidence = false;
                break;
            }
            proposal_instruction_evidence.push_back(
                recode::core::FunctionInstructionEvidence{start, decoded->second.instruction.bytes});
        }
        const auto duplicate_proposal = std::ranges::find_if(function_candidate_proposals_, [&](const auto& proposal) {
            return proposal.entry == entry && proposal.name == proposal_name &&
                   proposal.body_ranges == proposal_ranges &&
                   proposal.instruction_starts == proposal_instruction_starts &&
                   proposal.producer == proposal_producer && proposal.decoder_identity == decoder_identity_ &&
                   proposal.instruction_evidence == proposal_instruction_evidence;
        });
        if (complete_instruction_evidence && duplicate_proposal == function_candidate_proposals_.end()) {
            function_candidate_proposals_.push_back(FunctionCandidateProposal{
                entry, proposal_name, proposal_ranges, proposal_instruction_starts, proposal_producer,
                decoder_identity_, std::move(proposal_instruction_evidence)});
            record_mutation("function_candidate_proposal", "applied");
        }
        // The second proposal at an occupied entry remains evidence, but changing the legacy selected row here would
        // violate existing clients' one-function-per-entry contract.
        if (entry_already_selected) {
            mutation.finish("duplicate_noop");
            return false;
        }

        // Mirror subtractBodyFromExisting(): preserve the original bodies so
        // a later failure can restore every changed owner, then carve only the
        // address interval that belongs to the new entry.
        std::vector<std::pair<Address, Function>> original_functions;
        const Address new_end = *new_body.rbegin();
        for (auto& [existing_entry, existing] : functions_) {
            if (options_.allow_shared_function_body || existing_entry == entry) {
                continue;
            }
            const bool overlaps = std::any_of(new_body.begin(), new_body.end(),
                                              [&](Address address) { return existing.body.contains(address); });
            if (!overlaps) {
                continue;
            }
            original_functions.emplace_back(existing_entry, existing);
            if (existing.body.size() == 1U) {
                const auto placeholder_starts = follow_function_body(*this, existing_entry);
                if (placeholder_starts.contains(entry)) {
                    // This is the special placeholder case in
                    // CreateFunctionCmd.subtractBodyFromExisting().
                    continue;
                }
                assign_body_from_starts(*this, existing, placeholder_starts);
            }
            const Address carve_start = entry;
            const auto carve_end =
                existing_entry < entry
                    ? std::optional<Address>{new_end}
                    : (existing_entry == 0U ? std::nullopt : std::optional<Address>{existing_entry - 1U});
            if (carve_end && carve_start <= *carve_end) {
                for (auto iterator = existing.body.begin(); iterator != existing.body.end();) {
                    if (*iterator >= carve_start && *iterator <= *carve_end) {
                        iterator = existing.body.erase(iterator);
                    } else {
                        ++iterator;
                    }
                }
                for (auto iterator = new_body.begin(); iterator != new_body.end();) {
                    if (existing.body.contains(*iterator)) {
                        iterator = new_body.erase(iterator);
                    } else {
                        ++iterator;
                    }
                }
                std::set<Address> retained_starts;
                for (const Address start : original_functions.back().second.instruction_starts) {
                    if (contains_instruction(*this, existing.body, start)) {
                        retained_starts.insert(start);
                    }
                }
                assign_body_from_starts(*this, existing, std::move(retained_starts));
            }
        }
        if (!new_body.contains(entry)) {
            for (auto& [original_entry, original] : original_functions) {
                functions_.at(original_entry) = std::move(original);
            }
            mutation.finish("overlap_rejected");
            return false;
        }

        std::set<Address> new_starts;
        for (const Address start : discovered) {
            if (contains_instruction(*this, new_body, start)) {
                new_starts.insert(start);
            }
        }
        if (new_starts.empty()) {
            for (auto& [original_entry, original] : original_functions) {
                functions_.at(original_entry) = std::move(original);
            }
            mutation.finish("overlap_rejected");
            return false;
        }

        Function function{entry, proposal_name, {}, {}, {}, false, false};
        assign_body_from_starts(*this, function, std::move(new_starts));
        if (thunk_target && *thunk_target != entry && !thunk_target_is_import) {
            function.thunk = true;
            function.thunk_target = thunk_target;
        }
        functions_.emplace(entry, std::move(function));
        emit(EventKind::function_added, entry);
        for (const auto& [existing_entry, original] : original_functions) {
            const auto& current = functions_.at(existing_entry);
            if (current.body != original.body || current.body_ranges != original.body_ranges ||
                current.instruction_starts != original.instruction_starts) {
                // CreateFunctionCmd records the already-carved body change;
                // rebuilding from flow here could reclaim shared interior code
                // that now belongs to the newly created function.
                emit(EventKind::function_changed, existing_entry);
            }
        }
        static_cast<void>(rebuild_function_body(entry));
        mutation.finish("applied");
        return true;
    }

    /// Recomputes body blocks and CFG edges using SimpleBlockModel rules.
    [[nodiscard]] bool rebuild_function_body(Address entry) {
        MutationScope mutation{*this, "function_body"};
        auto function = functions_.find(entry);
        if (function == functions_.end()) {
            return false;
        }
        const auto old_body = function->second.body;
        const auto old_ranges = function->second.body_ranges;
        const auto old_blocks = function->second.blocks;
        const auto old_simple_blocks = function->second.simple_blocks;
        const auto body = follow_function_body(*this, entry);
        if (!body.empty()) {
            function->second.instruction_starts = body;
        }
        if (function->second.instruction_starts.empty()) {
            return false;
        }
        function->second.body_ranges = build_body_ranges(*this, function->second.instruction_starts);
        function->second.body.clear();
        for (const auto& range : function->second.body_ranges) {
            insert_address_range(function->second.body, range);
        }
        function->second.blocks.clear();
        function->second.simple_blocks.clear();
        if (function->second.instruction_starts.empty()) {
            return false;
        }
        std::set<Address> starts{entry};
        for (const Address address : function->second.instruction_starts) {
            const auto instruction = instructions_.find(address);
            if (instruction == instructions_.end()) {
                continue;
            }
            const auto& decoded = instruction->second.instruction;
            for (const auto reference_index : instruction->second.reference_indices) {
                const auto& reference = references_[reference_index];
                if (is_flow_reference(reference.kind) &&
                    function->second.instruction_starts.contains(reference.target)) {
                    starts.insert(reference.target);
                }
            }
            if (is_basic_block_terminator(instruction->second, references_)) {
                if (const auto next = checked_add(address, decoded.length);
                    next && function->second.instruction_starts.contains(*next)) {
                    starts.insert(*next);
                }
            }
        }
        BasicBlock current;
        Address previous_end = 0;
        for (const Address address : function->second.instruction_starts) {
            const auto instruction = instructions_.find(address);
            const auto length = instruction == instructions_.end() ? 1U : instruction->second.instruction.length;
            const bool new_block = current.instructions.empty() || starts.contains(address) || address != previous_end;
            if (new_block && !current.instructions.empty()) {
                function->second.blocks.push_back(std::move(current));
                current = BasicBlock{};
            }
            if (current.instructions.empty()) {
                current.start = address;
            }
            current.instructions.push_back(address);
            previous_end = checked_add(address, length).value_or(address + 1);
            current.end = previous_end - 1;
        }
        if (!current.instructions.empty()) {
            function->second.blocks.push_back(std::move(current));
        }
        std::map<Address, std::size_t> block_by_instruction;
        for (std::size_t index = 0; index < function->second.blocks.size(); ++index) {
            for (const Address address : function->second.blocks[index].instructions) {
                block_by_instruction.emplace(address, index);
            }
        }
        for (auto& block : function->second.blocks) {
            if (block.instructions.empty()) {
                continue;
            }
            const Address last = block.instructions.back();
            const auto instruction = instructions_.find(last);
            if (instruction == instructions_.end()) {
                continue;
            }
            const auto& decoded = instruction->second.instruction;
            for (const auto reference_index : instruction->second.reference_indices) {
                const auto& reference = references_[reference_index];
                if (is_flow_reference(reference.kind) &&
                    function->second.instruction_starts.contains(reference.target)) {
                    append_unique(block.successors, reference.target);
                }
            }
            const bool suppressed_call_return = std::any_of(
                instruction->second.reference_indices.begin(), instruction->second.reference_indices.end(),
                [&](auto index) {
                    const auto& reference = references_[index];
                    return is_call_reference(reference.kind) && reference.flow_override == FlowOverride::call_return;
                });
            if (!suppressed_call_return &&
                (decoded.flow.has_fallthrough || decoded.flow.kind == sleigh_runtime::FlowKind::none)) {
                if (const auto next = checked_add(last, decoded.length);
                    next && function->second.instruction_starts.contains(*next)) {
                    append_unique(block.successors, *next);
                }
            }
            for (const Address successor : block.successors) {
                const auto block_index = block_by_instruction.find(successor);
                if (block_index != block_by_instruction.end()) {
                    append_unique(function->second.blocks[block_index->second].predecessors, block.start);
                }
            }
        }
        function->second.simple_blocks = build_simple_blocks(*this, function->second, references_);
        const bool changed = old_body != function->second.body || old_ranges != function->second.body_ranges ||
                             old_blocks != function->second.blocks ||
                             old_simple_blocks != function->second.simple_blocks;
        if (changed) {
            emit(EventKind::function_changed, entry);
            mutation.finish("applied");
        } else {
            mutation.finish("duplicate_noop");
        }
        return changed;
    }

    /// Adds one reference unless an identical relation already exists.
    [[nodiscard]] bool add_reference(Reference reference) {
        MutationScope mutation{*this, "reference"};
        // Ghidra's ReferenceManager keeps a stronger code or symbol reference
        // from being shadowed by a speculative operand result for the same source.
        if (reference.analysis_source) {
            const auto stronger = std::find_if(references_.begin(), references_.end(), [&](const Reference& existing) {
                return !existing.analysis_source && existing.source == reference.source &&
                       existing.target == reference.target &&
                       (existing.operand_index == reference.operand_index ||
                        (!existing.operand_index && !reference.operand_index));
            });
            if (stronger != references_.end()) {
                // Keep the stronger disassembler/user relation, but retain access-direction evidence that its producer
                // did not expose.
                const auto merged_access = merge_reference_access(stronger->access, reference.access);
                if (merged_access != stronger->access) {
                    stronger->access = merged_access;
                    emit(EventKind::reference_added, stronger->source);
                    mutation.finish("merged");
                    return true;
                }
                mutation.finish("superseded_by_priority");
                return false;
            }
        }
        const auto duplicate = std::find_if(references_.begin(), references_.end(), [&](const Reference& existing) {
            return existing.source == reference.source && existing.target == reference.target &&
                   existing.kind == reference.kind && existing.operand_index == reference.operand_index &&
                   existing.stack_offset == reference.stack_offset;
        });
        if (duplicate != references_.end()) {
            const auto merged_access = merge_reference_access(duplicate->access, reference.access);
            if (merged_access != duplicate->access) {
                // A repeated p-code pass can refine the direction of an operand-only reference without duplicating it.
                duplicate->access = merged_access;
                emit(EventKind::reference_added, duplicate->source);
                mutation.finish("merged");
                return true;
            }
            mutation.finish("duplicate_noop");
            return false;
        }
        const Address source = reference.source;
        const auto index = references_.size();
        references_.push_back(std::move(reference));
        if (auto instruction = instructions_.find(source); instruction != instructions_.end()) {
            instruction->second.reference_indices.push_back(index);
        }
        emit(EventKind::reference_added, source);
        mutation.finish("applied");
        return true;
    }

    /// Adds one data object unless its address and size already exist.
    [[nodiscard]] bool add_data(DataObject data) {
        MutationScope mutation{*this, "data"};
        if (data.size == 0) {
            return false;
        }
        const auto end = checked_add(data.address, static_cast<std::uint64_t>(data.size - 1U));
        if (!end || !image_.find_memory_region(data.address, data.size)) {
            return false;
        }
        // CreateDataCmd refuses a range that intersects an instruction code
        // unit. This shared guard keeps media, strings, alignment, and pointer
        // analyzers from silently converting code into data.
        for (const auto& [instruction_address, instruction] : instructions_) {
            const auto instruction_end_address = instruction_end(instruction_address, instruction.instruction.length);
            if (instruction_end_address &&
                !(end.value() < instruction_address || data.address > *instruction_end_address)) {
                mutation.finish("overlap_rejected");
                return false;
            }
        }
        for (const auto& [address, existing] : data_) {
            if (address == data.address) {
                continue;
            }
            const auto existing_end = checked_add(address, static_cast<std::uint64_t>(existing.size - 1U));
            if (!existing_end || !(end.value() < address || data.address > *existing_end)) {
                mutation.finish("overlap_rejected");
                return false;
            }
        }
        if (auto existing = data_.find(data.address); existing != data_.end()) {
            if (existing->second.size >= data.size) {
                mutation.finish("duplicate_noop");
                return false;
            }
            existing->second = std::move(data);
            emit(EventKind::data_added, existing->first);
            mutation.finish("applied");
            return true;
        }
        const Address address = data.address;
        data_.emplace(address, std::move(data));
        emit(EventKind::data_added, address);
        mutation.finish("applied");
        return true;
    }

    /// Adds one recovered string and the corresponding listing data object.
    [[nodiscard]] bool add_string(StringRecord string) {
        MutationScope mutation{*this, "string"};
        if (string.size == 0 || string.value.empty() || string.character_width == 0) {
            return false;
        }
        const auto encoded_size = string.value.size() * static_cast<std::size_t>(string.character_width);
        if (encoded_size > string.size) {
            return false;
        }
        const auto duplicate = std::find_if(strings_.begin(), strings_.end(), [&](const StringRecord& existing) {
            return existing.address == string.address && existing.size >= string.size;
        });
        if (duplicate != strings_.end()) {
            mutation.finish("duplicate_noop");
            return false;
        }
        const Address address = string.address;
        const auto size = string.size;
        const auto type = string.type;
        if (!add_data(
                DataObject{address, size, type, string.value, false, string.aligned, true, string.character_width})) {
            return false;
        }
        strings_.push_back(std::move(string));
        mutation.finish("applied");
        return true;
    }

    /// Adds one symbol while preserving source priority and at most one primary symbol per address.
    /// @param symbol Symbol name, namespace, kind, primary intent, and provenance to retain.
    /// @return True when a new symbol record is stored; false for a duplicate identity.
    [[nodiscard]] bool add_symbol(SymbolRecord symbol) {
        MutationScope mutation{*this, "symbol"};
        const auto duplicate = std::find_if(symbols_.begin(), symbols_.end(), [&](const SymbolRecord& existing) {
            return existing.address == symbol.address && existing.demangled_name == symbol.demangled_name &&
                   existing.kind == symbol.kind;
        });
        if (duplicate != symbols_.end()) {
            if (symbol_source_priority(symbol.source) <= symbol_source_priority(duplicate->source)) {
                mutation.finish("superseded_by_priority");
                return false;
            }
            // A later reliable import can strengthen an existing record without creating a duplicate label.
            duplicate->source = symbol.source;
            if (symbol.primary) {
                for (auto& existing : symbols_) {
                    if (existing.address == symbol.address && existing.primary &&
                        symbol_source_priority(existing.source) <= symbol_source_priority(symbol.source)) {
                        existing.primary = false;
                    }
                }
                duplicate->primary = true;
            }
            emit(EventKind::symbol_added, duplicate->address);
            mutation.finish("applied");
            return true;
        }
        if (symbol.primary) {
            const auto current_primary = std::find_if(symbols_.begin(), symbols_.end(), [&](const SymbolRecord& item) {
                return item.address == symbol.address && item.primary;
            });
            if (current_primary != symbols_.end() &&
                symbol_source_priority(symbol.source) < symbol_source_priority(current_primary->source)) {
                // Ghidra source priority keeps imported or user names primary over later analysis labels.
                symbol.primary = false;
            } else {
                for (auto& existing : symbols_) {
                    if (existing.address == symbol.address && existing.primary) {
                        existing.primary = false;
                    }
                }
            }
        }
        symbols_.push_back(std::move(symbol));
        emit(EventKind::symbol_added, symbols_.back().address);
        mutation.finish("applied");
        return true;
    }

    /// Records one discovered address table and emits the table's data event.
    [[nodiscard]] bool add_address_table(AddressTableRecord table) {
        MutationScope mutation{*this, "address_table"};
        if (table.targets.empty() || table.entry_size == 0) {
            return false;
        }
        if (table.targets.size() > std::numeric_limits<std::uint32_t>::max() / table.entry_size) {
            return false;
        }
        const auto byte_size = static_cast<std::uint64_t>(table.entry_size) * table.targets.size();
        if (byte_size > std::numeric_limits<std::uint32_t>::max()) {
            return false;
        }
        // Secondary indexes are switch metadata, so retain them only when the original byte-array contract is intact.
        if (table.secondary_index_address.has_value() != !table.secondary_index_values.empty()) {
            return false;
        }
        if (table.secondary_index_address) {
            const auto expected_index_address = checked_add(table.address, byte_size);
            const auto index_size = table.secondary_index_values.size();
            const auto zero_count = static_cast<std::size_t>(
                std::count(table.secondary_index_values.begin(), table.secondary_index_values.end(), std::uint8_t{0}));
            if (!expected_index_address || *table.secondary_index_address != *expected_index_address ||
                table.targets.size() >= 128U || index_size < table.targets.size() || zero_count >= index_size ||
                zero_count >= 100U ||
                !std::all_of(
                    table.secondary_index_values.begin(), table.secondary_index_values.end(),
                    [&](std::uint8_t value) { return value < table.targets.size(); }) ||
                !image_.find_memory_region(*table.secondary_index_address, index_size)) {
                return false;
            }
        }
        const auto duplicate = std::find_if(address_tables_.begin(), address_tables_.end(),
                                            [&](const auto& existing) { return existing.address == table.address; });
        if (duplicate != address_tables_.end()) {
            mutation.finish("duplicate_noop");
            return false;
        }
        // AddressTable.makeTable clears conflicting undefined code units, but
        // it must preserve any defined data or instructions that overlap the
        // candidate. Preflight the entire table before replacing placeholders.
        const auto table_end = checked_add(table.address, byte_size - 1U);
        if (!table_end) {
            return false;
        }
        for (std::size_t index = 0; index < table.targets.size(); ++index) {
            const auto offset = static_cast<std::uint64_t>(index) * table.entry_size;
            const auto cell = checked_add(table.address, offset);
            if (!cell || !image_.find_memory_region(*cell, table.entry_size)) {
                return false;
            }
            const auto cell_end = checked_add(*cell, table.entry_size - 1U);
            for (const auto& [instruction_address, instruction] : instructions_) {
                const auto instruction_end_address =
                    instruction_end(instruction_address, instruction.instruction.length);
                if (cell_end && instruction_end_address &&
                    !(*cell_end < instruction_address || *cell > *instruction_end_address)) {
                    mutation.finish("overlap_rejected");
                    return false;
                }
            }
            for (const auto& [data_address, data] : data_) {
                const auto data_end = checked_add(data_address, data.size - 1U);
                if (data_end && cell_end && !(*cell_end < data_address || *cell > *data_end) &&
                    !(data_address == *cell && data.size == table.entry_size && data.type == "pointer") &&
                    !is_undefined_data_type(data.type)) {
                    mutation.finish("overlap_rejected");
                    return false;
                }
            }
        }

        // DataObject can represent a larger undefined code unit, including an
        // undefined pointer array. Split any unaffected prefix or suffix so
        // pointer creation replaces only the bytes owned by the table.
        std::vector<DataObject> preserved_undefined;
        std::vector<Address> removed_undefined;
        for (const auto& [data_address, data] : data_) {
            if (!is_undefined_data_type(data.type)) {
                continue;
            }
            const auto data_end = checked_add(data_address, data.size - 1U);
            if (!data_end || *data_end < table.address || data_address > *table_end) {
                continue;
            }
            removed_undefined.push_back(data_address);
            if (data_address < table.address) {
                DataObject prefix = data;
                prefix.size = static_cast<std::uint32_t>(table.address - data_address);
                prefix.type = "undefined";
                prefix.value.clear();
                prefix.referenced_address.reset();
                preserved_undefined.push_back(std::move(prefix));
            }
            if (*data_end > *table_end) {
                DataObject suffix = data;
                suffix.address = *table_end + 1U;
                suffix.size = static_cast<std::uint32_t>(*data_end - *table_end);
                suffix.type = "undefined";
                suffix.value.clear();
                suffix.referenced_address.reset();
                preserved_undefined.push_back(std::move(suffix));
            }
        }
        for (const Address address : removed_undefined) {
            data_.erase(address);
            emit(EventKind::data_added, address, true);
        }
        for (auto& data : preserved_undefined) {
            const Address address = data.address;
            data_.emplace(address, std::move(data));
            emit(EventKind::data_added, address);
        }

        for (std::size_t index = 0; index < table.targets.size(); ++index) {
            const auto cell = checked_add(table.address, static_cast<std::uint64_t>(index) * table.entry_size);
            if (!cell) {
                return false;
            }
            const Address target = table.targets[index];
            if (auto existing = data_.find(*cell); existing != data_.end()) {
                // AddressTable.makeTable accepts an already-defined pointer unit, but still binds its resolved value.
                existing->second.referenced_address = target;
            } else {
                DataObject pointer{*cell, table.entry_size, "pointer"};
                pointer.referenced_address = target;
                if (!add_data(std::move(pointer))) {
                    return false;
                }
            }
            // Pointer data creates the same cell-to-target data edge in Ghidra's ReferenceManager.
            static_cast<void>(add_reference(
                Reference{*cell, target, ReferenceKind::data, std::nullopt, std::nullopt, FlowOverride::none, false}));
        }
        address_tables_.push_back(std::move(table));
        emit(EventKind::address_table_added, address_tables_.back().address);
        mutation.finish("applied");
        return true;
    }

    /// Records one validated embedded media object and exposes it as listing data.
    [[nodiscard]] bool add_embedded_media(EmbeddedMediaRecord media) {
        MutationScope mutation{*this, "embedded_media"};
        if (!media.validated || media.size == 0) {
            return false;
        }
        const auto duplicate = std::find_if(embedded_media_.begin(), embedded_media_.end(),
                                            [&](const auto& existing) { return existing.address == media.address; });
        if (duplicate != embedded_media_.end()) {
            mutation.finish("duplicate_noop");
            return false;
        }
        if (!add_data(DataObject{media.address, media.size, media.type})) {
            return false;
        }
        embedded_media_.push_back(std::move(media));
        emit(EventKind::embedded_media_added, embedded_media_.back().address);
        mutation.finish("applied");
        return true;
    }

    /// Records a selected datatype archive and whether its application succeeded.
    [[nodiscard]] bool add_data_archive(DataArchiveRecord archive) {
        MutationScope mutation{*this, "data_archive"};
        const auto duplicate = std::find_if(data_archives_.begin(), data_archives_.end(),
                                            [&](const auto& existing) { return existing.path == archive.path; });
        if (duplicate != data_archives_.end()) {
            mutation.finish("duplicate_noop");
            return false;
        }
        data_archives_.push_back(std::move(archive));
        emit(EventKind::data_archive_added, 0);
        mutation.finish("applied");
        return true;
    }

    /// Stores one PDB symbol and merges supported metadata when providers repeat the same record.
    /// @param symbol Imported PDB record with a mapped address, type identity, and procedure attributes.
    /// @return True when a record is inserted or gains a previously missing type index or no-return attribute.
    [[nodiscard]] bool add_pdb_symbol(PdbSymbolRecord symbol) {
        MutationScope mutation{*this, "pdb_symbol"};
        const auto duplicate = std::find_if(pdb_symbols_.begin(), pdb_symbols_.end(), [&](const auto& existing) {
            return existing.address == symbol.address && existing.name == symbol.name;
        });
        if (duplicate != pdb_symbols_.end()) {
            // Universal and DIA providers can discover one address independently; keep whichever source contributes
            // the richer signature/data type while never replacing already accepted positive metadata.
            bool enriched{};
            if (!duplicate->no_return && symbol.no_return) {
                duplicate->no_return = true;
                enriched = true;
            }
            if (duplicate->type_index == 0U && symbol.type_index != 0U) {
                duplicate->type_index = symbol.type_index;
                enriched = true;
            }
            if (enriched) {
                emit(EventKind::pdb_symbol_added, duplicate->address);
                mutation.finish("metadata_upgraded");
                return true;
            }
            mutation.finish("duplicate_noop");
            return false;
        }
        pdb_symbols_.push_back(std::move(symbol));
        emit(EventKind::pdb_symbol_added, pdb_symbols_.back().address);
        mutation.finish("applied");
        return true;
    }

    /// Stores one PDB type-graph node without replacing a declaration at the same TPI identity.
    [[nodiscard]] bool add_pdb_type(PdbTypeRecord type) {
        MutationScope mutation{*this, "pdb_type"};
        const auto duplicate = std::find_if(pdb_types_.begin(), pdb_types_.end(), [&](const auto& existing) {
            return existing.type_index == type.type_index;
        });
        if (duplicate != pdb_types_.end()) {
            mutation.finish("duplicate_noop");
            return false;
        }
        pdb_types_.push_back(std::move(type));
        emit(EventKind::pdb_type_added, 0);
        mutation.finish("applied");
        return true;
    }

    /// Marks a local address as an external entry point.
    [[nodiscard]] bool add_external_entry(Address address) {
        MutationScope mutation{*this, "external_entry"};
        if (!external_entries_.insert(address).second) {
            mutation.finish("duplicate_noop");
            return false;
        }
        emit(EventKind::external_entry_added, address);
        mutation.finish("applied");
        return true;
    }

    /// Updates a function signature only when the recovered contract changes and its source has sufficient priority.
    /// @param entry Entry address of the function whose signature is updated.
    /// @param calling_convention ABI calling-convention name to retain.
    /// @param return_type Rendered return type retained with the signature.
    /// @param parameters Ordered parameter types and storage descriptions.
    /// @param variadic Whether the signature accepts additional arguments.
    /// @param committed Whether the signature is committed rather than speculative.
    /// @param source Provenance whose priority is compared with the stored signature.
    /// @param complete_parameter_id Whether this same mutation also completes recovered parameter analysis.
    /// @param pdb_signature_type_index Exact CodeView LF_PROCEDURE/LF_MFUNCTION index when the source is PDB.
    /// @return True when signature facts or completion state change; all mutations emit at most one function event.
    [[nodiscard]] bool set_function_signature(Address entry, std::string calling_convention, std::string return_type,
                                              std::vector<FunctionParameter> parameters, bool variadic,
                                              bool committed = true, SymbolSource source = SymbolSource::analysis,
                                              bool complete_parameter_id = false,
                                              std::optional<std::uint32_t> pdb_signature_type_index = std::nullopt) {
        MutationScope mutation{*this, "function_signature"};
        auto function = functions_.find(entry);
        if (function == functions_.end()) {
            return false;
        }
        if (symbol_source_priority(source) < symbol_source_priority(function->second.signature_source)) {
            mutation.finish("superseded_by_priority");
            return false;
        }
        const bool signature_changed =
            function->second.calling_convention != calling_convention || function->second.return_type != return_type ||
            function->second.parameters != parameters || function->second.variadic != variadic ||
            function->second.signature_committed != committed || function->second.signature_source != source ||
            function->second.pdb_signature_type_index != pdb_signature_type_index;
        const bool completion_changed = complete_parameter_id && !function->second.parameter_id_complete;
        const bool attempt_changed = complete_parameter_id && !function->second.parameter_id_attempted;
        if (!signature_changed && !completion_changed && !attempt_changed) {
            mutation.finish("duplicate_noop");
            return false;
        }
        if (signature_changed) {
            // Parameter analysis describes a particular prototype, so a signature update invalidates old cached state.
            function->second.parameter_id_complete = false;
            function->second.parameter_id_attempted = false;
            function->second.calling_convention = std::move(calling_convention);
            function->second.return_type = std::move(return_type);
            function->second.parameters = std::move(parameters);
            function->second.variadic = variadic;
            function->second.signature_committed = committed;
            function->second.signature_source = source;
            function->second.pdb_signature_type_index = pdb_signature_type_index;
        }
        if (complete_parameter_id) {
            // Commit the recovered signature and its completion fact atomically to avoid event-driven re-analysis.
            function->second.parameter_id_complete = true;
            function->second.parameter_id_attempted = true;
        }
        if (signature_changed || completion_changed) {
            emit(EventKind::function_changed, entry);
        }
        mutation.finish("applied");
        return true;
    }

    /// Changes a primary function label and its optional namespace while retaining its body and source priority.
    /// @param entry Entry address of the function to rename.
    /// @param name New nonempty primary name to apply.
    /// @param source Provenance whose priority is compared with the existing name.
    /// @param namespace_name Optional namespace path to store with the name; omitted preserves the current path.
    /// @return True when the name, namespace, or source priority changes.
    [[nodiscard]] bool set_function_name(Address entry, std::string name,
                                         SymbolSource source = SymbolSource::analysis,
                                         std::optional<std::string> namespace_name = std::nullopt) {
        MutationScope mutation{*this, "function_name"};
        auto function = functions_.find(entry);
        if (function == functions_.end() || name.empty()) {
            return false;
        }
        if (symbol_source_priority(source) < symbol_source_priority(function->second.name_source)) {
            mutation.finish("superseded_by_priority");
            return false;
        }
        const bool name_changed = function->second.name != name || function->second.name_source != source;
        const bool namespace_changed = namespace_name && function->second.namespace_name != *namespace_name;
        if (!name_changed && !namespace_changed) {
            mutation.finish("duplicate_noop");
            return false;
        }
        if (name_changed) {
            function->second.name = std::move(name);
            function->second.name_source = source;
        }
        if (namespace_name)
            function->second.namespace_name = std::move(*namespace_name);
        emit(EventKind::function_changed, entry);
        mutation.finish("applied");
        return true;
    }

    /// Applies a demangled name to an imported symbol and emits a symbol event.
    [[nodiscard]] bool set_external_demangled_name(Address iat_address, std::string name) {
        MutationScope mutation{*this, "external_symbol_name"};
        auto symbol = std::find_if(external_symbols_.begin(), external_symbols_.end(),
                                   [&](const ExternalSymbol& item) { return item.iat_address == iat_address; });
        if (symbol == external_symbols_.end() || name.empty() || symbol->demangled_name == name) {
            mutation.finish(symbol != external_symbols_.end() && symbol->demangled_name == name ? "duplicate_noop"
                                                                                               : "rejected");
            return false;
        }
        symbol->demangled_name = std::move(name);
        emit(EventKind::external_changed, iat_address);
        mutation.finish("applied");
        return true;
    }

    /// Marks a function's recovered parameter analysis as complete or clears its retry guard.
    /// @param entry Entry address of the function whose parameter-analysis state changes.
    /// @param complete Whether structured recovery committed successfully; false clears completion and retry state.
    /// @return True when either cached state changed; only a completion change emits a function event.
    [[nodiscard]] bool set_parameter_id_complete(Address entry, bool complete = true) {
        MutationScope mutation{*this, "parameter_id_state"};
        auto function = functions_.find(entry);
        if (function == functions_.end()) {
            return false;
        }
        const bool completion_changed = function->second.parameter_id_complete != complete;
        const bool attempt_changed = function->second.parameter_id_attempted != complete;
        if (!completion_changed && !attempt_changed) {
            mutation.finish("duplicate_noop");
            return false;
        }
        function->second.parameter_id_complete = complete;
        function->second.parameter_id_attempted = complete;
        if (completion_changed) {
            emit(EventKind::function_changed, entry);
        }
        mutation.finish("applied");
        return true;
    }

    /// Caches one successful decompilation pass that produced no structured parameter commit.
    /// @param entry Entry address of the function whose analysis attempt completed without a signature update.
    /// @return True when the transient retry guard changed; no program fact or event is emitted.
    [[nodiscard]] bool set_parameter_id_attempted(Address entry) {
        MutationScope mutation{*this, "parameter_id_state"};
        auto function = functions_.find(entry);
        if (function == functions_.end() || function->second.parameter_id_complete ||
            function->second.parameter_id_attempted) {
            mutation.finish(function != functions_.end() ? "duplicate_noop" : "rejected");
            return false;
        }
        // This cache prevents function_changed feedback from repeating an expensive no-op pass in the same analysis.
        function->second.parameter_id_attempted = true;
        mutation.finish("applied");
        return true;
    }

    /// Marks a function as having an applied decompiler switch model.
    [[nodiscard]] bool set_switch_recovered(Address entry, bool recovered = true) {
        MutationScope mutation{*this, "switch_recovery"};
        auto function = functions_.find(entry);
        if (function == functions_.end() || function->second.switch_recovered == recovered) {
            mutation.finish(function != functions_.end() ? "duplicate_noop" : "rejected");
            return false;
        }
        function->second.switch_recovered = recovered;
        emit(EventKind::function_changed, entry);
        mutation.finish("applied");
        return true;
    }

    /// Adds one stack variable to a function unless its storage already exists.
    [[nodiscard]] bool add_stack_variable(Address function_entry, StackVariable variable) {
        MutationScope mutation{*this, "stack_variable"};
        auto function = functions_.find(function_entry);
        if (function == functions_.end()) {
            return false;
        }
        const auto duplicate =
            std::find_if(function->second.stack_variables.begin(), function->second.stack_variables.end(),
                         [&](const StackVariable& existing) {
                             return existing.offset == variable.offset && existing.size == variable.size;
                         });
        if (duplicate != function->second.stack_variables.end()) {
            mutation.finish("duplicate_noop");
            return false;
        }
        function->second.stack_variables.push_back(std::move(variable));
        emit(EventKind::function_changed, function_entry);
        mutation.finish("applied");
        return true;
    }

    /// Adds or changes a flow override on a reference at an instruction.
    [[nodiscard]] bool set_flow_override(Address source, FlowOverride override_kind,
                                         std::optional<Address> target = std::nullopt) {
        MutationScope mutation{*this, "flow_override"};
        bool changed = false;
        for (auto& reference : references_) {
            if (reference.source == source && (!target || reference.target == *target) &&
                (is_call_reference(reference.kind) || reference.kind == ReferenceKind::unconditional_jump ||
                 reference.kind == ReferenceKind::conditional_jump || reference.flow_original_kind) &&
                reference.flow_override != override_kind) {
                if (override_kind == FlowOverride::none && reference.flow_original_kind) {
                    reference.kind = *reference.flow_original_kind;
                    reference.fallthrough = reference.flow_original_fallthrough;
                    reference.flow_original_kind.reset();
                    reference.flow_original_fallthrough.reset();
                    reference.flow_override = FlowOverride::none;
                    changed = true;
                    continue;
                }
                if (override_kind == FlowOverride::call_return &&
                    (reference.kind == ReferenceKind::unconditional_jump ||
                     reference.kind == ReferenceKind::conditional_jump)) {
                    // SharedReturnJumpAnalyzer converts a jump into a call-like
                    // edge before ClearFlowAndRepairCmd rebuilds the caller.
                    reference.flow_original_kind = reference.kind;
                    reference.flow_original_fallthrough = reference.fallthrough;
                    reference.kind = reference.kind == ReferenceKind::conditional_jump
                                         ? ReferenceKind::conditional_call
                                         : ReferenceKind::unconditional_call;
                    if (const auto instruction = instructions_.find(source); instruction != instructions_.end()) {
                        reference.fallthrough = checked_add(source, instruction->second.instruction.length);
                    }
                }
                reference.flow_override = override_kind;
                changed = true;
            }
        }
        if (changed) {
            emit(EventKind::flow_changed, source);
            mutation.finish("applied");
        } else {
            mutation.finish("duplicate_noop");
        }
        return changed;
    }

    /// Sets the no-return property and emits a function-change event if needed.
    [[nodiscard]] bool set_function_no_return(Address entry, bool no_return) {
        MutationScope mutation{*this, "function_no_return"};
        auto function = functions_.find(entry);
        if (function == functions_.end() || function->second.no_return == no_return) {
            mutation.finish(function != functions_.end() ? "duplicate_noop" : "rejected");
            return false;
        }
        function->second.no_return = no_return;
        emit(EventKind::function_changed, entry);
        mutation.finish("applied");
        return true;
    }

    /// Stores the resolved compiler call-fixup behavior consumed by flow and no-return analysis.
    /// @param entry Entry address of the function whose call-fixup was resolved.
    /// @param fixup_name Compiler-spec payload name; empty names are rejected because they cannot identify a payload.
    /// @param falls_through True when the payload resumes caller flow after replacing the call.
    /// @return True when the stored identity or fall-through behavior changed.
    /// @sideeffects Emits `function_changed` so downstream analyzers can observe updated call semantics.
    /// @invariant A function without a resolved fixup has no call-fixup metadata; this operation requires an existing
    /// function and a non-empty payload name.
    [[nodiscard]] bool set_function_call_fixup(Address entry, std::string fixup_name, bool falls_through) {
        MutationScope mutation{*this, "function_call_fixup"};
        auto function = functions_.find(entry);
        if (function == functions_.end() || fixup_name.empty()) {
            return false;
        }
        if (function->second.call_fixup_name == fixup_name &&
            function->second.call_fixup_fallthrough == falls_through) {
            mutation.finish("duplicate_noop");
            return false;
        }
        function->second.call_fixup_name = std::move(fixup_name);
        function->second.call_fixup_fallthrough = falls_through;
        emit(EventKind::function_changed, entry);
        mutation.finish("applied");
        return true;
    }

    /// Sets the thunk property and emits the corresponding change.
    [[nodiscard]] bool set_function_thunk(Address entry, bool thunk) {
        MutationScope mutation{*this, "function_thunk"};
        auto function = functions_.find(entry);
        if (function == functions_.end() || function->second.thunk == thunk) {
            mutation.finish(function != functions_.end() ? "duplicate_noop" : "rejected");
            return false;
        }
        function->second.thunk = thunk;
        emit(EventKind::function_changed, entry);
        mutation.finish("applied");
        return true;
    }

    /// Stores recovered stack-frame metadata on a function.
    [[nodiscard]] bool set_function_stack_frame(Address entry, std::uint32_t frame_size,
                                                std::int64_t stack_pointer_delta,
                                                std::optional<std::string> frame_pointer) {
        MutationScope mutation{*this, "stack_frame"};
        auto function = functions_.find(entry);
        if (function == functions_.end()) {
            return false;
        }
        if (function->second.stack_frame_size == frame_size &&
            function->second.stack_pointer_delta == stack_pointer_delta &&
            function->second.frame_pointer == frame_pointer) {
            mutation.finish("duplicate_noop");
            return false;
        }
        function->second.stack_frame_size = frame_size;
        function->second.stack_pointer_delta = stack_pointer_delta;
        function->second.frame_pointer = std::move(frame_pointer);
        emit(EventKind::function_changed, entry);
        mutation.finish("applied");
        return true;
    }

    /// Sets the no-return property of an imported/external symbol.
    [[nodiscard]] bool set_external_no_return(Address iat_address, bool no_return) {
        MutationScope mutation{*this, "external_symbol_no_return"};
        auto symbol = std::find_if(external_symbols_.begin(), external_symbols_.end(),
                                   [&](const ExternalSymbol& item) { return item.iat_address == iat_address; });
        if (symbol == external_symbols_.end() || symbol->no_return == no_return) {
            mutation.finish(symbol != external_symbols_.end() ? "duplicate_noop" : "rejected");
            return false;
        }
        symbol->no_return = no_return;
        emit(EventKind::external_changed, iat_address);
        mutation.finish("applied");
        return true;
    }

    /// Removes a function entry while preserving a removal event for analyzers.
    [[nodiscard]] bool remove_function(Address entry) {
        MutationScope mutation{*this, "function_removal"};
        const auto function = functions_.find(entry);
        if (function == functions_.end()) {
            return false;
        }
        functions_.erase(function);
        emit(EventKind::function_changed, entry, true);
        mutation.finish("applied");
        return true;
    }

    /// Adds one bookmark unless the same address/category/comment exists.
    [[nodiscard]] bool add_bookmark(Bookmark bookmark) {
        MutationScope mutation{*this, "bookmark"};
        const auto duplicate = std::find_if(bookmarks_.begin(), bookmarks_.end(), [&](const Bookmark& existing) {
            return existing.address == bookmark.address && existing.category == bookmark.category &&
                   existing.comment == bookmark.comment;
        });
        if (duplicate != bookmarks_.end()) {
            mutation.finish("duplicate_noop");
            return false;
        }
        bookmarks_.push_back(std::move(bookmark));
        mutation.finish("applied");
        return true;
    }

    /// Adds one constant fact unless the same fact is already known.
    [[nodiscard]] bool add_constant_fact(ConstantFact fact) {
        MutationScope mutation{*this, "constant_fact"};
        const auto duplicate =
            std::find_if(constant_facts_.begin(), constant_facts_.end(), [&](const ConstantFact& old) {
                return old.instruction == fact.instruction && old.location == fact.location &&
                       old.value == fact.value && old.path_stable == fact.path_stable &&
                       old.function_entry == fact.function_entry;
            });
        if (duplicate != constant_facts_.end()) {
            mutation.finish("duplicate_noop");
            return false;
        }
        const Address address = fact.instruction;
        constant_facts_.push_back(std::move(fact));
        emit(EventKind::constant_added, address);
        mutation.finish("applied");
        return true;
    }

    /// Retains a candidate and its source pattern index for delayed analysis.
    [[nodiscard]] bool mark_potential_function_start(Address address, std::size_t pattern_index,
                                                     FunctionStartProperties properties = {}) {
        MutationScope mutation{*this, "function_start_candidate"};
        if (potential_function_starts_.contains(address)) {
            mutation.finish("duplicate_noop");
            return false;
        }
        potential_function_starts_.emplace(address, pattern_index);
        potential_function_properties_.emplace(address, std::move(properties));
        mutation.finish("applied");
        return true;
    }

    /// Returns decoded instructions in deterministic address order.
    [[nodiscard]] const std::map<Address, InstructionRecord>& instructions() const noexcept {
        return instructions_;
    }

    /// Returns references in insertion order, which is also event order.
    [[nodiscard]] const std::vector<Reference>& references() const noexcept {
        return references_;
    }

    /// Returns data objects in deterministic address order.
    [[nodiscard]] const std::map<Address, DataObject>& data() const noexcept {
        return data_;
    }

    /// Returns functions in deterministic entry-address order.
    [[nodiscard]] const std::map<Address, Function>& functions() const noexcept {
        return functions_;
    }

    /// Returns all discovered function proposals before legacy selected-map normalization.
    /// @return Stable insertion-order proposals with independent producer attribution.
    [[nodiscard]] const std::vector<FunctionCandidateProposal>& function_candidate_proposals() const noexcept {
        return function_candidate_proposals_;
    }

    /// Returns the SLA filename used to produce decoder evidence without retaining its machine-local parent path.
    /// @return Stable filename identity associated with decoded instruction bytes in this context.
    [[nodiscard]] const std::string& decoder_identity() const noexcept {
        return decoder_identity_;
    }

    /// Returns the versioned compiled-SLA identity of the translator that produced this context's instructions.
    /// @return Exact loaded-byte fingerprint independent of later changes at the original specification path.
    [[nodiscard]] std::string decoder_specification_fingerprint() const {
        return decoder_.specification_fingerprint();
    }

    /// Returns retained bookmarks in deterministic insertion order.
    [[nodiscard]] const std::vector<Bookmark>& bookmarks() const noexcept {
        return bookmarks_;
    }

    /// Returns retained constant facts in deterministic insertion order.
    [[nodiscard]] const std::vector<ConstantFact>& constant_facts() const noexcept {
        return constant_facts_;
    }

    /// Returns parsed PE imports represented as external symbols.
    [[nodiscard]] const std::vector<ExternalSymbol>& external_symbols() const noexcept {
        return external_symbols_;
    }

    /// Returns all strings created by the string model.
    [[nodiscard]] const std::vector<StringRecord>& strings() const noexcept {
        return strings_;
    }

    /// Returns local, external, and demangled symbols.
    [[nodiscard]] const std::vector<SymbolRecord>& symbols() const noexcept {
        return symbols_;
    }

    /// Returns archives selected or rejected by the datatype archive analyzer.
    [[nodiscard]] const std::vector<DataArchiveRecord>& data_archives() const noexcept {
        return data_archives_;
    }

    /// Returns validated address tables.
    [[nodiscard]] const std::vector<AddressTableRecord>& address_tables() const noexcept {
        return address_tables_;
    }

    /// Returns validated embedded media records.
    [[nodiscard]] const std::vector<EmbeddedMediaRecord>& embedded_media() const noexcept {
        return embedded_media_;
    }

    /// Returns symbols applied from a PDB provider.
    [[nodiscard]] const std::vector<PdbSymbolRecord>& pdb_symbols() const noexcept {
        return pdb_symbols_;
    }

    /// Returns datatype declarations applied from a PDB provider.
    [[nodiscard]] const std::vector<PdbTypeRecord>& pdb_types() const noexcept {
        return pdb_types_;
    }

    /// Returns all local addresses marked as external entry points.
    [[nodiscard]] const std::set<Address>& external_entries() const noexcept {
        return external_entries_;
    }

    /// Returns all delayed function candidates and their pattern indexes.
    [[nodiscard]] const std::map<Address, std::size_t>& potential_function_starts() const noexcept {
        return potential_function_starts_;
    }

    /// Returns delayed action attributes by candidate address.
    [[nodiscard]] const std::map<Address, FunctionStartProperties>& potential_function_properties() const noexcept {
        return potential_function_properties_;
    }

    /// Returns the function whose body contains an address, if any.
    [[nodiscard]] const Function* function_containing(Address address) const noexcept {
        for (const auto& [entry, function] : functions_) {
            if (std::any_of(function.body_ranges.begin(), function.body_ranges.end(),
                            [&](const AddressRange& range) { return range.contains(address); })) {
                return &function;
            }
        }
        return nullptr;
    }

    /// Returns the function at an exact entry address, if any.
    [[nodiscard]] const Function* function_at(Address address) const noexcept {
        const auto function = functions_.find(address);
        return function == functions_.end() ? nullptr : &function->second;
    }

    /// Returns a mapped executable region containing an address.
    [[nodiscard]] std::optional<pe::MemoryRegion> executable_region(Address address) const noexcept {
        const auto region = image_.find_memory_region(address);
        if (!region || !region->executable) {
            return std::nullopt;
        }
        return region;
    }

    /// Returns the resolved simple thunk destination used by
    /// FunctionAnalyzer's optional createOnlyThunks mode.
    [[nodiscard]] std::optional<Address> thunk_target(Address entry) const {
        return simple_thunk_target(entry);
    }
};

} // namespace recode::analyzer
