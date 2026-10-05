// Module purpose: This module loads the primary binary and commits initial facts through session callbacks, keeping
// seed ordering and image initialization out of session orchestration. Before body cutover it seeds whole compatibility
// snapshots; after cutover it retains metadata and exact-byte body candidates as separate event facts.
export module recode.runtime.project.loading.primary_binary_loader;

import analyzer;
import recode.core;
import recode.runtime.project.analysis.legacy_analysis_adapter;
import recode.runtime.project.config;
import recode.runtime.project.state;
import recode.runtime.telemetry;
import recode.runtime.projections.software_model;
import recode.runtime.workers.pool;
import recode.service.decompiler;
import recode.service.pe_loader;
import recode.service.sleigh;
import std;

export namespace recode::runtime::project::loading {

namespace core = recode::core;
namespace legacy = recode::analyzer;
namespace pe_service = recode::services::pe_loader;
namespace sleigh_service = recode::services::sleigh;
namespace decompiler_service = recode::services::decompiler;
namespace runtime_workers = recode::runtime::workers;
namespace project_projections = recode::runtime::projections;
namespace telemetry = recode::runtime::telemetry;

/// Owns the load-to-seed algorithm while borrowing project state, service handles, and commit/decode callbacks.
/// The caller retains the project mutation lock and owns every referenced object for the complete call.
class PrimaryBinaryLoader final {
public:
    /// Loads PE facts, initializes decoding, seeds the entry point and exports, then returns the stable load summary.
    /// @param config Mutable project configuration, including the resolved Sleigh specification path.
    /// @param state Project lifecycle status and revision updated by load failures and commits.
    /// @param next_operation Monotonic sequence used to create this session's event correlation identity.
    /// @param loader PE service that validates the artifact and opens the immutable memory image.
    /// @param worker_pool Shared worker pool borrowed by the decoder and decompiler services.
    /// @param image_output Receives the opened PE image used by decoding and later project providers.
    /// @param decoder_output Receives the initialized Sleigh decoder used by later project operations.
    /// @param decompiler Receives the decompiler service after at least one function seed commits.
    /// @param architecture Receives the architecture snapshot derived from the loaded image.
    /// @param projection Current query projection shared with the newly created decompiler service.
    /// @param span Active project-load span used for bounded lifecycle results and attributes.
    /// @param commit Callback that appends/applies event drafts through the ProjectSession commit lane.
    /// @param decode_entry Callback that decodes an entry window using the session's canonical decoder path.
    /// @return The committed revision and PE/decode summary, or the first project/service diagnostic.
    template <typename Commit, typename DecodeEntry>
    [[nodiscard]] static core::Result<LoadSummary>
    load(ProjectConfig& config, ProjectState& state, std::uint64_t& next_operation, pe_service::PeLoaderService& loader,
         const std::shared_ptr<runtime_workers::WorkerPool>& worker_pool,
         std::shared_ptr<pe_service::PeImage>& image_output,
         std::shared_ptr<sleigh_service::SleighService>& decoder_output,
         std::shared_ptr<decompiler_service::DecompilerService>& decompiler,
         std::shared_ptr<const core::ArchitectureDescription>& architecture,
         const std::shared_ptr<project_projections::SoftwareModelProjection>& projection, telemetry::Span& span,
         Commit&& commit, DecodeEntry&& decode_entry) {
        if (state.status == ProjectStatus::closed) {
            span.fail("Project is closed");
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        }
        state.status = ProjectStatus::loading;
        const auto correlation = core::CorrelationId{core::make_identifier("load", next_operation++)};
        auto loaded = loader.load(config.primary_artifact, config.load_options);
        if (!loaded) {
            state.status = ProjectStatus::failed;
            span.fail("PE load failed");
            return std::unexpected(loaded.error());
        }
        auto image = loader.open(config.primary_artifact.locator, config.load_options);
        if (!image) {
            state.status = ProjectStatus::failed;
            span.fail("PE image open failed");
            return std::unexpected(image.error());
        }
        image_output = std::move(*image);
        architecture = std::make_shared<core::ArchitectureDescription>(loaded->architecture);
        std::vector<core::events::EventDraft> drafts;
        drafts.push_back(core::events::project_inputs_changed(config.id, config.primary_artifact, correlation));
        for (const auto& region : image_output->regions())
            drafts.push_back(core::events::memory_state_changed(config.id, region, correlation));
        for (const auto& symbol : loaded->exported_symbols)
            drafts.push_back(core::events::symbol_state_changed(config.id, symbol, correlation));
        for (const auto& symbol : loaded->imported_symbols)
            drafts.push_back(core::events::symbol_state_changed(config.id, symbol, correlation));
        if (const auto committed = commit(drafts, std::nullopt); !committed) {
            state.status = ProjectStatus::failed;
            span.fail("Initial project facts could not be committed");
            return std::unexpected(committed.error());
        }
        if (config.sleigh_specification.empty())
            config.sleigh_specification = std::filesystem::path(SLEIGH_RUNTIME_SPECIFICATION_DIR) / "x86-64.sla";
        auto decoder = sleigh_service::SleighService::open(config.sleigh_specification, worker_pool);
        if (!decoder) {
            span.fail("Sleigh specification could not be loaded");
            return std::unexpected(decoder.error());
        }
        decoder_output = std::move(*decoder);
        auto entry = image_output->entry_point();
        if (!entry) {
            span.fail("PE entry point could not be resolved");
            return std::unexpected(entry.error());
        }

        /// Couples one PE export-derived function snapshot with its bounded decode batch.
        struct FunctionSeed {
            /// Function identity or snapshot to which this value applies.
            core::FunctionSnapshot function;
            /// The body associated with this function seed.
            core::contracts::DecodeBatchResult body;
        };
        std::vector<FunctionSeed> seeds;
        std::set<core::Address> function_boundaries{*entry};
        for (const auto& symbol : loaded->exported_symbols)
            if (symbol.address && image_output->is_executable(*symbol.address))
                function_boundaries.insert(*symbol.address);
        std::set<core::Address> seed_addresses;
        // Each executable PE export is a deterministic seed; duplicate RVAs are
        // intentionally coalesced before event creation.
        const auto add_seed = [&](core::Address address, std::string name) -> core::Result<void> {
            if (!image_output->is_executable(address) || !seed_addresses.insert(address).second)
                return {};
            const auto next_boundary = function_boundaries.upper_bound(address);
            auto body =
                decode_entry(address, correlation,
                             next_boundary == function_boundaries.end() ? std::nullopt
                                                                        : std::optional<core::Address>{*next_boundary});
            if (!body)
                return std::unexpected(body.error());
            if (body->instructions.empty())
                return {};
            core::FunctionSnapshot function;
            function.key =
                core::FunctionKey{core::EntityId{core::make_identifier("function", address.offset)}, address};
            function.name = std::move(name);
            function.analysis_status = "decoded";
            function.instruction_starts.reserve(body->instructions.size());
            std::vector<core::Instruction> decoded_instructions;
            decoded_instructions.reserve(body->instructions.size());
            for (const auto& decoded_instruction : body->instructions) {
                const auto instruction = core::materialize_decoded_instruction(
                    decoded_instruction, core::Address{address.space, decoded_instruction.address});
                if (instruction.length == 0 ||
                    instruction.length > std::numeric_limits<std::uint64_t>::max() - instruction.key.address.offset)
                    continue;
                function.instruction_starts.push_back(instruction.key.address.offset);
                const auto end = instruction.key.address.offset + instruction.length - 1;
                function.body.add(
                    core::AddressRange{instruction.key.address, core::Address{instruction.key.address.space, end}});
                decoded_instructions.push_back(instruction);
            }
            if (function.body.empty())
                return {};
            // Entry/export decoding already knows branch targets, so persist its CFG before optional analyzers run.
            function.blocks = core::build_basic_blocks(function, decoded_instructions);
            seeds.push_back(FunctionSeed{std::move(function), std::move(*body)});
            return {};
        };

        std::string entry_name = "entry";
        for (const auto& symbol : loaded->exported_symbols)
            if (symbol.address && symbol.address->offset == entry->offset && !symbol.name.empty())
                entry_name = symbol.name;
        if (const auto seeded = add_seed(*entry, std::move(entry_name)); !seeded) {
            state.status = ProjectStatus::failed;
            span.fail("PE entry-point decode failed");
            return std::unexpected(seeded.error());
        }
        for (const auto& symbol : loaded->exported_symbols)
            if (symbol.address && !symbol.name.empty())
                if (const auto seeded = add_seed(*symbol.address, symbol.name); !seeded) {
                    state.status = ProjectStatus::failed;
                    span.fail("Exported-function decode failed");
                    return std::unexpected(seeded.error());
                }

        if (!seeds.empty()) {
            std::vector<core::events::EventDraft> listing;
            std::vector<legacy::FunctionCandidateProposal> body_proposals;
            std::set<core::Address> materialized_addresses;
            std::size_t decoded_instructions{};
            const auto artifact_key = config.primary_artifact.sha256.empty()
                                          ? config.id.value() + ":" + config.primary_artifact.id.value()
                                          : config.primary_artifact.sha256;
            const bool hypothesis_body_authority =
                projection->semantic_authority(artifact_key, core::contracts::SemanticKind::function_body) ==
                core::contracts::SemanticAuthority::hypothesis;
            for (auto& seed : seeds) {
                decoded_instructions += seed.body.instructions.size();
                std::vector<legacy::AddressRange> body_ranges;
                body_ranges.reserve(seed.function.body.ranges().size());
                for (const auto& range : seed.function.body.ranges())
                    body_ranges.push_back(legacy::AddressRange{range.start.offset, range.end.offset});
                std::vector<core::FunctionInstructionEvidence> instruction_evidence;
                instruction_evidence.reserve(seed.function.instruction_starts.size());
                for (const auto& decoded_instruction : seed.body.instructions) {
                    const auto instruction = core::materialize_decoded_instruction(
                        decoded_instruction, core::Address{seed.function.key.entry.space, decoded_instruction.address});
                    if (instruction.length == 0)
                        continue;
                    if (hypothesis_body_authority && instruction.bytes.size() == instruction.length)
                        instruction_evidence.push_back(core::FunctionInstructionEvidence{instruction.key.address.offset,
                                                                                         instruction.bytes.values()});
                    if (!materialized_addresses.insert(instruction.key.address).second)
                        continue;
                    listing.push_back(core::events::listing_state_changed(config.id, instruction, correlation));
                }
                if (hypothesis_body_authority) {
                    body_proposals.push_back(legacy::FunctionCandidateProposal{
                        seed.function.key.entry.offset, seed.function.name, std::move(body_ranges),
                        seed.function.instruction_starts, "sleigh-primary-loader.v1", "sleigh-decoded-listing.v1",
                        std::move(instruction_evidence)});
                    listing.push_back(
                        core::events::function_metadata_changed(config.id, seed.function, correlation, "sleigh"));
                } else {
                    listing.push_back(
                        core::events::function_state_changed(config.id, seed.function, correlation, "sleigh"));
                }
            }
            if (hypothesis_body_authority) {
                const auto candidate_events =
                    analysis::LegacyAnalysisAdapter::candidate_events(config, body_proposals, correlation);
                if (!candidate_events) {
                    state.status = ProjectStatus::failed;
                    span.fail("Post-cut primary-binary function bodies could not be encoded as candidates");
                    return std::unexpected(candidate_events.error());
                }
                listing.insert(listing.end(), candidate_events->begin(), candidate_events->end());
            }
            if (const auto committed = commit(listing, std::nullopt); !committed) {
                span.fail("Decoded project facts could not be committed");
                return std::unexpected(committed.error());
            }
            decompiler = std::make_shared<decompiler_service::DecompilerService>(config.sleigh_specification,
                                                                                 projection, image_output, worker_pool);
            state.status = ProjectStatus::ready;
            span.attribute("recode.pe.region_count", static_cast<std::int64_t>(image_output->regions().size()));
            span.attribute("recode.sleigh.instruction_count", static_cast<std::int64_t>(decoded_instructions));
            span.attribute("recode.function.seed_count", static_cast<std::int64_t>(seeds.size()));
            span.result("ok");
            telemetry::log(
                telemetry::Severity::info, "project", "Primary binary loaded",
                std::array{telemetry::Field{"recode.program.id", config.id.value()},
                           telemetry::Field{"recode.pe.region_count",
                                            static_cast<std::int64_t>(image_output->regions().size())},
                           telemetry::Field{"recode.function.seed_count", static_cast<std::int64_t>(seeds.size())},
                           telemetry::Field{"recode.sleigh.instruction_count",
                                            static_cast<std::int64_t>(decoded_instructions)}});
            return LoadSummary{state.revision,
                               image_output->regions().size(),
                               image_output->parsed_image().optional_header().image_base,
                               decoded_instructions,
                               seeds.front().function.key,
                               {}};
        }
        state.status = ProjectStatus::ready;
        span.attribute("recode.pe.region_count", static_cast<std::int64_t>(image_output->regions().size()));
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "project", "Primary binary loaded without function seeds",
                       std::array{telemetry::Field{"recode.program.id", config.id.value()},
                                  telemetry::Field{"recode.pe.region_count",
                                                   static_cast<std::int64_t>(image_output->regions().size())},
                                  telemetry::Field{"recode.function.seed_count", std::int64_t{0}}});
        return LoadSummary{state.revision,
                           image_output->regions().size(),
                           image_output->parsed_image().optional_header().image_base,
                           0,
                           std::nullopt,
                           {}};
    }
};

} // namespace recode::runtime::project::loading
