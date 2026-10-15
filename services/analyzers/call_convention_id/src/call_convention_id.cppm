// Module purpose: Identifies an unknown function calling convention from the native decompiler's recovered
// prototype model. This analyzer owns candidate selection and safe signature mutation; ABI selection and rendering
// remain responsibilities of the decompiler frontend.

export module analyzer_call_convention_id;

import analyzer;
import decompiler;
import recode.observability.telemetry;
import sleigh_runtime;
import std;

// Ported behavior is traced to
// Ghidra/Features/Decompiler/src/main/java/ghidra/app/plugin/core/analysis/
// DecompilerCallConventionAnalyzer.java and DecompilerParallelConventionAnalysisCmd.java.

export namespace recode::analyzer {

/// Identifies unknown function conventions by running the decompiler frontend.
class CallConventionIdAnalyzer final : public Analyzer {
public:
    /// Returns the decompiler convention analyzer scheduling contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Decompiles eligible functions and persists only explicit convention results.
    /// @param context Mutable program facts and providers used for each synchronous decompilation.
    /// @param events Event batch that triggered this pass; candidates are read from the current context snapshot.
    /// @param cancellation Cooperative stop signal checked between function decompilations.
    /// @return None; successful evidence is committed to `context` and unsupported bodies are skipped.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override;
};

} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Supplies PE bytes to the decompiler's immutable memory boundary.
class ContextMemory final : public recode::decompiler::MemoryProvider {
public:
    /// Borrows the analysis context for the synchronous decompilation call.
    explicit ContextMemory(const AnalysisContext& context) : context_(context) {}

    /// Reads exactly the requested preferred-image range.
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, recode::decompiler::ProviderError>
    read(std::uint64_t address, std::size_t size) const override {
        const auto bytes = context_.image().read_memory(address, size);
        if (!bytes)
            return std::unexpected(recode::decompiler::ProviderError{bytes.error().message});
        return *bytes;
    }

private:
    const AnalysisContext& context_;
};

/// Converts one Sleigh instruction into the decompiler provider contract.
class ContextPcode final : public recode::decompiler::PcodeProvider {
public:
    /// Borrows the decoder for the synchronous decompilation call.
    explicit ContextPcode(const AnalysisContext& context) : context_(context) {}

    /// Decodes and materializes all p-code operations for one instruction.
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

/// Supplies the prototype already retained by the analyzer model.
class ContextPrototype final : public recode::decompiler::PrototypeProvider {
public:
    /// Borrows function facts and identifies the root whose unknown prototype uses the compiler default.
    /// @param context Analysis state supplying the root and called-function prototypes.
    /// @param inference_entry Root address whose unresolved convention and parameters are recovered from p-code.
    ContextPrototype(const AnalysisContext& context, Address inference_entry)
        : context_(context), inference_entry_(inference_entry) {}

