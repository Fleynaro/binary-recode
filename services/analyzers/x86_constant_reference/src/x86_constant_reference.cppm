// Module purpose: This module materializes data references from x86 LEA instructions after constant propagation.
// It keeps legacy address-resolution rules while incrementally tracking stable register facts and LEA candidates.
// This preserves reverse-append fact precedence without rescanning every decoded instruction on each callback.
export module analyzer_x86_constant_reference;

import analyzer;
import recode.observability.telemetry;
import std;

// Original sources:
// Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
// Ghidra/Features/Base/ghidra_scripts/PropagateX86ConstantReferences.java

/// Creates x86 data references for LEA destinations recovered by constant propagation.
export namespace recode::analyzer {
struct X86ConstantReferenceFactCache;

/// Owns incremental LEA and stable-fact caches for one x86 constant-reference analysis context.
class X86ConstantReferenceAnalyzer final : public Analyzer {
public:
    /// Returns the x86 constant-reference name and REFERENCE_ANALYSIS.before() priority.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Applies the LEA address, minimum-address, mapped-memory, and duplicate-reference rules.
    /// @param context Listing, image mappings, stable facts, and reference insertion API.
    /// @param events New code, constant, or function events that can introduce candidate instructions or facts.
    /// @param cancellation Token checked while indexing facts and refreshing LEA candidates.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;

private:
    /// Reuses the append-only constant-fact index across callbacks for one analysis context.
    std::shared_ptr<X86ConstantReferenceFactCache> fact_cache_;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Parses an absolute hexadecimal address from a printed LEA operand.
/// @param text Decoder-rendered operand text that may contain an absolute `0x` value.
/// @return Parsed unsigned value, or no value when the text has no complete hexadecimal address.
[[nodiscard]] std::optional<std::uint64_t> printed_address(std::string_view text) {
    const auto marker = text.find("0x");
    if (marker == std::string_view::npos) {
        return std::nullopt;
    }
    std::uint64_t value = 0;
    const auto begin = text.data() + marker + 2;
    const auto end = begin + (text.size() - marker - 2);
    const auto parsed = std::from_chars(begin, end, value, 16);
    return parsed.ec == std::errc{} ? std::optional{value} : std::nullopt;
}

/// Recognizes an LEA operand whose printed effective address is an absolute literal, not a register-relative offset.
/// @param text Decoder-rendered memory operand associated with an LEA instruction.
/// @return True only when the whole bracketed operand is one hexadecimal address literal.
[[nodiscard]] bool is_absolute_lea_operand(std::string_view text) {
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())) != 0) {
        text.remove_prefix(1U);
    }
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back())) != 0) {
        text.remove_suffix(1U);
    }
    if (text.size() < 4U || text.front() != '[' || text.back() != ']') {
        return false;
    }
    text.remove_prefix(1U);
    text.remove_suffix(1U);
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())) != 0) {
        text.remove_prefix(1U);
    }
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back())) != 0) {
        text.remove_suffix(1U);
    }
    if (!text.starts_with("0x") && !text.starts_with("0X")) {
        return false;
    }
    std::uint64_t ignored{};
    const auto parsed = std::from_chars(text.data() + 2U, text.data() + text.size(), ignored, 16);
    return parsed.ec == std::errc{} && parsed.ptr == text.data() + text.size();
}

/// Orders storage locations by their full space, offset, and width identity.
struct StorageLocationOrder {
    /// Compares storage identity without allocating formatted keys in the lookup path.
    /// @param left First location in the ordering comparison.
    /// @param right Second location in the ordering comparison.
    /// @return True when `left` precedes `right` by address-space name, offset, then width.
    [[nodiscard]] bool operator()(const sleigh_runtime::Varnode& left,
                                  const sleigh_runtime::Varnode& right) const noexcept {
        if (left.space != right.space) {
            return left.space < right.space;
        }
        if (left.offset != right.offset) {
            return left.offset < right.offset;
        }
        return left.size < right.size;
    }
};

