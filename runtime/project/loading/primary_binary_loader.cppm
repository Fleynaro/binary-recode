// Module purpose: This module loads the primary binary and commits initial facts through session callbacks, keeping
// seed ordering and image initialization out of session orchestration. Before body cutover it seeds whole compatibility
// snapshots; after cutover it retains metadata and exact-byte body candidates as separate event facts.
export module recode.runtime.project.loading.primary_binary_loader;

import analyzer;
import recode.core;
import recode.runtime.project.analysis.legacy_analysis_adapter;
import recode.runtime.project.config;
import recode.runtime.project.input_manifest;
import recode.runtime.project.state;
import recode.observability.telemetry;
import recode.runtime.projections.software_model;
import recode.runtime.storage.listing.instruction_chunk;
import recode.runtime.storage.listing.instruction_chunk_publisher;
import recode.runtime.storage.objects.store;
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
namespace project_projections = recode::runtime::projections;
namespace telemetry = recode::observability::telemetry;
namespace listing = recode::runtime::storage::listing;
namespace storage_objects = recode::runtime::storage::objects;

/// Owns the load-to-seed algorithm while borrowing project state, service handles, and commit/decode callbacks.
/// The caller retains the project mutation lock and owns every referenced object for the complete call.
class PrimaryBinaryLoader final {
public:
    /// Loads PE facts, initializes decoding, seeds the entry point and exports, then returns the stable load summary.
    /// @param config Mutable project configuration, including the resolved Sleigh specification path.
    /// @param state Project lifecycle status and revision updated by load failures and commits.
    /// @param next_operation Monotonic sequence used to create this session's event correlation identity.
    /// @param loader PE service that validates the artifact and opens the immutable memory image.
    /// @param image_output Receives the opened PE image used by decoding and later project providers.
    /// @param decoder_output Receives the initialized Sleigh decoder used by later project operations.
    /// @param decompiler Receives the decompiler service after at least one function seed commits.
    /// @param architecture Receives the architecture snapshot derived from the loaded image.
    /// @param projection Current query projection shared with the newly created decompiler service.
    /// @param span Active project-load span used for bounded lifecycle results and attributes.
    /// @param object_store Project object store used to publish each chunk before its event is committed.
    /// @param commit Callback that appends/applies event drafts through the ProjectSession commit lane.
    /// @param decode_entry Callback that decodes an entry window using the session's canonical decoder path.
    /// @return The committed revision and PE/decode summary, or the first project/service diagnostic.
    template <typename Commit, typename DecodeEntry>
    [[nodiscard]] static core::Result<LoadSummary>
    load(ProjectConfig& config, ProjectState& state, std::uint64_t& next_operation, pe_service::PeLoaderService& loader,
         std::shared_ptr<pe_service::PeImage>& image_output,
         std::shared_ptr<sleigh_service::SleighService>& decoder_output,
         std::shared_ptr<decompiler_service::DecompilerService>& decompiler,
         std::shared_ptr<const core::ArchitectureDescription>& architecture,
         const std::shared_ptr<project_projections::SoftwareModelProjection>& projection, telemetry::Span& span,
         const std::shared_ptr<storage_objects::ObjectStore>& object_store, Commit&& commit, DecodeEntry&& decode_entry) {
        span.attribute("recode.pe.input.artifact_id", config.primary_artifact.id.value());
        span.attribute("recode.pe.input.format",
                       config.primary_artifact.format.empty() ? "unknown" : config.primary_artifact.format);
        if (state.status == ProjectStatus::closed) {
            span.fail("Project is closed");
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        }
        auto prepared_input = InputArtifactManifestStore::prepare(config.directory, config.primary_artifact);
        if (!prepared_input) {
            state.status = ProjectStatus::failed;
            span.fail(prepared_input.error(), "prepare_pinned_input");
            return std::unexpected(prepared_input.error());
        }
        // The descriptor locator remains provenance; only this private loader copy points at verified project bytes.
        auto resolved_artifact = config.primary_artifact;
        resolved_artifact.locator = prepared_input->resolved_path.string();
        config.primary_artifact_content_location = prepared_input->resolved_path;
        state.status = ProjectStatus::loading;
        const auto correlation = core::CorrelationId{core::make_identifier("load", next_operation++)};
        auto loaded = loader.load(resolved_artifact, config.load_options);
        if (!loaded) {
            state.status = ProjectStatus::failed;
            span.fail(loaded.error(), "pe_parse_load");
            return std::unexpected(loaded.error());
        }
        auto image = loader.open(prepared_input->resolved_path, config.load_options);
        if (!image) {
            state.status = ProjectStatus::failed;
            span.fail(image.error(), "pe_image_open");
            return std::unexpected(image.error());
        }
        // PE facts and the long-lived memory provider open the path separately; bind them only when both parses saw
        // the same bytes, otherwise initial symbols and the later decoder image could describe different binaries.
        const auto& provider_bytes = (*image)->parsed_image().file_bytes();
        const auto provider_digest = core::sha256_digest_hex(std::span<const std::uint8_t>{provider_bytes});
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
        if (const auto recorded = InputArtifactManifestStore::record_loaded_image(
                *prepared_input, config.load_options, (*image)->parsed_image());
            !recorded) {
            state.status = ProjectStatus::failed;
            span.fail(recorded.error(), "record_pinned_input_mapping");
            return std::unexpected(recorded.error());
        }
        // Preserve the original path in project history while updating only the digest facts established by parsing.
        config.primary_artifact.byte_size = loaded->artifact.byte_size;
        config.primary_artifact.sha256 = loaded->artifact.sha256;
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
        std::size_t reused_existing_memory_region_count{};
        std::size_t reused_existing_memory_fragment_count{};
        std::size_t upgraded_existing_memory_header_count{};
        for (auto region : image_output->regions()) {
            if (region.initialized) {
                if (region.range.end.offset < region.range.start.offset ||
                    region.range.end.offset - region.range.start.offset ==
                        std::numeric_limits<std::uint64_t>::max()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Mapped PE memory region length is not representable");
                    state.status = ProjectStatus::failed;
                    span.fail(error, "validate_memory_region_length");
                    return std::unexpected(error);
                }
                const auto length = region.range.end.offset - region.range.start.offset + 1U;
                if (length > std::numeric_limits<std::size_t>::max()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Mapped PE memory region exceeds the addressable object range");
                    state.status = ProjectStatus::failed;
                    span.fail(error, "validate_memory_region_length");
                    return std::unexpected(error);
                }
                const auto bytes = image_output->parsed_image().read_memory_window(region.range.start.offset, length);
                if (!bytes || bytes->size() != static_cast<std::size_t>(length)) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::io_failure,
                        bytes ? "Mapped PE region returned an incomplete memory window" : bytes.error().message);
                    state.status = ProjectStatus::failed;
                    span.fail(error, "read_memory_region_bytes");
                    return std::unexpected(error);
                }
                std::optional<std::string> region_content_digest;
                const auto content_digest = [&]() -> const std::string& {
                    if (!region_content_digest)
                        region_content_digest = core::sha256_digest_hex(std::span<const std::uint8_t>{*bytes});
                    return *region_content_digest;
                };

                // A reopened migrated project may already have this exact region under the importer-owned identity.
                // Reuse that canonical mapping when its bytes and address metadata match instead of publishing a second
                // overlapping PE-loader row. The bounded indexed lookup keeps this check independent of project size.
                if (projection) {
                    const auto existing = projection->memory_region_at(region.range.start);
                    if (!existing) {
                        state.status = ProjectStatus::failed;
                        span.fail(existing.error(), "existing_memory_region_lookup");
                        return std::unexpected(existing.error());
                    }
                    if (*existing) {
                        const auto& mapped = **existing;
                        const bool same_mapping_facts =
                            mapped.range == region.range && mapped.name == region.name &&
                            mapped.permissions.readable == region.permissions.readable &&
                            mapped.permissions.writable == region.permissions.writable &&
                            mapped.permissions.executable == region.permissions.executable &&
                            mapped.initialized == region.initialized && mapped.headers == region.headers &&
                            mapped.file_backed == region.file_backed &&
                            mapped.artifact_range == region.artifact_range &&
                            mapped.artifact_range_state == region.artifact_range_state &&
                            mapped.content_object_namespace == "project-memory" &&
                            mapped.content_object_schema_version == 1U &&
                            mapped.content_object_byte_length == length;
                        const bool same_mapping =
                            same_mapping_facts && mapped.content_object_id == content_digest();
                        if (same_mapping) {
                            ++reused_existing_memory_region_count;
                            continue;
                        }
                    }

                    // GZF can represent one PE section as adjacent imported fragments (for example, two .data
                    // windows), while the PE loader sees the section as one larger range. Reuse a complete fragment
                    // cover only after checking the mapped bytes against the just-loaded PE section in bounded chunks.
                    // This keeps the imported SQLite mapping authoritative without publishing a partially overlapping
                    // PE row. Real byte/permission conflicts remain errors.
                    const auto existing_regions = projection->memory_regions_in_range(region.range, 512U);
                    if (!existing_regions) {
                        state.status = ProjectStatus::failed;
                        span.fail(existing_regions.error(), "existing_memory_region_range_lookup");
                        return std::unexpected(existing_regions.error());
                    }
                    const auto is_overlap = [&](const core::MemoryRegion& mapped) {
                        return mapped.range.start.space == region.range.start.space &&
                               mapped.range.start.offset <= region.range.end.offset &&
                               mapped.range.end.offset >= region.range.start.offset;
                    };
                    bool found_overlap{};
                    bool equivalent_full_cover = !existing_regions->empty();
                    std::size_t equivalent_fragment_count{};
                    auto next_uncovered = region.range.start.offset;
                    bool coverage_reaches_end{};
                    for (const auto& mapped : *existing_regions) {
                        if (!is_overlap(mapped))
                            continue;
                        found_overlap = true;
                        const bool mapped_length_valid =
                            mapped.range.end.offset >= mapped.range.start.offset &&
                            mapped.range.end.offset - mapped.range.start.offset !=
                                std::numeric_limits<std::uint64_t>::max() &&
                            mapped.content_object_byte_length ==
                                mapped.range.end.offset - mapped.range.start.offset + 1U;
                        if (mapped.range.start.offset > next_uncovered ||
                            mapped.name != region.name ||
                            mapped.permissions.readable != region.permissions.readable ||
                            mapped.permissions.writable != region.permissions.writable ||
                            mapped.permissions.executable != region.permissions.executable ||
                            mapped.initialized != region.initialized ||
                            (mapped.headers != region.headers &&
                             !(mapped.range == region.range && region.headers && !mapped.headers)) ||
                            mapped.content_object_namespace != "project-memory" ||
                            mapped.content_object_schema_version != 1U ||
                            !mapped_length_valid ||
                            mapped.content_object_id.empty()) {
                            equivalent_full_cover = false;
                            break;
                        }

                        const auto overlap_start = std::max(next_uncovered, mapped.range.start.offset);
                        const auto overlap_end = std::min(region.range.end.offset, mapped.range.end.offset);
                        const storage_objects::ObjectReference mapped_object{
                            storage_objects::ObjectId{mapped.content_object_id},
                            mapped.content_object_namespace,
                            mapped.content_object_schema_version,
                            mapped.content_object_byte_length};
                        constexpr std::uint64_t comparison_chunk_bytes{64U * 1024U};
                        auto compare_address = overlap_start;
                        for (;;) {
                            const auto remaining = overlap_end - compare_address + 1U;
                            const auto chunk_length = std::min(remaining, comparison_chunk_bytes);
                            const auto mapped_offset = compare_address - mapped.range.start.offset;
                            const auto pe_offset = compare_address - region.range.start.offset;
                            const auto existing_bytes =
                                object_store->read_range(mapped_object, mapped_offset, chunk_length);
                            if (!existing_bytes) {
                                state.status = ProjectStatus::failed;
                                span.fail(existing_bytes.error(), "verify_existing_memory_fragment");
                                return std::unexpected(existing_bytes.error());
                            }
                            const auto pe_byte_offset = static_cast<std::size_t>(pe_offset);
                            const auto pe_byte_count = static_cast<std::size_t>(chunk_length);
                            if (pe_byte_offset > bytes->size() ||
                                pe_byte_count > bytes->size() - pe_byte_offset ||
                                existing_bytes->size() != chunk_length ||
                                !std::ranges::equal(*existing_bytes,
                                                    std::span<const std::uint8_t>{*bytes}.subspan(
                                                        pe_byte_offset, pe_byte_count),
                                                    [](char left, std::uint8_t right) {
                                                        return static_cast<std::uint8_t>(
                                                                   static_cast<unsigned char>(left)) == right;
                                                    })) {
                                equivalent_full_cover = false;
                                break;
                            }
                            if (chunk_length == remaining)
                                break;
                            compare_address += chunk_length;
                        }
                        if (!equivalent_full_cover)
                            break;
                        ++equivalent_fragment_count;
                        if (overlap_end == region.range.end.offset) {
                            coverage_reaches_end = true;
                            break;
                        }
                        next_uncovered = overlap_end + 1U;
                    }
                    const bool fully_covered = equivalent_full_cover && found_overlap &&
                                               equivalent_fragment_count > 0U && coverage_reaches_end;
                    const bool header_flags_match = std::ranges::all_of(
                        *existing_regions, [&](const core::MemoryRegion& mapped) {
                            return !is_overlap(mapped) || mapped.headers == region.headers;
                        });
                    bool exact_header_upgrade{};
                    if (fully_covered && existing_regions->size() == 1U && equivalent_fragment_count == 1U) {
                        const auto& mapped = existing_regions->front();
                        exact_header_upgrade =
                            mapped.range == region.range && region.headers && !mapped.headers &&
                            mapped.name == region.name &&
                            mapped.permissions.readable == region.permissions.readable &&
                            mapped.permissions.writable == region.permissions.writable &&
                            mapped.permissions.executable == region.permissions.executable &&
                            mapped.initialized == region.initialized && mapped.file_backed == region.file_backed &&
                            mapped.artifact_range == region.artifact_range &&
                            mapped.artifact_range_state == region.artifact_range_state &&
                            mapped.content_object_namespace == "project-memory" &&
                            mapped.content_object_schema_version == 1U &&
                            mapped.content_object_byte_length == length &&
                            mapped.content_object_id == content_digest();
                    }
                    if (exact_header_upgrade) {
                        auto upgraded_region = existing_regions->front();
                        upgraded_region.headers = true;
                        drafts.push_back(core::events::memory_state_refined(config.id, upgraded_region, correlation));
                        ++reused_existing_memory_region_count;
                        ++reused_existing_memory_fragment_count;
                        ++upgraded_existing_memory_header_count;
                        continue;
                    }
                    if (fully_covered && header_flags_match) {
                        ++reused_existing_memory_region_count;
                        reused_existing_memory_fragment_count += equivalent_fragment_count;
                        continue;
                    }
                    if (found_overlap) {
                        const auto error = core::Error::make(
                            core::DiagnosticCode::conflict,
                            "The PE region partially overlaps existing project memory with different bytes or mapping metadata");
                        state.status = ProjectStatus::failed;
                        span.fail(error, "reject_conflicting_existing_memory_region");
                        return std::unexpected(error);
                    }
                }

                const auto stored = object_store->write_bytes("project-memory", 1U,
                                                              std::span<const std::uint8_t>{*bytes});
                if (!stored) {
                    state.status = ProjectStatus::failed;
                    span.fail(stored.error(), "store_memory_region_bytes");
                    return std::unexpected(stored.error());
                }
                region.content_object_id = stored->reference.object_id.value();
                region.content_object_namespace = stored->reference.object_namespace;
                region.content_object_schema_version = stored->reference.schema_version;
                region.content_object_byte_length = stored->reference.byte_length;
            }
            drafts.push_back(core::events::memory_state_changed(config.id, region, correlation));
        }
        span.attribute("recode.pe.memory_region.reused_existing_count",
                       static_cast<std::int64_t>(reused_existing_memory_region_count));
        span.attribute("recode.pe.memory_region.reused_existing_fragment_count",
                       static_cast<std::int64_t>(reused_existing_memory_fragment_count));
        span.attribute("recode.pe.memory_region.header_upgrade_count",
                       static_cast<std::int64_t>(upgraded_existing_memory_header_count));
        telemetry::Span initial_commit_span{"project.load.initial_commit", telemetry::current_operation_id(),
                                            telemetry::SpanKind::internal, "project"};
        initial_commit_span.attribute("recode.event.count", static_cast<std::int64_t>(drafts.size()));
        initial_commit_span.attribute(
            "recode.pe.symbol_count",
            static_cast<std::int64_t>(loaded->exported_symbols.size() + loaded->imported_symbols.size()));
        if (const auto committed = commit(drafts, std::nullopt); !committed) {
            state.status = ProjectStatus::failed;
            initial_commit_span.fail(committed.error(), "initial_fact_commit");
            span.fail(committed.error(), "initial_fact_commit");
            return std::unexpected(committed.error());
        }
        initial_commit_span.result("committed");
        constexpr std::size_t maximum_symbols_per_commit{128U};
        std::vector<core::events::EventDraft> symbol_batch;
        symbol_batch.reserve(maximum_symbols_per_commit);
        std::size_t committed_symbol_count{};
        std::size_t symbol_batch_count{};
        telemetry::Span symbol_commit_span{"project.load.symbol_commit", telemetry::current_operation_id(),
                                            telemetry::SpanKind::internal, "project"};
        symbol_commit_span.attribute(
            "recode.pe.symbol_count",
            static_cast<std::int64_t>(loaded->exported_symbols.size() + loaded->imported_symbols.size()));
        // PE discovery can produce large symbol sets; bound staged event drafts while preserving one event per symbol.
        const auto commit_symbol_batch = [&]() -> core::Result<void> {
            if (symbol_batch.empty())
                return {};
            const auto committed = commit(symbol_batch, std::nullopt);
            if (!committed)
                return std::unexpected(committed.error());
            committed_symbol_count += symbol_batch.size();
            ++symbol_batch_count;
            symbol_batch.clear();
            return {};
        };
        const auto append_symbols = [&](const auto& symbols) -> core::Result<void> {
            for (const auto& symbol : symbols) {
                symbol_batch.push_back(core::events::symbol_state_changed(config.id, symbol, correlation));
                if (symbol_batch.size() == maximum_symbols_per_commit)
                    if (const auto committed = commit_symbol_batch(); !committed)
                        return std::unexpected(committed.error());
            }
            return {};
        };
        core::Result<void> symbol_publication;
        if (const auto exported = append_symbols(loaded->exported_symbols); !exported)
            symbol_publication = std::unexpected(exported.error());
        if (symbol_publication)
            if (const auto imported = append_symbols(loaded->imported_symbols); !imported)
                symbol_publication = std::unexpected(imported.error());
        if (symbol_publication)
            symbol_publication = commit_symbol_batch();
        symbol_commit_span.attribute("recode.event.committed_count",
                                     static_cast<std::int64_t>(committed_symbol_count));
        symbol_commit_span.attribute("recode.event.batch_count", static_cast<std::int64_t>(symbol_batch_count));
        if (!symbol_publication) {
            state.status = ProjectStatus::failed;
            symbol_commit_span.fail(symbol_publication.error(), "symbol_publication");
            span.fail(symbol_publication.error(), "symbol_publication");
            return std::unexpected(symbol_publication.error());
        }
        symbol_commit_span.result("committed");
        if (config.sleigh_specification.empty())
            config.sleigh_specification = std::filesystem::path(SLEIGH_RUNTIME_SPECIFICATION_DIR) / "x86-64.sla";
        telemetry::Span decoder_open_span{"project.load.decoder_open", telemetry::current_operation_id(),
                                           telemetry::SpanKind::internal, "sleigh"};
        // Keep the decoder identity useful for reproduction without exposing the machine-local SLA directory.
        const auto sla_filename = config.sleigh_specification.filename().string();
        decoder_open_span.attribute("recode.sleigh.sla_filename", sla_filename.empty() ? "unavailable" : sla_filename);
        decoder_open_span.attribute("recode.sleigh.language_id", architecture->language_id);
        decoder_open_span.attribute("recode.sleigh.compiler_spec_id", architecture->compiler_spec_id);
        auto decoder = sleigh_service::SleighService::open(config.sleigh_specification);
        if (!decoder) {
            decoder_open_span.fail(decoder.error(), "decoder_acquisition");
            span.fail(decoder.error(), "decoder_acquisition");
            return std::unexpected(decoder.error());
        }
        decoder_output = std::move(*decoder);
        decoder_open_span.result("opened");
        if (!object_store) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Project instruction chunks require the immutable object store");
            decoder_open_span.fail(error, "object_store_unavailable");
            span.fail(error, "object_store_unavailable");
            return std::unexpected(error);
        }
        auto decoder_fingerprint = decoder_output->configuration_fingerprint();
        if (!decoder_fingerprint) {
            decoder_open_span.fail(decoder_fingerprint.error(), "decoder_fingerprint");
            span.fail(decoder_fingerprint.error(), "decoder_fingerprint");
            return std::unexpected(decoder_fingerprint.error());
        }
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

        /// Stores one seed's stable decode request so the listing and function passes can be replayed separately.
        struct SeedCandidate final {
            /// Entry address decoded for this executable function seed.
            core::Address address;
            /// Export or entry name retained by the resulting function snapshot.
            std::string name;
            /// Original seed source used for bounded lifecycle counters and skip samples.
            std::string source;
            /// Seed encounter order, retained because function event IDs and first-function selection use it.
            std::size_t ordinal{};
            /// Whether the first decode pass produced a usable function body.
            bool accepted{};
        };

        /// Owns one seed's bounded materialized instructions and derived function state for the active pass.
        struct PreparedSeed final {
            /// Function summary reconstructed from this exact decoded instruction window.
            core::FunctionSnapshot function;
            /// Valid instruction states consumed by either chunk publication or CFG construction.
            std::vector<core::Instruction> instructions;
            /// Raw decoder result count retained for the stable LoadSummary metric.
            std::size_t decoded_instruction_count{};
        };
        std::vector<SeedCandidate> seed_candidates;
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
        // Keep trace diagnostics bounded so exporting a large symbol table cannot produce an unbounded span value.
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
        // Each executable PE export is a deterministic seed; duplicate RVAs are intentionally coalesced before decode.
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
            seed_candidates.push_back(
                SeedCandidate{address, std::move(name), std::string{source}, seed_candidates.size(), false});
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
        std::ranges::sort(seed_candidates, {}, &SeedCandidate::address);
        // Reconstruct one bounded decoded body in each pass instead of retaining all decoded exports at once.
        const auto prepare_seed = [&](const SeedCandidate& candidate, bool count_skips)
            -> core::Result<std::optional<PreparedSeed>> {
            const auto next_boundary = function_boundaries.upper_bound(candidate.address);
            auto body = decode_entry(candidate.address, correlation,
                                     next_boundary == function_boundaries.end()
                                         ? std::nullopt
                                         : std::optional<core::Address>{*next_boundary});
            if (!body)
                return std::unexpected(body.error());
            if (body->instructions.empty()) {
                if (count_skips) {
                    ++skipped_empty_decode;
                    record_seed_skip(candidate.source, "no_decoded_instructions", candidate.address);
                }
                return std::optional<PreparedSeed>{};
            }
            PreparedSeed prepared;
            prepared.function.key = core::FunctionKey{
                core::EntityId{core::make_function_identifier(candidate.address.offset)}, candidate.address};
            prepared.function.name = candidate.name;
            prepared.function.analysis_status = "decoded";
            prepared.function.instruction_starts.reserve(body->instructions.size());
            prepared.instructions.reserve(body->instructions.size());
            prepared.decoded_instruction_count = body->instructions.size();
            for (const auto& decoded_instruction : body->instructions) {
                auto instruction = core::materialize_decoded_instruction(
                    decoded_instruction, core::Address{candidate.address.space, decoded_instruction.address});
                if (instruction.length == 0U ||
                    instruction.length > std::numeric_limits<std::uint64_t>::max() - instruction.key.address.offset) {
                    if (count_skips)
                        ++skipped_invalid_instruction;
                    continue;
                }
                prepared.function.instruction_starts.push_back(instruction.key.address.offset);
                const auto end = instruction.key.address.offset + instruction.length - 1U;
                prepared.function.body.add(core::AddressRange{
                    instruction.key.address, core::Address{instruction.key.address.space, end}});
                prepared.instructions.push_back(std::move(instruction));
            }
            if (prepared.function.body.empty()) {
                if (count_skips) {
                    ++skipped_empty_body;
                    record_seed_skip(candidate.source, "no_valid_body_ranges", candidate.address);
                }
                return std::optional<PreparedSeed>{};
            }
            // Entry/export decoding already knows branch targets, so persist its CFG before optional analyzers run.
            prepared.function.blocks = core::build_basic_blocks(prepared.function, prepared.instructions);
            return std::optional<PreparedSeed>{std::move(prepared)};
        };

        const auto module_id = config.primary_artifact.id.value();
        constexpr std::string_view producer_id{"sleigh"};
        constexpr std::string_view candidate_identity{"primary-binary"};
        const listing::ListingChunkScopeOwner owner{"ram", module_id, std::string{producer_id},
                                                     std::string{candidate_identity}};
        // Preserve mode must also avoid replacing a scope that already contains a wider imported or analyzed chunk.
        // The indexed scope read is capped at one million metadata rows and does not hydrate instruction payloads.
        const auto previous_scopes_result = projection->listing_chunk_scopes_checked(owner);
        if (!previous_scopes_result)
            return std::unexpected(previous_scopes_result.error());
        const auto& previous_scopes = *previous_scopes_result;
        std::set<std::uint64_t> published_scopes;
        std::size_t preserved_existing_scope_count{};
        std::vector<core::Instruction> scope_instructions;
        std::optional<std::uint64_t> active_scope;
        std::optional<std::uint64_t> previous_address;
        std::size_t chunk_event_count{};
        std::size_t decoded_instructions{};
        std::size_t function_count{};
        std::optional<core::FunctionKey> first_function;
        telemetry::Span listing_commit_span{"project.load.listing_commit", telemetry::current_operation_id(),
                                             telemetry::SpanKind::internal, "project"};

        // Route each object-backed scope transition through the same serialized project commit lane as other events.
        const auto commit_one = [&](const core::events::EventDraft& event) -> core::Result<void> {
            if (const auto committed = commit(std::span{&event, 1U}, std::nullopt); !committed)
                return std::unexpected(committed.error());
            return {};
        };
        // Close one aligned scope only after its final candidate window, preserving producer replacement boundaries.
        const auto flush_scope = [&]() -> core::Result<void> {
            if (!active_scope || scope_instructions.empty())
                return {};
            const auto scope_start = *active_scope;
            if (config.preserve_existing_listing_scopes &&
                std::ranges::binary_search(previous_scopes, scope_start)) {
                ++preserved_existing_scope_count;
                scope_instructions.clear();
                return {};
            }
            const auto scope_end = scope_start + listing::instruction_chunk_scope_size - 1U;
            listing::InstructionChunkHeader header{core::AddressSpaceId{"ram"}, module_id, scope_start, scope_end,
                                                    std::string{producer_id}, std::string{candidate_identity},
                                                    config.primary_artifact.sha256, *decoder_fingerprint};
            auto published = listing::publish_instruction_chunk(
                *object_store, config.id, header, scope_instructions,
                core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
            if (!published)
                return std::unexpected(published.error());
            if (const auto committed = commit_one(*published); !committed)
                return std::unexpected(committed.error());
            published_scopes.insert(scope_start);
            ++chunk_event_count;
            scope_instructions.clear();
            return {};
        };

        // Sorted seed windows are disjoint by their exclusive next-function bound, so one decoded body and one
        // address scope are sufficient to retain the former deterministic lowest-seed selection without a k-way heap.
        for (std::size_t index{}; index < seed_candidates.size(); ++index) {
            auto& candidate = seed_candidates[index];
            auto prepared = prepare_seed(candidate, true);
            if (!prepared) {
                state.status = ProjectStatus::failed;
                seed_span.fail(prepared.error(), "listing_seed_decode");
                span.fail(prepared.error(), "listing_seed_decode");
                return std::unexpected(prepared.error());
            }
            if (*prepared) {
                candidate.accepted = true;
                if (candidate.source == "entry")
                    ++entry_seed_accepted;
                else
                    ++export_seed_accepted;
                decoded_instructions += prepared->value().decoded_instruction_count;
                for (const auto& instruction : prepared->value().instructions) {
                    if (instruction.length == 0U ||
                        instruction.length > listing::instruction_chunk_maximum_instruction_length ||
                        instruction.length - 1U >
                            std::numeric_limits<std::uint64_t>::max() - instruction.key.address.offset ||
                        (previous_address && instruction.key.address.offset == *previous_address))
                        continue;
                    const auto scope_start = instruction.key.address.offset -
                                             instruction.key.address.offset % listing::instruction_chunk_scope_size;
                    if (active_scope && scope_start != *active_scope) {
                        if (const auto flushed = flush_scope(); !flushed) {
                            state.status = ProjectStatus::failed;
                            listing_commit_span.fail(flushed.error(), "publish_chunk");
                            span.fail(flushed.error(), "listing_publication");
                            return std::unexpected(flushed.error());
                        }
                    }
                    if (!active_scope || scope_start != *active_scope) {
                        active_scope = scope_start;
                        scope_instructions.clear();
                    }
                    scope_instructions.push_back(instruction);
                    previous_address = instruction.key.address.offset;
                }
            }
            // The decoder cannot produce starts at or beyond the next seed's upper bound, so an earlier scope can
            // be committed as soon as the following seed begins outside it.
            if (active_scope &&
                (index + 1U == seed_candidates.size() ||
                 *active_scope + listing::instruction_chunk_scope_size - 1U < seed_candidates[index + 1U].address.offset)) {
                if (const auto flushed = flush_scope(); !flushed) {
                    state.status = ProjectStatus::failed;
                    listing_commit_span.fail(flushed.error(), "publish_completed_scope");
                    span.fail(flushed.error(), "listing_publication");
                    return std::unexpected(flushed.error());
                }
            }
        }
        if (const auto flushed = flush_scope(); !flushed) {
            state.status = ProjectStatus::failed;
            listing_commit_span.fail(flushed.error(), "publish_final_chunk");
            span.fail(flushed.error(), "listing_publication");
            return std::unexpected(flushed.error());
        }
        if (!config.preserve_existing_listing_scopes) {
            for (const auto old_scope : previous_scopes) {
                if (published_scopes.contains(old_scope))
                    continue;
                const auto invalidation = core::events::listing_chunk_unpublished(
                    config.id, "ram", module_id, old_scope,
                    old_scope + listing::instruction_chunk_scope_size - 1U, candidate_identity, producer_id,
                    config.primary_artifact.sha256, *decoder_fingerprint, correlation);
                if (const auto committed = commit_one(invalidation); !committed) {
                    state.status = ProjectStatus::failed;
                    listing_commit_span.fail(committed.error(), "invalidate_missing_scope");
                    span.fail(committed.error(), "listing_publication");
                    return std::unexpected(committed.error());
                }
                ++chunk_event_count;
            }
        }
        listing_commit_span.attribute("recode.storage.listing.preserve_existing_scopes",
                                      config.preserve_existing_listing_scopes);
        listing_commit_span.attribute("recode.storage.listing.preserved_existing_scope_count",
                                      static_cast<std::int64_t>(preserved_existing_scope_count));

        // Re-decode after listing commits so function snapshots stay ordered after their listing scopes without
        // retaining every function body or a binary-wide EventDraft vector in memory.
        std::ranges::sort(seed_candidates, {}, &SeedCandidate::ordinal);
        constexpr std::size_t maximum_function_events_per_commit{128U};
        std::vector<core::events::EventDraft> function_events;
        function_events.reserve(maximum_function_events_per_commit);
        // Bound function-event drafts independently of the number of entry and export seeds.
        const auto commit_function_batch = [&]() -> core::Result<void> {
            if (function_events.empty())
                return {};
            auto committed = commit(function_events, std::nullopt);
            if (!committed)
                return std::unexpected(committed.error());
            function_events.clear();
            return {};
        };
        for (const auto& candidate : seed_candidates) {
            auto prepared = prepare_seed(candidate, false);
            if (!prepared) {
                state.status = ProjectStatus::failed;
                seed_span.fail(prepared.error(), "function_seed_decode");
                span.fail(prepared.error(), "function_seed_decode");
                return std::unexpected(prepared.error());
            }
            if (prepared->has_value() != candidate.accepted) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Primary image or decoder output changed between bounded listing and function passes",
                    "Retry loading the project after restoring its pinned input and decoder configuration.");
                state.status = ProjectStatus::failed;
                seed_span.fail(error, "function_seed_consistency");
                span.fail(error, "function_seed_consistency");
                return std::unexpected(error);
            }
            if (!*prepared)
                continue;
            ++function_count;
            if (!first_function)
                first_function = prepared->value().function.key;
            function_events.push_back(core::events::function_state_changed(
                config.id, prepared->value().function, correlation, "sleigh"));
            if (function_events.size() == maximum_function_events_per_commit)
                if (const auto committed = commit_function_batch(); !committed) {
                    state.status = ProjectStatus::failed;
                    listing_commit_span.fail(committed.error(), "function_snapshot_publication");
                    span.fail(committed.error(), "function_snapshot_publication");
                    return std::unexpected(committed.error());
                }
        }
        if (const auto committed = commit_function_batch(); !committed) {
            state.status = ProjectStatus::failed;
            listing_commit_span.fail(committed.error(), "final_function_snapshot_publication");
            span.fail(committed.error(), "function_snapshot_publication");
            return std::unexpected(committed.error());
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
        seed_span.attribute("recode.function.seed.decode_pass_count", std::int64_t{2});
        seed_span.result(function_count == 0U ? "no_accepted_seeds" : "seeds_ready");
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

        listing_commit_span.attribute("recode.storage.listing.chunk_event_count",
                                      static_cast<std::int64_t>(chunk_event_count));
        listing_commit_span.result("committed");
        if (function_count != 0U) {
            decompiler = std::make_shared<decompiler_service::DecompilerService>(config.sleigh_specification,
                                                                                 projection, image_output, true);
            state.status = ProjectStatus::ready;
            span.attribute("recode.pe.region_count", static_cast<std::int64_t>(image_output->regions().size()));
            span.attribute("recode.sleigh.instruction_count", static_cast<std::int64_t>(decoded_instructions));
            span.attribute("recode.function.seed_count", static_cast<std::int64_t>(function_count));
            span.result("ok");
            telemetry::log(
                telemetry::Severity::info, "project", "Primary binary loaded",
                std::array{telemetry::Field{"recode.program.id", config.id.value()},
                           telemetry::Field{"recode.pe.region_count",
                                            static_cast<std::int64_t>(image_output->regions().size())},
                           telemetry::Field{"recode.function.seed_count", static_cast<std::int64_t>(function_count)},
                           telemetry::Field{"recode.sleigh.instruction_count",
                                            static_cast<std::int64_t>(decoded_instructions)}});
            return LoadSummary{state.revision,
                               image_output->regions().size(),
                               image_output->parsed_image().optional_header().image_base,
                               decoded_instructions,
                               first_function,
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
