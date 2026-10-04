// Module purpose: Runs the native decompiler for eligible functions and commits its structured prototype recovery
// into the analyzer's function model. This module preserves ABI storage and source priority while marking completion
// only in the same transaction that stores recovered parameter and return facts.

export module analyzer_decompiler_parameter_id;

import analyzer;
import decompiler;
import recode.runtime.telemetry;
import std;

// Ported behavior is traced to
// Ghidra/Features/Decompiler/src/main/java/ghidra/app/plugin/core/analysis/
// DecompilerFunctionAnalyzer.java and
// Ghidra/Features/Decompiler/src/main/java/ghidra/app/cmd/function/DecompilerParameterIdCmd.java.

export namespace recode::analyzer {

/// Runs native decompiler parameter recovery for eligible functions.
class DecompilerParameterIdAnalyzer final : public Analyzer {
public:
    /// Returns the parameter identification scheduling contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Runs the native decompiler and commits usable structured prototype facts for eligible functions.
    /// @param context Mutable function facts and providers used by each synchronous decompilation.
    /// @param events Event batch that triggered this pass; eligible candidates come from the current context.
    /// @param cancellation Cooperative stop signal checked between function decompilations.
    /// @return None; successful prototype commits update the function and completion state atomically.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override;
};

} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::runtime::telemetry;
namespace {

/// Supplies immutable PE bytes to the decompiler frontend.
class Memory final : public recode::decompiler::MemoryProvider {
public:
    /// Borrows the analysis context for one synchronous operation.
    explicit Memory(const AnalysisContext& context) : context_(context) {}

    /// Reads exactly the requested preferred-image range.
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, recode::decompiler::ProviderError>
    read(std::uint64_t address, std::size_t size) const override {
        const auto bytes = context_.image().read_memory(address, size);
        return bytes ? std::expected<std::vector<std::uint8_t>, recode::decompiler::ProviderError>{*bytes}
                     : std::unexpected(recode::decompiler::ProviderError{bytes.error().message});
    }

private:
    const AnalysisContext& context_;
};

/// Converts the production Sleigh decode into frontend p-code records.
class Pcode final : public recode::decompiler::PcodeProvider {
public:
    /// Borrows the production decoder for one synchronous operation.
    explicit Pcode(const AnalysisContext& context) : context_(context) {}

    /// Decodes one instruction and preserves its complete p-code sequence.
    [[nodiscard]] std::expected<recode::decompiler::Instruction, recode::decompiler::ProviderError>
    decode(std::uint64_t address) const override {
        const auto decoded = context_.decode(address);
        if (!decoded)
            return std::unexpected(recode::decompiler::ProviderError{decoded.error().message});
        return *decoded;
    }

private:
    const AnalysisContext& context_;
};

/// Supplies committed signatures for known callees so decompilation can propagate call-site type evidence.
class FunctionPrototypeProvider final : public recode::decompiler::PrototypeProvider {
public:
    /// Borrows the analysis model while making the analyzed root's weak parameters type-recoverable.
    /// @param context Analysis functions whose already committed signatures may constrain decompilation.
    /// @param analyzed_entry Entry whose low-priority parameter types must be replaced by neutral ABI types.
    FunctionPrototypeProvider(const AnalysisContext& context, Address analyzed_entry)
        : context_(context), analyzed_entry_(analyzed_entry) {}