    /// Converts the current native function signature without adding ABI guesses.
    [[nodiscard]] std::optional<recode::decompiler::PrototypeDescription>
    prototype_at(std::uint64_t address) const override {
        const auto* function = context_.function_at(address);
        if (!function)
            return std::nullopt;
        if (address == inference_entry_ &&
            (function->calling_convention.empty() || function->calling_convention == "default" ||
             function->calling_convention == "unknown")) {
            // The original analyzer exposes an unknown root to compiler-model analysis instead of pinning a default
            // provider prototype; returning no root record lets the native engine apply its actual default model.
            return std::nullopt;
        }
        recode::decompiler::PrototypeDescription prototype;
        prototype.calling_convention = function->calling_convention.empty() ? "default" : function->calling_convention;
        prototype.return_type = function->return_type.empty() ? "void" : function->return_type;
        prototype.parameters.reserve(function->parameters.size());
        for (const auto& parameter : function->parameters)
            prototype.parameters.push_back({parameter.name, parameter.type, storage_from(parameter.storage), {}});
        return prototype;
    }

private:
    /// Parses only storage strings already supplied by the model.
    [[nodiscard]] static std::optional<recode::decompiler::Storage> storage_from(std::string_view value) {
        if (value.empty())
            return std::nullopt;
        const auto first = value.find(':');
        const auto second = value.find(':', first == std::string_view::npos ? first : first + 1U);
        if (first == std::string_view::npos || second == std::string_view::npos)
            return std::nullopt;
        const auto parse = [](std::string_view text) -> std::optional<std::uint64_t> {
            unsigned base = 10U;
            if (text.starts_with("0x") || text.starts_with("0X")) {
                text.remove_prefix(2U);
                base = 16U;
            }
            std::uint64_t parsed{};
            const auto* begin = text.data();
            const auto* end = begin + text.size();
            const auto result = std::from_chars(begin, end, parsed, base);
            return result.ec == std::errc{} && result.ptr == end ? std::optional{parsed} : std::nullopt;
        };
        const auto offset = parse(value.substr(first + 1U, second - first - 1U));
        const auto size = parse(value.substr(second + 1U));
        if (!offset || !size)
            return std::nullopt;
        return recode::decompiler::Storage{std::string(value.substr(0, first)), *offset,
                                           static_cast<std::uint32_t>(*size)};
    }

    const AnalysisContext& context_;
    /// Entry whose unresolved convention must be inferred from the compiler's default prototype model.
    const Address inference_entry_;
};

/// Supplies the current function name to the decompiler printer.
class ContextSymbols final : public recode::decompiler::SymbolProvider {
public:
    /// Borrows function names for one synchronous frontend invocation.
    explicit ContextSymbols(const AnalysisContext& context) : context_(context) {}

    /// Returns the function symbol at an exact address.
    [[nodiscard]] std::optional<recode::decompiler::SymbolDescription> symbol_at(std::uint64_t address) const override {
        const auto* function = context_.function_at(address);
        if (!function)
            return std::nullopt;
        return recode::decompiler::SymbolDescription{
            address, function->name, {}, recode::decompiler::SymbolKind::function, 0, {}, false};
    }

private:
    /// Borrows the analysis context for this synchronous provider lifetime.
    const AnalysisContext& context_;
};

/// Creates the x86-64 architecture facts required by the existing decompiler frontend.
[[nodiscard]] recode::decompiler::ArchitectureDescription architecture() {
    return recode::decompiler::make_x86_64_architecture();
}

/// Returns the exclusive native function end from provider bounds, compact ranges, or expanded-byte fallback.
[[nodiscard]] std::optional<std::uint64_t> function_end(const Function& function) {
    if (function.provider_end)
        return *function.provider_end + 1U;
    if (!function.body_ranges.empty())
        return function.body_ranges.back().end + 1U;
    if (function.body.empty())
        return std::nullopt;
    return *function.body.rbegin() + 1U;
}

/// Runs the same decompiler frontend used by the CLI against one native function.
[[nodiscard]] std::optional<recode::decompiler::DecompilationResult> decompile(const AnalysisContext& context,
                                                                               const Function& function) {
    const auto end = function_end(function);
    if (!end || *end <= function.entry)
        return std::nullopt;
    recode::decompiler::ProviderContext providers;
    providers.pcode = std::make_shared<ContextPcode>(context);
    providers.memory = std::make_shared<ContextMemory>(context);
    providers.prototypes = std::make_shared<ContextPrototype>(context, function.entry);
    providers.symbols = std::make_shared<ContextSymbols>(context);
    recode::decompiler::Decompiler frontend(architecture(), std::move(providers));
    return frontend.decompile({function.name, function.entry, *end});
}

} // namespace

/// Returns the decompiler convention analyzer scheduling contract.
AnalyzerDescriptor CallConventionIdAnalyzer::descriptor() const {
    return {"Call Convention ID", 900, {EventKind::function_added, EventKind::function_changed}, {}};
}