/// Maintains the reverse-append lookup as a step function for each register location.
class IncrementalStableConstantFactIndex final {
private:
    /// Newest stable value for each address breakpoint, grouped by complete register identity.
    std::map<sleigh_runtime::Varnode, std::map<Address, std::uint64_t>, StorageLocationOrder> values_by_location_;
    /// First append-only fact index not yet incorporated into the breakpoint maps.
    std::size_t indexed_fact_count_{};

public:
    /// Adds newly appended facts while preserving the prior reverse-vector lookup result.
    /// @param facts Current append-only fact history owned by the analysis context.
    /// @param context Analysis context receiving bounded progress snapshots during a large first update.
    /// @param cancellation Token checked between progress checkpoints while facts are incorporated.
    /// @param relevant_fact_added Output set when a new stable register fact can change an existing LEA result.
    /// @return True when all current facts are indexed; false when cancellation interrupted the update.
    bool update(std::span<const ConstantFact> facts, AnalysisContext& context, CancellationToken& cancellation,
                bool& relevant_fact_added) {
        relevant_fact_added = false;
        if (indexed_fact_count_ > facts.size()) {
            // A reset fact vector invalidates every stored append index, so discard the compact lookup state.
            values_by_location_.clear();
            indexed_fact_count_ = 0U;
        }
        for (std::size_t index = indexed_fact_count_; index < facts.size(); ++index) {
            if ((index % 262144U) == 0U) {
                context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                    .analyzer = "X86 Constant Reference Analyzer",
                    .phase = "indexing stable register constant facts",
                    .completed = index,
                    .total = facts.size(),
                    .functions_examined = context.functions().size(),
                });
                if (cancellation.is_cancelled()) {
                    return false;
                }
            }
            const auto& fact = facts[index];
            if (fact.path_stable && fact.location.space == "register") {
                relevant_fact_added = true;
                auto& breakpoints = values_by_location_[fact.location];
                // This newest observation overrides older values for every query at or above its address.
                breakpoints.erase(breakpoints.lower_bound(fact.instruction), breakpoints.end());
                breakpoints.emplace(fact.instruction, fact.value);
            }
            indexed_fact_count_ = index + 1U;
        }
        return true;
    }

    /// Finds the newest stable value eligible for one LEA instruction.
    /// @param instruction LEA address limiting the facts that may be observed.
    /// @param location Register storage whose full space, offset, and width identify its fact history.
    /// @return The newest stable fact at or before the instruction, or no value when none is eligible.
    [[nodiscard]] std::optional<std::uint64_t> find(Address instruction,
                                                    const sleigh_runtime::Varnode& location) const {
        const auto facts = values_by_location_.find(location);
        if (facts == values_by_location_.end()) {
            return std::nullopt;
        }
        const auto eligible = facts->second.upper_bound(instruction);
        return eligible == facts->second.begin() ? std::nullopt : std::optional{std::prev(eligible)->second};
    }

    /// Returns how many source facts have been consumed from the append-only history.
    /// @return Index of the next fact to process after a complete update.
    [[nodiscard]] std::size_t indexed_fact_count() const noexcept {
        return indexed_fact_count_;
    }
};

/// Returns whether the supplied instruction is an x86 LEA.
/// @param instruction Decoded instruction whose mnemonic is compared without allocating a normalized copy.
/// @return True when the three-letter mnemonic matches `lea` case-insensitively.
[[nodiscard]] bool is_lea(const sleigh_runtime::Instruction& instruction) {
    const std::string_view mnemonic = instruction.mnemonic;
    return mnemonic.size() == 3U && static_cast<char>(std::tolower(static_cast<unsigned char>(mnemonic[0]))) == 'l' &&
           static_cast<char>(std::tolower(static_cast<unsigned char>(mnemonic[1]))) == 'e' &&
           static_cast<char>(std::tolower(static_cast<unsigned char>(mnemonic[2]))) == 'a';
}

} // namespace

/// Owns append-only fact lookup state associated with the analyzer current context.
struct X86ConstantReferenceFactCache final {
    /// Context identity prevents facts from an earlier analysis run leaking into this cache.
    const AnalysisContext* context{};
    /// Incremental lookup reused while new stable facts arrive during event dispatch.
    IncrementalStableConstantFactIndex index;
    /// Sorted LEA locations already present in the context, avoiding repeated full instruction-map scans.
    std::set<Address> lea_addresses;
    /// Marks whether the initial instruction inventory has been incorporated.
    bool initialized{};
};

/// Returns the original x86 constant reference priority and event triggers.
AnalyzerDescriptor X86ConstantReferenceAnalyzer::descriptor() const {
    return {"x86 Constant Reference Analyzer",
            596,
            {EventKind::code_added, EventKind::constant_added, EventKind::function_added},
            {}};
}