    /// Returns a committed non-root function signature for a direct or indirect call target.
    /// @param address Native function entry requested by the decompiler.
    /// @return Provider prototype when the entry has a committed signature, otherwise no value.
    [[nodiscard]] std::optional<recode::decompiler::PrototypeDescription>
    prototype_at(std::uint64_t address) const override {
        const Function* function = context_.function_at(address);
        if (function == nullptr || !function->signature_committed || function->variadic) {
            return std::nullopt;
        }
        recode::decompiler::PrototypeDescription prototype;
        prototype.calling_convention = function->calling_convention.empty() || function->calling_convention == "unknown"
                                           ? "default"
                                           : function->calling_convention;
        prototype.return_type = function->return_type.empty() ? "void" : function->return_type;
        prototype.parameters.reserve(function->parameters.size());
        for (const FunctionParameter& parameter : function->parameters) {
            const bool recovering_root = address == analyzed_entry_;
            const std::string type_name = recovering_root
                                              ? "undefined" + std::to_string(parameter.size == 0 ? 8 : parameter.size)
                                              : (parameter.type.empty() ? "unknown" : parameter.type);
            prototype.parameters.push_back({parameter.name, type_name, std::nullopt});
        }
        return prototype;
    }

private:
    /// Provides read-only access to committed function metadata for this synchronous analysis pass.
    const AnalysisContext& context_;
    /// Prevents weak root parameter types from acting as high-priority decompiler evidence.
    Address analyzed_entry_{};
};

/// Creates the processor spaces and register facts required by x86-64.sla.
[[nodiscard]] recode::decompiler::ArchitectureDescription architecture() {
    return recode::decompiler::make_x86_64_architecture();
}

/// Returns the bounded end required by the native flow engine.
[[nodiscard]] std::optional<std::uint64_t> end_of(const Function& function) {
    if (function.provider_end)
        return *function.provider_end + 1U;
    return function.body.empty() ? std::nullopt : std::optional{*function.body.rbegin() + 1U};
}

/// Identifies native type names that carry usable evidence for a recovered function signature.
/// @param type_name Type spelling emitted by the native datatype factory.
/// @return True when the spelling is nonempty and is not a generic undefined placeholder.
[[nodiscard]] bool has_recovered_type(std::string_view type_name) {
    return !type_name.empty() && type_name != "unknown" && type_name != "default" &&
           !type_name.starts_with("undefined");
}

/// Formats one recovered native storage location in the analyzer model's stable three-part spelling.
/// @param storage Register or stack location captured from the native prototype.
/// @return A storage string with the space name, byte offset, and byte size.
[[nodiscard]] std::string storage_text(const recode::decompiler::Storage& storage) {
    return storage.space.name() + ":" + std::to_string(storage.offset) + ":" + std::to_string(storage.size);
}

} // namespace

/// Returns the parameter identification scheduling contract.
AnalyzerDescriptor DecompilerParameterIdAnalyzer::descriptor() const {
    return {"Decompiler Parameter ID", 901, {EventKind::function_added, EventKind::function_changed}, {}};
}

