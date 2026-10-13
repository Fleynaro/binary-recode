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

/// Returns the latest stable propagated value for a register output at an instruction.
[[nodiscard]] std::optional<std::uint64_t> propagated_value(const AnalysisContext& context, Address instruction,
                                                            const sleigh_runtime::Varnode& output) {
    for (auto iterator = context.constant_facts().rbegin(); iterator != context.constant_facts().rend(); ++iterator) {
        if (iterator->instruction <= instruction && iterator->location == output && iterator->path_stable) {
            return iterator->value;
        }
    }
    return std::nullopt;
}

/// Returns whether the supplied instruction is an x86 LEA.
[[nodiscard]] bool is_lea(const sleigh_runtime::Instruction& instruction) {
    std::string mnemonic = instruction.mnemonic;
    std::transform(mnemonic.begin(), mnemonic.end(), mnemonic.begin(),
                   [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
    return mnemonic == "lea";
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
    for (const auto& [address, record] : context.instructions()) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++instructions_scanned;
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
                if (const auto propagated = propagated_value(context, address, *operation.output)) {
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
