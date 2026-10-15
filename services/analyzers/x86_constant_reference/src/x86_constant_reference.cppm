// Module purpose: This module materializes data references from x86 LEA instructions after constant propagation.
// It keeps the legacy operand and address-resolution rules while indexing stable register facts so each LEA lookup
// does not rescan the complete binary-wide fact history; analyzer work checkpoints make long instruction scans visible.
export module analyzer_x86_constant_reference;

import analyzer;
import recode.observability.telemetry;
import std;

// Original sources:
// Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java
// Ghidra/Features/Base/ghidra_scripts/PropagateX86ConstantReferences.java

/// Creates x86 data references for LEA destinations recovered by constant propagation.
export namespace recode::analyzer {
class X86ConstantReferenceAnalyzer final : public Analyzer {
public:
    /// Returns the x86 constant-reference name and REFERENCE_ANALYSIS.before() priority.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Applies the LEA address, minimum-address, mapped-memory, and duplicate-reference rules.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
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

/// Stores one stable fact observation for binary search by register and instruction address.
struct ConstantFactLookupEntry {
    /// Fact identifying this location and address boundary; its pointer remains valid for the immutable analysis vector.
    const ConstantFact* fact{};
    /// Latest append-order value among stable facts at this location and at or before `fact->instruction`.
    std::uint64_t latest_eligible_value{};
};

/// Resolves the latest appended eligible register fact without rescanning the complete fact vector per LEA.
class StableConstantFactIndex final {
private:
    /// One temporary fact reference retaining its original vector position for exact reverse-scan semantics.
    struct SortEntry {
        /// Stable fact referenced by the temporary ordering record.
        const ConstantFact* fact{};
        /// Original vector position, where larger values mean a later append.
        std::size_t insertion_order{};
    };

    /// Sorted, compact address boundaries with a prefix-selected fact value for each register location.
    std::vector<ConstantFactLookupEntry> entries_;

    /// Compares a location with an index entry using the same complete storage identity as the sorted index.
    /// @param location Query or indexed register location.
    /// @param entry Indexed observation whose location is compared with the query.
    /// @return True when `location` sorts before the entry's location.
    [[nodiscard]] static bool location_precedes(const sleigh_runtime::Varnode& location,
                                                const ConstantFactLookupEntry& entry) noexcept {
        return StorageLocationOrder{}(location, entry.fact->location);
    }

public:
    /// Builds address-prefix values from the append-only fact snapshot before the instruction scan begins.
    /// @param facts Constant fact history retained by the current analysis context.
    /// @param context Context receiving bounded construction progress while the large fact history is indexed.
    /// @post Every indexed register/address pair returns the same value as the old reverse history scan.
    explicit StableConstantFactIndex(std::span<const ConstantFact> facts, AnalysisContext& context) {
        std::vector<SortEntry> ordered;
        ordered.reserve(facts.size());
        for (std::size_t index = 0U; index < facts.size(); ++index) {
            if ((index % 262144U) == 0U) {
                context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                    .analyzer = "X86 Constant Reference Analyzer",
                    .phase = "indexing stable register constant facts",
                    .completed = index,
                    .total = facts.size(),
                    .functions_examined = context.functions().size(),
                });
            }
            const ConstantFact& fact = facts[index];
            if (fact.path_stable && fact.location.space == "register") {
                ordered.push_back(SortEntry{&fact, index});
            }
        }

        const StorageLocationOrder location_order;
        std::sort(ordered.begin(), ordered.end(), [&](const SortEntry& left, const SortEntry& right) {
            if (location_order(left.fact->location, right.fact->location)) {
                return true;
            }
            if (location_order(right.fact->location, left.fact->location)) {
                return false;
            }
            if (left.fact->instruction != right.fact->instruction) {
                return left.fact->instruction < right.fact->instruction;
            }
            return left.insertion_order < right.insertion_order;
        });

        entries_.reserve(ordered.size());
        for (std::size_t group_begin = 0U; group_begin < ordered.size();) {
            std::size_t group_end = group_begin + 1U;
            while (group_end < ordered.size() &&
                   ordered[group_end].fact->location == ordered[group_begin].fact->location) {
                ++group_end;
            }

            // Address order controls eligibility; retaining the greatest original position at each prefix reproduces
            // the previous reverse vector scan even when facts were appended out of instruction-address order.
            std::optional<std::size_t> latest_insertion;
            std::uint64_t latest_value{};
            for (std::size_t address_begin = group_begin; address_begin < group_end;) {
                std::size_t address_end = address_begin + 1U;
                while (address_end < group_end && ordered[address_end].fact->instruction ==
                                                      ordered[address_begin].fact->instruction) {
                    ++address_end;
                }
                for (std::size_t index = address_begin; index < address_end; ++index) {
                    if (!latest_insertion || ordered[index].insertion_order > *latest_insertion) {
                        latest_insertion = ordered[index].insertion_order;
                        latest_value = ordered[index].fact->value;
                    }
                }
                entries_.push_back(ConstantFactLookupEntry{ordered[address_begin].fact, latest_value});
                address_begin = address_end;
            }
            group_begin = group_end;
        }
    }

