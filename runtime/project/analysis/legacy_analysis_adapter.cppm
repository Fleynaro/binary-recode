// Module purpose: This module adapts the established legacy analyzer profile to runtime contracts, preserving diagnostics and provider repair while making promotion policy explicit.
export module recode.runtime.project.analysis.legacy_analysis_adapter;

import analyzer;
import pe_loader;
import recode.core;
import recode.runtime.project.config;
import recode.runtime.telemetry;
import std;

export namespace recode::runtime::project::analysis {

namespace core = recode::core;
namespace legacy = recode::analyzer;
namespace telemetry = recode::runtime::telemetry;

/// Carries the legacy analyzer outcomes and optional canonical event drafts back to the session commit lane.
/// The vectors own their contents; event publication remains the caller's responsibility.
struct LegacyAnalysisOutput final {
    /// Analyzer identifiers that completed during this run.
    std::vector<std::string> executed_analyzers;
    /// Legacy analysis mutations converted into durable events.
    std::vector<core::events::EventDraft> promoted_mutations;
    /// Unique analyzer count recorded for this legacy analysis output.
    std::size_t unique_analyzer_count{};
};

/// Adapts the legacy analyzer manager and its facts into the native project analysis result boundary.
/// It owns each temporary legacy context only for one call and leaves durable event commits to ProjectSession.
class LegacyAnalysisAdapter final {
public:
    /// Runs the requested legacy profile, verifies the default profile, and optionally converts facts to events.
    /// @param config Project artifact, language specification, identity, and legacy-promotion policy.
    /// @param selected_options Optional user-selected profile; an empty value enables the complete default profile.
    /// @param correlation Correlation identity shared by the enclosing analysis run and promoted events.
    /// @param span Active analysis span used for failure reporting and bounded provider-repair attributes.
    /// @return Executed analyzer identities and promoted events, or a diagnostic when loading or execution fails.
    [[nodiscard]] static core::Result<LegacyAnalysisOutput> run(const ProjectConfig& config,
                                                                std::optional<legacy::AnalysisOptions> selected_options,
                                                                const core::CorrelationId& correlation,
                                                                telemetry::Span& span) {
        auto legacy_image = pe::PeLoader::load_file(config.primary_artifact.locator);
        if (!legacy_image) {
            span.fail("Legacy analyzer profile could not load the PE image");
            return std::unexpected(core::Error::make(core::DiagnosticCode::parse_failure,
                                                     "Legacy analyzer profile could not load the primary PE: " +
                                                         legacy_image.error().message));
        }
        legacy::AnalysisContext legacy_context(std::move(*legacy_image), config.sleigh_specification.string());
        if (selected_options)
            legacy_context.options() = std::move(*selected_options);
        else
            configure_complete_legacy_profile(legacy_context);
        legacy::AutoAnalysisManager legacy_manager(legacy_context);
        legacy_manager.register_builtin_analyzers();
        const auto legacy_result = legacy_manager.analyze();
        if (!legacy_result.completed || !legacy_result.errors.empty()) {
            span.fail("Legacy analyzer profile failed");
            telemetry::log(
                telemetry::Severity::error, "analysis", "Legacy analyzer profile failed",
                std::array{telemetry::Field{"recode.program.id", config.id.value()},
                           telemetry::Field{"recode.analysis.analyzer_count",
                                            static_cast<std::int64_t>(legacy_result.executed_analyzers.size())},
                           telemetry::Field{"recode.analysis.error_count",
                                            static_cast<std::int64_t>(legacy_result.errors.size())}});
            const auto details = std::accumulate(
                legacy_result.errors.begin(), legacy_result.errors.end(), std::string{},
                [](std::string left, const std::string& right) { return left.empty() ? right : left + "; " + right; });
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Complete legacy analyzer profile failed: " + details));
        }
        std::set<std::string> unique_legacy_analyzers(legacy_result.executed_analyzers.begin(),
                                                      legacy_result.executed_analyzers.end());
        if (!selected_options && unique_legacy_analyzers.size() != 34U) {
            span.fail("Legacy analyzer profile did not execute the complete analyzer set");
            telemetry::log(telemetry::Severity::error, "analysis", "Legacy analyzer profile was incomplete",
                           std::array{telemetry::Field{"recode.program.id", config.id.value()},
                                      telemetry::Field{"recode.analysis.analyzer_count",
                                                       static_cast<std::int64_t>(unique_legacy_analyzers.size())},
                                      telemetry::Field{"recode.analysis.expected_analyzer_count", std::int64_t{34}}});
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Complete legacy analyzer profile executed " +
                                                         std::to_string(unique_legacy_analyzers.size()) +
                                                         " unique analyzers; expected 34"));
        }
        if (config.promote_legacy_analysis) {
            // PE unwind entries start as one-byte placeholders; complete them only before publishing analyzer facts.
            std::vector<legacy::Address> incomplete_provider_entries;
            for (const auto& [entry, function] : legacy_context.functions())
                if (function.provider_end && function.body.size() == 1U)
                    incomplete_provider_entries.push_back(entry);
            std::size_t repaired_provider_function_count = 0;
            for (const auto entry : incomplete_provider_entries)
                repaired_provider_function_count += legacy_context.rebuild_function_body(entry) ? 1U : 0U;
            if (repaired_provider_function_count > 0) {
                span.attribute("recode.analysis.repaired_provider_function_count",
                               static_cast<std::int64_t>(repaired_provider_function_count));
                telemetry::log(
                    telemetry::Severity::debug, "analysis", "Rebuilt provider-bounded function bodies for promotion",
                    std::array{telemetry::Field{"recode.program.id", config.id.value()},
                               telemetry::Field{"recode.analysis.repaired_provider_function_count",
                                                static_cast<std::int64_t>(repaired_provider_function_count)}});
            }
        }
        std::vector<core::events::EventDraft> promoted_mutations;
        if (config.promote_legacy_analysis) {
            // Preserve legacy Listing/Function semantics by translating them into the durable event model.
            promoted_mutations.reserve(legacy_context.functions().size() + legacy_context.instructions().size());
            for (const auto& [entry, legacy_function] : legacy_context.functions()) {
                core::FunctionSnapshot function;
                function.key = core::FunctionKey{core::EntityId{core::make_identifier("function", entry)},
                                                 core::Address{core::AddressSpaceId{"ram"}, entry}};
                function.name = legacy_function.name.empty() ? "FUN_" + std::to_string(entry) : legacy_function.name;
                function.analysis_status = "analyzed";
                function.no_return = legacy_function.no_return;
                for (const auto& range : legacy_function.body_ranges)
                    function.body.add(core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, range.start},
                                                         core::Address{core::AddressSpaceId{"ram"}, range.end}});
                if (function.body.empty() && !legacy_function.body.empty())
                    function.body.add(
                        core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, *legacy_function.body.begin()},
                                           core::Address{core::AddressSpaceId{"ram"}, *legacy_function.body.rbegin()}});
                for (const auto instruction_start : legacy_function.instruction_starts)
                    function.instruction_starts.push_back(instruction_start);
                // Legacy successors name block starts; translate both edges to the same deterministic event IDs.
                std::map<std::uint64_t, core::EntityId> block_ids_by_start;
                for (std::size_t block_index = 0; block_index < legacy_function.blocks.size(); ++block_index) {
                    const auto& legacy_block = legacy_function.blocks[block_index];
                    const auto id =
                        core::EntityId{function.key.entity.value() + ".block." + std::to_string(block_index)};
                    block_ids_by_start.try_emplace(legacy_block.start, id);
                }
                for (std::size_t block_index = 0; block_index < legacy_function.blocks.size(); ++block_index) {
                    const auto& legacy_block = legacy_function.blocks[block_index];
                    core::BasicBlock block;
                    block.id = core::EntityId{function.key.entity.value() + ".block." + std::to_string(block_index)};
                    block.kind =
                        legacy_block.start == entry ? core::BasicBlockKind::entry : core::BasicBlockKind::normal;
                    block.ranges.add(core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, legacy_block.start},
                                                        core::Address{core::AddressSpaceId{"ram"}, legacy_block.end}});
                    for (const auto address : legacy_block.instructions)
                        block.instruction_starts.push_back(address);
                    for (const auto successor : legacy_block.successors)
                        if (const auto found = block_ids_by_start.find(successor); found != block_ids_by_start.end())
                            block.successors.push_back(found->second);
                    for (const auto predecessor : legacy_block.predecessors)
                        if (const auto found = block_ids_by_start.find(predecessor); found != block_ids_by_start.end())
                            block.predecessors.push_back(found->second);
                    if (block.successors.empty() && block.kind != core::BasicBlockKind::entry)
                        block.kind = core::BasicBlockKind::exit;
                    function.blocks.push_back(std::move(block));
                }
                if (!function.blocks.empty() && std::ranges::none_of(function.blocks, [](const auto& block) {
                        return block.kind == core::BasicBlockKind::entry;
                    }))
                    function.blocks.front().kind = core::BasicBlockKind::entry;
                if (!function.body.empty())
                    promoted_mutations.push_back(
                        core::events::function_state_changed(config.id, function, correlation, "legacy-analyzer"));
            }
            for (const auto& [address, record] : legacy_context.instructions()) {
                const auto native_address = core::Address{core::AddressSpaceId{"ram"}, address};
                auto instruction = core::materialize_decoded_instruction(record.instruction, native_address);
                instruction.provenance = "legacy-analyzer";
                promoted_mutations.push_back(core::events::listing_state_changed(config.id, instruction, correlation));
            }
        }
        return LegacyAnalysisOutput{legacy_result.executed_analyzers, std::move(promoted_mutations),
                                    unique_legacy_analyzers.size()};
    }

