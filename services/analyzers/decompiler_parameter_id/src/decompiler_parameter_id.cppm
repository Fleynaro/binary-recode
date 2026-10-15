// Module purpose: Runs the native decompiler for eligible functions and commits its structured prototype recovery
// into the analyzer's function model. This module preserves ABI storage and source priority while marking completion
// only in the same transaction that stores recovered parameter and return facts.

export module analyzer_decompiler_parameter_id;

import analyzer;
import decompiler;
import recode.observability.telemetry;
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
namespace telemetry = recode::observability::telemetry;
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

    /// Supplies an exact listing snapshot or decodes one instruction, preserving its complete p-code sequence.
    [[nodiscard]] std::expected<recode::decompiler::Instruction, recode::decompiler::ProviderError>
    decode(std::uint64_t address) const override {
        if (context_.can_disassemble(address)) {
            const auto existing = context_.instructions().find(address);
            if (existing != context_.instructions().end()) {
                const auto& instruction = existing->second.instruction;
                if (instruction.length != 0U && instruction.bytes.size() == instruction.length) {
                    const auto current_bytes = context_.image().read_memory(address, instruction.length);
                    // Test-injected instructions may share an address with the image; reuse only a byte-identical
                    // production listing record so synthetic evidence still takes the original decode path.
                    if (current_bytes && *current_bytes == instruction.bytes) {
                        ++listing_reuse_count_;
                        return instruction;
                    }
                }
            }
        }
        ++fresh_decode_count_;
        const auto decoded = context_.decode(address);
        if (!decoded)
            return std::unexpected(recode::decompiler::ProviderError{decoded.error().message});
        return *decoded;
    }

    /// Reports listing-backed decodes served during this synchronous frontend call.
    [[nodiscard]] std::size_t listing_reuse_count() const noexcept {
        return listing_reuse_count_;
    }

    /// Reports requests that fell back to the production decoder.
    [[nodiscard]] std::size_t fresh_decode_count() const noexcept {
        return fresh_decode_count_;
    }

private:
    const AnalysisContext& context_;
    /// Counts exact byte matches reused from the immutable analysis listing.
    mutable std::size_t listing_reuse_count_{};
    /// Counts missing, synthetic, or mismatched listing records decoded from image bytes.
    mutable std::size_t fresh_decode_count_{};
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

