// Module purpose: This module maps existing imported-function signatures back to x86 PUSH instructions at direct and
// thunk-mediated call sites. It preserves Ghidra's reverse-iterator, nested-call, and label-boundary rules while
// exposing only transient parameter-to-instruction evidence until the shared listing supports real comments and data.
export module analyzer_windows_pe_x86_propagate_external_parameters;

import analyzer;
import recode.observability.telemetry;
import std;

// Original source:
// Ghidra/Features/MicrosoftCodeAnalyzer/src/main/java/ghidra/app/plugin/prototype/MicrosoftCodeAnalyzerPlugin/PropagateExternalParametersAnalyzer.java

/// Propagates already-known external x86 parameter metadata to pushed call arguments.
export namespace recode::analyzer {
/// Identifies the formal parameter associated with one caller PUSH, without pretending the assignment is a comment.
/// The value is transient analyzer evidence for focused validation and future shared listing mutation support.
struct ParameterPushAssignment final {
    /// Address of the direct or thunk-caller CALL instruction whose arguments are being recovered.
    Address call_address{};
    /// Address of the PUSH instruction selected for one external formal parameter.
    Address push_address{};
    /// Zero-based formal parameter position from the external function signature.
    std::size_t parameter_index{};

    /// Supports exact source-oracle comparisons in focused analyzer tests.
    friend bool operator==(const ParameterPushAssignment&, const ParameterPushAssignment&) = default;
};

/// Receives transient parameter-to-PUSH assignments synchronously during indexed call-site traversal.
using ParameterPushVisitor = std::function<void(const ParameterPushAssignment&)>;

/// Selects imported-call PUSH positions without writing surrogate symbols before listing mutations are supported.
class WindowsPeX86PropagateExternalParametersAnalyzer final : public Analyzer {
public:
    /// Returns the exact Java analyzer name and DATA_TYPE_PROPOGATION.after()^5 priority.
    /// @return Analyzer descriptor with the matching name, priority, and source event subscriptions.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Visits PUSH assignments for direct imported calls and callers of imported thunks.
    /// @param context Analysis state containing indexed references, decoded instructions, and function signatures.
    /// @param external Imported function whose IAT-targeting relations are being followed.
    /// @param external_function Function model carrying the existing imported formal parameter list.
    /// @param primary_symbol_addresses Sorted unique addresses with a primary symbol, matching CodeUnit.getLabel().
    /// @param cancellation Cooperative cancellation token checked while traversing references and instructions.
    /// @param visitor Synchronous consumer of each assignment; it must not mutate context references or retain the
    ///                callback argument by reference.
    /// @return No direct value; one callback occurs for every selected formal-parameter/PUSH pair.
    /// @sideeffects None unless the supplied visitor performs them; this method itself only reads context state.
    static void visit_external_parameter_pushes(const AnalysisContext& context, const ExternalSymbol& external,
                                                const Function& external_function,
                                                std::span<const Address> primary_symbol_addresses,
                                                CancellationToken& cancellation,
                                                const ParameterPushVisitor& visitor);

    /// Visits a single call's PUSH assignments using Ghidra's backward call-aware listing traversal.
    /// @param context Analysis state used to resolve intervening CALL targets and their formal parameter counts.
    /// @param caller Function body whose instruction starts bound the reverse walk.
    /// @param call_address Address of the target CALL; only earlier instruction starts in `caller` are visited.
    /// @param parameter_count Number of formal parameters at the target external call.
    /// @param primary_symbol_addresses Sorted unique primary-symbol addresses that terminate propagation after the
    ///        labeled code unit is processed.
    /// @param cancellation Cooperative cancellation token checked throughout the bounded body walk.
    /// @param visitor Synchronous assignment consumer that must not mutate context references or retain its argument.
    /// @return No direct value; selected pairs are passed to `visitor` in formal parameter order.
    /// @sideeffects None unless the supplied visitor performs them; this method itself only reads context state.
    static void visit_call_pushes(const AnalysisContext& context, const Function& caller, Address call_address,
                                  std::size_t parameter_count,
                                  std::span<const Address> primary_symbol_addresses,
                                  CancellationToken& cancellation, const ParameterPushVisitor& visitor);