private:
    /// Enables the established 34-analyzer profile while disabling machine-specific PDB providers.
    /// @param context Legacy analysis providers and state captured for this analyzer run.
    static void configure_complete_legacy_profile(legacy::AnalysisContext& context) {
        auto& options = context.options();
        options.aggressive_instruction_finder = true;
        options.apply_data_archives = true;
        options.ascii_strings = true;
        options.call_convention_id = true;
        options.call_fixup_installer = true;
        options.condense_filler_bytes = true;
        options.constant_propagation = true;
        options.create_address_tables = true;
        options.data_reference = true;
        options.decompiler_parameter_id = true;
        options.decompiler_switch_analysis = true;
        options.demangler_microsoft = true;
        options.disassemble_entry_points = true;
        options.embedded_media = true;
        options.external_entry_references = true;
        options.function_id = true;
        options.function_start_search = true;
        options.non_returning_functions = true;
        options.known_non_returning_functions = true;
        options.discovered_non_returning_functions = true;
        options.reference = true;
        options.scalar_operand_references = true;
        options.shared_return_calls = true;
        options.stack = true;
        options.subroutine_references = true;
        options.variadic_function_signature_override = true;
        options.windows_pe_x86_propagate_external_parameters = true;
        options.windows_resource_reference = true;
        options.x86_constant_reference = true;
        options.pdb_msdia = false;
        options.pdb_universal = false;
        options.pdb_path.clear();
        options.address_table_alignment = 8U;
        options.address_table_minimum_entries = 4U;
        options.address_table_auto_label = true;
        options.create_stack_parameters = true;
        options.aggressive_minimum_functions = 20U;
        options.ascii_minimum_length = 5U;
        options.ascii_require_null_termination = true;
        options.ascii_end_alignment = 4U;
        options.filler_minimum_length = 1U;
        options.maximum_disassembly_instructions = 200000U;
        options.maximum_events = 300000U;
    }
};

} // namespace recode::runtime::project::analysis