/// Returns the bounded end from provider metadata, compact ranges, or expanded-byte fallback for the native flow engine.
[[nodiscard]] std::optional<std::uint64_t> end_of(const Function& function) {
    if (function.provider_end)
        return *function.provider_end + 1U;
    if (!function.body_ranges.empty())
        return function.body_ranges.back().end + 1U;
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
    analysis_span.attribute("recode.analyzer.event_count", static_cast<std::int64_t>(events.size()));
    analysis_span.attribute("recode.analyzer.enabled", context.options().decompiler_parameter_id);
    if (!context.options().decompiler_parameter_id) {
        analysis_span.result("disabled");
        telemetry::log(telemetry::Severity::debug, "analyzer", "Decompiler Parameter ID is disabled",
                       std::array{telemetry::Field{"recode.analyzer.id", std::string{"Decompiler Parameter ID"}},
                                  telemetry::Field{"recode.analyzer.result", std::string{"disabled"}}});
        return;
    }
    std::vector<Address> entries;
    std::int64_t external_exclusions = 0;
    std::int64_t thunk_exclusions = 0;
    std::int64_t stronger_signature_exclusions = 0;
    std::int64_t complete_exclusions = 0;
    std::int64_t attempted_exclusions = 0;
    std::int64_t body_instruction_total = 0;
    std::int64_t smallest_body = std::numeric_limits<std::int64_t>::max();
    std::int64_t largest_body = 0;
    std::array<std::int64_t, 4> body_size_buckets{};
    for (const auto& [entry, function] : context.functions()) {
        const bool source_can_be_replaced =
            symbol_source_priority(function.signature_source) <= symbol_source_priority(SymbolSource::analysis);
        // The ordered counters describe the first eligibility gate that excludes each function.
        if (function.external) {
            ++external_exclusions;
            continue;
        }
        if (function.thunk) {
            ++thunk_exclusions;
            continue;
        }
        if (!source_can_be_replaced) {
            ++stronger_signature_exclusions;
            continue;
        }
        if (function.parameter_id_complete) {
            ++complete_exclusions;
            continue;
        }
        if (function.parameter_id_attempted) {
            ++attempted_exclusions;
            continue;
        }
        if (!function.external && !function.thunk && source_can_be_replaced && !function.parameter_id_complete &&
            !function.parameter_id_attempted) {
            entries.push_back(entry);
            const auto body_size = static_cast<std::int64_t>(function.instruction_starts.size());
            body_instruction_total += body_size;
            smallest_body = std::min(smallest_body, body_size);
            largest_body = std::max(largest_body, body_size);
            const auto bucket = body_size <= 4 ? 0U : body_size <= 16 ? 1U : body_size <= 64 ? 2U : 3U;
            ++body_size_buckets[bucket];
        }
    }
    analysis_span.attribute("recode.analyzer.candidate_count", static_cast<std::int64_t>(entries.size()));
    analysis_span.attribute("recode.analyzer.excluded.external", external_exclusions);
    analysis_span.attribute("recode.analyzer.excluded.thunk", thunk_exclusions);
    analysis_span.attribute("recode.analyzer.excluded.stronger_signature", stronger_signature_exclusions);
    analysis_span.attribute("recode.analyzer.excluded.already_complete", complete_exclusions);
    analysis_span.attribute("recode.analyzer.excluded.already_attempted", attempted_exclusions);
    analysis_span.attribute("recode.analyzer.candidate_body_instruction_total", body_instruction_total);
    analysis_span.attribute("recode.analyzer.candidate_body_instruction_minimum",
                            smallest_body == std::numeric_limits<std::int64_t>::max() ? 0 : smallest_body);
    analysis_span.attribute("recode.analyzer.candidate_body_instruction_maximum", largest_body);
    analysis_span.attribute("recode.analyzer.candidate_body_size.1_to_4", body_size_buckets[0]);
    analysis_span.attribute("recode.analyzer.candidate_body_size.5_to_16", body_size_buckets[1]);
    analysis_span.attribute("recode.analyzer.candidate_body_size.17_to_64", body_size_buckets[2]);
    analysis_span.attribute("recode.analyzer.candidate_body_size.65_plus", body_size_buckets[3]);
    analysis_span.attribute("recode.decompiler.machine", pe::machine_name(context.image().coff_header().machine));
    analysis_span.attribute("recode.decompiler.provider", "native");
    telemetry::Span decompile_span{"analyzer.decompiler_parameter_id.decompile", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "analyzer"};
    decompile_span.attribute("recode.decompiler.candidate_count", static_cast<std::int64_t>(entries.size()));
    std::int64_t committed_count = 0;
    std::int64_t failed_count = 0;
    std::int64_t decompile_attempts = 0;
    std::int64_t listing_reuse_count = 0;
    std::int64_t fresh_decode_count = 0;
    std::int64_t missing_function_count = 0;
    std::int64_t unusable_body_count = 0;
    std::int64_t empty_source_count = 0;
    std::int64_t empty_prototype_count = 0;
    std::int64_t empty_measurement_retained_count = 0;
    std::int64_t type_only_recovery_count = 0;
    std::int64_t storage_recovery_count = 0;
    std::int64_t signature_commit_noop_count = 0;
    std::int64_t parameter_total = 0;
    std::int64_t parameter_type_total = 0;
    std::int64_t parameter_storage_total = 0;
    std::int64_t cancellation_count = 0;
    std::size_t address_sample_count = 0;
    std::int64_t address_samples_suppressed = 0;
    std::string address_samples;
    for (const Address entry : entries) {
        if (cancellation.is_cancelled()) {
            cancellation_count = 1;
            break;
        }
        const auto* function = context.function_at(entry);
        if (!function) {
            ++missing_function_count;
            continue;
        }
        try {
            const auto end = end_of(*function);
            if (!end || *end <= function->entry) {
                ++unusable_body_count;
                continue;
            }
            ++decompile_attempts;
            recode::decompiler::ProviderContext providers;
            auto pcode = std::make_shared<Pcode>(context);
            providers.pcode = pcode;
            providers.memory = std::make_shared<Memory>(context);
            providers.prototypes = std::make_shared<FunctionPrototypeProvider>(context, entry);
            recode::decompiler::Decompiler frontend(architecture(), std::move(providers));
            const auto result = frontend.decompile({function->name, function->entry, *end});
            listing_reuse_count += static_cast<std::int64_t>(pcode->listing_reuse_count());
            fresh_decode_count += static_cast<std::int64_t>(pcode->fresh_decode_count());
            const auto& recovered = result.recovered_prototype;
            if (result.c_source.empty()) {
                ++empty_source_count;
            }
            if (recovered.calling_convention.empty() || recovered.return_type.empty()) {
                ++empty_prototype_count;
            }
            if (result.c_source.empty() || recovered.calling_convention.empty() || recovered.return_type.empty()) {
                // A rendered declaration without structured native prototype facts is not a parameter commit.
                static_cast<void>(context.set_parameter_id_attempted(entry));
                if (address_sample_count < 8U) {
                    std::ostringstream sample;
                    sample << "ram:0x" << std::hex << entry << ":unusable_prototype";
                    if (!address_samples.empty()) address_samples.push_back(';');
                    address_samples += sample.str();
                    ++address_sample_count;
                } else {
                    ++address_samples_suppressed;
                }
                continue;
            }
            const auto& measured_parameters = result.parameter_id_inputs;
            if (measured_parameters.empty() && !function->parameters.empty()) {
                // Empty native input evidence must not erase a signature that already carries parameter facts.
                static_cast<void>(context.set_parameter_id_attempted(entry));
                ++empty_measurement_retained_count;
                if (address_sample_count < 8U) {
                    std::ostringstream sample;
                    sample << "ram:0x" << std::hex << entry << ":existing_signature_retained";
                    if (!address_samples.empty()) address_samples.push_back(';');
                    address_samples += sample.str();
                    ++address_sample_count;
                } else {
                    ++address_samples_suppressed;
                }
                continue;
            }

            std::vector<FunctionParameter> parameters;
            parameters.reserve(measured_parameters.size());
            std::size_t visible_parameter_index = 0;
            std::int64_t recovered_type_count = 0;
            std::int64_t recovered_storage_count = 0;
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
                    ++recovered_type_count;
                }
                if (parameter.storage.empty() && recovered_parameter.storage) {
                    parameter.storage = storage_text(*recovered_parameter.storage);
                    parameter.storage_offset = std::bit_cast<std::int64_t>(recovered_parameter.storage->offset);
                    parameter.size = recovered_parameter.storage->size;
                    ++recovered_storage_count;
                }
                parameters.push_back(std::move(parameter));
                ++visible_parameter_index;
            }
            const std::string return_type = has_recovered_type(recovered.return_type) || recovered.return_type == "void"
                                                ? recovered.return_type
                                                : function->return_type;
            const std::string calling_convention =
                recovered.calling_convention == "unknown" ? function->calling_convention : recovered.calling_convention;
            parameter_total += static_cast<std::int64_t>(measured_parameters.size());
            parameter_type_total += recovered_type_count;
            parameter_storage_total += recovered_storage_count;
            if (recovered_type_count > 0 && recovered_storage_count == 0) ++type_only_recovery_count;
            if (recovered_storage_count > 0) ++storage_recovery_count;
            const bool signature_committed = context.set_function_signature(
                entry, calling_convention, return_type, std::move(parameters), recovered.variadic, true,
                SymbolSource::analysis, true);
            const std::string outcome = signature_committed ? "committed" : "signature_noop";
            if (signature_committed) {
                ++committed_count;
            } else {
                ++signature_commit_noop_count;
            }
            if (address_sample_count < 8U) {
                std::ostringstream sample;
                sample << "ram:0x" << std::hex << entry << ':' << outcome << ":parameters=" << std::dec
                       << measured_parameters.size() << ":types=" << recovered_type_count
                       << ":storage=" << recovered_storage_count << ":calling_convention="
                       << (recovered.calling_convention == "unknown" ? "unknown" : "recognized");
                if (!address_samples.empty()) address_samples.push_back(';');
                address_samples += sample.str();
                ++address_sample_count;
            } else {
                ++address_samples_suppressed;
            }
        } catch (const std::exception& error) {
            static_cast<void>(error);
            telemetry::log(
                telemetry::Severity::warning, "analyzer",
                "Decompiler Parameter ID skipped a function after decompilation failed",
                std::array{telemetry::Field{"recode.function.address", [&] {
                                               std::ostringstream address;
                                               address << "ram:0x" << std::hex << entry;
                                               return address.str();
                                           }()},
                           telemetry::Field{"recode.error.stage", std::string{"decompile_and_measure"}},
                           telemetry::Field{"recode.error.category", "standard_exception"},
                           telemetry::Field{"recode.error.message", std::string{"Exception details omitted"}}});
            ++failed_count;
            continue;
        } catch (...) {
            telemetry::log(telemetry::Severity::warning, "analyzer",
                           "Decompiler Parameter ID skipped a function after an unknown decompilation failure",
                           std::array{telemetry::Field{"recode.function.address", [&] {
                                                          std::ostringstream address;
                                                          address << "ram:0x" << std::hex << entry;
                                                          return address.str();
                                                      }()},
                                      telemetry::Field{"recode.error.stage", std::string{"decompile_and_measure"}},
                                      telemetry::Field{"recode.error.category", "unknown_exception"}});
            ++failed_count;
            // One unsupported body must not prevent structured signature recovery for later functions.
            continue;
        }
    }
    const bool cancelled = cancellation_count != 0;
    decompile_span.attribute("recode.decompiler.attempt_count", decompile_attempts);
    decompile_span.attribute("recode.decompiler.listing_instruction_reuse_count", listing_reuse_count);
    decompile_span.attribute("recode.decompiler.fresh_decode_count", fresh_decode_count);
    decompile_span.attribute("recode.decompiler.missing_function_count", missing_function_count);
    decompile_span.attribute("recode.decompiler.unusable_body_count", unusable_body_count);
    decompile_span.attribute("recode.decompiler.empty_source_count", empty_source_count);
    decompile_span.attribute("recode.decompiler.empty_prototype_count", empty_prototype_count);
    decompile_span.attribute("recode.decompiler.empty_measurement_signature_retained_count",
                             empty_measurement_retained_count);
    decompile_span.attribute("recode.decompiler.type_only_recovery_count", type_only_recovery_count);
    decompile_span.attribute("recode.decompiler.storage_recovery_count", storage_recovery_count);
    decompile_span.attribute("recode.decompiler.parameter_count", parameter_total);
    decompile_span.attribute("recode.decompiler.parameter_with_type_count", parameter_type_total);
    decompile_span.attribute("recode.decompiler.parameter_with_storage_count", parameter_storage_total);
    decompile_span.attribute("recode.decompiler.signature_commit_noop_count", signature_commit_noop_count);
    decompile_span.attribute("recode.decompiler.failed_count", failed_count);
    decompile_span.attribute("recode.decompiler.cancelled", cancelled);
    decompile_span.result(cancelled ? "cancelled" : failed_count > 0 ? "partial_failure"
                                          : committed_count > 0 ? "ok_with_changes"
                                                               : entries.empty() ? "no_candidates" : "no_commit");
    analysis_span.attribute("recode.analyzer.committed_count", committed_count);
    analysis_span.attribute("recode.analyzer.failed_count", failed_count);
    analysis_span.attribute("recode.analyzer.cancelled", cancelled);
    analysis_span.attribute("recode.analyzer.address_samples_suppressed", address_samples_suppressed);
    if (!address_samples.empty()) {
        telemetry::log(telemetry::Severity::trace, "analyzer", "Decompiler Parameter ID candidate outcomes",
                       std::array{telemetry::Field{"recode.analyzer.id", std::string{"Decompiler Parameter ID"}},
                                  telemetry::Field{"recode.analyzer.address_samples", std::move(address_samples)},
                                  telemetry::Field{"recode.analyzer.samples_suppressed", address_samples_suppressed}});
    }
    const std::string_view result = cancelled ? "cancelled" : failed_count > 0 ? "partial_failure"
                                              : committed_count > 0 ? "ok_with_changes"
                                                                   : entries.empty() ? "no_candidates" : "no_commit";
    analysis_span.result(result);
    telemetry::log(committed_count > 0 ? telemetry::Severity::info
                                       : failed_count > 0 ? telemetry::Severity::warning : telemetry::Severity::debug,
                   "analyzer", "Decompiler Parameter ID completed",
                   std::array{telemetry::Field{"recode.analyzer.id", std::string{"Decompiler Parameter ID"}},
                              telemetry::Field{"recode.analyzer.result", std::string{result}},
                              telemetry::Field{"recode.analyzer.candidate_count",
                                               static_cast<std::int64_t>(entries.size())},
                              telemetry::Field{"recode.analyzer.committed_count", committed_count},
                              telemetry::Field{"recode.analyzer.failed_count", failed_count}});
}

} // namespace recode::analyzer
