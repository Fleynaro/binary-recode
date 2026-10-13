export module analyzer_windows_pe_x86_propagate_external_parameters;

import analyzer;
import recode.observability.telemetry;
import std;

// Original source:
// Ghidra/Features/MicrosoftCodeAnalyzer/src/main/java/ghidra/app/plugin/prototype/MicrosoftCodeAnalyzerPlugin/PropagateExternalParametersAnalyzer.java

/// Propagates already-known external x86 parameter metadata to pushed call arguments.
export namespace recode::analyzer {
class WindowsPeX86PropagateExternalParametersAnalyzer final : public Analyzer {
public:
    /// Returns the exact Java analyzer name and DATA_TYPE_PROPOGATION.after()^5 priority.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Creates parameter evidence for calls whose external function signature is public native state.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Returns whether an instruction is the x86 stack-argument PUSH operation.
[[nodiscard]] bool is_push(const sleigh_runtime::Instruction& instruction) {
    std::string mnemonic = instruction.mnemonic;
    std::transform(mnemonic.begin(), mnemonic.end(), mnemonic.begin(),
                   [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
    return mnemonic == "push";
}

/// Accepts direct and computed call references that can target an imported function.
[[nodiscard]] bool is_call_reference_kind(ReferenceKind kind) noexcept {
    return kind == ReferenceKind::unconditional_call || kind == ReferenceKind::conditional_call ||
           kind == ReferenceKind::computed_call;
}

/// Adds native evidence for one parameter because the public context lacks EOL comments.
void record_parameter_evidence(AnalysisContext& context, Address address, const ExternalSymbol& external,
                               const FunctionParameter& parameter, std::size_t index) {
    const std::string comment = parameter.type + " " + parameter.name + " for " + external.name;
    static_cast<void>(
        context.add_symbol(SymbolRecord{address, {}, parameter.name, comment, "external_parameter", false, false}));
    if (context.options().create_analysis_bookmarks) {
        static_cast<void>(context.add_bookmark(Bookmark{address, "External Parameter", comment}));
    }
    (void)index;
}

/// Processes one call reference using the formal parameters already attached to its external function.
void process_reference(AnalysisContext& context, const Reference& reference, const ExternalSymbol& external,
                       const Function& external_function) {
    if (!is_call_reference_kind(reference.kind) && reference.kind != ReferenceKind::external) {
        return;
    }
    if (external_function.parameters.empty()) {
        return;
    }
    std::vector<Address> pushes;
    if (const auto caller = context.function_containing(reference.source)) {
        for (const auto address : caller->instruction_starts) {
            if (address >= reference.source) {
                break;
            }
            const auto instruction = context.instructions().find(address);
            if (instruction != context.instructions().end() && is_push(instruction->second.instruction)) {
                pushes.push_back(address);
            }
        }
    } else {
        // A native caller body may not have been materialized yet. Use the closest decoded PUSH
        // instructions as the same bounded fallback used by the resource-reference port.
        for (const auto& [address, instruction] : context.instructions()) {
            if (address < reference.source && is_push(instruction.instruction)) {
                pushes.push_back(address);
            }
        }
        if (pushes.size() > 64U) {
            pushes.erase(pushes.begin(), pushes.end() - 64);
        }
    }
    if (pushes.size() < external_function.parameters.size()) {
        return;
    }
    const auto start = pushes.size() - external_function.parameters.size();
    for (std::size_t index = 0; index < external_function.parameters.size(); ++index) {
        record_parameter_evidence(context, pushes[start + index], external, external_function.parameters[index], index);
    }
}

} // namespace

/// Returns the exact Java name, priority, and BYTE_ANALYZER event contract.
AnalyzerDescriptor WindowsPeX86PropagateExternalParametersAnalyzer::descriptor() const {
    return {"WindowsPE x86 Propagate External Parameters",
            905,
            {EventKind::code_added, EventKind::external_added, EventKind::function_changed},
            {}};
}

/// Applies only signatures already represented in the public native function model.
void WindowsPeX86PropagateExternalParametersAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
                                                              CancellationToken& cancellation) {
    telemetry::Span span{"analyzer.windows_pe_x86_external_parameters", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    const auto machine = context.image().coff_header().machine;
    const bool supported_machine = machine == pe::Machine::i386 || machine == pe::Machine::amd64;
    span.attribute("recode.analyzer.enabled", context.options().windows_pe_x86_propagate_external_parameters);
    span.attribute("recode.analyzer.machine", pe::machine_name(machine));
    span.attribute("recode.analyzer.machine_supported", supported_machine);
    span.attribute("recode.analyzer.instruction_count", static_cast<std::int64_t>(context.instructions().size()));
    std::size_t external_symbols_inspected{};
    std::size_t external_functions_with_signatures{};
    std::size_t matching_call_references{};
    std::size_t calls_without_signature{};
    std::size_t references_scanned{};
    std::size_t evidence_symbols_added{};
    std::size_t evidence_bookmarks_added{};
    const auto symbols_before = static_cast<std::size_t>(std::count_if(
        context.symbols().begin(), context.symbols().end(), [](const auto& symbol) {
            return symbol.kind == "external_parameter";
        }));
    const auto bookmarks_before = static_cast<std::size_t>(std::count_if(
        context.bookmarks().begin(), context.bookmarks().end(), [](const auto& bookmark) {
            return bookmark.category == "External Parameter";
        }));
    bool cancelled = false;
    if (!context.options().windows_pe_x86_propagate_external_parameters || !supported_machine) {
        span.result(!context.options().windows_pe_x86_propagate_external_parameters ? "disabled" : "unsupported_machine");
        return;
    }
    const auto references = context.references();
    for (const auto& external : context.external_symbols()) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++external_symbols_inspected;
        const auto function = context.function_at(external.iat_address);
        if (!function || function->parameters.empty()) {
            calls_without_signature += function == nullptr ? 0U : 1U;
            continue;
        }
        ++external_functions_with_signatures;
        for (const auto& reference : references) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            ++references_scanned;
            if (reference.target == external.iat_address) {
                matching_call_references += is_call_reference_kind(reference.kind) || reference.kind == ReferenceKind::external
                                                ? 1U
                                                : 0U;
                process_reference(context, reference, external, *function);
            }
        }
        if (cancelled)
            break;
    }
    const auto symbols_after = static_cast<std::size_t>(std::count_if(
        context.symbols().begin(), context.symbols().end(), [](const auto& symbol) {
            return symbol.kind == "external_parameter";
        }));
    const auto bookmarks_after = static_cast<std::size_t>(std::count_if(
        context.bookmarks().begin(), context.bookmarks().end(), [](const auto& bookmark) {
            return bookmark.category == "External Parameter";
        }));
    evidence_symbols_added = symbols_after - symbols_before;
    evidence_bookmarks_added = bookmarks_after - bookmarks_before;
    span.attribute("recode.analyzer.external_symbols_inspected", static_cast<std::int64_t>(external_symbols_inspected));
    span.attribute("recode.analyzer.external_functions_with_signatures",
                   static_cast<std::int64_t>(external_functions_with_signatures));
    span.attribute("recode.analyzer.matching_call_references", static_cast<std::int64_t>(matching_call_references));
    span.attribute("recode.analyzer.externals_without_signature", static_cast<std::int64_t>(calls_without_signature));
    span.attribute("recode.analyzer.references_scanned", static_cast<std::int64_t>(references_scanned));
    span.attribute("recode.analyzer.external_parameter_symbols_total",
                   static_cast<std::int64_t>(evidence_symbols_added));
    span.attribute("recode.analyzer.external_parameter_bookmarks_total",
                   static_cast<std::int64_t>(evidence_bookmarks_added));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled" : evidence_symbols_added != 0U ? "parameter_evidence_available"
                                                                                 : "no_parameter_evidence";
    span.result(outcome);
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : evidence_symbols_added != 0U ? telemetry::Severity::info : telemetry::Severity::debug,
                   "analyzer", "External parameter recovery completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.matching_call_references",
                                               static_cast<std::int64_t>(matching_call_references)},
                              telemetry::Field{"recode.analyzer.external_parameter_symbols_total",
                                               static_cast<std::int64_t>(evidence_symbols_added)}});
}

} // namespace recode::analyzer
