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

/// Bridges canonical memory reads to the native decompiler LoadImage contract.
class LegacyMemoryProvider final : public recode::decompiler::MemoryProvider {
public:
    /// Retains immutable image reads and dynamic pointer-cell exclusions for one decompiler task.
    /// @param memory Canonical memory source used by native LoadImage reads.
    /// @param address_space Address space shared by the function body and mapped image.
    /// @param dynamic_pointer_slots Import or indirect-branch cells whose contents must remain symbolic.
    /// @param pointer_size Width of each dynamic cell in bytes.
    LegacyMemoryProvider(std::shared_ptr<const core::contracts::IMemoryProvider> memory,
                         core::AddressSpaceId address_space, std::vector<std::uint64_t> dynamic_pointer_slots,
                         std::uint32_t pointer_size)
        : memory_(std::move(memory)), address_space_(std::move(address_space)),
          dynamic_pointer_slots_(std::move(dynamic_pointer_slots)), pointer_size_(pointer_size) {
        std::ranges::sort(dynamic_pointer_slots_);
        dynamic_pointer_slots_.erase(std::unique(dynamic_pointer_slots_.begin(), dynamic_pointer_slots_.end()),
                                     dynamic_pointer_slots_.end());
    }

    /// Reads a native ram range through the canonical provider.
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, recode::decompiler::ProviderError>
    read(std::uint64_t address, std::size_t size) const override {
        auto bytes = memory_->read(core::Address{address_space_, address}, size);
        if (!bytes)
            return std::unexpected(recode::decompiler::ProviderError{bytes.error().message});
        return bytes->values();
    }

    /// Promotes canonical volatile ranges into the native memory-provider representation.
    [[nodiscard]] std::vector<recode::decompiler::MemoryRangeDescription> volatile_ranges() const override {
        std::vector<recode::decompiler::MemoryRangeDescription> result;
        for (const auto& range : memory_->volatile_ranges()) {
            if (range.start.space != address_space_)
                continue;
            result.push_back(recode::decompiler::MemoryRangeDescription{range.start.space.name(), range.start.offset,
                                                                        range.end.offset - range.start.offset + 1U});
        }
        return result;
    }

    /// Promotes mapped non-writable regions into the native immutable-memory contract.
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
            // Import and indirect-jump pointer cells share read-only PE regions with constants, but their values
            // describe runtime control flow rather than immutable scalars. Keep those exact cells symbolic.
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

private:
    std::shared_ptr<const core::contracts::IMemoryProvider> memory_;
    core::AddressSpaceId address_space_;
    /// Sorted import and indirect-branch cells omitted from readonly propagation even in non-writable sections.
    std::vector<std::uint64_t> dynamic_pointer_slots_;
    /// Native pointer width used to exclude each exact control-flow pointer cell.
    std::uint32_t pointer_size_{};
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
        for (const auto& range : candidate_body_ranges_)
            if (range.start <= address && address < range.end_exclusive &&
                !std::ranges::binary_search(candidate_instruction_starts_, address))
                return std::unexpected(recode::decompiler::ProviderError{
                    "Candidate decompilation requested an instruction without captured body evidence"});
        if (query_) {
            if (auto instruction = query_->instruction_at(core::Address{address_space_, address});
                instruction && !instruction->pcode.operations.empty()) {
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
        }
        auto bytes = memory_->read(core::Address{address_space_, address}, 16);
        if (!bytes)
            return std::unexpected(recode::decompiler::ProviderError{bytes.error().message});
        core::contracts::DecodeRequest request;
        request.address = core::Address{address_space_, address};
        request.bytes = std::move(*bytes);
        request.context = x86_64_processor_context();
        auto decoded = decoder_->decode(request);
        if (!decoded)
            return std::unexpected(recode::decompiler::ProviderError{decoded.error().message});
        normalize_memory_selectors(*decoded);
        return *decoded;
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
                    root_.instruction_starts.end())
                continue;
            if (!instruction.flow.target || instruction.flow.kind == core::FlowKind::indirect_branch ||
                instruction.flow.kind == core::FlowKind::indirect_call || *instruction.flow.target == root_.key.entry)
                continue;
            auto child = query_->function_at(*instruction.flow.target);
            if (!child || child->body.empty())
                continue;
            const auto child_instructions = query_->instructions_in(child->body);
            // A legacy child body that claims a different instruction inside the pinned root range cannot safely be
            // combined with the candidate; leave that call unresolved instead of borrowing the conflicting bytes.
            if (!root_.instruction_starts.empty() &&
                std::ranges::any_of(child_instructions, [&](const auto& child_instruction) {
                    return root_.body.contains(child_instruction.key.address) &&
                           std::ranges::find(root_.instruction_starts, child_instruction.key.address.offset) ==
                               root_.instruction_starts.end();
                }))
                continue;
            if (std::ranges::any_of(child_instructions, [](const auto& candidate) {
                    return candidate.flow.kind == core::FlowKind::indirect_branch;
                }))
                continue;
            callees.try_emplace(child->key.entry, std::move(*child));
        }
        std::vector<recode::decompiler::FunctionDescription> result;
        result.reserve(callees.size());
        for (const auto& [unused, function] : callees) {
            static_cast<void>(unused);
            const auto maximum = std::ranges::max_element(function.body.ranges(), {},
                                                          [](const auto& range) { return range.end.offset; });
            if (maximum->end.offset == std::numeric_limits<std::uint64_t>::max())
                continue;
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
            if (!ranges_representable)
                continue;
            description.instruction_starts.reserve(function.instruction_starts.size());
            for (const auto start : function.instruction_starts)
                description.instruction_starts.push_back(start);
            result.push_back(std::move(description));
        }
        return result;
    }

