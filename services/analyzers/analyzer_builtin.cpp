// Module purpose: This aggregate registration unit links every built-in legacy analyzer implementation into the
// backend while keeping individual analyzer libraries independently buildable and observable as one profile.
import analyzer;
import analyzer_aggressive_instruction_finder;
import analyzer_apply_data_archives;
import analyzer_ascii_strings;
import analyzer_call_convention_id;
import analyzer_call_fixup_installer;
import analyzer_constant_propagation;
import analyzer_condense_filler_bytes;
import analyzer_create_address_tables;
import analyzer_data_reference;
import analyzer_data_referenced_function_discovery;
import analyzer_decompiler_parameter_id;
import analyzer_decompiler_switch_analysis;
import analyzer_demangler_microsoft;
import analyzer_embedded_media;
import analyzer_disassemble_entry_points;
import analyzer_external_entry_references;
import analyzer_function_id;
import analyzer_function_start_search;
import analyzer_non_returning_functions_discovered;
import analyzer_non_returning_functions_known;
import analyzer_pdb_msdia;
import analyzer_pdb_universal;
import analyzer_reference;
import analyzer_scalar_operand_references;
import analyzer_shared_return_calls;
import analyzer_stack;
import analyzer_subroutine_references;
import analyzer_undefined_function_coverage;
import analyzer_create_thunks_early;
import analyzer_variadic_function_signature_override;
import analyzer_windows_pe_x86_propagate_external_parameters;
import analyzer_windows_resource_reference;
import analyzer_x86_constant_reference;
import recode.observability.telemetry;
import std;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;


namespace recode::analyzer {

/// Registers the complete built-in pipeline for the aggregate application target.
/// Individual analyzer libraries intentionally do not depend on this aggregate
/// registration unit, allowing their focused builds and tests to remain isolated.
void register_builtin_analyzers_impl(AutoAnalysisManager& manager) {
    recode::observability::telemetry::Span span{"analysis.legacy_registry", recode::observability::telemetry::current_operation_id(),
                                          recode::observability::telemetry::SpanKind::internal, "analyzer"};
    constexpr std::int64_t expected_builtin_count = 38;
    const std::size_t count_before = manager.registry().analyzers().size();
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<CreateThunksEarlyAnalyzer>());
    manager.register_analyzer(std::make_unique<EmbeddedMediaAnalyzer>());
    manager.register_analyzer(std::make_unique<ApplyDataArchivesAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartPreAnalyzer>());
    manager.register_analyzer(std::make_unique<ExternalEntryReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<DiscoveredNoReturnFunctionsAnalyzer>());
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>(SharedReturnCallbackMode::function));
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>(SharedReturnCallbackMode::instruction));
    manager.register_analyzer(std::make_unique<CallFixupInstallerAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<KnownNoReturnFunctionsAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartFunctionAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ScalarOperandReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<DataReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<DataReferencedFunctionDiscoveryAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartPostAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartDataPostAnalyzer>());
    manager.register_analyzer(std::make_unique<StackAnalyzer>());
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    manager.register_analyzer(std::make_unique<AsciiStringsAnalyzer>());
    manager.register_analyzer(std::make_unique<CondenseFillerBytesAnalyzer>());
    manager.register_analyzer(std::make_unique<DemanglerMicrosoftAnalyzer>());
    manager.register_analyzer(std::make_unique<WindowsResourceReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<WindowsPeX86PropagateExternalParametersAnalyzer>());
    manager.register_analyzer(std::make_unique<X86ConstantReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<AggressiveInstructionFinderAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionIdAnalyzer>());
    manager.register_analyzer(std::make_unique<DecompilerSwitchAnalysisAnalyzer>());
    manager.register_analyzer(std::make_unique<DecompilerParameterIdAnalyzer>());
    manager.register_analyzer(std::make_unique<CallConventionIdAnalyzer>());
    manager.register_analyzer(std::make_unique<VariadicFunctionSignatureOverrideAnalyzer>());
    manager.register_analyzer(std::make_unique<PdbUniversalAnalyzer>());
    manager.register_analyzer(std::make_unique<PdbMsdiaAnalyzer>());
    manager.register_analyzer(std::make_unique<UndefinedFunctionCoverageAnalyzer>());
    const auto& analyzers = manager.registry().analyzers();
    const std::size_t registered_count = analyzers.size() - count_before;
    std::set<EventKind> trigger_kinds;
    std::size_t pdb_analyzer_count = 0;
    std::size_t decompiler_analyzer_count = 0;
    std::size_t function_start_phase_count = 0;
    for (std::size_t index = count_before; index < analyzers.size(); ++index) {
        const auto descriptor = analyzers[index]->descriptor();
        trigger_kinds.insert(descriptor.triggers.begin(), descriptor.triggers.end());
        pdb_analyzer_count += descriptor.name.starts_with("pdb_") ? 1U : 0U;
        decompiler_analyzer_count += descriptor.name.starts_with("decompiler_") ? 1U : 0U;
        function_start_phase_count += descriptor.name.starts_with("Function Start") ? 1U : 0U;
    }
    span.attribute("recode.analysis.registered_analyzer_count", static_cast<std::int64_t>(registered_count));
    span.attribute("recode.analysis.expected_analyzer_count", expected_builtin_count);
    span.attribute("recode.analysis.distinct_trigger_kind_count", static_cast<std::int64_t>(trigger_kinds.size()));
    span.attribute("recode.analysis.category.pdb_count", static_cast<std::int64_t>(pdb_analyzer_count));
    span.attribute("recode.analysis.category.decompiler_count", static_cast<std::int64_t>(decompiler_analyzer_count));
    span.attribute("recode.analysis.category.function_start_phase_count",
                   static_cast<std::int64_t>(function_start_phase_count));
    if (registered_count != static_cast<std::size_t>(expected_builtin_count)) {
        span.fail("Built-in analyzer registration count differs from the expected profile");
        recode::observability::telemetry::log(
            recode::observability::telemetry::Severity::warning, "analyzer",
            "Built-in analyzer registration does not match the expected profile",
            std::array{recode::observability::telemetry::Field{"recode.analysis.registered_analyzer_count",
                                                          static_cast<std::int64_t>(registered_count)},
                       recode::observability::telemetry::Field{"recode.analysis.expected_analyzer_count",
                                                          expected_builtin_count}});
    } else {
        span.result("registered");
    }
}

} // namespace recode::analyzer
