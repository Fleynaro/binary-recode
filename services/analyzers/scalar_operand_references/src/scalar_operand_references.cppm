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
    /// @param context Listing, PE mappings, relocations, and reference insertion API.
    /// @param events Code-added addresses bounding scalar checks; an empty span requests the direct full-scan fallback.
    /// @param cancellation Token checked between candidate instructions.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;

private:
    /// Context associated with the cached maximum instruction width used for exact offcut queries.
    const AnalysisContext* indexed_context_{};
    /// Maximum byte length among current instructions; new code-added events can only increase this bound.
    std::size_t maximum_instruction_length_{};
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;

/// Returns the Scalar Operand analyzer priority and code-event contract.
AnalyzerDescriptor ScalarOperandReferencesAnalyzer::descriptor() const {
    return {"Scalar Operand References", 598, {EventKind::code_added}, {"Constant Propagation"}};
}

/// Applies the scalar address-reference acceptance and rejection rules.
void ScalarOperandReferencesAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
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
    std::size_t duplicate_reference_probes{};
    std::size_t references_attempted{};
    std::size_t references_added{};
    bool cancelled = false;
    if (!context.options().scalar_operand_references) {
        span.result("disabled");
        return;
    }
    const bool reset_instruction_index = events.empty() || indexed_context_ != &context;
    if (reset_instruction_index) {
        // The first call or a direct full-scan call rebuilds the maximum width from the complete current listing.
        maximum_instruction_length_ = 0U;
        for (const auto& [address, record] : context.instructions()) {
            static_cast<void>(address);
            maximum_instruction_length_ = std::max(maximum_instruction_length_,
                                                   record.instruction.length);
        }
        indexed_context_ = &context;
    } else {
        // Listing growth is append-only, so code-added events can safely raise but never lower the cached bound.
        for (const auto& event : events) {
            if (event.kind != EventKind::code_added) {
                continue;
            }
            for (const Address address : event.addresses) {
                const auto instruction = context.instructions().find(address);
                if (instruction != context.instructions().end()) {
                    maximum_instruction_length_ =
                        std::max(maximum_instruction_length_, instruction->second.instruction.length);
                }
            }
        }
    }
    std::set<Address> candidate_address_set;
    if (events.empty()) {
        for (const auto& [address, record] : context.instructions()) {
            static_cast<void>(record);
            candidate_address_set.insert(address);
        }
    } else {
        for (const auto& event : events) {
            if (event.kind == EventKind::code_added) {
                candidate_address_set.insert(event.addresses.begin(), event.addresses.end());
            }
        }
    }
    const std::vector<Address> candidate_addresses(candidate_address_set.begin(), candidate_address_set.end());
    // Relocation queries cover only a few bytes of one operand, so sort targets once and probe that narrow range
    // instead of rescanning every PE relocation entry for each scalar operand.
    std::size_t relocation_target_count{};
    for (const auto& block : context.image().relocations()) {
        relocation_target_count += block.entries.size();
    }
    std::vector<std::pair<Address, std::uint32_t>> relocation_targets;
    relocation_targets.reserve(relocation_target_count);
    for (const auto& block : context.image().relocations()) {
        for (const auto& relocation : block.entries) {
            relocation_targets.emplace_back(relocation.target_va, relocation.type);
        }
    }
    std::ranges::sort(relocation_targets, [](const auto& left, const auto& right) {
        return left.first < right.first;
    });
    const auto relocation_matches_scalar = [&](Address address, std::size_t length, std::uint64_t scalar) {
        ++relocation_checks;
        const auto first = std::lower_bound(
            relocation_targets.begin(), relocation_targets.end(), address,
            [](const auto& relocation, Address query) { return relocation.first < query; });
        for (auto relocation = first;
             relocation != relocation_targets.end() && relocation->first - address < length; ++relocation) {
            std::size_t width = context.image().optional_header().pe32_plus ? 8U : 4U;
            switch (relocation->second) {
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
            const auto bytes = context.image().read_memory(relocation->first, width);
            if (!bytes || bytes->size() != width) {
                continue;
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
            if (matches) {
                return true;
            }
        }
        return false;
    };
    /// Checks prior instructions within the cached maximum-width window, preserving overlapping synthetic records.
    /// @param target Mapped operand value being considered as a scalar reference destination.
    /// @return True when an earlier code unit contains the target, including when direct synthetic records overlap.
    const auto offcut_instruction = [&](Address target) {
        auto instruction = context.instructions().lower_bound(target);
        while (instruction != context.instructions().begin()) {
            --instruction;
            if (maximum_instruction_length_ == 0U || target - instruction->first >= maximum_instruction_length_) {
                break;
            }
            const auto length = instruction->second.instruction.length;
            if (length != 0U && length - 1U <= std::numeric_limits<Address>::max() - instruction->first &&
                instruction->first + static_cast<Address>(length - 1U) >= target) {
                return true;
            }
        }
        return false;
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
    for (std::size_t instruction_progress_index = 0U; instruction_progress_index < candidate_addresses.size();
         ++instruction_progress_index) {
        if ((instruction_progress_index % 4096U) == 0U) {
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Scalar Operand References",
                .phase = "checking changed scalar operands",
                .completed = instruction_progress_index,
                .total = candidate_addresses.size(),
                .instructions_examined = instruction_progress_index,
                .references_examined = duplicate_reference_probes,
                .functions_examined = context.functions().size(),
            });
        }
        const Address address = candidate_addresses[instruction_progress_index];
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
            const auto duplicate = std::find_if(
                record.reference_indices.begin(), record.reference_indices.end(),
                [&](std::size_t reference_index) {
                    ++duplicate_reference_probes;
                    if (reference_index >= context.references().size()) {
                        return false;
                    }
                    const auto& reference = context.references()[reference_index];
                    const bool flow_reference = reference.kind == ReferenceKind::conditional_jump ||
                                                reference.kind == ReferenceKind::unconditional_jump ||
                                                reference.kind == ReferenceKind::computed_jump ||
                                                reference.kind == ReferenceKind::conditional_call ||
                                                reference.kind == ReferenceKind::unconditional_call ||
                                                reference.kind == ReferenceKind::computed_call;
                    return reference.source == address &&
                           (reference.operand_index == operand_index ||
                            (flow_reference && reference.target == *target));
                });
            if (duplicate == record.reference_indices.end()) {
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
    span.attribute("recode.analyzer.duplicate_reference_probes",
                   static_cast<std::int64_t>(duplicate_reference_probes));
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