private:
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    core::FunctionSnapshot root_;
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

/// Records bounded aggregate evidence used to resolve imported tail branches for one decompilation request.
struct ImportedTailCallEvidence final {
    /// Recorded root instruction starts that lie within the function's exact body bounds.
    std::size_t root_instruction_count{};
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

/// Finds indirect unconditional jumps whose p-code names an exact imported IAT cell.
/// @param instructions Decoded instructions in the root function body.
/// @param symbols Project symbols available in the same pinned query revision.
/// @param code_space Address space containing the root and import-slot offsets.
/// @param evidence Optional aggregate sink that records why a candidate did or did not match an import.
/// @return One target record per distinct call-site/IAT-slot pair, in instruction order.
[[nodiscard]] std::vector<ImportedTailCallTarget>
identify_imported_tail_calls(std::span<const core::DecodedInstruction> instructions,
                             std::span<const core::Symbol> symbols,
                             const core::AddressSpaceId& code_space,
                             ImportedTailCallEvidence* evidence = nullptr) {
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
    if (imported_symbols_by_slot.empty())
        return {};

    std::vector<ImportedTailCallTarget> result;
    std::set<std::pair<std::uint64_t, std::uint64_t>> observed_call_sites;
    for (const auto& instruction : instructions) {
        if (instruction.flow.kind != core::FlowKind::indirect_branch || instruction.mnemonic.empty() ||
            (instruction.mnemonic.front() != 'J' && instruction.mnemonic.front() != 'j'))
            continue;
        for (const auto& operation : instruction.pcode) {
            if (operation.opcode != core::PcodeOpcode::branch_ind || operation.inputs.empty())
                continue;
            if (evidence != nullptr)
                ++evidence->branch_indirect_count;
            const auto& branch_target = operation.inputs.front();
            if (branch_target.space.name() != code_space.name())
                continue;
            const auto imported_symbol = imported_symbols_by_slot.find(branch_target.offset);
            if (imported_symbol == imported_symbols_by_slot.end())
                continue;
            if (evidence != nullptr)
                ++evidence->matching_import_slot_count;
            if (!observed_call_sites.emplace(instruction.address, branch_target.offset).second)
                continue;
            result.push_back(ImportedTailCallTarget{instruction.address, imported_symbol->second, false});
        }
    }
    return result;
}

/// Resolves an indirect call only when its CALLIND input is a COPY of an exact imported IAT cell.
/// @param instruction Decoded indirect-call instruction with its ordered p-code operations.
/// @param symbols Project symbols whose imported external entries identify PE IAT slots.
/// @param code_space Address space shared by executable code and PE import slots.
/// @return The exact imported slot and symbol, or no value when the call target is not a direct IAT load.
[[nodiscard]] std::optional<ImportedTailCallTarget>
identify_imported_indirect_call(const core::DecodedInstruction& instruction,
                                std::span<const core::Symbol> symbols,
                                const core::AddressSpaceId& code_space) {
    if (instruction.flow.kind != core::FlowKind::indirect_call)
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
[[nodiscard]] bool imported_call_is_non_returning(const core::contracts::IProjectQuery& query,
                                                  std::uint64_t call_address, std::uint64_t imported_slot,
                                                  const core::AddressSpaceId& code_space, bool function_no_return,
                                                  std::optional<std::uint64_t> terminal_instruction) {
    const auto references = query.references_from(core::Address{code_space, call_address});
    return imported_call_is_non_returning(references, call_address, imported_slot, code_space, function_no_return,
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

/// Converts named project data symbols into native global symbols without assigning unsupported type identities.
/// @param symbols Revision-pinned project symbols to consider for C output.
/// @param data_objects Typed data extents that can supply a bounded storage size when one starts at a named symbol.
/// @param address_space Address space used by the native decompiler for this image's global storage.
/// @return One deterministic native data symbol per address, preferring the strongest primary project name.
[[nodiscard]] std::vector<recode::decompiler::SymbolDescription> project_data_symbol_descriptions(
    std::span<const core::Symbol> symbols, std::span<const core::DataObject> data_objects,
    const core::AddressSpaceId& address_space) {
    std::map<std::uint64_t, std::tuple<bool, std::int32_t, recode::decompiler::SymbolDescription>> selected;
    for (const auto& symbol : symbols) {
        // PE exports can have source `default_name` while still carrying their real export spelling; discard only
        // address-derived DAT labels so those semantic names survive into native global resolution.
        if (symbol.kind != core::SymbolKind::data || symbol.name.empty() || !symbol.address ||
            symbol.address->space != address_space ||
            (symbol.source == core::SymbolSource::default_name && is_generated_data_label(symbol.name)))
            continue;

        recode::decompiler::SymbolDescription description;
        description.address = symbol.address->offset;
        description.name = symbol.name;
        description.namespace_name = symbol.namespace_name;
        description.kind = recode::decompiler::SymbolKind::data;
        description.space = symbol.address->space.name();
        // Project symbol events can omit a type; reuse only an exact data extent and let native analysis infer its ABI.
        const auto data_object = std::ranges::find_if(data_objects, [&](const core::DataObject& candidate) {
            return candidate.range.start == *symbol.address && candidate.range.end.space == address_space &&
                   candidate.range.end.offset >= candidate.range.start.offset;
        });
        if (data_object != data_objects.end()) {
            const std::uint64_t extent = data_object->range.end.offset - data_object->range.start.offset;
            if (extent < std::numeric_limits<std::uint32_t>::max())
                description.size = static_cast<std::uint32_t>(extent + 1U);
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

    std::vector<recode::decompiler::SymbolDescription> result;
    result.reserve(selected.size());
    for (auto& [address, candidate] : selected) {
        static_cast<void>(address);
        result.push_back(std::move(std::get<2>(candidate)));
    }
    return result;
}

/// Exposes named project data plus exact imported tail jumps and indirect calls proven by a root function.
class QueryImportedTailCallProvider final : public recode::decompiler::SymbolProvider {
public:
    /// Captures named data symbols and resolves root indirect transfers against the same immutable project query.
    /// @param query Project view that owns the root's instructions and PE import symbols.
    /// @param pcode Provider that supplies persisted p-code or decodes missing evidence from the root instruction.
    /// @param address_space Code/data address space used by this native x86-64 image.
    /// @param root Function snapshot whose exact body bounds restrict import resolution.
    QueryImportedTailCallProvider(std::shared_ptr<const core::contracts::IProjectQuery> query,
                                  std::shared_ptr<recode::decompiler::PcodeProvider> pcode,
                                  core::AddressSpaceId address_space, core::FunctionSnapshot root)
        : address_space_(std::move(address_space)) {
        if (!query)
            return;
        // Global names remain available even when this request has no p-code body to inspect for imports.
        const auto project_symbols = query->symbols();
        const auto project_data_objects = query->data_objects();
        named_data_symbols_ = project_data_symbol_descriptions(project_symbols, project_data_objects, address_space_);
        if (!pcode || root.body.empty())
            return;
        std::vector<const core::Instruction*> scoped_instructions;
        const auto body_instructions = query->instructions_in(root.body);
        for (const auto& instruction : body_instructions) {
            if ((!root.instruction_starts.empty() &&
                 std::ranges::find(root.instruction_starts, instruction.key.address.offset) ==
                     root.instruction_starts.end()))
                continue;
            scoped_instructions.push_back(std::addressof(instruction));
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
        evidence_.root_instruction_count = scoped_instructions.size();
        const std::optional<std::uint64_t> terminal_instruction =
            scoped_instructions.empty()
                ? std::nullopt
                : std::optional<std::uint64_t>{scoped_instructions.back()->key.address.offset};
        if (scoped_instructions.size() == 1U) {
            const auto& instruction = *scoped_instructions.front();
            // The root signature is a valid import ABI only for a one-instruction IAT wrapper. Larger routines
            // preserve their independently recovered inputs instead of borrowing the export's prototype.
            if (instruction.flow.kind == core::FlowKind::indirect_branch && !instruction.mnemonic.empty() &&
                (instruction.mnemonic.front() == 'J' || instruction.mnemonic.front() == 'j')) {
                ++evidence_.candidate_jump_count;
                std::vector<core::DecodedInstruction> indirect_jumps;
                // Project snapshots intentionally omit p-code to keep events small; decode only this wrapper jump.
                const auto* decoded = decoded_instruction_at(instruction);
                if (decoded != nullptr) {
                    ++evidence_.decoded_jump_count;
                    evidence_.decoded_pcode_operation_count += decoded->pcode.size();
                    indirect_jumps.push_back(*decoded);
                }
                targets_ = identify_imported_tail_calls(indirect_jumps, project_symbols, address_space_, &evidence_);
            }
        }

        // A regular CALLIND can be named without borrowing an ABI: exact CALLIND <- COPY(IAT slot) evidence
        // identifies the export, while a persisted callreturn reference independently supplies no-return status.
        for (const auto* instruction : scoped_instructions) {
            if (instruction->flow.kind != core::FlowKind::indirect_call)
                continue;
            const auto* decoded = decoded_instruction_at(*instruction);
            if (decoded == nullptr)
                continue;
            auto target = identify_imported_indirect_call(*decoded, project_symbols, address_space_);
            if (!target)
                continue;
            target->no_return = imported_call_is_non_returning(
                *query, instruction->key.address.offset, target->imported_symbol.address->offset, address_space_,
                root.no_return, terminal_instruction);
            indirect_calls_.push_back(std::move(*target));
        }
    }

    /// Returns a provider-owned function identity at a previously verified IAT slot.
    /// @param address Native data-space offset queried by the function loader.
    /// @return A named project data symbol or verified imported function, or no symbol for unrelated addresses.
    [[nodiscard]] std::optional<recode::decompiler::SymbolDescription>
    symbol_at(std::uint64_t address) const override {
        const auto target = target_at(address);
        if (target)
            return function_symbol(*target);
        const auto call = std::ranges::find_if(indirect_calls_, [&](const ImportedTailCallTarget& candidate) {
            return candidate.imported_symbol.address && candidate.imported_symbol.address->offset == address;
        });
        if (call != indirect_calls_.end())
            return function_symbol(*call);
        const auto data_symbol = std::lower_bound(named_data_symbols_.begin(), named_data_symbols_.end(), address,
                                                  [](const auto& candidate, std::uint64_t requested_address) {
                                                      return candidate.address < requested_address;
                                                  });
        return data_symbol == named_data_symbols_.end() || data_symbol->address != address
                   ? std::nullopt
                   : std::optional{*data_symbol};
    }

    /// Returns named primary project data and one function symbol per verified import slot.
    /// @return Address-ordered native symbols with only project-owned data names and root-proven imports.
    [[nodiscard]] std::vector<recode::decompiler::SymbolDescription> symbols() const override {
        std::vector<recode::decompiler::SymbolDescription> result = named_data_symbols_;
        std::set<std::uint64_t> seen_slots;
        for (const auto& target : targets_) {
            if (!target.imported_symbol.address ||
                !seen_slots.insert(target.imported_symbol.address->offset).second)
                continue;
            result.push_back(function_symbol(target));
        }
        for (const auto& target : indirect_calls_) {
            if (!target.imported_symbol.address ||
                !seen_slots.insert(target.imported_symbol.address->offset).second)
                continue;
            result.push_back(function_symbol(target));
        }
        std::ranges::sort(result, [](const auto& left, const auto& right) {
            return std::tie(left.address, left.kind, left.name) < std::tie(right.address, right.kind, right.name);
        });
        return result;
    }

    /// Returns the bounded number of named project globals supplied to this native decompilation.
    /// @return Count of address-resolved semantic data symbols captured from the query.
    [[nodiscard]] std::size_t named_data_symbol_count() const noexcept {
        return named_data_symbols_.size();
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

private:
    /// Converts a PE import identity into the unqualified external function name expected in C output.
    /// @param target Verified call-site/IAT relation supplying the imported symbol name and slot.
    /// @return Native function symbol description keyed by the IAT slot address.
    [[nodiscard]] static recode::decompiler::SymbolDescription
    function_symbol(const ImportedTailCallTarget& target) {
        return recode::decompiler::SymbolDescription{
            .address = target.imported_symbol.address->offset,
            .name = target.imported_symbol.name,
            .kind = recode::decompiler::SymbolKind::function,
            .space = target.imported_symbol.address->space.name(),
        };
    }

    /// Address space shared by the function entry and matching import table slots.
    core::AddressSpaceId address_space_;
    /// Verified call-site/slot mappings, immutable for the native decompilation request.
    std::vector<ImportedTailCallTarget> targets_;
    /// Root-bounded CALLIND targets whose import identity and no-return evidence were resolved independently.
    std::vector<ImportedTailCallTarget> indirect_calls_;
    /// Selected named project globals retained so native C output can use PDB, analysis, and user names.
    std::vector<recode::decompiler::SymbolDescription> named_data_symbols_;
    /// Aggregate evidence retained to make failed import matches diagnosable without logging binary contents.
    ImportedTailCallEvidence evidence_;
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
    /// @param imported_tail_calls Verified import slots whose ABI is inherited from this one-instruction wrapper.
    /// @param architecture Register inventory and pointer width used to recover omitted Windows x64 float slots.
    /// @param types Canonical type facts used to distinguish floating parameters from integer parameters.
    QueryPrototypeProvider(std::shared_ptr<const core::contracts::IProjectQuery> query,
                           core::AddressSpaceId address_space, core::FunctionSnapshot root,
                           std::shared_ptr<const QueryImportedTailCallProvider> imported_tail_calls = {},
                           recode::decompiler::ArchitectureDescription architecture =
                               recode::decompiler::make_x86_64_architecture(),
                           std::shared_ptr<const ProjectTypeSnapshot> types = {})
        : query_(std::move(query)), address_space_(std::move(address_space)), root_(std::move(root)),
          imported_tail_calls_(std::move(imported_tail_calls)), architecture_(std::move(architecture)),
          types_(std::move(types)) {}

    /// Returns the current projected signature for a function entry or a verified imported tail-call target.
    /// @param address Function entry or verified IAT slot queried by the native prototype loader.
    /// @return The revision-bound function ABI, or no prototype when this request has no matching signature.
    [[nodiscard]] std::optional<recode::decompiler::PrototypeDescription>
    prototype_at(std::uint64_t address) const override {
        const bool is_root = root_.key.entry.space == address_space_ && root_.key.entry.offset == address;
        const bool is_imported_tail_target = imported_tail_calls_ && imported_tail_calls_->target_at(address);
        const bool is_non_returning_import = imported_tail_calls_ && imported_tail_calls_->is_non_returning_import(address);
        // The explicit root snapshot is already revision-bound and remains usable even for standalone callers
        // without a project-wide query service. An import reached only by this root's unconditional tail jump has
        // the wrapper's declared ABI, so reusing that exact signature preserves arguments and return behavior.
        const auto found = is_root || is_imported_tail_target
                               ? std::optional{root_}
                               : query_ ? query_->function_at(core::Address{address_space_, address}) : std::nullopt;
        if (!found && !is_non_returning_import) {
            record_prototype_query(address, std::nullopt);
            return std::nullopt;
        }
        recode::decompiler::PrototypeDescription result;
        result.no_return = is_non_returning_import || (found && found->no_return);
        // A non-returning analyzer fact remains useful without a full signature.
        if (!found || !found->signature) {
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
        for (std::size_t parameter_index = 0; parameter_index < found->signature->parameters.size(); ++parameter_index) {
            const auto& parameter = found->signature->parameters[parameter_index];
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

private:
    /// Resolves an omitted Windows x64 scalar-float parameter to its positional XMM argument register.
    /// @param type_id Canonical identity of the parameter's source type.
    /// @param parameter_index Zero-based ABI slot; only the four register-passed slots are considered.
    /// @return Exact scalar storage when the type and architecture prove a usable XMM register.
    [[nodiscard]] std::optional<recode::decompiler::Storage>
    windows_float_parameter_storage(const core::DataTypeId& type_id, std::size_t parameter_index) const {
        if (!types_ || architecture_.pointer_size != 8U || parameter_index >= 4U)
            return std::nullopt;
        const core::DataTypeDescriptor* type = nullptr;
        std::set<std::string> visited;
        std::string current_id = type_id.value();
        while (visited.insert(current_id).second) {
            const auto found = types_->by_id.find(current_id);
            if (found == types_->by_id.end())
                return std::nullopt;
            type = std::addressof(found->second);
            if (type->kind != core::DataTypeKind::typedef_type)
                break;
            current_id = type->element_type;
        }
        if (type == nullptr || type->kind != core::DataTypeKind::floating_point ||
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
    /// Verified import slots whose one-instruction wrapper supplies their call ABI.
    std::shared_ptr<const QueryImportedTailCallProvider> imported_tail_calls_;
    /// Register map used only when a Windows PDB prototype omits scalar float argument locations.
    recode::decompiler::ArchitectureDescription architecture_;
    /// Revision-bound type facts used to classify and size floating parameters.
    std::shared_ptr<const ProjectTypeSnapshot> types_;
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

    for (const auto& table : tables) {
        const core::Address branch_address{code_space, table.branch_address};
        if (!root.body.contains(branch_address) ||
            (!root.instruction_starts.empty() &&
             std::ranges::find(root.instruction_starts, table.branch_address) == root.instruction_starts.end()))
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
/// @param pointer_size Pointer width in bytes; table decoding rejects widths unsupported by this reader.
/// @param evidence Bounded recognition and resolution stages recorded for request telemetry.
/// @return Complete compatible target functions, or an empty set when any table fact is incomplete or unsafe.
[[nodiscard]] std::vector<core::FunctionSnapshot> indexed_tail_dispatch_functions(
    const std::shared_ptr<const core::contracts::IProjectQuery>& query,
    const std::shared_ptr<const recode::decompiler::MemoryProvider>& memory, const core::FunctionSnapshot& root,
    std::span<const recode::decompiler::Instruction> instructions, const core::AddressSpaceId& code_space,
    std::uint32_t pointer_size, IndexedTailDispatchEvidence& evidence) {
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
    for (std::size_t index = 0; index < table->entry_count; ++index) {
        std::uint64_t target_entry{};
        for (std::size_t byte = 0; byte < pointer_size; ++byte)
            target_entry |= static_cast<std::uint64_t>((*bytes)[index * pointer_size + byte]) << (byte * 8U);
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
    evidence.complete_compatible_targets =
        has_compatible_indirect_tail_targets(root, *instruction, references, result, code_space);
    if (!evidence.complete_compatible_targets)
        result.clear();
    return result;
}

/// Marks bounded direct calls and verified IAT tail jumps for native flow analysis.
class QueryFlowProvider final : public recode::decompiler::FlowProvider {
public:
    /// Retains the immutable query and root-scoped import evidence used to construct overrides.
    /// @param query Project view used to resolve known callees.
    /// @param address_space Code address space interpreted by native decompiler providers.
    /// @param root Function snapshot whose body determines the in-scope flow overrides.
    /// @param imported_tail_calls Root-bounded mappings from indirect jump sites to exact PE import slots.
    QueryFlowProvider(std::shared_ptr<const core::contracts::IProjectQuery> query, core::AddressSpaceId address_space,
                      core::FunctionSnapshot root,
                      std::shared_ptr<const QueryImportedTailCallProvider> imported_tail_calls = {})
        : query_(std::move(query)), address_space_(std::move(address_space)), root_(std::move(root)),
          imported_tail_calls_(std::move(imported_tail_calls)) {}

    /// Returns call flow corrections for direct callees and exact imported tail-jump targets.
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
            for (const auto& instruction : query_->instructions_in(root->body)) {
                if (instruction.mnemonic.empty() || instruction.mnemonic.front() != 'J' ||
                    !instruction.flow.target || instruction.flow.kind == core::FlowKind::indirect_branch ||
                    instruction.flow.kind == core::FlowKind::indirect_call || *instruction.flow.target == root->key.entry)
                    continue;
                if (query_->function_at(*instruction.flow.target))
                    description.flow_overrides.push_back(
                        recode::decompiler::FlowOverrideDescription{instruction.key.address.offset, "callreturn"});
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
        }
        return description.flow_overrides.empty() && description.indirect_call_targets.empty()
                   ? std::nullopt
                   : std::optional{std::move(description)};
    }

private:
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    core::AddressSpaceId address_space_;
    core::FunctionSnapshot root_;
    /// Immutable import evidence is only applied to the captured root, never another function's same query.
    std::shared_ptr<const QueryImportedTailCallProvider> imported_tail_calls_;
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
        telemetry::Span span{"decompiler.queue", context.operation_id, telemetry::SpanKind::internal, "decompiler"};
        span.attribute("recode.function.id", function_id);
        span.attribute("recode.function.address", function_address);
        const auto captured_context = telemetry::capture_context(context.operation_id);
        auto submitted = pool_->submit(
            context.project, priority,
            // Queued cancellations are useful lifecycle diagnostics; native hot paths stay aggregate-only.
            [this, request = std::move(request), completion_handler = std::move(completion_handler), function_id,
             function_address](core::contracts::CancellationToken token) mutable {
                if (token.stop_requested()) {
                    telemetry::log(telemetry::Severity::debug, "decompiler",
                                   "Decompilation cancelled before native analysis",
                                   std::array{telemetry::Field{"recode.function.id", function_id},
                                              telemetry::Field{"recode.function.address", function_address}});
                    return core::Result<core::Decompilation>{std::unexpected(core::Error::make(
                        core::DiagnosticCode::cancelled, "Decompilation was cancelled before native analysis"))};
                }
                auto result = decompile_now(request);
                if (!result || !completion_handler || result->status != core::DecompilationStatus::complete)
                    return result;

                // This callback runs on the existing bounded decompiler worker so durable publication is part of the
                // same task and cannot race a detached continuation against project shutdown.
                telemetry::Span completion_span{"decompiler.completion", telemetry::current_operation_id(),
                                                telemetry::SpanKind::internal, "decompiler"};
                completion_span.attribute("recode.hypothesis.candidate_decompile", request.body_hypothesis.has_value());
                if (token.stop_requested()) {
                    completion_span.result("cancelled");
                    return core::Result<core::Decompilation>{std::unexpected(
                        core::Error::make(core::DiagnosticCode::cancelled,
                                          "Candidate decompilation was cancelled before graph publication"))};
                }
                const auto published = completion_handler(*result);
                if (!published) {
                    completion_span.fail("Decompilation completion handler rejected the native result");
                    return core::Result<core::Decompilation>{std::unexpected(published.error())};
                }
                completion_span.result("completed");
                return result;
            },
            captured_context, wait_for_capacity);
        if (!submitted) {
            span.fail("Decompiler worker queue rejected the request");
            throw std::runtime_error(submitted.error().message);
        }
        span.result("queued");
        return std::move(*submitted);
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
        // Keep request validation errors useful without logging binary or provider payloads.
        const auto log_failure = [&](std::string_view error_code) {
            telemetry::log(telemetry::Severity::error, "decompiler", "Decompilation could not start",
                           std::array{telemetry::Field{"recode.function.id", function_id},
                                      telemetry::Field{"recode.function.address", function_address},
                                      telemetry::Field{"recode.error.code", std::string{error_code}}});
        };
        // A returned listing fallback is a degraded domain result, distinct from a failed RPC request.
        const auto fallback_after_native_failure = [&](std::string diagnostic, std::string_view failure_stage) {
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
            const auto severity = fallback_returned && !unexpected_native_failure ? telemetry::Severity::warning
                                                                                  : telemetry::Severity::error;
            const std::string_view message =
                fallback_returned ? (unexpected_native_failure
                                         ? "Unexpected native failure; listing fallback returned with failed status"
                                         : "Native decompilation failed; listing fallback returned with failed status")
                                  : "Native decompilation and listing fallback both failed";
            telemetry::log(
                severity, "decompiler", message,
                std::array{telemetry::Field{"recode.function.id", function_id},
                           telemetry::Field{"recode.function.address", function_address},
                           telemetry::Field{"recode.decompiler.failure_stage", std::string{failure_stage}},
                           telemetry::Field{"recode.decompiler.output_status",
                                            fallback_returned ? std::string{"failed"} : std::string{"unavailable"}},
                           telemetry::Field{"recode.result",
                                            fallback_returned ? std::string{"fallback"} : std::string{"error"}},
                           telemetry::Field{"recode.error.code",
                                            fallback_returned ? std::string{"native_decompilation_failed_with_fallback"}
                                                              : std::string{"native_and_listing_fallback_failed"}}});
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
            const auto provider_project = request.providers.project ? request.providers.project : query_;
            const auto architecture =
                request.providers.architecture && !request.providers.architecture->registers.empty()
                    ? make_native_architecture(*request.providers.architecture)
                    : default_native_architecture();
            std::vector<std::uint64_t> import_slots;
            std::vector<std::uint64_t> indirect_branch_slots;
            if (provider_project) {
                for (const auto& symbol : provider_project->symbols()) {
                    if (symbol.source == core::SymbolSource::import && symbol.kind == core::SymbolKind::external &&
                        symbol.address && symbol.address->space == address_space)
                        import_slots.push_back(symbol.address->offset);
                }
                if (!request.function.body.empty()) {
                    const auto body_instructions = provider_project->instructions_in(request.function.body);
                    std::vector<core::Instruction> scoped_instructions;
                    scoped_instructions.reserve(body_instructions.size());
                    for (const auto& instruction : body_instructions) {
                        if (!request.function.instruction_starts.empty() &&
                            std::ranges::find(request.function.instruction_starts,
                                              instruction.key.address.offset) ==
                                request.function.instruction_starts.end())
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
                    indirect_branch_slots = identify_indirect_branch_storage_slots(scoped_instructions, address_space);
                }
            }
            // Exact indirect-jump operands are mutable control-flow inputs even when their PE section is read-only.
            // Leaving them symbolic prevents one stored code pointer from becoming a false in-function branch.
            import_slots.insert(import_slots.end(), indirect_branch_slots.begin(), indirect_branch_slots.end());
            std::ranges::sort(import_slots);
            import_slots.erase(std::unique(import_slots.begin(), import_slots.end()), import_slots.end());
            span.attribute("recode.decompiler.indirect_branch_storage_slot_count",
                           static_cast<std::int64_t>(indirect_branch_slots.size()));
            auto legacy_memory = std::make_shared<LegacyMemoryProvider>(provider_memory, address_space,
                                                                        std::move(import_slots),
                                                                        architecture.pointer_size);
            if (!request.providers.pcode) {
                span.fail("Decompiler p-code provider is unavailable");
                log_failure("pcode_provider_unavailable");
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Decompiler requires an IPCodeDecoder contract"));
            }
            std::vector<recode::decompiler::FunctionCodeRange> candidate_body_ranges;
            std::vector<std::uint64_t> candidate_instruction_starts;
            if (request.body_hypothesis) {
                candidate_body_ranges.reserve(request.function.body.ranges().size());
                for (const auto& range : request.function.body.ranges()) {
                    if (range.end.offset == std::numeric_limits<std::uint64_t>::max()) {
                        span.fail("Candidate body range exceeds the native exclusive address bound");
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
            const auto imported_tail_calls = std::make_shared<QueryImportedTailCallProvider>(
                provider_project, legacy_pcode, address_space, request.function);
            span.attribute("recode.decompiler.named_project_data_symbol_count",
                           static_cast<std::int64_t>(imported_tail_calls->named_data_symbol_count()));
            span.attribute("recode.decompiler.imported_tail_targets",
                           static_cast<std::int64_t>(imported_tail_calls->targets().size()));
            span.attribute("recode.decompiler.imported_indirect_call_target_count",
                           static_cast<std::int64_t>(imported_tail_calls->indirect_calls().size()));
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
            span.attribute("recode.decompiler.imported_tail_candidate_jump_count",
                           static_cast<std::int64_t>(imported_tail_evidence.candidate_jump_count));
            span.attribute("recode.decompiler.imported_tail_decoded_jump_count",
                           static_cast<std::int64_t>(imported_tail_evidence.decoded_jump_count));
            span.attribute("recode.decompiler.imported_tail_decoded_pcode_operation_count",
                           static_cast<std::int64_t>(imported_tail_evidence.decoded_pcode_operation_count));
            span.attribute("recode.decompiler.imported_tail_project_symbol_count",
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
            recode::decompiler::ProviderContext native_context;
            native_context.pcode = legacy_pcode;
            native_context.memory = legacy_memory;
            const auto readonly_ranges = legacy_memory->readonly_ranges();
            native_context.analysis_options.readonly_propagate = !readonly_ranges.empty();
            span.attribute("recode.decompiler.readonly_range_count", static_cast<std::int64_t>(readonly_ranges.size()));
            span.attribute("recode.decompiler.readonly_propagate", native_context.analysis_options.readonly_propagate);
            native_context.symbols = imported_tail_calls;
            const auto project_types = project_type_snapshot();
            native_context.types = std::make_shared<QueryTypeProvider>(project_types);
            const auto prototype_provider = std::make_shared<QueryPrototypeProvider>(
                provider_project, address_space, request.function, imported_tail_calls, architecture, project_types);
            native_context.prototypes = prototype_provider;
            native_context.functions = std::make_shared<QueryFunctionProvider>(provider_project, request.function);
            native_context.flow = std::make_shared<QueryFlowProvider>(provider_project, address_space, request.function,
                                                                      imported_tail_calls);
            // Each request owns its Architecture and Funcdata; mutable identifier registries use call_once and
            // rendering counters are thread-local, so independent native pipelines need no process-wide lock.
            recode::decompiler::Decompiler native{architecture, native_context};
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
            auto result = native.decompile(native_function);
            std::vector<core::FunctionSnapshot> tail_dispatch_functions;
            IndexedTailDispatchEvidence indexed_tail_evidence;
            tail_dispatch_functions = recovered_tail_dispatch_functions(
                provider_project, request.function, result.recovered_jump_tables, address_space);
            if (tail_dispatch_functions.empty())
                tail_dispatch_functions = indexed_tail_dispatch_functions(
                    provider_project, legacy_memory, request.function, result.raw_instructions, address_space,
                    architecture.pointer_size, indexed_tail_evidence);
            span.attribute("recode.decompiler.recovered_tail_dispatch_target_count",
                           static_cast<std::int64_t>(tail_dispatch_functions.size()));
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
            if (!tail_dispatch_functions.empty()) {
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
                for (const auto& target : tail_dispatch_functions)
                    ranges_valid = append_snapshot_ranges(target) && ranges_valid;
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
            span.attribute("recode.decompiler.recovered_tail_body_range_count",
                           static_cast<std::int64_t>(expanded_tail_body_range_count));
            const auto prototype_assumptions = prototype_provider->captured_prototype_assumptions();
            if (!prototype_assumptions) {
                span.fail("Prototype assumptions changed during one immutable decompilation request");
                log_failure("prototype_assumption_conflict");
                return std::unexpected(prototype_assumptions.error());
            }
            span.attribute("recode.decompiler.inferred_float_parameter_storage_count",
                           static_cast<std::int64_t>(prototype_provider->inferred_float_parameter_storage_count()));
            core::Decompilation decompilation;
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
            for (const auto& instruction : result.raw_instructions) {
                const core::Address address{request.function.key.entry.space, instruction.address};
                decompilation.raw_instructions.push_back(core::materialize_decoded_instruction(instruction, address));
            }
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
                for (const auto& phi_input : operation.phi_inputs)
                    snapshot.phi_inputs.push_back(core::DecompilationPhiInputProvenance{
                        phi_input.operand_ordinal,
                        phi_input.predecessor_block,
                        phi_input.predecessor_outgoing_ordinal,
                        phi_input.incoming_ordinal,
                    });
                decompilation.pcode_provenance.push_back(std::move(snapshot));
            }
            for (const auto& block : result.high_control_flow_blocks) {
                decompilation.high_control_flow_blocks.push_back(
                    core::DecompilationHighControlFlowBlock{block.id, block.address_space, block.entry_address});
            }
            for (const auto& edge : result.high_control_flow_edges) {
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
            for (const auto& instruction : result.instruction_provenance) {
                decompilation.instruction_provenance.push_back(core::DecompilationInstructionProvenance{
                    instruction.address_space,
                    instruction.address,
                    instruction.length,
                    instruction.pcode_operations,
                    instruction.clang_node_ids,
                });
            }
            decompilation.debug_instruction_mappings = result.debug_instruction_mappings;
            span.attribute("recode.decompiler.raw_instruction_count",
                           static_cast<std::int64_t>(decompilation.raw_instructions.size()));
            span.attribute("recode.decompiler.high_pcode_bytes",
                           static_cast<std::int64_t>(decompilation.high_pcode.size()));
            span.attribute("recode.decompiler.markup_node_count",
                           static_cast<std::int64_t>(decompilation.markup_nodes.size()));
            span.attribute("recode.decompiler.pcode_operation_count",
                           static_cast<std::int64_t>(decompilation.pcode_provenance.size()));
            span.attribute("recode.decompiler.output_bytes", static_cast<std::int64_t>(decompilation.c_source.size()));
            span.result("ok");
            telemetry::log(
                telemetry::Severity::debug, "decompiler", "Decompilation completed",
                std::array{telemetry::Field{"recode.function.id", function_id},
                           telemetry::Field{"recode.function.address", function_address},
                           telemetry::Field{"recode.decompiler.raw_instruction_count",
                                            static_cast<std::int64_t>(decompilation.raw_instructions.size())},
                           telemetry::Field{"recode.decompiler.pcode_operation_count",
                                            static_cast<std::int64_t>(decompilation.pcode_provenance.size())},
                           telemetry::Field{"recode.decompiler.output_bytes",
                                            static_cast<std::int64_t>(decompilation.c_source.size())}});
            return decompilation;
        } catch (const ghidra::DecoderError& error) {
            return fallback_after_native_failure(std::string("Native decompiler decoder failure: ") + error.explain,
                                                 "decoder");
        } catch (const ghidra::LowlevelError& error) {
            return fallback_after_native_failure(std::string("Native decompiler failure: ") + error.explain,
                                                 "native_analysis");
        } catch (const std::exception& error) {
            return fallback_after_native_failure(std::string("Native decompiler range recovery used: ") + error.what(),
                                                 "exception");
        } catch (...) {
            return fallback_after_native_failure(
                "Native decompiler range recovery used after an unknown native exception", "unknown");
        }
    }

private:
    /// Builds or reuses the immutable type index matching the current project revision.
    [[nodiscard]] std::shared_ptr<const ProjectTypeSnapshot> project_type_snapshot() const {
        if (!query_)
            return {};
        std::scoped_lock lock(type_snapshot_mutex_);
        for (;;) {
            const auto revision = query_->current_revision().value;
            if (type_snapshot_ && type_snapshot_revision_ == revision)
                return type_snapshot_;
            const auto descriptors = query_->data_types();
            if (query_->current_revision().value != revision)
                continue;
            auto snapshot = std::make_shared<ProjectTypeSnapshot>();
            for (auto type : descriptors) {
                snapshot->id_by_name.try_emplace(type.name, type.id);
                snapshot->by_id.emplace(type.id, std::move(type));
            }
            type_snapshot_revision_ = revision;
            type_snapshot_ = std::move(snapshot);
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