/// Runs the native frontend and atomically commits its structured function prototype when analysis succeeds.
/// @param context Mutable function facts and providers used by each synchronous decompilation.
/// @param events Event batch that triggered this pass; eligible candidates come from the current context.
/// @param cancellation Cooperative stop signal checked between function decompilations.
/// @return None; successful structured recovery is published as an analysis signature and marked complete.
void DecompilerParameterIdAnalyzer::analyze(AnalysisContext& context,
                                            [[maybe_unused]] std::span<const AnalysisEvent> events,
                                            CancellationToken& cancellation) {
    telemetry::Span analysis_span{"analyzer.decompiler_parameter_id", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "analyzer"};
    if (!context.options().decompiler_parameter_id) {
        analysis_span.result("disabled");
        return;
    }
    std::vector<Address> entries;
    for (const auto& [entry, function] : context.functions()) {
        const bool source_can_be_replaced =
            symbol_source_priority(function.signature_source) <= symbol_source_priority(SymbolSource::analysis);
        if (!function.external && !function.thunk && source_can_be_replaced && !function.parameter_id_complete &&
            !function.parameter_id_attempted) {
            entries.push_back(entry);
        }
    }
    analysis_span.attribute("recode.analyzer.candidate_count", static_cast<std::int64_t>(entries.size()));
    std::int64_t committed_count = 0;
    std::int64_t failed_count = 0;
    for (const Address entry : entries) {
        if (cancellation.is_cancelled()) {
            analysis_span.result("cancelled");
            return;
        }
        const auto* function = context.function_at(entry);
        if (!function)
            continue;
        try {
            const auto end = end_of(*function);
            if (!end || *end <= function->entry)
                continue;
            recode::decompiler::ProviderContext providers;
            providers.pcode = std::make_shared<Pcode>(context);
            providers.memory = std::make_shared<Memory>(context);
            providers.prototypes = std::make_shared<FunctionPrototypeProvider>(context, entry);
            recode::decompiler::Decompiler frontend(architecture(), std::move(providers));
            const auto result = frontend.decompile({function->name, function->entry, *end});
            const auto& recovered = result.recovered_prototype;
            if (result.c_source.empty() || recovered.calling_convention.empty() || recovered.return_type.empty()) {
                // A rendered declaration without structured native prototype facts is not a parameter commit.
                static_cast<void>(context.set_parameter_id_attempted(entry));
                continue;
            }
            const auto& measured_parameters = result.parameter_id_inputs;
            if (measured_parameters.empty() && !function->parameters.empty()) {
                // Empty native input evidence must not erase a signature that already carries parameter facts.
                static_cast<void>(context.set_parameter_id_attempted(entry));
                continue;
            }

            std::vector<FunctionParameter> parameters;
            parameters.reserve(measured_parameters.size());
            std::size_t visible_parameter_index = 0;
            for (const auto& recovered_parameter : measured_parameters) {
                FunctionParameter parameter;
                if (visible_parameter_index < function->parameters.size()) {
                    parameter = function->parameters[visible_parameter_index];
                }
                if (parameter.name.empty()) {
                    parameter.name = recovered_parameter.name.empty()
                                         ? "param_" + std::to_string(visible_parameter_index + 1U)
                                         : recovered_parameter.name;
                }
                if (has_recovered_type(recovered_parameter.type_name)) {
                    parameter.type = recovered_parameter.type_name;
                }
                if (parameter.storage.empty() && recovered_parameter.storage) {
                    parameter.storage = storage_text(*recovered_parameter.storage);
                    parameter.storage_offset = std::bit_cast<std::int64_t>(recovered_parameter.storage->offset);
                    parameter.size = recovered_parameter.storage->size;
                }
                parameters.push_back(std::move(parameter));
                ++visible_parameter_index;
            }
            const std::string return_type = has_recovered_type(recovered.return_type) || recovered.return_type == "void"
                                                ? recovered.return_type
                                                : function->return_type;
            const std::string calling_convention =
                recovered.calling_convention == "unknown" ? function->calling_convention : recovered.calling_convention;
            if (context.set_function_signature(entry, calling_convention, return_type, std::move(parameters),
                                               recovered.variadic, true, SymbolSource::analysis, true)) {
                ++committed_count;
            }
        } catch (const std::exception& error) {
            telemetry::log(
                telemetry::Severity::warning, "analyzer",
                "Decompiler Parameter ID skipped a function after decompilation failed",
                std::array{telemetry::Field{"recode.function.entry", static_cast<std::int64_t>(entry)},
                           telemetry::Field{"recode.error.category", "standard_exception"},
                           telemetry::Field{"recode.error.message", std::string{error.what()}.substr(0, 256)}});
            ++failed_count;
            continue;
        } catch (...) {
            telemetry::log(telemetry::Severity::warning, "analyzer",
                           "Decompiler Parameter ID skipped a function after an unknown decompilation failure",
                           std::array{telemetry::Field{"recode.function.entry", static_cast<std::int64_t>(entry)},
                                      telemetry::Field{"recode.error.category", "unknown_exception"}});
            ++failed_count;
            // One unsupported body must not prevent structured signature recovery for later functions.
            continue;
        }
    }
    analysis_span.attribute("recode.analyzer.committed_count", committed_count);
    analysis_span.attribute("recode.analyzer.failed_count", failed_count);
    analysis_span.result(failed_count == 0 ? "ok" : "partial_failure");
}

} // namespace recode::analyzer
