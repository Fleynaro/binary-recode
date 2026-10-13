// Module purpose: Finds large scalar operands that resolve to mapped addresses and records conservative data references.
// The analyzer owns scalar-specific mapping, relocation, offcut, and duplicate rules while preserving stronger
// instruction-flow and existing reference evidence in the shared AnalysisContext.
export module analyzer_scalar_operand_references;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns the scalar operand reference analyzer declaration and implementation.
export namespace recode::analyzer {
class ScalarOperandReferencesAnalyzer final : public Analyzer {
public:
    /// Returns the ScalarOperandAnalyzer-compatible contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Applies Ghidra's size, mapping, and offcut rejection rules.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;

/// Returns the Scalar Operand analyzer priority and code-event contract.
AnalyzerDescriptor ScalarOperandReferencesAnalyzer::descriptor() const {
    return {"Scalar Operand References", 598, {EventKind::code_added}, {"Constant Propagation"}};
}

/// Applies the scalar address-reference acceptance and rejection rules.
void ScalarOperandReferencesAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
                                              CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ScalarOperandAnalyzer.java
    // Relevant methods: checkOperands(), addReference(), checkOffcutFuncRef(), and checkForJumpTable().
    telemetry::Span span{"analyzer.scalar_operand_references", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().scalar_operand_references);
    span.attribute("recode.analyzer.machine", pe::machine_name(context.image().coff_header().machine));
    span.attribute("recode.analyzer.pointer_width_bytes",
                   static_cast<std::int64_t>(context.image().optional_header().pe32_plus ? 8U : 4U));
    span.attribute("recode.analyzer.relocation_entry_count",
                   static_cast<std::int64_t>(context.image().relocations().size()));
    std::size_t instructions_scanned{};
    std::size_t operands_inspected{};
    std::size_t non_scalar_operands{};
    std::size_t sentinels_rejected{};
    std::size_t small_values_without_relocation{};
    std::size_t relocation_checks{};
    std::size_t relocation_matches{};
    std::size_t direct_va_targets{};
    std::size_t translated_rva_targets{};
    std::size_t unmapped_targets{};
    std::size_t instruction_offcuts{};
    std::size_t function_offcuts{};
    std::size_t duplicate_references{};
    std::size_t references_attempted{};
    std::size_t references_added{};
    bool cancelled = false;
    if (!context.options().scalar_operand_references) {
        span.result("disabled");
        return;
    }
    // Direct synthetic instruction records can overlap, so retain the old any-containing-instruction rule with a
    // prefix maximum instead of assuming one predecessor always owns the target. This turns each target check into a
    // binary search while building the compact index only once for this analyzer invocation.
    std::vector<std::pair<Address, Address>> instruction_offcut_index;
    instruction_offcut_index.reserve(context.instructions().size());
    std::optional<Address> maximum_instruction_end;
    for (const auto& [start, record] : context.instructions()) {
        const std::size_t length = record.instruction.length;
        if (length == 0U || length - 1U > std::numeric_limits<Address>::max() - start) {
            continue;
        }
        const Address end = start + static_cast<Address>(length - 1U);
        maximum_instruction_end = maximum_instruction_end ? std::max(*maximum_instruction_end, end) : end;
        instruction_offcut_index.emplace_back(start, *maximum_instruction_end);
    }
    const auto relocation_matches_scalar = [&](Address address, std::size_t length, std::uint64_t scalar) {
        ++relocation_checks;
        return std::any_of(context.image().relocations().begin(), context.image().relocations().end(),
                           [&](const pe::RelocationBlock& block) {
                               return std::any_of(
                                   block.entries.begin(), block.entries.end(),
                                   [&](const pe::RelocationEntry& relocation) {
                                       if (relocation.target_va < address || relocation.target_va - address >= length) {
                                           return false;
                                       }
                                       std::size_t width = context.image().optional_header().pe32_plus ? 8U : 4U;
                                       switch (relocation.type) {
                                           case 1: // IMAGE_REL_BASED_HIGH
                                           case 2: // IMAGE_REL_BASED_LOW
                                               width = 2U;
                                               break;
                                           case 3: // IMAGE_REL_BASED_HIGHLOW
                                               width = 4U;
                                               break;
                                           case 10: // IMAGE_REL_BASED_DIR64
                                               width = 8U;
                                               break;
                                           default:
                                               break;
                                       }
                                       const auto bytes = context.image().read_memory(relocation.target_va, width);
                                       if (!bytes || bytes->size() != width) {
                                           return false;
                                       }
                                       std::uint64_t encoded = 0;
                                       for (std::size_t index = 0; index < width; ++index) {
                                           encoded |= static_cast<std::uint64_t>((*bytes)[index]) << (index * 8U);
                                       }
                                       auto expected = scalar;
                                       if (width < sizeof(std::uint64_t)) {
                                           encoded &= (std::uint64_t{1} << (width * 8U)) - 1U;
                                           expected &= (std::uint64_t{1} << (width * 8U)) - 1U;
                                       }
                                       const bool matches = encoded == expected;
                                       relocation_matches += matches ? 1U : 0U;
                                       return matches;
                                   });
                           });
    };
    /// Checks whether an address lies strictly inside any instruction that starts before it.
    /// @param target Mapped operand value being considered as a scalar reference destination.
    /// @return True when an earlier code unit contains the target, including when direct synthetic records overlap.
    const auto offcut_instruction = [&](Address target) {
        const auto after_prior_instructions =
            std::lower_bound(instruction_offcut_index.begin(), instruction_offcut_index.end(), target,
                             [](const auto& interval, Address address) { return interval.first < address; });
        return after_prior_instructions != instruction_offcut_index.begin() &&
               std::prev(after_prior_instructions)->second >= target;
    };
    const auto offcut_function = [&](Address target) {
        if (const auto* function = context.function_containing(target)) {
            return function->entry != target;
        }
        return false;
    };
    const auto rejected_sentinel = [](std::uint64_t value) {
        static constexpr std::array<std::uint64_t, 9> sentinels{
            0xffffU, 0xff00U, 0xffffffU, 0xff0000U, 0xff00ffU, 0xffffffffU, 0xffffff00U, 0xffff0000U, 0xff000000U};
        return std::ranges::find(sentinels, value) != sentinels.end();
    };
    for (const auto& [address, record] : context.instructions()) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++instructions_scanned;
        for (std::size_t operand_index = 0; operand_index < record.instruction.operands.size(); ++operand_index) {
            const auto& operand = record.instruction.operands[operand_index];
            ++operands_inspected;
            if (!operand.value || (operand.kind != sleigh_runtime::OperandKind::immediate &&
                                   operand.kind != sleigh_runtime::OperandKind::address)) {
                ++non_scalar_operands;
                continue;
            }
            if (rejected_sentinel(*operand.value)) {
                ++sentinels_rejected;
                continue;
            }
            const bool relocation_backed =
                relocation_matches_scalar(address, record.instruction.length, *operand.value);
            if (!relocation_backed && *operand.value < 0x1000) {
                ++small_values_without_relocation;
                continue;
            }
            std::optional<Address> target;
            if (context.image().find_memory_region(*operand.value)) {
                target = *operand.value;
                ++direct_va_targets;
            } else if (const auto translated = context.image().rva_to_va(static_cast<pe::Rva>(*operand.value));
                       translated) {
                target = *translated;
                ++translated_rva_targets;
            }
            if (!target || !context.image().find_memory_region(*target)) {
                ++unmapped_targets;
                continue;
            }
            if (offcut_instruction(*target)) {
                ++instruction_offcuts;
                continue;
            }
            if (offcut_function(*target)) {
                ++function_offcuts;
                continue;
            }
            const auto duplicate =
                std::find_if(context.references().begin(), context.references().end(), [&](const Reference& reference) {
                    const bool flow_reference = reference.kind == ReferenceKind::conditional_jump ||
                                                reference.kind == ReferenceKind::unconditional_jump ||
                                                reference.kind == ReferenceKind::computed_jump ||
                                                reference.kind == ReferenceKind::conditional_call ||
                                                reference.kind == ReferenceKind::unconditional_call ||
                                                reference.kind == ReferenceKind::computed_call;
                    return reference.source == address && (reference.operand_index == operand_index ||
                                                           (flow_reference && reference.target == *target));
                });
            if (duplicate == context.references().end()) {
                ++references_attempted;
                references_added += context.add_reference(Reference{
                                        address, *target, ReferenceKind::scalar, operand_index, std::nullopt,
                                        FlowOverride::none, true})
                                        ? 1U
                                        : 0U;
            } else {
                ++duplicate_references;
            }
        }
    }
    span.attribute("recode.analyzer.instructions_scanned", static_cast<std::int64_t>(instructions_scanned));
    span.attribute("recode.analyzer.operands_inspected", static_cast<std::int64_t>(operands_inspected));
    span.attribute("recode.analyzer.non_scalar_operands", static_cast<std::int64_t>(non_scalar_operands));
    span.attribute("recode.analyzer.sentinels_rejected", static_cast<std::int64_t>(sentinels_rejected));
    span.attribute("recode.analyzer.small_values_without_relocation",
                   static_cast<std::int64_t>(small_values_without_relocation));
    span.attribute("recode.analyzer.relocation_checks", static_cast<std::int64_t>(relocation_checks));
    span.attribute("recode.analyzer.relocation_matches", static_cast<std::int64_t>(relocation_matches));
    span.attribute("recode.analyzer.direct_va_targets", static_cast<std::int64_t>(direct_va_targets));
    span.attribute("recode.analyzer.translated_rva_targets", static_cast<std::int64_t>(translated_rva_targets));
    span.attribute("recode.analyzer.unmapped_targets", static_cast<std::int64_t>(unmapped_targets));
    span.attribute("recode.analyzer.instruction_offcuts", static_cast<std::int64_t>(instruction_offcuts));
    span.attribute("recode.analyzer.function_offcuts", static_cast<std::int64_t>(function_offcuts));
    span.attribute("recode.analyzer.duplicate_references", static_cast<std::int64_t>(duplicate_references));
    span.attribute("recode.analyzer.references_attempted", static_cast<std::int64_t>(references_attempted));
    span.attribute("recode.analyzer.references_added", static_cast<std::int64_t>(references_added));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled" : references_added != 0U ? "references_added" : "no_match";
    span.result(outcome);
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : references_added != 0U ? telemetry::Severity::info : telemetry::Severity::debug,
                   "analyzer", "Scalar operand reference analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.operands_inspected",
                                               static_cast<std::int64_t>(operands_inspected)},
                              telemetry::Field{"recode.analyzer.references_added",
                                               static_cast<std::int64_t>(references_added)},
                              telemetry::Field{"recode.analyzer.unmapped_targets",
                                               static_cast<std::int64_t>(unmapped_targets)}});
}

} // namespace recode::analyzer