    /// Applies only the native analyzer's supported selection behavior; comments/data remain pending shared APIs.
    /// @param context Analysis state whose PE imports, signatures, references, and decoded instructions are inspected.
    /// @param events Scheduler events that triggered this callback; selection is by existing reference indexes.
    /// @param cancellation Cooperative cancellation token checked between imports and within call walks.
    /// @return No direct value; emits bounded telemetry and does not fabricate comment-like model records.
    /// @sideeffects None to analysis state until the shared comment/data mutation APIs are implemented.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Compares a mnemonic case-insensitively without allocating in the backward instruction walk.
/// @param instruction Decoded instruction whose mnemonic should be compared.
/// @param expected Lower-case mnemonic spelling used by the Java analyzer.
/// @return True when both strings have equal length and case-fold to the same ASCII mnemonic.
[[nodiscard]] bool mnemonic_is(const sleigh_runtime::Instruction& instruction, std::string_view expected) noexcept {
    if (instruction.mnemonic.size() != expected.size()) {
        return false;
    }
    return std::equal(instruction.mnemonic.begin(), instruction.mnemonic.end(), expected.begin(),
                      [](unsigned char actual, unsigned char wanted) {
                          return std::tolower(actual) == std::tolower(wanted);
                      });
}

/// Returns whether an instruction is the x86 stack-argument PUSH operation.
/// @param instruction Decoded instruction to compare.
/// @return True only for the PUSH mnemonic, ignoring mnemonic case.
[[nodiscard]] bool is_push(const sleigh_runtime::Instruction& instruction) {
    return mnemonic_is(instruction, "push");
}

/// Returns whether a decoded instruction has the CALL mnemonic used by the Java listing checks.
/// @param instruction Decoded instruction to compare.
/// @return True for direct and indirect CALL instructions.
[[nodiscard]] bool is_call(const sleigh_runtime::Instruction& instruction) {
    return mnemonic_is(instruction, "call");
}

/// Returns the parameter count of the first function referenced by one CALL instruction.
/// @param context Analysis state used for outgoing-reference and exact function-entry lookups.
/// @param instruction CALL whose first outgoing reference supplies the callee address.
/// @return The referenced function's formal count, or zero when no reference/function is available.
[[nodiscard]] std::size_t referenced_parameter_count(const AnalysisContext& context,
                                                    const sleigh_runtime::Instruction& instruction) {
    const auto* outgoing = context.reference_indices_from(instruction.address);
    if (outgoing == nullptr || outgoing->empty()) {
        return 0U;
    }
    const auto& references = context.references();
    const std::size_t reference_index = outgoing->front();
    if (reference_index >= references.size()) {
        return 0U;
    }
    const Function* const callee = context.function_at(references[reference_index].target);
    return callee == nullptr ? 0U : callee->parameters.size();
}

/// Returns whether one address carries the primary symbol exposed as CodeUnit.getLabel() by Ghidra.
/// @param address Instruction start whose label boundary is being checked.
/// @param primary_symbol_addresses Sorted unique primary-symbol addresses from the current context.
/// @return True when the address has a primary symbol.
[[nodiscard]] bool has_primary_symbol(Address address, std::span<const Address> primary_symbol_addresses) {
    return std::binary_search(primary_symbol_addresses.begin(), primary_symbol_addresses.end(), address);
}

/// Performs Ghidra's preflight count, including PUSHes belonging to intervening nested CALLs.
/// @param context Analysis state used to get each nested CALL's referenced function signature.
/// @param caller Function whose starts bound this backward instruction walk.
/// @param call_address Address of the outer CALL, excluded from its own argument scan.
/// @param parameter_count Mutable required count expanded by intervening callee formal counts.
/// @param cancellation Cooperative cancellation source checked on each visited instruction.
/// @return True when the reverse walk finds the expanded number of PUSH instructions.
[[nodiscard]] bool has_enough_pushes(const AnalysisContext& context, const Function& caller, Address call_address,
                                     std::size_t parameter_count, CancellationToken& cancellation) {
    std::size_t pushes{};
    auto instruction = caller.instruction_starts.lower_bound(call_address);
    while (instruction != caller.instruction_starts.begin() && pushes < parameter_count) {
        if (cancellation.is_cancelled()) {
            return false;
        }
        --instruction;
        const auto decoded = context.instructions().find(*instruction);
        if (decoded == context.instructions().end()) {
            continue;
        }
        const auto& native_instruction = decoded->second.instruction;
        if (is_call(native_instruction)) {
            const std::size_t nested_parameters = referenced_parameter_count(context, native_instruction);
            if (nested_parameters > std::numeric_limits<std::size_t>::max() - parameter_count) {
                return false;
            }
            // Ghidra's preflight's numSkips is never incremented; therefore it counts nested pushes too and expands
            // the required total by the callee's known signature before checking that enough pushes exist.
            parameter_count += nested_parameters;
        } else if (is_push(native_instruction)) {
            ++pushes;
        }
    }
    return pushes >= parameter_count;
}

/// Collects primary symbol addresses once so backward scans preserve Ghidra's label stop without rescanning symbols
/// for every instruction. The temporary sorted vector uses one address per primary symbol and dies after the callback.
/// @param context Analysis state that owns the symbol records.
/// @return Sorted unique primary-symbol addresses; retained memory is O(primary symbol count) for this analyzer call.
[[nodiscard]] std::vector<Address> primary_symbol_addresses(const AnalysisContext& context) {
    std::vector<Address> addresses;
    addresses.reserve(context.symbols().size());
    for (const auto& symbol : context.symbols()) {
        if (symbol.primary) {
            addresses.push_back(symbol.address);
        }
    }
    std::ranges::sort(addresses);
    addresses.erase(std::unique(addresses.begin(), addresses.end()), addresses.end());
    return addresses;
}

} // namespace

/// Visits the outer call's formal parameter assignments in the same descending code-unit order as Ghidra.
void WindowsPeX86PropagateExternalParametersAnalyzer::visit_call_pushes(
    const AnalysisContext& context, const Function& caller, Address call_address, std::size_t parameter_count,
    std::span<const Address> primary_symbols, CancellationToken& cancellation,
    const ParameterPushVisitor& visitor) {
    if (parameter_count == 0U || !visitor ||
        !has_enough_pushes(context, caller, call_address, parameter_count, cancellation)) {
        return;
    }

    std::size_t parameter_index{};
    std::size_t pushes_to_skip{};
    auto instruction = caller.instruction_starts.lower_bound(call_address);
    while (instruction != caller.instruction_starts.begin() && parameter_index < parameter_count) {
        if (cancellation.is_cancelled()) {
            return;
        }
        --instruction;
        const auto decoded = context.instructions().find(*instruction);
        if (decoded == context.instructions().end()) {
            continue;
        }
        const auto& native_instruction = decoded->second.instruction;
        const bool is_branch = has_primary_symbol(native_instruction.address, primary_symbols);
        if (is_call(native_instruction)) {
            const std::size_t nested_parameters = referenced_parameter_count(context, native_instruction);
            pushes_to_skip = nested_parameters > std::numeric_limits<std::size_t>::max() - pushes_to_skip
                                 ? std::numeric_limits<std::size_t>::max()
                                 : pushes_to_skip + nested_parameters;
        } else if (is_push(native_instruction)) {
            if (pushes_to_skip > 0U) {
                --pushes_to_skip;
            } else {
                visitor(ParameterPushAssignment{call_address, native_instruction.address, parameter_index});
                ++parameter_index;
            }
        }
        // Ghidra permits a parameter on the labeled code unit itself, then stops before crossing the branch label.
        if (is_branch) {
            return;
        }
    }
}

/// Follows direct imported CALLs and one source-backed import-thunk layer to their caller PUSHes.
void WindowsPeX86PropagateExternalParametersAnalyzer::visit_external_parameter_pushes(
    const AnalysisContext& context, const ExternalSymbol& external, const Function& external_function,
    std::span<const Address> primary_symbols, CancellationToken& cancellation,
    const ParameterPushVisitor& visitor) {
    if (external_function.parameters.empty() || !visitor || cancellation.is_cancelled()) {
        return;
    }
    const auto* external_references = context.reference_indices_to(external.iat_address);
    if (external_references == nullptr) {
        return;
    }
    const auto& references = context.references();
    for (const std::size_t reference_index : *external_references) {
        if (cancellation.is_cancelled()) {
            return;
        }
        if (reference_index >= references.size()) {
            continue;
        }
        const Reference& external_reference = references[reference_index];
        const auto instruction = context.instructions().find(external_reference.source);
        const Function* const containing_function = context.function_containing(external_reference.source);
        if (instruction == context.instructions().end() || containing_function == nullptr) {
            continue;
        }
        const auto& source_instruction = instruction->second.instruction;
        if (mnemonic_is(source_instruction, "jmp") && containing_function->thunk) {
            // Ghidra follows references to the imported JMP thunk, then processes only CALL references to that thunk.
            const auto* thunk_references = context.reference_indices_to(containing_function->entry);
            if (thunk_references == nullptr) {
                continue;
            }
            for (const std::size_t thunk_reference_index : *thunk_references) {
                if (cancellation.is_cancelled()) {
                    return;
                }
                if (thunk_reference_index >= references.size()) {
                    continue;
                }
                const Reference& thunk_reference = references[thunk_reference_index];
                const auto thunk_call = context.instructions().find(thunk_reference.source);
                const Function* const caller = context.function_containing(thunk_reference.source);
                if (thunk_call != context.instructions().end() && caller != nullptr &&
                    is_call(thunk_call->second.instruction)) {
                    visit_call_pushes(context, *caller, thunk_reference.source, external_function.parameters.size(),
                                      primary_symbols, cancellation, visitor);
                }
            }
        } else if (is_call(source_instruction)) {
            visit_call_pushes(context, *containing_function, external_reference.source,
                              external_function.parameters.size(), primary_symbols, cancellation, visitor);
        }
    }
}

/// Returns the exact Java name, priority, and BYTE_ANALYZER event contract.
AnalyzerDescriptor WindowsPeX86PropagateExternalParametersAnalyzer::descriptor() const {
    return {"WindowsPE x86 Propagate External Parameters",
            905,
            {EventKind::code_added, EventKind::external_added, EventKind::function_changed},
            {}};
}

/// Applies only signatures already represented in the public native function model.
/// @param context Analysis state whose eligible external functions are visited.
/// @param events Scheduler events for the invocation; unused because this analyzer follows indexed references.
/// @param cancellation Cooperative token; a cancelled run stops at its next bounded traversal checkpoint.
/// @return No direct value; reports selected positions and termination status through telemetry.
/// @sideeffects None to analysis state while native EOL/plate-comment and data APIs remain unavailable.
void WindowsPeX86PropagateExternalParametersAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
                                                              CancellationToken& cancellation) {
    telemetry::Span span{"analyzer.windows_pe_x86_external_parameters", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    const auto machine = context.image().coff_header().machine;
    span.attribute("recode.analyzer.enabled", context.options().windows_pe_x86_propagate_external_parameters);
    span.attribute("recode.analyzer.machine", pe::machine_name(machine));
    span.attribute("recode.analyzer.instruction_count", static_cast<std::int64_t>(context.instructions().size()));
    std::size_t external_symbols_inspected{};
    std::size_t external_functions_with_signatures{};
    std::size_t external_incoming_references{};
    std::size_t external_functions_without_signature{};
    std::size_t parameter_assignments{};
    bool cancelled = false;
    if (!context.options().windows_pe_x86_propagate_external_parameters) {
        span.result("disabled");
        return;
    }
    std::vector<Address> labels;
    bool labels_loaded = false;
    for (const auto& external : context.external_symbols()) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        ++external_symbols_inspected;
        const auto function = context.function_at(external.iat_address);
        if (!function || function->parameters.empty()) {
            ++external_functions_without_signature;
            continue;
        }
        const auto* incoming = context.reference_indices_to(external.iat_address);
        if (incoming == nullptr || incoming->empty()) {
            continue;
        }
        ++external_functions_with_signatures;
        external_incoming_references += incoming->size();
        if (!labels_loaded) {
            labels = primary_symbol_addresses(context);
            labels_loaded = true;
        }
        visit_external_parameter_pushes(
            context, external, *function, labels, cancellation,
            [&](const ParameterPushAssignment&) { ++parameter_assignments; });
        cancelled = cancellation.is_cancelled();
        if (cancelled) {
            break;
        }
    }
    span.attribute("recode.analyzer.external_symbols_inspected", static_cast<std::int64_t>(external_symbols_inspected));
    span.attribute("recode.analyzer.external_functions_with_signatures",
                   static_cast<std::int64_t>(external_functions_with_signatures));
    span.attribute("recode.analyzer.external_incoming_references", static_cast<std::int64_t>(external_incoming_references));
    span.attribute("recode.analyzer.externals_without_signature",
                   static_cast<std::int64_t>(external_functions_without_signature));
    span.attribute("recode.analyzer.parameter_assignments", static_cast<std::int64_t>(parameter_assignments));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled" : parameter_assignments != 0U ? "parameter_positions_selected"
                                                                                  : "no_parameter_positions";
    span.result(outcome);
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : parameter_assignments != 0U ? telemetry::Severity::info : telemetry::Severity::debug,
                    "analyzer", "External parameter positions selected",
                    std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                               telemetry::Field{"recode.analyzer.external_incoming_references",
                                                static_cast<std::int64_t>(external_incoming_references)},
                               telemetry::Field{"recode.analyzer.parameter_assignments",
                                                static_cast<std::int64_t>(parameter_assignments)}});
}

} // namespace recode::analyzer