/// Materializes DATA references from stable LEA constants without reimplementing the p-code propagator.
void X86ConstantReferenceAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                           CancellationToken& cancellation) {
    telemetry::Span span{"analyzer.x86_constant_reference", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    const auto machine = context.image().coff_header().machine;
    const bool supported_machine = machine == pe::Machine::i386 || machine == pe::Machine::amd64;
    span.attribute("recode.analyzer.enabled", context.options().x86_constant_reference);
    span.attribute("recode.analyzer.machine", pe::machine_name(machine));
    span.attribute("recode.analyzer.machine_supported", supported_machine);
    span.attribute("recode.analyzer.instruction_count", static_cast<std::int64_t>(context.instructions().size()));
    span.attribute("recode.analyzer.constant_fact_count", static_cast<std::int64_t>(context.constant_facts().size()));
    const auto fact_index_started = std::chrono::steady_clock::now();
    std::size_t instructions_scanned{};
    std::size_t lea_instructions{};
    std::size_t concrete_operands{};
    std::size_t printed_operand_fallbacks{};
    std::size_t absolute_lea_operands{};
    std::size_t propagated_register_facts{};
    std::size_t values_at_or_below_minimum{};
    std::size_t direct_va_targets{};
    std::size_t translated_rva_targets{};
    std::size_t unmapped_targets{};
    std::size_t references_attempted{};
    std::size_t references_added{};
    bool cancelled = false;
    if (!context.options().x86_constant_reference || !supported_machine) {
        span.result(!context.options().x86_constant_reference ? "disabled" : "unsupported_machine");
        return;
    }
    const bool reset_cache = events.empty() || !fact_cache_ || fact_cache_->context != &context ||
                             fact_cache_->index.indexed_fact_count() > context.constant_facts().size();
    if (reset_cache) {
        // Direct calls and context changes require an independent full inventory and fact lookup state.
        fact_cache_ = std::make_shared<X86ConstantReferenceFactCache>();
        fact_cache_->context = &context;
    }
    bool relevant_fact_added{};
    const bool fact_index_complete =
        fact_cache_->index.update(context.constant_facts(), context, cancellation, relevant_fact_added);
    const auto fact_index_duration = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - fact_index_started);
    span.attribute("recode.analyzer.stable_register_fact_index_size",
                   static_cast<std::int64_t>(fact_cache_->index.indexed_fact_count()));
    span.attribute("recode.analyzer.constant_fact_index_build_ms", fact_index_duration.count());
    if (!fact_index_complete || cancellation.is_cancelled()) {
        span.attribute("recode.analyzer.cancelled", true);
        span.result("cancelled");
        return;
    }

    // The first call inventories all LEAs. Later code additions extend this set, while relevant fact changes refresh
    // every known LEA to preserve the old global reverse-append lookup behavior.
    if (!fact_cache_->initialized) {
        for (const auto& [address, record] : context.instructions()) {
            if (is_lea(record.instruction)) {
                fact_cache_->lea_addresses.insert(address);
            }
        }
        fact_cache_->initialized = true;
    }
    std::vector<Address> changed_lea_addresses;
    for (const auto& event : events) {
        if (event.kind != EventKind::code_added) {
            continue;
        }
        for (const Address address : event.addresses) {
            const auto instruction = context.instructions().find(address);
            if (instruction != context.instructions().end() && is_lea(instruction->second.instruction) &&
                fact_cache_->lea_addresses.insert(address).second) {
                changed_lea_addresses.push_back(address);
            }
        }
    }
    const bool refresh_all_leas = reset_cache || relevant_fact_added;
    std::vector<Address> candidate_addresses;
    if (refresh_all_leas) {
        candidate_addresses.assign(fact_cache_->lea_addresses.begin(), fact_cache_->lea_addresses.end());
    } else {
        candidate_addresses = std::move(changed_lea_addresses);
    }
    // Coarse checkpoints report work over LEAs rather than repeatedly walking every decoded instruction.
    for (std::size_t candidate_index = 0U; candidate_index < candidate_addresses.size(); ++candidate_index) {
        const Address address = candidate_addresses[candidate_index];
        const auto instruction = context.instructions().find(address);
        if (instruction == context.instructions().end()) {
            continue;
        }
        const auto& record = instruction->second;
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++instructions_scanned;
        if ((candidate_index % 32768U) == 0U) {
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "X86 Constant Reference Analyzer",
                .phase = "scanning instructions for LEA references",
                .completed = candidate_index,
                .total = candidate_addresses.size(),
                .instructions_examined = instructions_scanned,
                .functions_examined = context.functions().size(),
            });
        }
        if (!is_lea(record.instruction) || record.instruction.operands.size() < 2U) {
            continue;
        }
        ++lea_instructions;
        const auto& target_operand = record.instruction.operands[1];
        std::optional<std::uint64_t> value = target_operand.value;
        const bool absolute_operand_target = target_operand.kind == sleigh_runtime::OperandKind::address ||
                                             is_absolute_lea_operand(target_operand.text);
        absolute_lea_operands += absolute_operand_target ? 1U : 0U;
        concrete_operands += value.has_value() ? 1U : 0U;
        if (!value) {
            value = printed_address(target_operand.text);
            printed_operand_fallbacks += value.has_value() ? 1U : 0U;
        }
        for (const auto& operation : record.instruction.pcode) {
            // A literal LEA destination is independent of older register facts. Reusing a stable fact from a
            // different incoming branch can redirect this reference even though the instruction encodes its target.
            if (!absolute_operand_target && operation.output && operation.output->space == "register") {
                if (const auto propagated = fact_cache_->index.find(address, *operation.output)) {
                    value = propagated;
                    ++propagated_register_facts;
                }
            }
        }
        if (!value) {
            continue;
        }
        if (*value <= 0x1000U) {
            ++values_at_or_below_minimum;
            continue;
        }
        std::optional<Address> target;
        if (context.image().find_memory_region(*value)) {
            target = *value;
            ++direct_va_targets;
        } else if (const auto translated = context.image().rva_to_va(static_cast<pe::Rva>(*value)); translated &&
                   context.image().find_memory_region(*translated)) {
            target = *translated;
            ++translated_rva_targets;
        }
        if (!target) {
            ++unmapped_targets;
            continue;
        }
        ++references_attempted;
        references_added += context.add_reference(
                                Reference{address, *target, ReferenceKind::data, 1U, std::nullopt,
                                          FlowOverride::none, true})
                                ? 1U
                                : 0U;
    }
    span.attribute("recode.analyzer.instructions_scanned", static_cast<std::int64_t>(instructions_scanned));
    span.attribute("recode.analyzer.instruction_scan_total",
                   static_cast<std::int64_t>(candidate_addresses.size()));
    span.attribute("recode.analyzer.known_lea_count",
                   static_cast<std::int64_t>(fact_cache_->lea_addresses.size()));
    span.attribute("recode.analyzer.lea_instructions", static_cast<std::int64_t>(lea_instructions));
    span.attribute("recode.analyzer.concrete_operands", static_cast<std::int64_t>(concrete_operands));
    span.attribute("recode.analyzer.printed_operand_fallbacks", static_cast<std::int64_t>(printed_operand_fallbacks));
    span.attribute("recode.analyzer.absolute_lea_operands", static_cast<std::int64_t>(absolute_lea_operands));
    span.attribute("recode.analyzer.propagated_register_facts", static_cast<std::int64_t>(propagated_register_facts));
    span.attribute("recode.analyzer.values_at_or_below_minimum",
                   static_cast<std::int64_t>(values_at_or_below_minimum));
    span.attribute("recode.analyzer.direct_va_targets", static_cast<std::int64_t>(direct_va_targets));
    span.attribute("recode.analyzer.translated_rva_targets", static_cast<std::int64_t>(translated_rva_targets));
    span.attribute("recode.analyzer.unmapped_targets", static_cast<std::int64_t>(unmapped_targets));
    span.attribute("recode.analyzer.references_attempted", static_cast<std::int64_t>(references_attempted));
    span.attribute("recode.analyzer.references_added", static_cast<std::int64_t>(references_added));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled" : references_added != 0U ? "references_added" : "no_match";
    span.result(outcome);
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : references_added != 0U ? telemetry::Severity::info : telemetry::Severity::debug,
                   "analyzer", "x86 constant reference analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.lea_instructions",
                                               static_cast<std::int64_t>(lea_instructions)},
                              telemetry::Field{"recode.analyzer.references_added",
                                               static_cast<std::int64_t>(references_added)},
                              telemetry::Field{"recode.analyzer.unmapped_targets",
                                               static_cast<std::int64_t>(unmapped_targets)}});
}

} // namespace recode::analyzer
