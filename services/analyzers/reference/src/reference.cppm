// Module purpose: Creates direct operand and p-code memory references from decoded instructions. The module owns
// address-resolution policy and event refresh scope, while AnalysisContext owns listing state and reference insertion.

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
/// @param instruction Decoded instruction whose p-code references the operand.
/// @param operand_index Operand number used by the listing reference.
/// @param target Absolute mapped address resolved from that operand.
/// @return Read, write, or both when p-code exposes direction; otherwise unspecified.
[[nodiscard]] ReferenceAccess access_for_operand(const InstructionRecord& instruction, std::size_t operand_index,
                                                 Address target) {
    ReferenceAccess access = ReferenceAccess::unspecified;
    for (const auto& operation : instruction.instruction.pcode) {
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
    std::size_t concrete_memory_operands{};
    std::size_t printed_operand_fallbacks{};
    std::size_t operand_resolution_failures{};
    std::size_t pcode_load_store_inspected{};
    std::size_t pcode_resolution_failures{};
    std::size_t external_call_references{};
    std::size_t references_attempted{};
    std::size_t references_added{};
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
    ConstantFactLocationIndex constant_fact_index;
    constant_fact_index.reserve(constant_facts.size());
    for (std::size_t fact_index = 0U; fact_index < constant_facts.size(); ++fact_index) {
        if ((fact_index % 262144U) == 0U) {
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Reference",
                .phase = "indexing path-stable constant facts",
                .completed = fact_index,
                .total = constant_facts.size(),
                .functions_examined = context.functions().size(),
            });
            if (cancellation.is_cancelled()) {
                // A timeout must not spend the remainder of its grace period indexing facts the callback will not use.
                cancelled = true;
                break;
            }
        }
        if (!constant_facts[fact_index].path_stable) {
            // Unstable joins were never valid address substitutions in the original resolver.
            continue;
        }
        const auto& fact = constant_facts[fact_index];
        // Appending the retained position lets resolution preserve the original newest-usable-fact precedence.
        constant_fact_index.emplace(constant_fact_location_hash(fact.function_entry, fact.location), fact_index);
        ++indexed_constant_facts;
    }
    constant_fact_index_build_microseconds = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                              constant_fact_index_started)
            .count());
    span.attribute("recode.analyzer.constant_facts_indexed", static_cast<std::int64_t>(indexed_constant_facts));
    span.attribute("recode.analyzer.constant_fact_index_build_us",
                   static_cast<std::int64_t>(constant_fact_index_build_microseconds));
    const auto is_in_event_scope = [&](Address address) {
        if (events.empty()) {
            return true;
        }
        for (const auto& event : events) {
            if (event.kind == EventKind::constant_added || event.kind == EventKind::external_added) {
                // A changed fact can affect later consumers; refresh broadly until reverse dependencies are modeled.
                broad_rescan = true;
                return true;
            }
            if (event.kind == EventKind::code_added &&
                std::find(event.addresses.begin(), event.addresses.end(), address) != event.addresses.end()) {
                return true;
            }
        }
        return false;
    };
    for (const auto& [address, record] : context.instructions()) {
        if (!is_in_event_scope(address)) {
            ++instructions_skipped_by_scope;
            continue;
        }
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++scoped_instructions;
        for (std::size_t operand_index = 0; operand_index < record.instruction.operands.size(); ++operand_index) {
            const auto& operand = record.instruction.operands[operand_index];
            if (is_memory_operand(operand)) {
                ++memory_operands_inspected;
                concrete_memory_operands += operand.value.has_value() ? 1U : 0U;
                printed_operand_fallbacks += operand.value.has_value() ? 0U : 1U;
                const auto target = operand.value ? operand_address(context, *operand.value)
                                                  : printed_operand_address(context, operand.text);
                if (target) {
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
                    Reference reference{address,
                                        *target,
                                        external && call_flow ? ReferenceKind::external : ReferenceKind::data,
                                        operand_index,
                                        fallthrough,
                                        FlowOverride::none,
                                        true};
                    reference.access = access_for_operand(record, operand_index, *target);
                    ++references_attempted;
                    references_added += context.add_reference(std::move(reference)) ? 1U : 0U;
                    external_call_references += external && call_flow ? 1U : 0U;
                } else {
                    ++operand_resolution_failures;
                }
            }
        }
        for (const auto& operation : record.instruction.pcode) {
            if (operation.opcode != sleigh_runtime::PcodeOpcode::load &&
                operation.opcode != sleigh_runtime::PcodeOpcode::store) {
                continue;
            }
            ++pcode_load_store_inspected;
            const auto target = memory_operand(context, address, operation, constant_fact_index);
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
    span.attribute("recode.analyzer.broad_rescan", broad_rescan);
    span.attribute("recode.analyzer.scoped_instructions", static_cast<std::int64_t>(scoped_instructions));
    span.attribute("recode.analyzer.instructions_skipped_by_scope",
                   static_cast<std::int64_t>(instructions_skipped_by_scope));
    span.attribute("recode.analyzer.memory_operands_inspected", static_cast<std::int64_t>(memory_operands_inspected));
    span.attribute("recode.analyzer.concrete_memory_operands", static_cast<std::int64_t>(concrete_memory_operands));
    span.attribute("recode.analyzer.printed_operand_fallbacks", static_cast<std::int64_t>(printed_operand_fallbacks));
    span.attribute("recode.analyzer.operand_resolution_failures", static_cast<std::int64_t>(operand_resolution_failures));
    span.attribute("recode.analyzer.pcode_load_store_inspected", static_cast<std::int64_t>(pcode_load_store_inspected));
    span.attribute("recode.analyzer.pcode_resolution_failures", static_cast<std::int64_t>(pcode_resolution_failures));
    span.attribute("recode.analyzer.external_call_references", static_cast<std::int64_t>(external_call_references));
    span.attribute("recode.analyzer.references_attempted", static_cast<std::int64_t>(references_attempted));
    span.attribute("recode.analyzer.references_added", static_cast<std::int64_t>(references_added));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled" : references_added != 0U ? "references_added" : "no_reference_changes";
    span.result(outcome);
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : references_added != 0U ? telemetry::Severity::info : telemetry::Severity::debug,
                   "analyzer", "Operand and p-code reference analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.references_attempted",
                                               static_cast<std::int64_t>(references_attempted)},
                              telemetry::Field{"recode.analyzer.references_added",
                                               static_cast<std::int64_t>(references_added)},
                              telemetry::Field{"recode.analyzer.pcode_resolution_failures",
                                               static_cast<std::int64_t>(pcode_resolution_failures)}});
}

} // namespace recode::analyzer