/// Decompiles unresolved functions with signature evidence and stores the native compiler model that analyzed them.
/// @param context Mutable program facts and providers used for each synchronous decompilation.
/// @param events Event batch that triggered this pass; candidates are read from the current context snapshot.
/// @param cancellation Cooperative stop signal checked between function decompilations.
/// @return None; recovered models update only the convention and retain stronger signature provenance.
void CallConventionIdAnalyzer::analyze(AnalysisContext& context, [[maybe_unused]] std::span<const AnalysisEvent> events,
                                       CancellationToken& cancellation) {
    telemetry::Span analysis_span{"analyzer.call_convention_id", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "analyzer"};
    analysis_span.attribute("recode.analyzer.enabled", context.options().call_convention_id);
    analysis_span.attribute("recode.analyzer.machine", pe::machine_name(context.image().coff_header().machine));
    analysis_span.attribute("recode.analyzer.event_count", static_cast<std::int64_t>(events.size()));
    analysis_span.attribute("recode.analyzer.function_count", static_cast<std::int64_t>(context.functions().size()));
    std::size_t external_exclusions{};
    std::size_t thunk_exclusions{};
    std::size_t call_fixup_exclusions{};
    std::size_t standard_library_exclusions{};
    std::size_t known_convention_exclusions{};
    std::size_t missing_typed_signature_exclusions{};
    std::size_t candidate_count{};
    std::size_t decompile_attempts{};
    std::size_t decompile_unavailable{};
    std::size_t convention_unknown{};
    std::size_t convention_valid{};
    std::size_t commit_attempts{};
    std::size_t commit_noops{};
    bool cancelled = false;
    if (!context.options().call_convention_id) {
        analysis_span.result("disabled");
        return;
    }

    // Ghidra requires at least one non-default parameter type or a non-default namespaced signature before analysis.
    const auto has_defined_parameters = [](const Function& function) {
        return std::any_of(function.parameters.begin(), function.parameters.end(),
                           [](const FunctionParameter& parameter) {
                               const std::string_view type = parameter.type;
                               return !type.empty() && type != "default" && type != "unknown" && type != "void" &&
                                      !type.starts_with("undefined");
                           });
    };
    std::vector<Address> entries;
    for (const auto& [entry, function] : context.functions()) {
        const bool unknown_convention = function.calling_convention.empty() ||
                                        function.calling_convention == "default" ||
                                        function.calling_convention == "unknown";
        const bool qualified_nondefault_signature =
            function.name.find("::") != std::string::npos && function.signature_source != SymbolSource::default_source;
        const bool standard_library_namespace = function.name.starts_with("std::");
        if (function.external) { ++external_exclusions; continue; }
        if (function.thunk) { ++thunk_exclusions; continue; }
        if (function.call_fixup_name) { ++call_fixup_exclusions; continue; }
        if (standard_library_namespace) { ++standard_library_exclusions; continue; }
        if (!unknown_convention) { ++known_convention_exclusions; continue; }
        if (!has_defined_parameters(function) && !qualified_nondefault_signature) {
            ++missing_typed_signature_exclusions;
            continue;
        }
        entries.push_back(entry);
    }
    candidate_count = entries.size();
    analysis_span.attribute("recode.analyzer.external_exclusions", static_cast<std::int64_t>(external_exclusions));
    analysis_span.attribute("recode.analyzer.thunk_exclusions", static_cast<std::int64_t>(thunk_exclusions));
    analysis_span.attribute("recode.analyzer.call_fixup_exclusions", static_cast<std::int64_t>(call_fixup_exclusions));
    analysis_span.attribute("recode.analyzer.standard_library_exclusions",
                            static_cast<std::int64_t>(standard_library_exclusions));
    analysis_span.attribute("recode.analyzer.known_convention_exclusions",
                            static_cast<std::int64_t>(known_convention_exclusions));
    analysis_span.attribute("recode.analyzer.missing_typed_signature_exclusions",
                            static_cast<std::int64_t>(missing_typed_signature_exclusions));
    analysis_span.attribute("recode.analyzer.candidate_count", static_cast<std::int64_t>(candidate_count));
    telemetry::Span decompile_span{"analyzer.call_convention_id.decompile", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "analyzer"};
    decompile_span.attribute("recode.analyzer.candidate_count", static_cast<std::int64_t>(candidate_count));
    std::int64_t updated_count = 0;
    std::int64_t failed_count = 0;
    for (const Address entry : entries) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        const auto* function = context.function_at(entry);
        if (!function) {
            continue;
        }
        try {
            ++decompile_attempts;
            const auto result = decompile(context, *function);
            if (!result) {
                ++decompile_unavailable;
                continue;
            }
            const std::string& convention = result->recovered_prototype.calling_convention;
            if (convention.empty() || convention == "default" || convention == "unknown") {
                ++convention_unknown;
                continue;
            }
            ++convention_valid;
            const SymbolSource source = function->signature_source == SymbolSource::default_source
                                            ? SymbolSource::analysis
                                            : function->signature_source;
            ++commit_attempts;
            if (context.set_function_signature(entry, convention, function->return_type, function->parameters,
                                               function->variadic, function->signature_committed, source)) {
                ++updated_count;
            } else {
                ++commit_noops;
            }
        } catch (...) {
            // One malformed or unsupported native function must not abort the
            // aggregate run. The Java analyzer skips a failed decompiler task;
            // preserve that isolation while allowing later functions to run.
            ++failed_count;
            continue;
        }
    }
    decompile_span.attribute("recode.analyzer.decompile_attempts", static_cast<std::int64_t>(decompile_attempts));
    decompile_span.attribute("recode.analyzer.decompile_unavailable", static_cast<std::int64_t>(decompile_unavailable));
    decompile_span.attribute("recode.analyzer.unknown_conventions", static_cast<std::int64_t>(convention_unknown));
    decompile_span.attribute("recode.analyzer.valid_conventions", static_cast<std::int64_t>(convention_valid));
    decompile_span.attribute("recode.analyzer.commit_attempts", static_cast<std::int64_t>(commit_attempts));
    decompile_span.attribute("recode.analyzer.commit_noops", static_cast<std::int64_t>(commit_noops));
    decompile_span.attribute("recode.analyzer.failed_count", failed_count);
    decompile_span.result(cancelled ? "cancelled" : failed_count != 0 ? "partial" : "completed");
    analysis_span.attribute("recode.analyzer.updated_count", updated_count);
    analysis_span.attribute("recode.analyzer.failed_count", failed_count);
    analysis_span.attribute("recode.analyzer.decompile_attempts", static_cast<std::int64_t>(decompile_attempts));
    analysis_span.attribute("recode.analyzer.commit_noops", static_cast<std::int64_t>(commit_noops));
    analysis_span.attribute("recode.analyzer.cancelled", cancelled);
    analysis_span.result(cancelled ? "cancelled" : failed_count != 0 ? "partial" : "completed");
    telemetry::log(cancelled || failed_count != 0 ? telemetry::Severity::warning
                    : updated_count != 0 ? telemetry::Severity::info
                                         : telemetry::Severity::debug,
                   "analyzer", "Calling-convention identification completed",
                   std::array{telemetry::Field{"recode.analyzer.candidate_count",
                                               static_cast<std::int64_t>(candidate_count)},
                              telemetry::Field{"recode.analyzer.updated_count", updated_count},
                              telemetry::Field{"recode.analyzer.failed_count", failed_count},
                              telemetry::Field{"recode.analyzer.commit_noops",
                                               static_cast<std::int64_t>(commit_noops)}});
}

} // namespace recode::analyzer
