// Module purpose: This module loads the primary binary and commits initial facts through session callbacks, keeping
// seed ordering and image initialization out of session orchestration. Before body cutover it seeds whole compatibility
// snapshots; after cutover it retains metadata and exact-byte body candidates as separate event facts.
export module recode.runtime.project.loading.primary_binary_loader;

import analyzer;
import recode.core;
import recode.runtime.project.analysis.legacy_analysis_adapter;
import recode.runtime.project.config;
import recode.runtime.project.state;
import recode.observability.telemetry;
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
namespace telemetry = recode::observability::telemetry;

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
        span.attribute("recode.pe.input.artifact_id", config.primary_artifact.id.value());
        span.attribute("recode.pe.input.format",
                       config.primary_artifact.format.empty() ? "unknown" : config.primary_artifact.format);
        if (state.status == ProjectStatus::closed) {
            span.fail("Project is closed");
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        }
        state.status = ProjectStatus::loading;
        const auto correlation = core::CorrelationId{core::make_identifier("load", next_operation++)};
        auto loaded = loader.load(config.primary_artifact, config.load_options);
        if (!loaded) {
            state.status = ProjectStatus::failed;
            span.fail(loaded.error(), "pe_parse_load");
            return std::unexpected(loaded.error());
        }
        auto image = loader.open(config.primary_artifact.locator, config.load_options);
        if (!image) {
            state.status = ProjectStatus::failed;
            span.fail(image.error(), "pe_image_open");
            return std::unexpected(image.error());
        }
        // PE facts and the long-lived memory provider open the path separately; bind them only when both parses saw
        // the same bytes, otherwise initial symbols and the later decoder image could describe different binaries.
        const auto& provider_bytes = (*image)->parsed_image().file_bytes();
        const auto provider_digest = core::hypothesis_digest_hex(std::span<const std::uint8_t>{provider_bytes});
        if (provider_digest != loaded->artifact.sha256 ||
            static_cast<std::uint64_t>(provider_bytes.size()) != loaded->artifact.byte_size) {
            state.status = ProjectStatus::failed;
            const auto error = core::Error::make(
                core::DiagnosticCode::conflict,
                "The primary PE changed while its project image was being loaded",
                "Restore the pinned primary artifact bytes and retry opening the project.");
            span.fail(error, "source_identity_changed_during_load");
            return std::unexpected(error);
        }
        config.primary_artifact = loaded->artifact;
        span.attribute("recode.pe.input.artifact_digest", config.primary_artifact.sha256);
        span.attribute("recode.pe.input.byte_size_bytes",
                       static_cast<std::int64_t>(config.primary_artifact.byte_size));
        image_output = std::move(*image);
        architecture = std::make_shared<core::ArchitectureDescription>(loaded->architecture);
        span.attribute("recode.pe.processor.language_id", architecture->language_id);
        span.attribute("recode.pe.processor.compiler_spec_id", architecture->compiler_spec_id);
        span.attribute("recode.pe.processor.architecture_id", architecture->architecture_id);
        span.attribute("recode.pe.processor.pointer_size_bytes", static_cast<std::int64_t>(architecture->pointer_size));
        span.attribute("recode.pe.processor.big_endian", architecture->big_endian);
        std::vector<core::events::EventDraft> drafts;
        drafts.push_back(core::events::project_inputs_changed(config.id, config.primary_artifact, correlation));
        for (const auto& region : image_output->regions())
            drafts.push_back(core::events::memory_state_changed(config.id, region, correlation));
        for (const auto& symbol : loaded->exported_symbols)
            drafts.push_back(core::events::symbol_state_changed(config.id, symbol, correlation));
        for (const auto& symbol : loaded->imported_symbols)
            drafts.push_back(core::events::symbol_state_changed(config.id, symbol, correlation));
        telemetry::Span initial_commit_span{"project.load.initial_commit", telemetry::current_operation_id(),
                                            telemetry::SpanKind::internal, "project"};
        initial_commit_span.attribute("recode.event.count", static_cast<std::int64_t>(drafts.size()));
        if (const auto committed = commit(drafts, std::nullopt); !committed) {
            state.status = ProjectStatus::failed;
            initial_commit_span.fail(committed.error(), "initial_fact_commit");
            span.fail(committed.error(), "initial_fact_commit");
            return std::unexpected(committed.error());
        }
        initial_commit_span.result("committed");
        if (config.sleigh_specification.empty())
            config.sleigh_specification = std::filesystem::path(SLEIGH_RUNTIME_SPECIFICATION_DIR) / "x86-64.sla";
        telemetry::Span decoder_open_span{"project.load.decoder_open", telemetry::current_operation_id(),
                                           telemetry::SpanKind::internal, "sleigh"};
        // Keep the decoder identity useful for reproduction without exposing the machine-local SLA directory.
        const auto sla_filename = config.sleigh_specification.filename().string();
        decoder_open_span.attribute("recode.sleigh.sla_filename", sla_filename.empty() ? "unavailable" : sla_filename);
        decoder_open_span.attribute("recode.sleigh.language_id", architecture->language_id);
        decoder_open_span.attribute("recode.sleigh.compiler_spec_id", architecture->compiler_spec_id);
        auto decoder = sleigh_service::SleighService::open(config.sleigh_specification, worker_pool);
        if (!decoder) {
            decoder_open_span.fail(decoder.error(), "decoder_acquisition");
            span.fail(decoder.error(), "decoder_acquisition");
            return std::unexpected(decoder.error());
        }
        decoder_output = std::move(*decoder);
        decoder_open_span.result("opened");
        telemetry::Span entry_resolve_span{"project.load.entry_resolve", telemetry::current_operation_id(),
                                           telemetry::SpanKind::internal, "pe_loader"};
        auto entry = image_output->entry_point();
        if (!entry) {
            entry_resolve_span.fail(entry.error(), "entry_point_resolution");
            span.fail(entry.error(), "entry_point_resolution");
            return std::unexpected(entry.error());
        }
        entry_resolve_span.attribute("recode.decode.entry", core::format_address(*entry));
        entry_resolve_span.result("resolved");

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
        std::size_t entry_seed_attempted{};
        std::size_t export_seed_attempted{};
        std::size_t entry_seed_accepted{};
        std::size_t export_seed_accepted{};
        std::size_t skipped_non_executable{};
        std::size_t skipped_duplicate{};
        std::size_t skipped_empty_decode{};
        std::size_t skipped_empty_body{};
        std::size_t skipped_invalid_instruction{};
        std::string skipped_seed_samples;
        std::size_t skipped_seed_sample_count{};
        std::size_t skipped_seed_samples_suppressed{};
        constexpr std::size_t maximum_skipped_seed_samples = 12U;
        const auto record_seed_skip = [&](std::string_view source, std::string_view reason,
                                          const core::Address& address) {
            if (!telemetry::enabled(telemetry::Severity::trace, "project"))
                return;
            if (skipped_seed_sample_count >= maximum_skipped_seed_samples) {
                ++skipped_seed_samples_suppressed;
                return;
            }
            if (!skipped_seed_samples.empty())
                skipped_seed_samples.push_back(';');
            skipped_seed_samples.append(source);
            skipped_seed_samples.push_back(':');
            skipped_seed_samples.append(reason);
            skipped_seed_samples.push_back(':');
            skipped_seed_samples.append(core::format_address(address));
            ++skipped_seed_sample_count;
        };
        // Each executable PE export is a deterministic seed; duplicate RVAs are
        // intentionally coalesced before event creation.
        const auto add_seed = [&](core::Address address, std::string name, std::string_view source) -> core::Result<void> {
            if (source == "entry")
                ++entry_seed_attempted;
            else
                ++export_seed_attempted;
            if (!image_output->is_executable(address)) {
                ++skipped_non_executable;
                record_seed_skip(source, "non_executable", address);
                return {};
            }
            if (!seed_addresses.insert(address).second) {
                ++skipped_duplicate;
                record_seed_skip(source, "duplicate_address", address);
                return {};
            }
            const auto next_boundary = function_boundaries.upper_bound(address);
            auto body =
                decode_entry(address, correlation,
                             next_boundary == function_boundaries.end() ? std::nullopt
                                                                        : std::optional<core::Address>{*next_boundary});
            if (!body) {
                span.fail(body.error(), "seed_decode");
                return std::unexpected(body.error());
            }
            if (body->instructions.empty()) {
                ++skipped_empty_decode;
                record_seed_skip(source, "no_decoded_instructions", address);
                return {};
            }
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
                    instruction.length > std::numeric_limits<std::uint64_t>::max() - instruction.key.address.offset) {
                    ++skipped_invalid_instruction;
                    continue;
                }
                function.instruction_starts.push_back(instruction.key.address.offset);
                const auto end = instruction.key.address.offset + instruction.length - 1;
                function.body.add(
                    core::AddressRange{instruction.key.address, core::Address{instruction.key.address.space, end}});
                decoded_instructions.push_back(instruction);
            }
            if (function.body.empty()) {
                ++skipped_empty_body;
                record_seed_skip(source, "no_valid_body_ranges", address);
                return {};
            }
            // Entry/export decoding already knows branch targets, so persist its CFG before optional analyzers run.
            function.blocks = core::build_basic_blocks(function, decoded_instructions);
            seeds.push_back(FunctionSeed{std::move(function), std::move(*body)});
            if (source == "entry")
                ++entry_seed_accepted;
            else
                ++export_seed_accepted;
            return {};
        };

        std::string entry_name = "entry";
        for (const auto& symbol : loaded->exported_symbols)
            if (symbol.address && symbol.address->offset == entry->offset && !symbol.name.empty())
                entry_name = symbol.name;
        telemetry::Span seed_span{"project.load.seed_decode", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "project"};
        if (const auto seeded = add_seed(*entry, std::move(entry_name), "entry"); !seeded) {
            state.status = ProjectStatus::failed;
            seed_span.fail(seeded.error(), "entry_seed_decode");
            span.fail(seeded.error(), "entry_seed_decode");
            return std::unexpected(seeded.error());
        }
        for (const auto& symbol : loaded->exported_symbols)
            if (symbol.address && !symbol.name.empty())
                if (const auto seeded = add_seed(*symbol.address, symbol.name, "export"); !seeded) {
                    state.status = ProjectStatus::failed;
                    seed_span.fail(seeded.error(), "export_seed_decode");
                    span.fail(seeded.error(), "export_seed_decode");
                    return std::unexpected(seeded.error());
                }
        seed_span.attribute("recode.function.seed.attempted_entry_count",
                            static_cast<std::int64_t>(entry_seed_attempted));
        seed_span.attribute("recode.function.seed.accepted_entry_count",
                            static_cast<std::int64_t>(entry_seed_accepted));
        seed_span.attribute("recode.function.seed.attempted_export_count",
                            static_cast<std::int64_t>(export_seed_attempted));
        seed_span.attribute("recode.function.seed.accepted_export_count",
                            static_cast<std::int64_t>(export_seed_accepted));
        seed_span.attribute("recode.function.seed.skipped_non_executable_count",
                            static_cast<std::int64_t>(skipped_non_executable));
        seed_span.attribute("recode.function.seed.skipped_duplicate_count",
                            static_cast<std::int64_t>(skipped_duplicate));
        seed_span.attribute("recode.function.seed.skipped_empty_decode_count",
                            static_cast<std::int64_t>(skipped_empty_decode));
        seed_span.attribute("recode.function.seed.skipped_empty_body_count",
                            static_cast<std::int64_t>(skipped_empty_body));
        seed_span.attribute("recode.function.seed.skipped_invalid_instruction_count",
                            static_cast<std::int64_t>(skipped_invalid_instruction));
        seed_span.result(seeds.empty() ? "no_accepted_seeds" : "seeds_ready");
        telemetry::log(telemetry::Severity::debug, "project", "Primary binary function seed summary",
                       std::array{telemetry::Field{"recode.program.id", config.id.value()},
                                  telemetry::Field{"recode.function.seed.attempted_entry_count",
                                                   static_cast<std::int64_t>(entry_seed_attempted)},
                                  telemetry::Field{"recode.function.seed.accepted_entry_count",
                                                   static_cast<std::int64_t>(entry_seed_accepted)},
                                  telemetry::Field{"recode.function.seed.attempted_export_count",
                                                   static_cast<std::int64_t>(export_seed_attempted)},
                                  telemetry::Field{"recode.function.seed.accepted_export_count",
                                                   static_cast<std::int64_t>(export_seed_accepted)},
                                  telemetry::Field{"recode.function.seed.skipped_non_executable_count",
                                                   static_cast<std::int64_t>(skipped_non_executable)},
                                  telemetry::Field{"recode.function.seed.skipped_duplicate_count",
                                                   static_cast<std::int64_t>(skipped_duplicate)},
                                  telemetry::Field{"recode.function.seed.skipped_empty_decode_count",
                                                   static_cast<std::int64_t>(skipped_empty_decode)},
                                  telemetry::Field{"recode.function.seed.skipped_empty_body_count",
                                                   static_cast<std::int64_t>(skipped_empty_body)},
                                  telemetry::Field{"recode.function.seed.skipped_invalid_instruction_count",
                                                   static_cast<std::int64_t>(skipped_invalid_instruction)}});
        telemetry::log(telemetry::Severity::trace, "project", "Skipped binary function seed samples",
                       std::array{telemetry::Field{"recode.function.seed.skip_samples",
                                                   std::move(skipped_seed_samples)},
                                  telemetry::Field{"recode.function.seed.skip_sample_limit",
                                                   static_cast<std::int64_t>(maximum_skipped_seed_samples)},
                                  telemetry::Field{"recode.function.seed.skip_samples_suppressed",
                                                   static_cast<std::int64_t>(skipped_seed_samples_suppressed)}});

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
            telemetry::Span listing_commit_span{"project.load.listing_commit", telemetry::current_operation_id(),
                                                 telemetry::SpanKind::internal, "project"};
            listing_commit_span.attribute("recode.event.count", static_cast<std::int64_t>(listing.size()));
            if (const auto committed = commit(listing, std::nullopt); !committed) {
                listing_commit_span.fail(committed.error(), "listing_publication");
                span.fail(committed.error(), "listing_publication");
                return std::unexpected(committed.error());
            }
            listing_commit_span.result("committed");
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