    /// Finds the latest stable register value whose instruction is no later than the LEA being analyzed.
    /// @param instruction LEA instruction address that bounds eligible fact observations.
    /// @param location Register output whose full storage identity must match the fact.
    /// @return The newest appended eligible stable value, or no value when none exists.
    [[nodiscard]] std::optional<std::uint64_t> find(Address instruction,
                                                    const sleigh_runtime::Varnode& location) const {
        const auto first = std::lower_bound(entries_.begin(), entries_.end(), location,
                                            [](const ConstantFactLookupEntry& entry,
                                               const sleigh_runtime::Varnode& query) {
                                                return StorageLocationOrder{}(entry.fact->location, query);
                                            });
        if (first == entries_.end() || StorageLocationOrder{}(location, first->fact->location)) {
            return std::nullopt;
        }
        const auto location_end = std::upper_bound(first, entries_.end(), location,
                                                   [](const sleigh_runtime::Varnode& query,
                                                      const ConstantFactLookupEntry& entry) {
                                                       return location_precedes(query, entry);
                                                   });
        const auto eligible_end = std::upper_bound(first, location_end, instruction,
                                                   [](Address query, const ConstantFactLookupEntry& entry) {
                                                       return query < entry.fact->instruction;
                                                   });
        if (eligible_end == first) {
            return std::nullopt;
        }
        return std::prev(eligible_end)->latest_eligible_value;
    }

    /// Returns the number of distinct stable register/address boundaries retained by the compact index.
    /// @return Count of address-prefix lookup entries, which may be lower than the raw stable fact count.
    [[nodiscard]] std::size_t size() const noexcept {
        return entries_.size();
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

/// Returns the original x86 constant reference priority and event triggers.
AnalyzerDescriptor X86ConstantReferenceAnalyzer::descriptor() const {
    return {"x86 Constant Reference Analyzer",
            596,
            {EventKind::code_added, EventKind::constant_added, EventKind::function_added},
            {}};
}

/// Materializes DATA references from stable LEA constants without reimplementing the p-code propagator.
void X86ConstantReferenceAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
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
    const StableConstantFactIndex constant_fact_index{context.constant_facts(), context};
    const auto fact_index_duration = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - fact_index_started);
    span.attribute("recode.analyzer.stable_register_fact_index_size",
                   static_cast<std::int64_t>(constant_fact_index.size()));
    span.attribute("recode.analyzer.constant_fact_index_build_ms", fact_index_duration.count());

    // Progress checkpoints are coarse enough to avoid hot-loop callback overhead while making a multi-million
    // instruction pass visibly advance even when no LEA produces an output reference.
    for (const auto& [address, record] : context.instructions()) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++instructions_scanned;
        if ((instructions_scanned % 32768U) == 0U) {
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "X86 Constant Reference Analyzer",
                .phase = "scanning instructions for LEA references",
                .completed = instructions_scanned,
                .total = context.instructions().size(),
                .instructions_examined = instructions_scanned,
                .functions_examined = context.functions().size(),
            });
        }
        if (!is_lea(record.instruction) || record.instruction.operands.size() < 2U) {
            continue;
        }
        ++lea_instructions;
        std::optional<std::uint64_t> value = record.instruction.operands[1].value;
        concrete_operands += value.has_value() ? 1U : 0U;
        if (!value) {
            value = printed_address(record.instruction.operands[1].text);
            printed_operand_fallbacks += value.has_value() ? 1U : 0U;
        }
        for (const auto& operation : record.instruction.pcode) {
            if (operation.output && operation.output->space == "register") {
                if (const auto propagated = constant_fact_index.find(address, *operation.output)) {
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
                   static_cast<std::int64_t>(context.instructions().size()));
    span.attribute("recode.analyzer.lea_instructions", static_cast<std::int64_t>(lea_instructions));
    span.attribute("recode.analyzer.concrete_operands", static_cast<std::int64_t>(concrete_operands));
    span.attribute("recode.analyzer.printed_operand_fallbacks", static_cast<std::int64_t>(printed_operand_fallbacks));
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
