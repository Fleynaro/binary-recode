// Module purpose: This module adapts the legacy analyzer profile into runtime contracts and direct project events. It
// preserves provider diagnostics and converts current data-object, function, listing, symbol, type, and reference facts
// for the project session to commit after successful analysis.
export module recode.runtime.project.analysis.legacy_analysis_adapter;

import analyzer;
import pe_loader;
import recode.core;
import recode.runtime.analysis.read_set_currentness;
import recode.runtime.project.config;
import recode.runtime.project.input_manifest;
import recode.runtime.projections.software_model;
import recode.runtime.storage.listing.instruction_chunk;
import recode.runtime.storage.listing.instruction_chunk_publisher;
import recode.runtime.storage.objects.store;
import recode.observability.telemetry;
import std;

namespace recode::runtime::project::analysis {
namespace {

/// Keeps analyzer output scopes distinct while retaining a readable provenance prefix for durable data rows.
/// @param producer Analyzer name captured by AnalysisContext; an empty value represents context-level PE facts.
/// @return Length-delimited provenance token that can be queried by exact producer identity.
[[nodiscard]] std::string legacy_analysis_data_provenance(std::string_view producer) {
    if (producer.empty())
        producer = "legacy-context";
    return "legacy-analysis:" + std::to_string(producer.size()) + ":" + std::string{producer};
}

/// Builds an entity-ID prefix for one analyzer so partial runs can reconcile only outputs they actually executed.
/// @param producer Analyzer name captured by AnalysisContext; an empty value represents context-level PE facts.
/// @return Stable symbol prefix derived from the producer name without embedding arbitrary analyzer text in IDs.
[[nodiscard]] std::string legacy_analysis_symbol_id_prefix(std::string_view producer) {
    if (producer.empty())
        producer = "legacy-context";
    return "symbol.legacy-analysis." + core::sha256_digest_hex(producer) + ".";
}

/// Orders persisted function-signature sources so analyzer output cannot replace stronger imported facts.
/// @param source Canonical signature source label stored in FunctionSnapshot.
/// @return Priority matching AnalysisContext's default, analysis, imported/PDB, and user source ordering.
[[nodiscard]] std::int32_t function_signature_source_priority(std::string_view source) noexcept {
    if (source == "user")
        return 4;
    if (source == "pdb" || source == "imported")
        return 3;
    if (source == "analysis")
        return 2;
    if (source == "default")
        return 1;
    return 0;
}

/// Owns temporary copies of external legacy-analysis inputs so a file cannot change between fingerprinting and use.
class LegacyInputStaging final {
public:
    /// Creates a unique private directory for staged PDB/archive inputs associated with one operation.
    /// @param correlation Operation identity used to derive a non-sensitive directory prefix.
    /// @return Staging owner, or an error when the temporary directory cannot be created safely.
    [[nodiscard]] static recode::core::Result<std::unique_ptr<LegacyInputStaging>> create(
        const recode::core::CorrelationId& correlation) {
        std::error_code error;
        const auto root = std::filesystem::temp_directory_path(error);
        if (error)
            return std::unexpected(recode::core::Error::make(
                recode::core::DiagnosticCode::resource_unavailable,
                "Temporary storage for immutable legacy analyzer inputs is unavailable",
                "Check the system temporary directory and retry analysis."));
        const auto directory_prefix =
            "recode-legacy-inputs-" + recode::core::sha256_digest_hex(correlation.value());
        const auto time_nonce = std::chrono::steady_clock::now().time_since_epoch().count();
        // Retries and later processes may reuse an operation correlation, while an interrupted older run can leave
        // its directory behind. The process-wide sequence makes each attempted name distinct; create_directory is
        // still the atomic arbiter when separate processes happen to choose the same timestamp and sequence.
        static std::atomic_uint64_t next_directory_sequence{};
        constexpr std::size_t maximum_directory_attempts{32U};
        for (std::size_t attempt{}; attempt < maximum_directory_attempts; ++attempt) {
            const auto sequence = next_directory_sequence.fetch_add(1U, std::memory_order_relaxed);
            const auto directory = root / (directory_prefix + "-" + std::to_string(time_nonce) + "-" +
                                           std::to_string(sequence));
            error.clear();
            if (std::filesystem::create_directory(directory, error))
                return std::unique_ptr<LegacyInputStaging>{new LegacyInputStaging{directory}};
            // Only retry a name collision. Permission, storage, and parent-directory failures need a direct
            // diagnostic instead of being hidden behind several futile attempts with different suffixes.
            std::error_code existence_error;
            const bool name_collision = error == std::errc::file_exists ||
                                        (!error && std::filesystem::exists(directory, existence_error) &&
                                         !existence_error);
            if (name_collision) {
                error.clear();
                continue;
            }
            if (existence_error)
                error = existence_error;
            if (error)
                return std::unexpected(recode::core::Error::make(
                    recode::core::DiagnosticCode::resource_unavailable,
                    "A unique temporary directory for legacy analyzer inputs could not be reserved",
                    error.message()));
            return std::unexpected(recode::core::Error::make(
                recode::core::DiagnosticCode::resource_unavailable,
                "A unique temporary directory for legacy analyzer inputs could not be reserved",
                "The temporary directory name was unavailable."));
        }
        return std::unexpected(recode::core::Error::make(
            recode::core::DiagnosticCode::resource_unavailable,
            "A unique temporary directory for legacy analyzer inputs could not be reserved",
            "Repeated name collisions prevented creation after the bounded retry limit."));
    }

    /// Deletes every staged copy when analysis exits, including early-error and exception paths.
    ~LegacyInputStaging() {
        std::error_code ignored;
        std::filesystem::remove_all(directory_, ignored);
    }

    /// Copies one verified external resource and confirms the staged bytes match its captured identity.
    /// @param resource Resource identity captured before compatibility analysis, including its runtime-only source path.
    /// @return Staged path for the analyzer, or a conflict if source bytes changed before the copy completed.
    [[nodiscard]] recode::core::Result<std::filesystem::path> stage(const recode::core::ResourceIdentity& resource) {
        if (!resource.managed_location || resource.sha256.size() != 64U)
            return std::unexpected(recode::core::Error::make(
                recode::core::DiagnosticCode::resource_unavailable,
                "External analyzer input has no verified content identity or source location"));
        const std::filesystem::path source{*resource.managed_location};
        const auto extension = source.extension().string();
        const auto destination = directory_ / ("input-" + std::to_string(next_file_index_++) + extension);
        std::error_code copy_error;
        std::filesystem::copy_file(source, destination, std::filesystem::copy_options::none, copy_error);
        if (copy_error)
            return std::unexpected(recode::core::Error::make(
                recode::core::DiagnosticCode::resource_unavailable,
                "External analyzer input could not be staged for immutable use",
                "Check the configured file and temporary storage, then retry analysis."));

        const auto staged = recode::runtime::analysis::capture_external_file_resource(
            resource.kind, resource.logical_id, destination, resource.format_version);
        if (!staged) {
            std::filesystem::remove(destination, copy_error);
            return std::unexpected(staged.error());
        }
        if (staged->sha256 != resource.sha256 || staged->byte_size != resource.byte_size) {
            std::filesystem::remove(destination, copy_error);
            return std::unexpected(recode::core::Error::make(
                recode::core::DiagnosticCode::conflict,
                "External analyzer input changed before its immutable snapshot could be staged",
                "Retry analysis after the configured input file has stopped changing."));
        }
        return destination;
    }

private:
    /// @param directory Private temporary directory exclusively owned until this object is destroyed.
    explicit LegacyInputStaging(std::filesystem::path directory) : directory_{std::move(directory)} {}

    /// Directory removed when the owning analysis finishes.
    std::filesystem::path directory_;
    /// Monotonic suffix that prevents two staged resources from sharing one destination name.
    std::size_t next_file_index_{};
};

} // namespace
} // namespace recode::runtime::project::analysis

export namespace recode::runtime::project::analysis {

namespace core = recode::core;
namespace legacy = recode::analyzer;
namespace telemetry = recode::observability::telemetry;
namespace listing = recode::runtime::storage::listing;
namespace storage_objects = recode::runtime::storage::objects;
namespace projections = recode::runtime::projections;

/// Carries references and stable publication metadata until the commit lane emits bounded set parts.
/// Moving legacy reference rows here avoids retaining both the temporary analysis vector and a full event copy.
struct LegacyReferenceSetPublication final {
    /// Project whose reference projection receives this complete scope replacement.
    core::ProjectId project;
    /// Unique run identity shared by every staged part and the final manifest.
    std::string set_id;
    /// Stable resource or artifact identity whose producer-owned rows are being replaced.
    std::string scope;
    /// Stable producer namespace that owns the complete reference set.
    std::string producer_id;
    /// Semantic version of the completed producer implementation and effective profile.
    std::string producer_version;
    /// Fingerprint of the immutable provider and decoder inputs consumed by this publication.
    std::string read_set_fingerprint;
    /// Analyzer-owned legacy rows sorted by stable source/call-site facts for deterministic part boundaries.
    std::vector<legacy::Reference> references;
};

/// Carries legacy analyzer outcomes and optional canonical mutations back to the session commit lane.
/// Reference rows stay typed and unencoded until the coordinator emits bounded parts.
struct LegacyAnalysisOutput final {
    /// Analyzer identifiers that completed during this run.
    std::vector<std::string> executed_analyzers;
    /// Exact immutable provider partitions consumed by promoted output.
    core::contracts::AnalyzerReadSet input_read_set;
    /// Legacy analysis mutations converted into durable events.
    std::vector<core::events::EventDraft> promoted_mutations;
    /// Complete analyzer-owned reference set waiting for bounded part publication and its final manifest.
    std::optional<LegacyReferenceSetPublication> reference_publication;
    /// Unique analyzer count recorded for this legacy analysis output.
    std::size_t unique_analyzer_count{};
};

/// Holds the parsed PE compatibility metadata for one live project session, excluding mapped bytes.
/// The immutable project artifact is verified on the first compatibility run; later runs reuse this metadata while
/// rebinding memory reads to the current revision-pinned ProjectMemoryProvider.
struct LegacyPeImageCache final {
    /// Mutable parser view whose mapped-image buffer is released after project memory is bound.
    std::shared_ptr<pe::LoadedPeImage> image;
    /// SHA-256 identity established from the verified project input on the cache miss path.
    std::string input_sha256;
    /// Exact source byte length established from the verified project input on the cache miss path.
    std::uint64_t input_byte_size{};
};

/// Pairs one trusted legacy signature with any canonical descriptor nodes needed to represent its pointer types.
struct LegacyImportedSignature final {
    /// Canonical return, parameter, and calling-convention facts mapped from the imported legacy prototype.
    core::FunctionSignature signature;
    /// Opaque named pointees and pointer descriptors absent from the current project type query.
    std::map<std::string, core::DataTypeDescriptor> synthesized_types;
};

/// Carries converted PDB declarations and their ordinary generated-source header records.
struct LegacyImportedPdbTypes final {
    /// Complete descriptors keyed by canonical ID, including wrappers referenced by named declarations.
    std::map<std::string, core::DataTypeDescriptor> descriptors;
    /// Generated per-type headers with type declarations represented by generic file members.
    std::vector<core::GeneratedSourceFile> generated_source_files;
    /// Canonical type IDs for raw TPI indexes referenced by imported function and data symbols.
    std::map<std::uint32_t, std::string> type_ids_by_index;
    /// Number of type graph nodes that could not be represented without guessing.
    std::size_t skipped_type_count{};
};

/// Adapts the legacy analyzer manager and its facts into the native project analysis result boundary.
/// It owns each temporary legacy context only for one call and leaves durable event commits to ProjectSession.
class LegacyAnalysisAdapter final {
private:
    /// Contains the reproducible effective-option identity and its configuration summary.
    struct EffectiveOptionIdentity {
        /// Versioned digest of the canonical ordered option serialization.
        std::string digest;
        /// Number of enabled boolean option fields.
        std::size_t enabled_boolean_count{};
        /// Number of disabled boolean option fields.
        std::size_t disabled_boolean_count{};
    };

    /// Reads the bounded project memory-region catalog needed by compatibility analyzers.
    /// @param snapshot Immutable query and mapped-memory providers pinned for this analyzer run.
    /// @return The complete catalog within the shared row/payload limits, or an empty vector when project providers
    /// are unavailable.
    [[nodiscard]] static core::Result<std::vector<core::MemoryRegion>>
    read_project_memory_region_catalog(const core::contracts::AnalysisSnapshot& snapshot) {
        if (!snapshot.query || !snapshot.memory)
            return std::vector<core::MemoryRegion>{};
        return core::contracts::read_project_memory_region_catalog(*snapshot.query);
    }

    /// Binds the revision-pinned project query and bounded executable-region catalog to the legacy context.
    /// @param snapshot Immutable query and mapped-memory providers pinned for this analyzer run.
    /// @param project_regions Bounded mapped-region catalog from the same pinned project snapshot.
    /// @return Coverage source, or an empty pointer when project providers are unavailable.
    [[nodiscard]] static core::Result<std::shared_ptr<const legacy::ProjectModelReadSource>>
    make_project_model_read_source(const core::contracts::AnalysisSnapshot& snapshot,
                                   const std::vector<core::MemoryRegion>& project_regions) {
        if (!snapshot.query || !snapshot.memory)
            return std::shared_ptr<const legacy::ProjectModelReadSource>{};

        auto source = std::make_shared<legacy::ProjectModelReadSource>();
        source->query = snapshot.query;
        source->executable_ranges.reserve(project_regions.size());
        for (const core::MemoryRegion& region : project_regions) {
            if (!region.permissions.executable || region.range.start.space.name() != "ram" ||
                region.range.end.space != region.range.start.space ||
                region.range.start.offset > region.range.end.offset)
                continue;
            source->executable_ranges.push_back(
                legacy::AddressRange{region.range.start.offset, region.range.end.offset});
        }
        std::ranges::sort(source->executable_ranges, {}, &legacy::AddressRange::start);
        return std::shared_ptr<const legacy::ProjectModelReadSource>{std::move(source)};
    }

public:
    /// Runs the requested legacy profile, verifies the default profile, and optionally converts facts to events.
    /// @param config Project artifact, language specification, identity, and legacy-promotion policy.
    /// @param selected_options Optional user-selected profile; an empty value enables the complete default profile.
    /// @param correlation Correlation identity shared by the enclosing analysis run and promoted events.
    /// @param span Active analysis span used for failure reporting and bounded provider-repair attributes.
    /// @param snapshot Immutable project providers and artifact identities captured before compatibility work began.
    /// @param expected_primary_sha256 Digest of the immutable PE image already loaded by the project session.
    /// @param expected_primary_byte_size Exact source-byte length of the PE image already loaded by the project session.
    /// @param expected_sla_fingerprint Exact compiled-SLA identity retained by the project's decoder runtime.
    /// @param progress_handler Best-effort observer for input, analyzer, and result-preparation stages.
    /// @param object_store Project-local immutable object store used for chunk-first publication.
    /// @param projection Replayed project model used to find former producer scopes omitted by this rerun.
    /// @return Executed analyzer identities and bounded direct event drafts, or a loading/execution diagnostic.
    [[nodiscard]] static core::Result<LegacyAnalysisOutput>
    run(const ProjectConfig& config, std::optional<legacy::AnalysisOptions> selected_options,
        const core::CorrelationId& correlation, telemetry::Span& span,
        const core::contracts::AnalysisSnapshot& snapshot, std::string_view expected_primary_sha256,
        std::uint64_t expected_primary_byte_size, std::string_view expected_sla_fingerprint,
        legacy::AnalysisProgressHandler progress_handler,
        const std::shared_ptr<storage_objects::ObjectStore>& object_store,
        const std::shared_ptr<projections::SoftwareModelProjection>& projection,
        LegacyPeImageCache& pe_image_cache) {
        bool progress_observer_available = static_cast<bool>(progress_handler);
        const auto report_progress = [&](legacy::AnalysisProgressSnapshot progress) {
            if (!progress_observer_available)
                return;
            try {
                progress_handler(progress);
            } catch (const std::exception&) {
                // UI and transport observers are optional; a delivery error must not discard analyzer output.
                progress_observer_available = false;
                telemetry::log(telemetry::Severity::warning, "analysis",
                               "Analysis progress observer failed; continuing without further updates",
                               std::array{telemetry::Field{"recode.analysis.progress_observer_status",
                                                          std::string{"disabled_after_exception"}}});
            } catch (...) {
                // Disable a broken observer after its first failure to avoid retrying an unknown callback contract.
                progress_observer_available = false;
                telemetry::log(telemetry::Severity::warning, "analysis",
                               "Analysis progress observer failed; continuing without further updates",
                               std::array{telemetry::Field{"recode.analysis.progress_observer_status",
                                                          std::string{"disabled_after_unknown_exception"}}});
            }
        };
        report_progress(legacy::AnalysisProgressSnapshot{
            .phase = legacy::AnalysisProgressPhase::preparing,
            .stage = "loading_binary",
            .message = "Loading the executable and analysis inputs",
        });
        if (!snapshot.memory) {
            const auto error = core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Legacy analysis requires the project's mapped-memory provider");
            span.fail(error, "legacy_project_memory_provider");
            return std::unexpected(error);
        }
        const bool pe_image_cache_hit = static_cast<bool>(pe_image_cache.image);
        if (!pe_image_cache_hit) {
            auto prepared_input = InputArtifactManifestStore::prepare(
                config.directory, config.primary_artifact, InputArtifactPreparationMode::capture_project_local_copy);
            if (!prepared_input) {
                span.fail(prepared_input.error(), "pinned_pe_input_prepare");
                return std::unexpected(prepared_input.error());
            }
            span.attribute("recode.analysis.pe_input_source", "pinned_project_artifact");
            pe::LoadOptions legacy_load_options;
            legacy_load_options.strict = config.load_options.strict;
            legacy_load_options.parse_directories = config.load_options.parse_directories;
            legacy_load_options.maximum_image_size = config.load_options.maximum_image_size;
            auto parsed_image = pe::PeLoader::load_file(prepared_input->resolved_path, legacy_load_options);
            if (!parsed_image) {
                span.fail("Legacy analyzer profile could not load the PE image");
                return std::unexpected(core::Error::make(core::DiagnosticCode::parse_failure,
                                                         "Legacy analyzer profile could not load the primary PE: " +
                                                             parsed_image.error().message));
            }
            if (const auto recorded = InputArtifactManifestStore::record_loaded_image(
                    *prepared_input, config.load_options, *parsed_image);
                !recorded) {
                span.fail(recorded.error(), "record_legacy_input_mapping");
                return std::unexpected(recorded.error());
            }
            const auto loaded_primary_sha256 = core::sha256_digest_hex(parsed_image->file_bytes());
            const auto loaded_primary_byte_size = static_cast<std::uint64_t>(parsed_image->file_bytes().size());
            if (loaded_primary_sha256 != prepared_input->manifest.sha256 ||
                loaded_primary_byte_size != prepared_input->manifest.byte_size) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::conflict,
                    "The compatibility PE parser did not read the verified project input bytes");
                span.fail(error, "legacy_input_identity_mismatch");
                return std::unexpected(error);
            }
            pe_image_cache.input_sha256 = prepared_input->manifest.sha256;
            pe_image_cache.input_byte_size = prepared_input->manifest.byte_size;
            pe_image_cache.image = std::make_shared<pe::LoadedPeImage>(std::move(*parsed_image));
            span.attribute("recode.analysis.pe_metadata_cache", "loaded_and_cached");
        } else {
            span.attribute("recode.analysis.pe_metadata_cache", "session_reuse");
        }
        if (!pe_image_cache.image || pe_image_cache.input_sha256.size() != 64U ||
            pe_image_cache.input_byte_size == 0U ||
            (!expected_primary_sha256.empty() && expected_primary_sha256 != pe_image_cache.input_sha256) ||
            (expected_primary_byte_size != 0U && expected_primary_byte_size != pe_image_cache.input_byte_size) ||
            (!config.primary_artifact.sha256.empty() &&
             config.primary_artifact.sha256 != pe_image_cache.input_sha256) ||
            (config.primary_artifact.byte_size != 0U &&
             config.primary_artifact.byte_size != pe_image_cache.input_byte_size)) {
            span.attribute("recode.analysis.legacy_input_status", "source_identity_mismatch");
            const auto error = core::Error::make(
                core::DiagnosticCode::conflict,
                "Cached compatibility PE metadata does not match the project input identity");
            span.fail(error, "legacy_input_identity_mismatch");
            return std::unexpected(error);
        }
        const std::string effective_primary_sha256 = pe_image_cache.input_sha256;
        if (config.promote_legacy_analysis) {
            const bool pinned_primary_identity_available = !expected_primary_sha256.empty();
            if (expected_sla_fingerprint.empty() ||
                (pinned_primary_identity_available &&
                 (config.primary_artifact.sha256 != expected_primary_sha256 ||
                  config.primary_artifact.byte_size != expected_primary_byte_size ||
                  pe_image_cache.input_sha256 != expected_primary_sha256 ||
                  pe_image_cache.input_byte_size != expected_primary_byte_size))) {
                span.attribute("recode.analysis.legacy_input_status", "source_identity_mismatch");
                span.fail("Legacy analyzer inputs no longer match the pinned project artifact");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Legacy analysis source bytes do not match the immutable project artifact identity",
                    "Restore the pinned artifact bytes and retry analysis."));
            }
        }
        std::shared_ptr<std::atomic_uint64_t> project_memory_read_count;
        std::shared_ptr<std::atomic_uint64_t> project_memory_read_bytes;
        auto project_regions = read_project_memory_region_catalog(snapshot);
        if (!project_regions) {
            span.fail(project_regions.error(), "legacy_project_memory_region_catalog");
            return std::unexpected(project_regions.error());
        }
        const auto legacy_image = pe_image_cache.image;
        struct MemoryHandlerReset final {
            std::shared_ptr<pe::LoadedPeImage> image;
            ~MemoryHandlerReset() {
                if (image)
                    image->set_memory_read_handler({}, false);
            }
        } memory_handler_reset{legacy_image};
        if (snapshot.memory) {
            const auto project_memory = snapshot.memory;
            const core::AddressSpaceId ram_space{"ram"};
            project_memory_read_count = std::make_shared<std::atomic_uint64_t>(0U);
            project_memory_read_bytes = std::make_shared<std::atomic_uint64_t>(0U);
            const auto read_count = project_memory_read_count;
            const auto read_bytes = project_memory_read_bytes;
            legacy_image->set_memory_read_handler(
                [project_memory, ram_space, read_count, read_bytes](pe::Va address, std::uint64_t size)
                    -> std::expected<std::vector<pe::Byte>, pe::MemoryError> {
                    read_count->fetch_add(1U, std::memory_order_relaxed);
                    if (size > std::numeric_limits<std::size_t>::max())
                        return std::unexpected(pe::MemoryError{
                            pe::MemoryErrorCode::overflow, address, size,
                            "Project memory request exceeds the host allocation limit"});
                    auto bytes = project_memory->read(core::Address{ram_space, address},
                                                      static_cast<std::size_t>(size));
                    if (!bytes)
                        return std::unexpected(pe::MemoryError{
                            pe::MemoryErrorCode::unmapped, address, size, bytes.error().message});
                    if (bytes->size() != size)
                        return std::unexpected(pe::MemoryError{
                            pe::MemoryErrorCode::unmapped, address, size,
                            "Project memory provider returned an incomplete byte range"});
                    read_bytes->fetch_add(size, std::memory_order_relaxed);
                    const auto& values = bytes->values();
                    return std::vector<pe::Byte>{values.begin(), values.end()};
                },
                true);
            span.attribute("recode.analysis.legacy_memory_source", "project_memory_provider");
            std::vector<pe::MemoryRegion> compatibility_regions;
            compatibility_regions.reserve(project_regions->size());
            for (const core::MemoryRegion& region : *project_regions) {
                if (region.range.start.space.name() != "ram" || region.range.end.space != region.range.start.space ||
                    region.range.start.offset > region.range.end.offset)
                    continue;
                const std::uint64_t region_delta = region.range.end.offset - region.range.start.offset;
                if (region_delta == std::numeric_limits<std::uint64_t>::max()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Legacy analysis received an unrepresentable project memory region");
                    span.fail(error, "legacy_project_memory_region_catalog");
                    return std::unexpected(error);
                }
                const std::uint64_t size = region_delta + 1U;
                std::optional<std::size_t> section_index;
                const auto& image_sections = legacy_image->sections();
                const auto image_base = legacy_image->optional_header().image_base;
                for (std::size_t index{}; index < image_sections.size(); ++index) {
                    const pe::Section& section = image_sections[index];
                    if (image_base <= std::numeric_limits<pe::Va>::max() - section.aligned_virtual_address &&
                        region.range.start.offset == image_base + section.aligned_virtual_address &&
                        region.name == section.name) {
                        section_index = index;
                        break;
                    }
                }
                compatibility_regions.push_back(pe::MemoryRegion{
                    .name = region.name,
                    .start = region.range.start.offset,
                    .size = size,
                    .readable = region.permissions.readable,
                    .writable = region.permissions.writable,
                    .executable = region.permissions.executable,
                    .initialized = region.initialized,
                    .headers = region.headers,
                    .section_index = section_index,
                });
            }
            const auto catalog_status = legacy_image->set_memory_region_catalog(std::move(compatibility_regions));
            if (!catalog_status) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Legacy analysis received an invalid project memory-region catalog",
                    catalog_status.error());
                span.fail(error, "legacy_project_memory_region_catalog");
                return std::unexpected(error);
            }
            span.attribute("recode.analysis.legacy_memory_region_count",
                           static_cast<std::int64_t>(project_regions->size()));
        } else {
            const auto error = core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Legacy analysis cannot fall back to bytes retained by the PE loader");
            span.fail(error, "legacy_project_memory_provider");
            return std::unexpected(error);
        }
        legacy::AnalysisContext legacy_context(legacy_image, config.sleigh_specification.string());
        // The project adapter publishes normalized ranges and instruction starts, not replayable candidate payloads.
        // Retaining one std::set node per function-body byte plus complete instruction evidence for every function
        // candidate duplicates the canonical models and can consume several GiB on large binaries. The compatibility
        // analyzers use exact ranges/instruction starts; standalone oracle contexts retain both full forms by default.
        legacy_context.set_materialize_function_body_bytes(false);
        legacy_context.set_retain_function_candidate_proposals(false);
        span.attribute("recode.analysis.function_body_storage", "normalized_ranges_and_instruction_starts");
        span.attribute("recode.analysis.function_candidate_storage", "identity_fingerprints_only");
        auto project_model_read_source = make_project_model_read_source(snapshot, *project_regions);
        if (!project_model_read_source) {
            span.fail(project_model_read_source.error(), "legacy_project_model_read_source");
            return std::unexpected(project_model_read_source.error());
        }
        legacy_context.set_project_model_read_source(std::move(*project_model_read_source));
        span.attribute("recode.analysis.project_model_read_source.enabled",
                       static_cast<bool>(legacy_context.project_model_read_source()));
        if (legacy_context.project_model_read_source()) {
            span.attribute("recode.analysis.project_model_read_source.query_bound",
                           legacy_context.project_query() != nullptr);
            span.attribute("recode.analysis.project_model_read_source.executable_region_count",
                           static_cast<std::int64_t>(
                               legacy_context.project_model_read_source()->executable_ranges.size()));
        }
        // Equal file names are insufficient provenance: compare compiled bytes after the translator has loaded them.
        if (config.promote_legacy_analysis &&
            legacy_context.decoder_specification_fingerprint() != expected_sla_fingerprint) {
            span.attribute("recode.analysis.legacy_input_status", "decoder_identity_mismatch");
            span.fail("Legacy analyzer decoder no longer matches the pinned project decoder");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "Legacy analysis compiled-SLA bytes do not match the immutable project decoder identity",
                "Restore the pinned language specification and retry analysis."));
        }
        core::contracts::AnalyzerReadSet input_read_set;
        const bool complete_profile = !selected_options.has_value();
        std::string pdb_configuration_source = complete_profile ? "automatic_sibling_sidecar" : "explicit_profile";
        if (selected_options)
            legacy_context.options() = std::move(*selected_options);
        else {
            configure_complete_legacy_profile(legacy_context);
            // Ready-mode projects use the paired PDB when one is shipped beside the primary PE; selected analyzer
            // profiles keep their explicit setting contract and never inherit this automatic default.
            auto sibling_pdb = std::filesystem::path{config.primary_artifact.locator};
            sibling_pdb.replace_extension(".pdb");
            std::error_code pdb_status_error;
            const bool sibling_pdb_exists = std::filesystem::is_regular_file(sibling_pdb, pdb_status_error);
            if (pdb_status_error) {
                // A sidecar lookup failure must not turn an otherwise valid PE-only profile into an analysis failure.
                pdb_configuration_source = "automatic_sidecar_check_failed";
                span.attribute("recode.analysis.pdb_universal_status", "sidecar_check_failed");
                telemetry::log(telemetry::Severity::warning, "analysis",
                               "Could not inspect the adjacent PDB; continuing without PDB names",
                               std::array{telemetry::Field{"recode.program.id", config.id.value()},
                                          telemetry::Field{"recode.error.message", pdb_status_error.message()}});
            } else if (sibling_pdb_exists) {
                legacy_context.options().pdb_universal = true;
                legacy_context.options().pdb_path = std::move(sibling_pdb);
                span.attribute("recode.analysis.pdb_universal_status", "enabled_from_sibling");
                telemetry::log(telemetry::Severity::info, "analysis",
                               "Enabled PDB Universal from the primary binary's adjacent sidecar",
                               std::array{telemetry::Field{"recode.program.id", config.id.value()},
                                          telemetry::Field{"recode.analysis.pdb_universal_enabled", true}});
            } else {
                pdb_configuration_source = "automatic_sidecar_missing";
                span.attribute("recode.analysis.pdb_universal_status", "sibling_not_found");
            }
        }
        // Explicit profiles that run function-start discovery can revalidate body boundaries; symbol-only PDB
        // profiles cannot, so their unrelated PE seeds must not replace already analyzed SQLite bodies.
        const bool profile_reanalyzes_function_bodies =
            complete_profile || legacy_context.options().function_start_search;
        // The exact sidecar path is intentionally omitted; source, enabled state, and the analyzer's own outcome
        // are enough to distinguish automatic defaulting from an explicitly selected profile.
        span.attribute("recode.analysis.profile_type", complete_profile ? "complete_default" : "explicit_selected");
        span.attribute("recode.analysis.pdb_universal.configuration_source", pdb_configuration_source);
        span.attribute("recode.analysis.pdb_universal.enabled", legacy_context.options().pdb_universal);
        span.attribute("recode.analysis.pdb_universal.path_configured", !legacy_context.options().pdb_path.empty());
        const auto option_identity = effective_option_identity(legacy_context.options());
        span.attribute("recode.analysis.option_set_digest", option_identity.digest);
        span.attribute("recode.analysis.option_boolean_enabled_count",
                       static_cast<std::int64_t>(option_identity.enabled_boolean_count));
        span.attribute("recode.analysis.option_boolean_disabled_count",
                       static_cast<std::int64_t>(option_identity.disabled_boolean_count));
        span.attribute("recode.analysis.primary_artifact_sha256", effective_primary_sha256);
        span.attribute("recode.analysis.decoder_identity", legacy_context.decoder_specification_fingerprint());

        std::unique_ptr<LegacyInputStaging> staged_inputs;
        if (config.promote_legacy_analysis) {
            // Bind the primary PE and loaded decoder, then add each explicitly consumed external file to the same
            // complete read set before the analyzer manager receives its private copy.
            auto decoder_read = recode::runtime::analysis::capture_decoder_configuration_read(snapshot);
            if (!decoder_read) {
                span.fail(decoder_read.error(), "legacy_decoder_read_capture");
                return std::unexpected(decoder_read.error());
            }
            // Ordinary PE sessions carry a verified immutable artifact manifest. A migrated saved-file input can
            // lack that PE-specific identity; it remains protected by the session revision fence and this run's
            // immutable decoded image rather than fabricating a manifest from the current pathname.
            if (!expected_primary_sha256.empty()) {
                auto artifact_read = recode::runtime::analysis::capture_artifact_content_read(
                    snapshot, "primary", config.primary_artifact.id.value());
                if (!artifact_read) {
                    span.fail(artifact_read.error(), "legacy_artifact_read_capture");
                    return std::unexpected(artifact_read.error());
                }
                input_read_set.partitions.push_back(std::move(*artifact_read));
            }
            input_read_set.partitions.push_back(std::move(*decoder_read));

            const auto configured_external_paths = [&]() {
                std::vector<std::tuple<std::string, std::string, std::filesystem::path, std::string>> paths;
                if ((legacy_context.options().pdb_universal || legacy_context.options().pdb_msdia) &&
                    !legacy_context.options().pdb_path.empty())
                    paths.emplace_back("pdb", config.primary_artifact.id.value() + ":pdb",
                                       legacy_context.options().pdb_path, "PDB.v1");
                if (legacy_context.options().apply_data_archives)
                    for (std::size_t index{}; index < legacy_context.options().data_archive_paths.size(); ++index) {
                        const auto& path = legacy_context.options().data_archive_paths[index];
                        if (!path.empty())
                            paths.emplace_back("data_archive",
                                               config.primary_artifact.id.value() + ":data-archive:" +
                                                   std::to_string(index),
                                               path, "GDT.v1");
                    }
                return paths;
            }();
            if (!configured_external_paths.empty()) {
                report_progress(legacy::AnalysisProgressSnapshot{
                    .phase = legacy::AnalysisProgressPhase::preparing,
                    .stage = "staging_external_inputs",
                    .message = "Verifying and staging configured analyzer inputs",
                });
                auto staging = LegacyInputStaging::create(correlation);
                if (!staging) {
                    span.fail(staging.error(), "legacy_external_input_staging");
                    return std::unexpected(staging.error());
                }
                staged_inputs = std::move(*staging);
                std::vector<std::filesystem::path> staged_archives;
                for (const auto& [kind, logical_id, path, format] : configured_external_paths) {
                    const auto resource = std::ranges::find_if(snapshot.resources.resources, [&](const auto& candidate) {
                        return candidate.kind == kind && candidate.logical_id == logical_id;
                    });
                    if (resource == snapshot.resources.resources.end() ||
                        resource->format_version != format || !resource->managed_location ||
                        std::filesystem::path{*resource->managed_location} != path) {
                        const auto error = core::Error::make(
                            core::DiagnosticCode::conflict,
                            "Configured legacy analyzer file was not present in the pinned resource snapshot",
                            "Restart analysis so every configured external input is captured before analyzer dispatch.");
                        span.fail(error, "legacy_external_input_snapshot");
                        return std::unexpected(error);
                    }
                    auto external_read = recode::runtime::analysis::capture_artifact_content_read(
                        snapshot, kind, logical_id);
                    if (!external_read) {
                        span.fail(external_read.error(), "legacy_external_input_read_capture");
                        return std::unexpected(external_read.error());
                    }
                    input_read_set.partitions.push_back(std::move(*external_read));
                    auto staged_path = staged_inputs->stage(*resource);
                    if (!staged_path) {
                        span.fail(staged_path.error(), "legacy_external_input_staging");
                        return std::unexpected(staged_path.error());
                    }
                    if (kind == "pdb")
                        legacy_context.options().pdb_path = std::move(*staged_path);
                    else if (kind == "data_archive")
                        staged_archives.push_back(std::move(*staged_path));
                }
                if (legacy_context.options().apply_data_archives)
                    legacy_context.options().data_archive_paths = std::move(staged_archives);
            }
        }
        legacy::AutoAnalysisManager legacy_manager(legacy_context);
        legacy_manager.register_builtin_analyzers();
        legacy_manager.set_progress_handler(report_progress);
        const auto analyzer_execution_started = std::chrono::steady_clock::now();
        const auto legacy_result = legacy_manager.analyze();
        const auto analyzer_execution_duration_ms = std::chrono::duration<double, std::milli>(
                                                        std::chrono::steady_clock::now() - analyzer_execution_started)
                                                        .count();
        span.attribute("recode.analysis.legacy_manager_duration_ms", analyzer_execution_duration_ms);
        span.attribute("recode.analysis.legacy_manager_instruction_count",
                       static_cast<std::int64_t>(legacy_context.instructions().size()));
        span.attribute("recode.analysis.legacy_manager_function_count",
                       static_cast<std::int64_t>(legacy_context.functions().size()));
        telemetry::log(
            telemetry::Severity::info, "analysis", "Compatibility analyzer callbacks completed",
            std::array{telemetry::Field{"recode.analysis.legacy_manager_duration_ms", analyzer_execution_duration_ms},
                       telemetry::Field{"recode.analysis.legacy_manager_instruction_count",
                                        static_cast<std::int64_t>(legacy_context.instructions().size())},
                       telemetry::Field{"recode.analysis.legacy_manager_function_count",
                                        static_cast<std::int64_t>(legacy_context.functions().size())},
                       telemetry::Field{"recode.analysis.legacy_manager_callback_count",
                                        static_cast<std::int64_t>(legacy_result.executed_analyzers.size())}});
        report_progress(legacy::AnalysisProgressSnapshot{
            .phase = legacy::AnalysisProgressPhase::finalizing,
            .stage = "preparing_analysis_results",
            .message = "Collecting analyzer output and preparing project updates",
        });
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
        std::string analyzer_set_material{"legacy-analyzer-set.v1\n"};
        for (const auto& analyzer_name : unique_legacy_analyzers)
            analyzer_set_material += std::to_string(analyzer_name.size()) + ":" + analyzer_name + "\n";
        const auto analyzer_set_fingerprint =
            "legacy-analyzer-set-sha256-v1:" + core::sha256_digest_hex(analyzer_set_material);
        span.attribute("recode.analysis.legacy_analyzer_set_digest", analyzer_set_fingerprint);
        // Analyzer invocations are event-driven: a valid binary may never emit an event for a registered phase, so
        // per-run callback count is not a reliable completeness check. The built-in registry validates its complete
        // analyzer set at construction; this run-specific set and digest remain diagnostic output only.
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
        std::optional<LegacyReferenceSetPublication> reference_publication;
        if (config.promote_legacy_analysis) {
            // Migration-only runs do not publish durable references, so they need no synthesized read-set identity.
            const auto read_set_fingerprint = core::contracts::analyzer_read_set_fingerprint(input_read_set);
            if (!read_set_fingerprint) {
                span.fail(read_set_fingerprint.error(), "legacy_read_set_fingerprint");
                return std::unexpected(read_set_fingerprint.error());
            }
            // Preserve legacy Listing/Function semantics by translating them into the durable event model.
            promoted_mutations.reserve(legacy_context.functions().size());
            const auto& legacy_bookmarks = legacy_context.bookmarks();
            constexpr std::size_t bookmark_identity_batch_size =
                core::contracts::maximum_project_model_bookmark_identity_lookup_count;
            bool bookmark_identity_lookup_supported = snapshot.query != nullptr;
            for (std::size_t offset{}; offset < legacy_bookmarks.size(); offset += bookmark_identity_batch_size) {
                const auto batch_size = std::min(bookmark_identity_batch_size, legacy_bookmarks.size() - offset);
                std::vector<std::string> bookmark_ids;
                bookmark_ids.reserve(batch_size);
                for (std::size_t index{}; index < batch_size; ++index) {
                    const auto& legacy_bookmark = legacy_bookmarks[offset + index];
                    const auto stable_material = std::to_string(legacy_bookmark.address) + "\n" +
                                                 legacy_bookmark.category + "\n" + legacy_bookmark.comment;
                    bookmark_ids.push_back("bookmark.analysis." + core::sha256_digest_hex(stable_material));
                }
                std::set<std::string> existing_bookmark_ids;
                if (bookmark_identity_lookup_supported) {
                    auto existing = snapshot.query->existing_listing_bookmark_ids(bookmark_ids);
                    if (existing) {
                        existing_bookmark_ids.insert(existing->begin(), existing->end());
                    } else if (existing.error().code == core::DiagnosticCode::unsupported) {
                        // Detached compatibility tests can provide older query adapters; keep their previous output
                        // behavior while production SQLite snapshots use the indexed identity lookup above.
                        bookmark_identity_lookup_supported = false;
                        span.attribute("recode.analysis.bookmark_dedup_status", "provider_unsupported");
                    } else {
                        span.fail(existing.error(), "legacy_bookmark_identity_lookup");
                        return std::unexpected(existing.error());
                    }
                }
                for (std::size_t index{}; index < batch_size; ++index) {
                    if (existing_bookmark_ids.contains(bookmark_ids[index]))
                        continue;
                    const auto& legacy_bookmark = legacy_bookmarks[offset + index];
                    core::ListingBookmark bookmark;
                    bookmark.id = std::move(bookmark_ids[index]);
                    bookmark.entry_id = "entry." + std::format("0x{:X}", legacy_bookmark.address);
                    bookmark.address = core::Address{core::AddressSpaceId{"ram"}, legacy_bookmark.address};
                    bookmark.color = "blue";
                    bookmark.comment = legacy_bookmark.comment;
                    bookmark.name = !bookmark.comment.empty() ? bookmark.comment : legacy_bookmark.category;
                    bookmark.category = legacy_bookmark.category;
                    bookmark.source = "analysis";
                    bookmark.last_modified = static_cast<std::uint64_t>(
                        std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch()).count());
                    promoted_mutations.push_back(core::events::bookmark_state_changed(
                        config.id, bookmark, correlation, "legacy-analysis"));
                }
            }
            span.attribute("recode.analysis.bookmark_count",
                           static_cast<std::int64_t>(legacy_context.bookmarks().size()));
            std::map<std::string, core::DataTypeDescriptor> signature_types;
            if (snapshot.query)
                for (auto& type : snapshot.query->data_types())
                    signature_types.try_emplace(type.id, std::move(type));
            std::size_t promoted_function_signature_count{};
            std::size_t imported_signature_count{};
            std::size_t unsupported_signature_count{};
            std::size_t unsupported_legacy_signature_count{};
            std::size_t preserved_canonical_function_body_count{};
            std::set<std::string> emitted_signature_type_ids;
            std::set<std::string> emitted_pdb_signature_type_ids;
            std::set<std::string> emitted_legacy_signature_type_ids;
            std::vector<std::uint32_t> pdb_signature_type_indices;
            for (const auto& [entry, legacy_function] : legacy_context.functions()) {
                static_cast<void>(entry);
                if (legacy_function.signature_committed &&
                    legacy_function.signature_source == legacy::SymbolSource::imported &&
                    legacy_function.pdb_signature_type_index)
                    pdb_signature_type_indices.push_back(*legacy_function.pdb_signature_type_index);
            }
            std::ranges::sort(pdb_signature_type_indices);
            pdb_signature_type_indices.erase(
                std::unique(pdb_signature_type_indices.begin(), pdb_signature_type_indices.end()),
                pdb_signature_type_indices.end());
            std::vector<std::uint32_t> pdb_data_symbol_type_indices;
            for (const auto& pdb_symbol : legacy_context.pdb_symbols())
                if (!pdb_symbol.function && pdb_symbol.type_index != 0U)
                    pdb_data_symbol_type_indices.push_back(pdb_symbol.type_index);
            std::ranges::sort(pdb_data_symbol_type_indices);
            pdb_data_symbol_type_indices.erase(
                std::unique(pdb_data_symbol_type_indices.begin(), pdb_data_symbol_type_indices.end()),
                pdb_data_symbol_type_indices.end());
            const auto namespace_inference_started = std::chrono::steady_clock::now();
            std::vector<core::EntityNamespaceInferenceObservation> namespace_observations;
            namespace_observations.reserve(legacy_context.pdb_types().size() +
                                           legacy_context.functions().size() +
                                           legacy_context.pdb_symbols().size() +
                                           legacy_context.symbols().size());
            std::set<std::pair<std::string_view, std::string_view>> seen_named_types;
            std::set<std::pair<std::string_view, std::string_view>> composite_scope_components;
            for (const auto& type : legacy_context.pdb_types())
                if (type.kind == "struct" || type.kind == "union" || type.kind == "class")
                    composite_scope_components.emplace(type.namespace_name, type.name);
            // A namespace node can arrive both as a path component and as an explicit namespace record. The
            // `(component, parent path)` key lets those two representations share one support count without owning
            // copies of every qualified path.
            std::set<std::pair<std::string_view, std::string_view>> seen_namespace_nodes;
            std::set<std::pair<legacy::Address, std::string_view>> seen_global_symbols;
            std::set<legacy::Address> seen_function_entries;
            const auto add_namespace_path_observations = [&](std::string_view path) {
                std::size_t begin{};
                std::size_t component_count{};
                bool inside_composite_scope{};
                while (begin < path.size() &&
                       component_count < core::entity_namespace_inference_maximum_path_components) {
                    const auto separator = path.find("::", begin);
                    const auto end = separator == std::string_view::npos ? path.size() : separator;
                    const auto component = path.substr(begin, end - begin);
                    const auto parent_path = begin < 2U ? std::string_view{} : path.substr(0U, begin - 2U);
                    const bool composite_scope = composite_scope_components.contains(
                        std::pair<std::string_view, std::string_view>{parent_path, component});
                    if (!component.empty() && !inside_composite_scope && !composite_scope &&
                        seen_namespace_nodes.emplace(component, parent_path).second) {
                        namespace_observations.push_back({component, parent_path, true});
                    }
                    inside_composite_scope = inside_composite_scope || composite_scope;
                    ++component_count;
                    if (separator == std::string_view::npos)
                        break;
                    begin = separator + 2U;
                }
            };
            const auto add_entity_observation = [&](std::string_view name, std::string_view namespace_name) {
                add_namespace_path_observations(namespace_name);
                namespace_observations.push_back({name, namespace_name, false});
            };
            const auto add_namespace_record_observation = [&](std::string_view name,
                                                              std::string_view namespace_name) {
                add_namespace_path_observations(namespace_name);
                if (name.empty() || !seen_namespace_nodes.emplace(name, namespace_name).second)
                    return;
                namespace_observations.push_back({name, namespace_name, true});
            };
            for (const auto& type : legacy_context.pdb_types()) {
                // Named nested aggregates are still independent type entities. Only anonymous graph nodes are
                // dependency details; actual PDB fields are held inside PdbTypeRecord::fields and never observed here.
                if (type.name.empty())
                    continue;
                if (!seen_named_types.emplace(type.namespace_name, type.name).second)
                    continue;
                add_entity_observation(type.name, type.namespace_name);
            }
            for (const auto& [entry, function] : legacy_context.functions()) {
                if (function.name_source == legacy::SymbolSource::default_source) {
                    add_entity_observation({}, function.namespace_name);
                    continue;
                }
                if (seen_function_entries.emplace(entry).second)
                    add_entity_observation(function.name, function.namespace_name);
            }
            const auto ascii_case_equal = [](std::string_view value, std::string_view expected) {
                if (value.size() != expected.size())
                    return false;
                return std::ranges::equal(value, expected, [](unsigned char left, unsigned char right) {
                    if (left >= 'A' && left <= 'Z')
                        left = static_cast<unsigned char>(left - 'A' + 'a');
                    if (right >= 'A' && right <= 'Z')
                        right = static_cast<unsigned char>(right - 'A' + 'a');
                    return left == right;
                });
            };
            // Scope records are not promoted as data symbols, but only true namespace records count as namespace
            // entities; class and library records keep their distinct source semantics.
            const auto is_namespace_symbol_kind = [&](std::string_view kind) {
                return ascii_case_equal(kind, "namespace") || ascii_case_equal(kind, "namespace_scope") ||
                       ascii_case_equal(kind, "class") || ascii_case_equal(kind, "library");
            };
            const auto is_namespace_entity_kind = [&](std::string_view kind) {
                return ascii_case_equal(kind, "namespace") || ascii_case_equal(kind, "namespace_scope");
            };
            std::set<std::string> pdb_symbol_names;
            for (const auto& pdb_symbol : legacy_context.pdb_symbols()) {
                const auto address_prefix = std::to_string(pdb_symbol.address) + "\n";
                pdb_symbol_names.insert(address_prefix + pdb_symbol.name);
                if (!pdb_symbol.display_name.empty())
                    pdb_symbol_names.insert(address_prefix + pdb_symbol.display_name);
                const auto display_name = pdb_symbol.display_name.empty() ? std::string_view{pdb_symbol.name}
                                                                           : std::string_view{pdb_symbol.display_name};
                if (pdb_symbol.function) {
                    if (seen_function_entries.emplace(pdb_symbol.address).second)
                        add_entity_observation(display_name, pdb_symbol.namespace_name);
                } else if (is_namespace_entity_kind(pdb_symbol.type)) {
                    add_namespace_record_observation(display_name, pdb_symbol.namespace_name);
                } else if (is_namespace_symbol_kind(pdb_symbol.type)) {
                    // Class and library scopes are not global variables or namespace entities.
                    continue;
                } else if (seen_global_symbols.emplace(pdb_symbol.address, display_name).second) {
                    add_entity_observation(display_name, pdb_symbol.namespace_name);
                }
            }
            for (const auto& symbol : legacy_context.symbols()) {
                const auto& display_name = symbol.demangled_name.empty() ? symbol.mangled_name
                                                                          : symbol.demangled_name;
                if (display_name.empty())
                    continue;
                const auto has_pdb_name = [&](std::string_view name) {
                    return !name.empty() && pdb_symbol_names.contains(
                                                std::to_string(symbol.address) + "\n" + std::string{name});
                };
                if (symbol.source == legacy::SymbolSource::imported &&
                    (has_pdb_name(symbol.mangled_name) || has_pdb_name(symbol.demangled_name)))
                    continue;
                if (is_namespace_entity_kind(symbol.kind)) {
                    add_namespace_record_observation(display_name, symbol.namespace_name);
                } else if (is_namespace_symbol_kind(symbol.kind)) {
                    // Class and library records describe scopes; named class types are counted from PDB type rows.
                    continue;
                } else if (symbol.source == legacy::SymbolSource::default_source) {
                    // Analyzer-generated FUN_/DAT_ labels do not provide prefix evidence, but their scope path can
                    // still identify unique source namespace nodes for the path split pass above.
                    add_entity_observation({}, symbol.namespace_name);
                    continue;
                } else if (symbol.kind == "function" || legacy_context.functions().contains(symbol.address)) {
                    if (seen_function_entries.emplace(symbol.address).second)
                        add_entity_observation(display_name, symbol.namespace_name);
                } else if (symbol.kind == "data" || symbol.kind == "global_data") {
                    if (seen_global_symbols.emplace(symbol.address, display_name).second)
                        add_entity_observation(display_name, symbol.namespace_name);
                } else {
                    // Labels from references, address-table helpers, analyzers, and other non-global symbol kinds do
                    // not provide prefix evidence. Real PDB globals were collected from pdb_symbols above.
                    continue;
                }
            }
            auto entity_namespace_plan = core::EntityNamespaceInferencePlan::build(namespace_observations);
            span.attribute("recode.analysis.namespace_inference_entity_count",
                           static_cast<std::int64_t>(namespace_observations.size()));
            span.attribute("recode.analysis.namespace_inference_supported_prefixes",
                           static_cast<std::int64_t>(entity_namespace_plan.supported_prefix_count()));
            span.attribute("recode.analysis.namespace_inference_elapsed_ms",
                           std::chrono::duration_cast<std::chrono::milliseconds>(
                               std::chrono::steady_clock::now() - namespace_inference_started).count());
            // The source views remain owned by LegacyAnalysisContext, so discard the temporary observation records
            // and deduplication trees now. Class-scope and PDB-name indexes stay alive for later materialization.
            std::vector<core::EntityNamespaceInferenceObservation>{}.swap(namespace_observations);
            std::set<std::pair<std::string_view, std::string_view>>{}.swap(seen_named_types);
            std::set<std::pair<std::string_view, std::string_view>>{}.swap(seen_namespace_nodes);
            std::set<std::pair<legacy::Address, std::string_view>>{}.swap(seen_global_symbols);
            std::set<legacy::Address>{}.swap(seen_function_entries);
            const auto transform_pdb_scope_path = [&](std::string_view source_path) {
                std::size_t begin{};
                while (begin < source_path.size()) {
                    const auto separator = source_path.find("::", begin);
                    const auto end = separator == std::string_view::npos ? source_path.size() : separator;
                    const auto component = source_path.substr(begin, end - begin);
                    const auto parent_path = begin < 2U ? std::string_view{} : source_path.substr(0U, begin - 2U);
                    const bool composite_scope = composite_scope_components.contains(
                        std::pair<std::string_view, std::string_view>{parent_path, component});
                    if (composite_scope) {
                        const auto namespace_prefix = source_path.substr(0U, begin == 0U ? 0U : begin - 2U);
                        auto transformed_path = entity_namespace_plan.apply_namespace_path(namespace_prefix);
                        if (!transformed_path.empty())
                            transformed_path += "::";
                        transformed_path.append(source_path.substr(begin));
                        return transformed_path;
                    }
                    if (separator == std::string_view::npos)
                        break;
                    begin = separator + 2U;
                }
                return entity_namespace_plan.apply_namespace_path(source_path);
            };
            auto pdb_type_graph = import_pdb_type_graph(
                legacy_context.pdb_types(), signature_types,
                snapshot.architecture ? snapshot.architecture->pointer_size : 0U, pdb_signature_type_indices,
                pdb_data_symbol_type_indices, &entity_namespace_plan);
            span.attribute("recode.analysis.pdb_type_graph_node_count",
                           static_cast<std::int64_t>(legacy_context.pdb_types().size()));
            span.attribute("recode.analysis.pdb_imported_type_count",
                           static_cast<std::int64_t>(pdb_type_graph.descriptors.size()));
            const auto emitted_pdb_type_count = std::accumulate(
                pdb_type_graph.generated_source_files.begin(), pdb_type_graph.generated_source_files.end(),
                std::size_t{}, [](std::size_t count, const auto& file) {
                    return count + std::ranges::count_if(file.members, [](const auto& member) {
                               return member.entity_kind == core::GeneratedSourceEntityKind::data_type &&
                                      member.role == core::GeneratedSourceEntityRole::declaration;
                           });
                });
            span.attribute("recode.analysis.pdb_emitted_type_count",
                           static_cast<std::int64_t>(emitted_pdb_type_count));
            span.attribute("recode.analysis.pdb_skipped_type_count",
                           static_cast<std::int64_t>(pdb_type_graph.skipped_type_count));
            for (auto& [type_id, type] : pdb_type_graph.descriptors) {
                const auto existing = signature_types.find(type_id);
                bool changed = existing == signature_types.end();
                if (existing != signature_types.end()) {
                    type.revision = existing->second.revision;
                    changed = core::events::encode_data_type(config.id, type) !=
                              core::events::encode_data_type(config.id, existing->second);
                }
                signature_types.insert_or_assign(type_id, type);
                if (changed)
                    promoted_mutations.push_back(core::events::type_state_changed(config.id, type, correlation));
            }
            std::map<std::string, core::GeneratedSourceFile> imported_source_files;
            for (auto& file : pdb_type_graph.generated_source_files)
                imported_source_files.emplace(file.id, std::move(file));
            std::vector<std::string> imported_file_ids;
            imported_file_ids.reserve(imported_source_files.size());
            for (const auto& [file_id, unused] : imported_source_files) {
                static_cast<void>(unused);
                imported_file_ids.push_back(file_id);
            }
            std::map<std::string, core::GeneratedSourceFile, std::less<>> current_source_files;
            constexpr auto generated_file_batch_size =
                core::contracts::maximum_generated_source_file_identity_batch_size;
            if (snapshot.query)
                for (std::size_t offset{}; offset < imported_file_ids.size(); offset += generated_file_batch_size) {
                    const auto count = std::min(generated_file_batch_size, imported_file_ids.size() - offset);
                    const auto selected = snapshot.query->generated_source_files_by_identity(
                        std::span<const std::string>{imported_file_ids}.subspan(offset, count));
                    if (!selected) {
                        span.fail(selected.error(), "read_pdb_generated_source_files");
                        return std::unexpected(selected.error());
                    }
                    for (auto& file : *selected)
                        current_source_files.emplace(file.id, std::move(file));
                }
            for (auto& [file_id, file] : imported_source_files) {
                const auto current = current_source_files.find(file_id);
                const bool file_changed = current == current_source_files.end() ||
                    current->second.relative_path != file.relative_path || current->second.kind != file.kind ||
                    current->second.order_mode != file.order_mode || current->second.sort_key != file.sort_key ||
                    current->second.group_by_namespace != file.group_by_namespace ||
                    current->second.namespace_order != file.namespace_order || current->second.members != file.members;
                if (!file_changed)
                    continue;
                if (current != current_source_files.end())
                    file.revision = current->second.revision + 1U;
                promoted_mutations.push_back(core::events::generated_source_file_state_changed(
                    config.id, file, correlation, true));
            }
            // The persistent type model is indexed by canonical IDs, while legacy analysis emits type spellings. Build
            // a resolver only for names already represented in the project; keep unrecognized spellings in the
            // DataObject display rather than inventing catalog types that source generation cannot define.
            std::set<std::string> legacy_data_type_names;
            for (const auto& [address, legacy_data] : legacy_context.data()) {
                static_cast<void>(address);
                if (!legacy_data.string_data && !legacy_data.type.empty())
                    legacy_data_type_names.insert(legacy_data.type);
            }
            std::map<std::string, std::string> legacy_data_type_ids;
            for (const auto& [type_id, type] : signature_types) {
                const bool requested_name = legacy_data_type_names.contains(type.name);
                const bool requested_id = legacy_data_type_names.contains(type_id);
                if (!requested_name && !requested_id)
                    continue;
                if (requested_name) {
                    const auto existing = legacy_data_type_ids.find(type.name);
                    if (existing == legacy_data_type_ids.end() ||
                        signature_types.at(existing->second).source_priority < type.source_priority)
                        legacy_data_type_ids.insert_or_assign(type.name, type_id);
                }
                if (requested_id)
                    legacy_data_type_ids.try_emplace(type_id, type_id);
            }
            const auto resolve_legacy_data_type = [&](std::string_view type_name) -> std::optional<core::DataTypeId> {
                if (type_name.empty())
                    return std::nullopt;
                const std::string owned_type_name{type_name};
                if (const auto found = legacy_data_type_ids.find(owned_type_name);
                    found != legacy_data_type_ids.end())
                    return core::DataTypeId{found->second};
                if (signature_types.contains(owned_type_name))
                    return core::DataTypeId{owned_type_name};
                return std::nullopt;
            };

            std::map<legacy::Address, core::DataTypeId> pdb_data_type_ids_by_address;
            std::set<legacy::Address> ambiguous_pdb_data_type_addresses;
            for (const auto& pdb_symbol : legacy_context.pdb_symbols()) {
                if (pdb_symbol.function || pdb_symbol.type_index == 0U)
                    continue;
                const auto type = pdb_type_graph.type_ids_by_index.find(pdb_symbol.type_index);
                if (type == pdb_type_graph.type_ids_by_index.end())
                    continue;
                const core::DataTypeId type_id{type->second};
                const auto [existing, inserted] = pdb_data_type_ids_by_address.try_emplace(pdb_symbol.address, type_id);
                if (!inserted && existing->second != type_id)
                    ambiguous_pdb_data_type_addresses.insert(pdb_symbol.address);
            }
            for (const auto address : ambiguous_pdb_data_type_addresses)
                pdb_data_type_ids_by_address.erase(address);

            std::size_t promoted_data_object_count{};
            std::vector<core::DataObject> promoted_data_objects;
            // Each accepted legacy DataObject is projected once with its stable address identity. A string record not
            // present in the address-keyed data map is emitted separately because the analyzer can retain overlapping
            // string extents at the same start address.
            const auto promote_data_object = [&](const legacy::DataObject& legacy_data, std::string id)
                -> core::Result<void> {
                if (!complete_profile && legacy_data.producer == "legacy-context") {
                    // A partial run reconstructs only PE loader defaults, not the complete persisted context. These
                    // records are not new analyzer findings and cannot replace or augment migrated project data.
                    return {};
                }
                const auto size = static_cast<std::uint64_t>(legacy_data.size);
                if (size == 0U || size - 1U > std::numeric_limits<std::uint64_t>::max() - legacy_data.address) {
                    // Context insertion rejects zero lengths; validate the inclusive range again at the durable model
                    // boundary so malformed analyzer output cannot wrap onto an unrelated address.
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "Legacy analyzer produced a data object with an invalid address range"));
                }
                const core::Address start{core::AddressSpaceId{"ram"}, legacy_data.address};
                core::DataObject data;
                data.id = core::EntityId{std::move(id)};
                data.range = {start, core::Address{start.space, start.offset + size - 1U}};
                // Legacy string width/type spellings are analyzer hints rather than canonical catalog IDs. Preserve
                // the string flag/value and leave the type unresolved so Listing can render a string DataEntry.
                if (!legacy_data.string_data) {
                    if (const auto pdb_type = pdb_data_type_ids_by_address.find(legacy_data.address);
                        pdb_type != pdb_data_type_ids_by_address.end()) {
                        data.type = pdb_type->second;
                        data.type_state = core::FactState::present;
                    } else if (const auto type = resolve_legacy_data_type(legacy_data.type)) {
                        data.type = *type;
                        data.type_state = core::FactState::present;
                    }
                }
                if (legacy_data.string_data || legacy_data.type.empty()) {
                    data.display = legacy_data.value;
                } else if (legacy_data.value.empty()) {
                    data.display = legacy_data.type;
                } else {
                    data.display = legacy_data.type + ": " + legacy_data.value;
                }
                data.value = legacy_data.value;
                data.value_state = legacy_data.value.empty() ? core::FactState::unknown : core::FactState::present;
                data.selection = core::CandidateSelectionState::selected;
                data.read_only = legacy_data.read_only;
                data.aligned = legacy_data.alignment;
                data.string_value = legacy_data.string_data;
                data.provenance = legacy_analysis_data_provenance(legacy_data.producer);
                promoted_data_objects.push_back(std::move(data));
                ++promoted_data_object_count;
                return {};
            };
            for (const auto& [address, legacy_data] : legacy_context.data()) {
                static_cast<void>(address);
                const auto id = legacy_data.string_data
                                    ? std::format("data.analysis.string.0x{:X}.0x{:X}", legacy_data.address,
                                                  legacy_data.size)
                                    : std::format("data.analysis.object.0x{:X}", legacy_data.address);
                if (const auto promoted = promote_data_object(legacy_data, id); !promoted) {
                    span.fail(promoted.error(), "promote_legacy_data_object");
                    return std::unexpected(promoted.error());
                }
            }
            // PE exports provide a stable name/address identity but no declared type. When PDB publishes a typed
            // global at that address and no other analyzer supplied a data object, materialize the PDB type as the
            // canonical typed-data fact so global lookup and generated declarations retain it across providers.
            for (const auto& [address, type_id] : pdb_data_type_ids_by_address) {
                if (legacy_context.data().contains(address))
                    continue;
                const auto type = signature_types.find(type_id.value());
                if (type == signature_types.end() || type->second.size == 0U ||
                    type->second.size > std::numeric_limits<std::uint32_t>::max())
                    continue;
                legacy::DataObject pdb_data{address, static_cast<std::uint32_t>(type->second.size), type->second.name,
                                            {}, false, false, false};
                pdb_data.producer = "pdb-universal";
                const auto id = std::format("data.analysis.pdb.0x{:X}", address);
                if (const auto promoted = promote_data_object(pdb_data, id); !promoted) {
                    span.fail(promoted.error(), "promote_pdb_global_data_object");
                    return std::unexpected(promoted.error());
                }
            }
            for (const auto& legacy_string : legacy_context.strings()) {
                const auto existing = legacy_context.data().find(legacy_string.address);
                if (existing != legacy_context.data().end() && existing->second.string_data &&
                    existing->second.size == legacy_string.size && existing->second.type == legacy_string.type &&
                    existing->second.value == legacy_string.value) {
                    // The address-keyed DataObject pass already emitted this exact string; keep only additional
                    // overlapping StringRecords as separate candidates.
                    continue;
                }
                legacy::DataObject string_data{legacy_string.address, legacy_string.size, legacy_string.type,
                                               legacy_string.value, false, legacy_string.aligned, true,
                                               legacy_string.character_width};
                string_data.producer = legacy_string.producer;
                const auto id = std::format("data.analysis.string.0x{:X}.0x{:X}", legacy_string.address,
                                            legacy_string.size);
                if (const auto promoted = promote_data_object(string_data, id); !promoted) {
                    span.fail(promoted.error(), "promote_legacy_string_candidate");
                    return std::unexpected(promoted.error());
                }
            }

            if (!snapshot.query) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Legacy data-object reconciliation requires the pinned project query");
                span.fail(error, "data_object_reconciliation_query");
                return std::unexpected(error);
            }
            std::vector<core::Address> data_addresses;
            data_addresses.reserve(promoted_data_objects.size());
            for (const auto& data : promoted_data_objects)
                data_addresses.push_back(data.range.start);
            std::ranges::sort(data_addresses);
            data_addresses.erase(std::unique(data_addresses.begin(), data_addresses.end()), data_addresses.end());
            std::map<core::Address, core::DataObject> selected_roots;
            constexpr auto listing_page_size = core::contracts::maximum_listing_query_page_size;
            for (std::size_t offset{}; offset < data_addresses.size(); offset += listing_page_size) {
                const auto count = std::min(listing_page_size, data_addresses.size() - offset);
                const auto roots = snapshot.query->data_objects_starting_at(
                    std::span<const core::Address>{data_addresses}.subspan(offset, count), true);
                if (!roots) {
                    span.fail(roots.error(), "resolve_selected_data_object_roots");
                    return std::unexpected(roots.error());
                }
                for (const auto& root : *roots)
                    selected_roots.insert_or_assign(root.range.start, root);
            }
            std::map<std::string, std::vector<core::events::EventDraft>> expected_data_events_by_provenance;
            for (auto& data : promoted_data_objects) {
                if (const auto selected = selected_roots.find(data.range.start);
                    selected != selected_roots.end() && selected->second.provenance != "legacy-analysis" &&
                    !selected->second.provenance.starts_with("legacy-analysis:"))
                    data.selection = core::CandidateSelectionState::candidate;
                const auto identity = data.id.value();
                expected_data_events_by_provenance[data.provenance].push_back(core::events::data_object_state_changed(
                    config.id, data, correlation, "legacy-analysis",
                    "legacy-analysis-data-" + identity + "-" + correlation.value()));
            }
            for (auto& [provenance, events] : expected_data_events_by_provenance) {
                static_cast<void>(provenance);
                std::ranges::sort(events, {}, &core::events::EventDraft::aggregate_id);
            }

            constexpr auto reconciliation_page_size = core::contracts::maximum_project_model_enumeration_page_size;
            std::vector<core::events::EventDraft> no_expected_data_events;
            const auto reconcile_exact_data_provenance = [&](std::string_view provenance,
                                                              std::vector<core::events::EventDraft>& expected_events)
                -> core::Result<void> {
                std::size_t expected_data_index{};
                std::string data_cursor;
                while (true) {
                    const auto old_rows = snapshot.query->data_objects_by_provenance_page(
                        provenance, data_cursor, reconciliation_page_size);
                    if (!old_rows)
                        return std::unexpected(old_rows.error());
                    if (old_rows->empty())
                        break;
                    for (const auto& old : *old_rows) {
                        data_cursor = old.id.value();
                        while (expected_data_index < expected_events.size() &&
                               expected_events[expected_data_index].aggregate_id < data_cursor) {
                            promoted_mutations.push_back(std::move(expected_events[expected_data_index++]));
                        }
                        if (expected_data_index < expected_events.size() &&
                            expected_events[expected_data_index].aggregate_id == data_cursor) {
                            const auto old_snapshot = core::events::data_object_state_changed(
                                config.id, old, correlation, "legacy-analysis");
                            if (old_snapshot.payload != expected_events[expected_data_index].payload)
                                promoted_mutations.push_back(std::move(expected_events[expected_data_index]));
                            ++expected_data_index;
                        } else {
                            promoted_mutations.push_back(core::events::data_object_removed(
                                config.id, old.id, correlation,
                                "legacy-analysis-remove-" + data_cursor + "-" + correlation.value(),
                                "legacy-analysis"));
                        }
                    }
                    if (old_rows->size() < reconciliation_page_size)
                        break;
                }
                while (expected_data_index < expected_events.size())
                    promoted_mutations.push_back(std::move(expected_events[expected_data_index++]));
                return {};
            };
            if (complete_profile) {
                // Retire pre-scope data snapshots left by earlier builds before sweeping all producer-scoped rows.
                if (const auto reconciled = reconcile_exact_data_provenance("legacy-analysis", no_expected_data_events);
                    !reconciled) {
                    span.fail(reconciled.error(), "page_legacy_data_objects");
                    return std::unexpected(reconciled.error());
                }
                auto expected_provenance = expected_data_events_by_provenance.begin();
                std::size_t expected_data_index{};
                std::string after_provenance;
                std::string after_entity_id;
                while (true) {
                    const auto old_rows = snapshot.query->data_objects_with_provenance_prefix_page(
                        "legacy-analysis:", after_provenance, after_entity_id, reconciliation_page_size);
                    if (!old_rows) {
                        span.fail(old_rows.error(), "page_legacy_data_object_producers");
                        return std::unexpected(old_rows.error());
                    }
                    if (old_rows->empty())
                        break;
                    for (const auto& old : *old_rows) {
                        after_provenance = old.provenance;
                        after_entity_id = old.id.value();
                        while (expected_provenance != expected_data_events_by_provenance.end() &&
                               expected_provenance->first < old.provenance) {
                            const auto& events = expected_provenance->second;
                            while (expected_data_index < events.size())
                                promoted_mutations.push_back(std::move(expected_provenance->second[expected_data_index++]));
                            ++expected_provenance;
                            expected_data_index = 0U;
                        }
                        if (expected_provenance != expected_data_events_by_provenance.end() &&
                            expected_provenance->first == old.provenance) {
                            const auto& events = expected_provenance->second;
                            while (expected_data_index < events.size() &&
                                   events[expected_data_index].aggregate_id < old.id.value())
                                promoted_mutations.push_back(
                                    std::move(expected_provenance->second[expected_data_index++]));
                            if (expected_data_index < events.size() &&
                                events[expected_data_index].aggregate_id == old.id.value()) {
                                const auto old_snapshot = core::events::data_object_state_changed(
                                    config.id, old, correlation, "legacy-analysis");
                                if (old_snapshot.payload != events[expected_data_index].payload)
                                    promoted_mutations.push_back(
                                        std::move(expected_provenance->second[expected_data_index]));
                                ++expected_data_index;
                            } else {
                                promoted_mutations.push_back(core::events::data_object_removed(
                                    config.id, old.id, correlation,
                                    "legacy-analysis-remove-" + old.id.value() + "-" + correlation.value(),
                                    "legacy-analysis"));
                            }
                        } else {
                            promoted_mutations.push_back(core::events::data_object_removed(
                                config.id, old.id, correlation,
                                "legacy-analysis-remove-" + old.id.value() + "-" + correlation.value(),
                                "legacy-analysis"));
                        }
                    }
                    if (old_rows->size() < reconciliation_page_size)
                        break;
                }
                while (expected_provenance != expected_data_events_by_provenance.end()) {
                    const auto& events = expected_provenance->second;
                    while (expected_data_index < events.size())
                        promoted_mutations.push_back(std::move(expected_provenance->second[expected_data_index++]));
                    ++expected_provenance;
                    expected_data_index = 0U;
                }
            } else {
                // The selected profile runs against a fresh PE compatibility context, not a complete hydrated view
                // of its persisted output. Publish only new or changed rows for producers that emitted facts; an
                // omitted row is not proof of deletion when the selected analyzer did not see its durable inputs.
                for (auto& [provenance, expected_events] : expected_data_events_by_provenance) {
                    std::size_t expected_data_index{};
                    std::string data_cursor;
                    while (true) {
                        const auto old_rows = snapshot.query->data_objects_by_provenance_page(
                            provenance, data_cursor, reconciliation_page_size);
                        if (!old_rows) {
                            span.fail(old_rows.error(), "page_legacy_data_objects");
                            return std::unexpected(old_rows.error());
                        }
                        if (old_rows->empty())
                            break;
                        for (const auto& old : *old_rows) {
                            data_cursor = old.id.value();
                            while (expected_data_index < expected_events.size() &&
                                   expected_events[expected_data_index].aggregate_id < data_cursor) {
                                promoted_mutations.push_back(std::move(expected_events[expected_data_index++]));
                            }
                            if (expected_data_index < expected_events.size() &&
                                expected_events[expected_data_index].aggregate_id == data_cursor) {
                                const auto old_snapshot = core::events::data_object_state_changed(
                                    config.id, old, correlation, "legacy-analysis");
                                if (old_snapshot.payload != expected_events[expected_data_index].payload)
                                    promoted_mutations.push_back(std::move(expected_events[expected_data_index]));
                                ++expected_data_index;
                            }
                            // Persisted rows missing from this partial context remain current. Only complete profiles
                            // have enough analyzer input to infer producer-scoped removals safely.
                        }
                        if (old_rows->size() < reconciliation_page_size)
                            break;
                    }
                    while (expected_data_index < expected_events.size())
                        promoted_mutations.push_back(std::move(expected_events[expected_data_index++]));
                }
            }
            span.attribute("recode.analysis.data_object_count", static_cast<std::int64_t>(promoted_data_object_count));
            span.attribute("recode.analysis.string_count",
                           static_cast<std::int64_t>(legacy_context.strings().size()));
            std::size_t promoted_stack_variable_count{};
            for (const auto& [entry, legacy_function] : legacy_context.functions()) {
                const core::FunctionKey function_key{core::EntityId{core::make_function_identifier(entry)},
                                                     core::Address{core::AddressSpaceId{"ram"}, entry}};
                const auto current_function = snapshot.query ? snapshot.query->function_at(function_key.entry)
                                                             : std::nullopt;
                // A selected legacy analyzer is run in a fresh PE context, so unchanged exports can still carry
                // one-byte loader seeds. Start from durable state and merge only facts that this partial pass adds.
                core::FunctionSnapshot function =
                    (!complete_profile && current_function) ? *current_function : core::FunctionSnapshot{};
                function.key = current_function ? current_function->key : function_key;
                const std::string fallback_name = core::make_function_identifier(entry);
                const bool has_imported_name = !legacy_function.name.empty() &&
                                               legacy_function.name != fallback_name &&
                                               !legacy_function.name.starts_with("FUN_");
                if (has_imported_name || function.name.empty())
                    function.name = legacy_function.name.empty() ? fallback_name : legacy_function.name;
                // PDB namespace ownership survives legacy promotion so the project and decompiler can keep a method
                // basename distinct from its containing class or C++ namespace.
                if (!legacy_function.namespace_name.empty() || function.namespace_name.empty())
                    function.namespace_name = legacy_function.namespace_name;
                const bool infer_function_name = legacy_function.name_source != legacy::SymbolSource::default_source;
                const auto inferred_function = entity_namespace_plan.apply(
                    infer_function_name ? std::string_view{function.name} : std::string_view{},
                    transform_pdb_scope_path(function.namespace_name));
                if (infer_function_name)
                    function.name = inferred_function.name;
                function.namespace_name = inferred_function.namespace_name;
                if (profile_reanalyzes_function_bodies || !current_function)
                    function.analysis_status = "analyzed";
                const bool inferred_undefined_function = !legacy_function.analysis_provenance.empty() &&
                    (!current_function || current_function->source.starts_with("undefined_function_coverage"));
                if (inferred_undefined_function)
                    function.analysis_status = legacy_function.analysis_provenance;
                function.no_return = function.no_return || legacy_function.no_return;
                function.undefined = complete_profile ? legacy_function.undefined
                                                      : (function.undefined || legacy_function.undefined);
                // Partial analyzer selections can add a positive external/thunk fact without having run the provider
                // that can prove the negative case, so only a complete profile clears prior truth values.
                if (complete_profile || legacy_function.external) {
                    function.external = legacy_function.external;
                    function.external_state = core::FactState::present;
                }
                if (complete_profile || legacy_function.thunk || legacy_function.thunk_target) {
                    if (legacy_function.thunk_target) {
                        const core::Address thunk_target_entry{core::AddressSpaceId{"ram"},
                                                               *legacy_function.thunk_target};
                        const auto current_thunk_target = snapshot.query
                                                              ? snapshot.query->function_at(thunk_target_entry)
                                                              : std::nullopt;
                        function.thunk_target = core::FunctionKey{
                            current_thunk_target ? current_thunk_target->key.entity
                                                 : core::EntityId{
                                                       core::make_function_identifier(*legacy_function.thunk_target)},
                            thunk_target_entry};
                        function.thunk_target_state = core::FactState::present;
                    } else if (legacy_function.thunk) {
                        function.thunk_target.reset();
                        function.thunk_target_state = core::FactState::unavailable;
                    } else {
                        function.thunk_target.reset();
                        function.thunk_target_state = core::FactState::empty;
                    }
                }
                if (legacy_function.stack_frame_size != 0U) {
                    // Core stack offsets use the same unsigned two's-complement encoding as recovered decompiler
                    // storage, preserving negative legacy stack-pointer deltas without narrowing them.
                    function.stack_frame = core::VariableStorage{{core::StorageLocation{
                        "stack", static_cast<std::uint64_t>(legacy_function.stack_pointer_delta),
                        legacy_function.stack_frame_size}}};
                    function.stack_frame_state = core::FactState::present;
                } else if (complete_profile) {
                    function.stack_frame.reset();
                    function.stack_frame_state = core::FactState::empty;
                }
                // A selected profile may not have run stack recovery. Replace its owned variable set only when a full
                // profile or fresh stack output provides evidence; retain variables owned by users and other services.
                if (complete_profile && current_function) {
                    // A complete analyzer profile replaces its own stack variables but must not erase committed user
                    // variables or facts owned by another analysis provider.
                    for (const auto& current_variable : current_function->variables)
                        if (!current_variable.source.starts_with("legacy-analysis-"))
                            function.variables.push_back(current_variable);
                }
                if (complete_profile || !legacy_function.stack_variables.empty()) {
                    std::erase_if(function.variables, [](const core::VariableDescription& variable) {
                        return variable.source.starts_with("legacy-analysis-");
                    });
                    for (const auto& legacy_variable : legacy_function.stack_variables) {
                        if (legacy_variable.size == 0U)
                            continue;
                        const auto stack_offset = static_cast<std::uint64_t>(legacy_variable.offset);
                        const auto variable_scope = legacy_variable.parameter ? ".parameter.legacy-stack."
                                                                              : ".local.legacy-stack.";
                        core::VariableDescription variable;
                        variable.id = core::EntityId{function.key.entity.value() + variable_scope + "0x" +
                                                     std::format("{:X}.0x{:X}", stack_offset, legacy_variable.size)};
                        variable.name_state = legacy_variable.name.empty() ? core::FactState::unknown
                                                                           : core::FactState::present;
                        variable.name = legacy_variable.name;
                        variable.storage_state = core::FactState::present;
                        variable.storage.pieces.emplace_back("stack", stack_offset, legacy_variable.size);
                        variable.source = legacy_variable.parameter ? "legacy-analysis-parameter"
                                                                    : "legacy-analysis-local";
                        variable.committed = true;
                        function.variables.push_back(std::move(variable));
                        ++promoted_stack_variable_count;
                    }
                    function.variables_state = std::ranges::any_of(
                                                   function.variables, [](const core::VariableDescription& variable) {
                                                       return variable.committed;
                                                   })
                                                   ? core::FactState::present
                                                   : core::FactState::empty;
                }
                const auto current_signature = current_function ? current_function->signature : std::nullopt;
                auto imported_signature = import_pdb_signature_by_type_index(
                    legacy_function, legacy_context.pdb_types(), pdb_type_graph.type_ids_by_index,
                    snapshot.architecture ? snapshot.architecture->compiler_spec_id : std::string{});
                if (!imported_signature)
                    imported_signature = import_legacy_signature(
                        legacy_function, signature_types,
                        snapshot.architecture ? snapshot.architecture->pointer_size : 0U,
                        snapshot.architecture ? snapshot.architecture->compiler_spec_id : std::string{},
                        &entity_namespace_plan);

                const bool unresolved_analysis_placeholder = current_signature &&
                    current_signature->source == "analysis" && current_signature->parameters.empty();
                if (unresolved_analysis_placeholder && !imported_signature)
                    function.signature.reset();
                const bool keep_current_signature = current_signature && !unresolved_analysis_placeholder &&
                    (current_signature->source == "user" || !imported_signature ||
                     function_signature_source_priority(current_signature->source) >
                         function_signature_source_priority(imported_signature->signature.source));
                if (keep_current_signature) {
                    // A missing or lower-priority analyzer fact is not evidence that a recovered prototype was
                    // revoked. An empty analysis placeholder remains recoverable from native decompilation instead.
                    function.signature = current_signature;
                } else if (imported_signature) {
                    function.signature = imported_signature->signature;
                    for (auto& [type_id, type] : imported_signature->synthesized_types) {
                        const auto [known, inserted] = signature_types.try_emplace(type_id, std::move(type));
                        static_cast<void>(known);
                        if (inserted && emitted_signature_type_ids.insert(type_id).second) {
                            promoted_mutations.push_back(
                                core::events::type_state_changed(config.id, signature_types.at(type_id), correlation));
                            if (imported_signature->signature.source == "pdb")
                                emitted_pdb_signature_type_ids.insert(type_id);
                            else
                                emitted_legacy_signature_type_ids.insert(type_id);
                        }
                    }
                    ++promoted_function_signature_count;
                    if (imported_signature->signature.source == "pdb")
                        ++imported_signature_count;
                } else if (legacy_function.signature_committed) {
                    // Do not publish a partial prototype when exact TPI references or safe spelling conversion
                    // cannot represent every part of the committed function signature.
                    if (legacy_function.signature_source == legacy::SymbolSource::imported)
                        ++unsupported_signature_count;
                    else
                        ++unsupported_legacy_signature_count;
                }
                const auto current_body_bytes = current_function ? function_body_byte_count(current_function->body) : 0U;
                const auto legacy_body_bytes =
                    function_body_byte_count(std::span<const legacy::AddressRange>{legacy_function.body_ranges},
                                             static_cast<std::uint64_t>(legacy_function.body.size()));
                const bool legacy_body_is_more_complete =
                    !current_function || profile_reanalyzes_function_bodies || current_body_bytes == 0U ||
                    legacy_body_bytes > current_body_bytes ||
                    (legacy_body_bytes == current_body_bytes &&
                     (legacy_function.instruction_starts.size() > current_function->instruction_starts.size() ||
                      legacy_function.blocks.size() > current_function->blocks.size()));
                if (legacy_body_is_more_complete) {
                    function.analysis_status = "analyzed";
                    function.body = core::AddressRangeSet{};
                    for (const auto& range : legacy_function.body_ranges)
                        function.body.add(core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, range.start},
                                                             core::Address{core::AddressSpaceId{"ram"}, range.end}});
                    if (function.body.empty() && !legacy_function.body.empty())
                        function.body.add(core::AddressRange{
                            core::Address{core::AddressSpaceId{"ram"}, *legacy_function.body.begin()},
                            core::Address{core::AddressSpaceId{"ram"}, *legacy_function.body.rbegin()}});
                    function.instruction_starts.assign(legacy_function.instruction_starts.begin(),
                                                       legacy_function.instruction_starts.end());
                    function.blocks.clear();
                } else if (!profile_reanalyzes_function_bodies) {
                    // A narrower partial-profile body is missing evidence, not a deletion of the analyzed function.
                    ++preserved_canonical_function_body_count;
                }
                // Legacy successors name block starts; translate both edges to the same deterministic event IDs.
                std::map<std::uint64_t, core::EntityId> block_ids_by_start;
                if (legacy_body_is_more_complete) {
                    for (std::size_t block_index = 0; block_index < legacy_function.blocks.size(); ++block_index) {
                        const auto& legacy_block = legacy_function.blocks[block_index];
                        const auto id =
                            core::EntityId{function.key.entity.value() + ".block." + std::to_string(block_index)};
                        block_ids_by_start.try_emplace(legacy_block.start, id);
                    }
                    for (std::size_t block_index = 0; block_index < legacy_function.blocks.size(); ++block_index) {
                        const auto& legacy_block = legacy_function.blocks[block_index];
                        core::BasicBlock block;
                        block.id =
                            core::EntityId{function.key.entity.value() + ".block." + std::to_string(block_index)};
                        block.kind =
                            legacy_block.start == entry ? core::BasicBlockKind::entry : core::BasicBlockKind::normal;
                        block.ranges.add(core::AddressRange{
                            core::Address{core::AddressSpaceId{"ram"}, legacy_block.start},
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
                }
                // External declarations and stack-only analyzer facts remain useful project entities without a body.
                if (!function.body.empty() || legacy_function.external || legacy_function.thunk ||
                    legacy_function.thunk_target || legacy_function.signature_committed ||
                    !legacy_function.stack_variables.empty() || legacy_function.no_return) {
                    const auto source = inferred_undefined_function ? "undefined_function_coverage" : "legacy-analyzer";
                    auto proposed = core::events::function_state_changed(config.id, function, correlation, source);
                    const auto current = current_function
                                             ? core::events::function_state_changed(config.id, *current_function,
                                                                                    correlation, source)
                                             : core::events::EventDraft{};
                    if (!current_function || proposed.payload != current.payload)
                        promoted_mutations.push_back(std::move(proposed));
                }
            }
            span.attribute("recode.analysis.stack_variable_count",
                           static_cast<std::int64_t>(promoted_stack_variable_count));
            span.attribute("recode.analysis.function_signature_count",
                           static_cast<std::int64_t>(promoted_function_signature_count));
            span.attribute("recode.analysis.pdb_function_signature_count",
                           static_cast<std::int64_t>(imported_signature_count));
            span.attribute("recode.analysis.pdb_function_signature_unsupported_count",
                           static_cast<std::int64_t>(unsupported_signature_count));
            span.attribute("recode.analysis.legacy_function_signature_unsupported_count",
                           static_cast<std::int64_t>(unsupported_legacy_signature_count));
            span.attribute("recode.analysis.preserved_canonical_function_body_count",
                           static_cast<std::int64_t>(preserved_canonical_function_body_count));
            span.attribute("recode.analysis.pdb_signature_type_count",
                           static_cast<std::int64_t>(emitted_pdb_signature_type_ids.size()));
            span.attribute("recode.analysis.legacy_signature_type_count",
                           static_cast<std::int64_t>(emitted_legacy_signature_type_ids.size()));
            if (imported_signature_count != 0U || unsupported_signature_count != 0U)
                telemetry::log(
                    telemetry::Severity::info, "analysis", "Promoted imported PDB function prototypes",
                    std::array{telemetry::Field{"recode.program.id", config.id.value()},
                               telemetry::Field{"recode.analysis.pdb_function_signature_count",
                                                static_cast<std::int64_t>(imported_signature_count)},
                               telemetry::Field{"recode.analysis.pdb_function_signature_unsupported_count",
                                                static_cast<std::int64_t>(unsupported_signature_count)},
                               telemetry::Field{"recode.analysis.pdb_signature_type_count",
                                                static_cast<std::int64_t>(emitted_signature_type_ids.size())}});
            // A matching PDB data record is authoritative for a global's identity, name, and type. Remove the PE
            // export row at that address before publishing the PDB row so later search and source generation never
            // have to choose between two global symbols. The address working set is bounded by this PDB pass; PE
            // export identities are read in indexed pages rather than hydrating the project symbol catalog.
            std::vector<legacy::Address> pdb_global_addresses;
            for (const auto& pdb_symbol : legacy_context.pdb_symbols())
                if (!pdb_symbol.function)
                    pdb_global_addresses.push_back(pdb_symbol.address);
            std::ranges::sort(pdb_global_addresses);
            pdb_global_addresses.erase(std::unique(pdb_global_addresses.begin(), pdb_global_addresses.end()),
                                       pdb_global_addresses.end());
            if (snapshot.query && !pdb_global_addresses.empty()) {
                constexpr std::size_t symbol_page_size{core::contracts::maximum_project_model_enumeration_page_size};
                std::string symbol_cursor;
                while (true) {
                    const auto export_ids = snapshot.query->symbol_ids_with_prefix_page("export-", symbol_cursor,
                                                                                         symbol_page_size);
                    if (!export_ids) {
                        span.fail(export_ids.error(), "read_pdb_global_export_conflicts");
                        return std::unexpected(export_ids.error());
                    }
                    if (export_ids->empty())
                        break;
                    const auto exports = snapshot.query->symbols_by_identity_checked(*export_ids);
                    if (!exports) {
                        span.fail(exports.error(), "read_pdb_global_export_rows");
                        return std::unexpected(exports.error());
                    }
                    for (const auto& symbol : *exports) {
                        if (!symbol.address ||
                            (symbol.kind != core::SymbolKind::data && symbol.kind != core::SymbolKind::label) ||
                            symbol.source == core::SymbolSource::user || symbol.source_priority >= 3 ||
                            !std::ranges::binary_search(pdb_global_addresses, symbol.address->offset))
                            continue;
                        const auto id = symbol.id.value();
                        promoted_mutations.push_back(core::events::symbol_removed(
                            config.id, symbol.id, correlation,
                            "pdb-global-export-remove-" + id + "-" + correlation.value(), "pdb-universal"));
                    }
                    symbol_cursor = export_ids->back();
                    if (export_ids->size() < symbol_page_size)
                        break;
                }
            }
            // Function state is promoted above, while global PDB names require independent symbol events to survive
            // the temporary legacy analysis context and remain address-searchable after the project commit.
            for (const auto& pdb_symbol : legacy_context.pdb_symbols()) {
                if (pdb_symbol.function)
                    continue;
                if (is_namespace_symbol_kind(pdb_symbol.type))
                    continue;
                core::Symbol symbol;
                symbol.id = core::EntityId{core::make_identifier("pdb", pdb_symbol.address)};
                symbol.address = core::Address{core::AddressSpaceId{"ram"}, pdb_symbol.address};
                symbol.name = pdb_symbol.display_name.empty() ? pdb_symbol.name : pdb_symbol.display_name;
                const auto inferred_symbol = entity_namespace_plan.apply(
                    symbol.name, transform_pdb_scope_path(pdb_symbol.namespace_name));
                symbol.name = inferred_symbol.name;
                symbol.namespace_name = inferred_symbol.namespace_name;
                symbol.kind = core::SymbolKind::data;
                symbol.primary = true;
                symbol.source = core::SymbolSource::pdb;
                symbol.source_priority = 3;
                if (const auto type = pdb_type_graph.type_ids_by_index.find(pdb_symbol.type_index);
                    type != pdb_type_graph.type_ids_by_index.end())
                    symbol.data_type = core::DataTypeId{type->second};
                promoted_mutations.push_back(core::events::symbol_state_changed(config.id, symbol, correlation));
            }
            std::map<legacy::Address, const legacy::ExternalSymbol*> external_symbols_by_address;
            for (const auto& external_symbol : legacy_context.external_symbols())
                external_symbols_by_address.try_emplace(external_symbol.iat_address, &external_symbol);

            std::size_t promoted_symbol_count{};
            std::size_t skipped_unnamed_symbol_count{};
            std::vector<core::events::EventDraft> expected_symbol_events;
            std::map<std::string, std::vector<core::events::EventDraft>> expected_symbol_events_by_prefix;
            for (const auto& legacy_symbol : legacy_context.symbols()) {
                if (!complete_profile && legacy_symbol.producer == "legacy-context") {
                    // Preserve migrated/imported labels until a complete project-backed context can reconcile them.
                    continue;
                }
                const auto& display_name = legacy_symbol.demangled_name.empty() ? legacy_symbol.mangled_name
                                                                                 : legacy_symbol.demangled_name;
                if (display_name.empty()) {
                    // The durable Symbol contract requires a searchable identity; preserve the aggregate skip count
                    // rather than inventing a user-visible name for a nameless analyzer record.
                    ++skipped_unnamed_symbol_count;
                    continue;
                }
                if (legacy_symbol.source == legacy::SymbolSource::imported) {
                    const auto has_pdb_name = [&](std::string_view name) {
                        return !name.empty() && pdb_symbol_names.contains(
                                                    std::to_string(legacy_symbol.address) + "\n" + std::string{name});
                    };
                    // PDB data symbols are already emitted with their resolved type IDs, and PDB function names are
                    // carried by FunctionSnapshot; avoid a duplicate generic symbol for the same PDB row.
                    if (has_pdb_name(legacy_symbol.mangled_name) || has_pdb_name(legacy_symbol.demangled_name))
                        continue;
                }

                core::Symbol symbol;
                symbol.name = display_name;
                const bool namespace_entity = is_namespace_entity_kind(legacy_symbol.kind);
                const bool infer_symbol_name = legacy_symbol.source != legacy::SymbolSource::default_source ||
                                               namespace_entity;
                const auto inferred_symbol = entity_namespace_plan.apply(
                    infer_symbol_name ? std::string_view{symbol.name} : std::string_view{},
                    transform_pdb_scope_path(legacy_symbol.namespace_name),
                    namespace_entity);
                if (infer_symbol_name)
                    symbol.name = inferred_symbol.name;
                symbol.namespace_name = inferred_symbol.namespace_name;
                symbol.primary = legacy_symbol.primary;
                symbol.source_priority = static_cast<std::int32_t>(legacy::symbol_source_priority(legacy_symbol.source));
                switch (legacy_symbol.source) {
                case legacy::SymbolSource::default_source:
                    symbol.source = core::SymbolSource::default_name;
                    break;
                case legacy::SymbolSource::analysis:
                    symbol.source = core::SymbolSource::analysis;
                    break;
                case legacy::SymbolSource::imported:
                    symbol.source = core::SymbolSource::import;
                    break;
                case legacy::SymbolSource::user_defined:
                    symbol.source = core::SymbolSource::user;
                    break;
                }
                // Legacy analyzer kind strings include analyzer names as well as semantic labels. Prefer the known
                // function/data collections when the spelling is not one of the canonical symbol classifications.
                if (legacy_symbol.external) {
                    symbol.kind = core::SymbolKind::external;
                    if (const auto external = external_symbols_by_address.find(legacy_symbol.address);
                        external != external_symbols_by_address.end()) {
                        const auto& external_symbol = *external->second;
                        symbol.external_identity = external_symbol.library;
                        if (!symbol.external_identity.empty())
                            symbol.external_identity.push_back('!');
                        symbol.external_identity += external_symbol.name;
                        if (external_symbol.ordinal)
                            symbol.external_identity += "#" + std::to_string(*external_symbol.ordinal);
                    } else {
                        symbol.external_identity = legacy_symbol.mangled_name;
                    }
                } else if (legacy_symbol.kind == "function" ||
                           legacy_context.functions().contains(legacy_symbol.address)) {
                    symbol.kind = core::SymbolKind::function;
                } else if (legacy_symbol.kind == "data" || legacy_symbol.kind == "global_data") {
                    symbol.kind = core::SymbolKind::data;
                } else if (legacy_symbol.kind == "label" || legacy_symbol.kind == "address_table" ||
                           legacy_symbol.kind == "address_table_index" ||
                           legacy_symbol.kind == "external_parameter") {
                    symbol.kind = core::SymbolKind::label;
                } else if (legacy_context.data().contains(legacy_symbol.address)) {
                    symbol.kind = core::SymbolKind::data;
                } else if (legacy_symbol.kind == "namespace_scope") {
                    symbol.kind = core::SymbolKind::namespace_scope;
                } else {
                    symbol.kind = core::SymbolKind::unknown;
                }
                const bool address_is_resolved = legacy_symbol.address != 0U ||
                                                 legacy_context.functions().contains(legacy_symbol.address) ||
                                                 legacy_context.data().contains(legacy_symbol.address) ||
                                                 external_symbols_by_address.contains(legacy_symbol.address);
                if (address_is_resolved)
                    symbol.address = core::Address{core::AddressSpaceId{"ram"}, legacy_symbol.address};
                if (!legacy_symbol.external && legacy_symbol.mangled_name != display_name)
                    symbol.external_identity = legacy_symbol.mangled_name;
                if (const auto pdb_type = pdb_data_type_ids_by_address.find(legacy_symbol.address);
                    pdb_type != pdb_data_type_ids_by_address.end()) {
                    symbol.data_type = pdb_type->second;
                } else if (const auto data = legacy_context.data().find(legacy_symbol.address);
                           data != legacy_context.data().end() && !data->second.string_data) {
                    symbol.data_type = resolve_legacy_data_type(data->second.type);
                }
                // Content-address snapshots keep each immutable symbol event self-describing; the producer prefix
                // identifies its owner without claiming that this temporary context is complete for that producer.
                const auto symbol_identity =
                    std::to_string(legacy_symbol.address) + "\n" +
                    std::to_string(std::to_underlying(symbol.source)) + "\n" +
                    std::to_string(symbol.source_priority) + "\n" +
                    std::to_string(std::to_underlying(symbol.kind)) + "\n" + symbol.name + "\n" +
                    symbol.namespace_name + "\n" + symbol.external_identity + "\n" + legacy_symbol.kind + "\n" +
                    legacy_symbol.mangled_name + "\n" + legacy_symbol.demangled_name + "\n" +
                    (symbol.primary ? "primary" : "secondary") + "\n" +
                    (symbol.data_type ? symbol.data_type->value() : std::string{});
                const auto producer_prefix = legacy_analysis_symbol_id_prefix(legacy_symbol.producer);
                symbol.id = core::EntityId{producer_prefix + core::sha256_digest_hex(symbol_identity)};
                const auto symbol_id = symbol.id.value();
                auto event = core::events::symbol_state_changed(
                    config.id, symbol, correlation,
                    "legacy-analysis-symbol-" + symbol_id + "-" + correlation.value());
                if (complete_profile)
                    expected_symbol_events.push_back(std::move(event));
                else
                    expected_symbol_events_by_prefix[producer_prefix].push_back(std::move(event));
                ++promoted_symbol_count;
            }
            // The temporary PE context is not authoritative for deletion: it contains only facts produced during
            // this run, while migrated and previously analyzed project symbols remain in the query snapshot. Merge
            // each sorted output with the producer's indexed current-ID pages. Matching content-address IDs need no
            // event, new observations are published, and omitted persisted rows remain untouched until analyzers
            // receive authoritative query-backed project state and expose explicit removals.
            if (!snapshot.query) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Legacy symbol publication requires the pinned project query");
                span.fail(error, "symbol_query_dependency");
                return std::unexpected(error);
            }
            std::size_t emitted_symbol_event_count{};
            const auto append_new_symbol_events = [&](std::string_view id_prefix,
                                                       std::vector<core::events::EventDraft>& expected_events)
                -> core::Result<void> {
                std::ranges::sort(expected_events, {}, &core::events::EventDraft::aggregate_id);
                std::size_t expected_symbol_index{};
                std::string symbol_cursor;
                while (true) {
                    const auto old_ids = snapshot.query->symbol_ids_with_prefix_page(
                        id_prefix, symbol_cursor, reconciliation_page_size);
                    if (!old_ids)
                        return std::unexpected(old_ids.error());
                    if (old_ids->empty())
                        break;
                    for (const auto& old_id : *old_ids) {
                        symbol_cursor = old_id;
                        while (expected_symbol_index < expected_events.size() &&
                               expected_events[expected_symbol_index].aggregate_id < old_id) {
                            promoted_mutations.push_back(std::move(expected_events[expected_symbol_index++]));
                            ++emitted_symbol_event_count;
                        }
                        if (expected_symbol_index < expected_events.size() &&
                            expected_events[expected_symbol_index].aggregate_id == old_id)
                            ++expected_symbol_index; // Identical content-addressed symbol already exists.
                    }
                    if (old_ids->size() < reconciliation_page_size)
                        break;
                }
                while (expected_symbol_index < expected_events.size()) {
                    promoted_mutations.push_back(std::move(expected_events[expected_symbol_index++]));
                    ++emitted_symbol_event_count;
                }
                return {};
            };
            if (complete_profile) {
                if (const auto appended = append_new_symbol_events("symbol.legacy-analysis.", expected_symbol_events);
                    !appended) {
                    span.fail(appended.error(), "page_legacy_symbols");
                    return std::unexpected(appended.error());
                }
            } else {
                for (auto& [producer_prefix, events] : expected_symbol_events_by_prefix) {
                    if (const auto appended = append_new_symbol_events(producer_prefix, events); !appended) {
                        span.fail(appended.error(), "page_legacy_symbols");
                        return std::unexpected(appended.error());
                    }
                }
            }
            span.attribute("recode.analysis.symbol_reconciliation.status", "append_new_preserve_unobserved");
            span.attribute("recode.analysis.symbol_event_count",
                           static_cast<std::int64_t>(emitted_symbol_event_count));
            span.attribute("recode.analysis.symbol_count", static_cast<std::int64_t>(promoted_symbol_count));
            span.attribute("recode.analysis.unnamed_symbol_skip_count",
                           static_cast<std::int64_t>(skipped_unnamed_symbol_count));
            if (!object_store || !projection) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Legacy listing promotion requires the project object store and replayed scope index");
                span.fail(error, "listing_chunk_dependencies");
                return std::unexpected(error);
            }
            constexpr std::string_view legacy_listing_producer{"legacy-analyzer"};
            constexpr std::string_view legacy_listing_candidate{"legacy-profile"};
            constexpr std::string_view sleigh_listing_producer{"sleigh"};
            constexpr std::string_view primary_binary_candidate{"primary-binary"};
            const auto module_id = config.primary_artifact.id.value();
            // Every decoder contributes to the same address-ordered instruction stream. The PE loader's bounded
            // seed and analyzer output therefore replace one canonical scope instead of creating competing
            // producer/candidate rows that Listing must resolve later.
            constexpr std::string_view listing_producer{sleigh_listing_producer};
            constexpr std::string_view listing_candidate{primary_binary_candidate};
            const listing::ListingChunkScopeOwner legacy_owner{"ram", module_id,
                                                                std::string{legacy_listing_producer},
                                                                std::string{legacy_listing_candidate}};
            const auto previous_legacy_scopes_result = projection->listing_chunk_scopes_checked(legacy_owner);
            if (!previous_legacy_scopes_result)
                return std::unexpected(previous_legacy_scopes_result.error());
            const auto& previous_legacy_scopes = *previous_legacy_scopes_result;
            const listing::ListingChunkScopeOwner owner{"ram", module_id, std::string{listing_producer},
                                                         std::string{listing_candidate}};
            constexpr auto replacement_semantics = core::events::ListingChunkReplacementSemantics::replace_producer_scope;
            std::set<std::uint64_t> published_scopes;
            std::set<std::uint64_t> removed_owned_scopes;
            std::vector<core::Instruction> scope_instructions;
            std::optional<std::uint64_t> active_scope;
            bool active_scope_needs_publication{};
            std::size_t chunk_event_count{};
            std::uint64_t project_listing_page_count{};
            std::uint64_t existing_instruction_count{};
            std::uint64_t preserved_instruction_count{};
            std::uint64_t added_instruction_count{};
            std::uint64_t changed_instruction_count{};
            std::uint64_t fast_primary_difference_count{};
            std::uint64_t full_payload_comparison_count{};
            double chunk_publication_duration_ms{};
            std::uint64_t owner_mismatch_count{};
            std::uint64_t unchanged_scope_count{};
            std::optional<std::uint64_t> first_changed_instruction_address;
            std::optional<std::string> first_changed_instruction_field;
            std::optional<std::string> first_changed_instruction_detail;
            std::optional<std::string> first_mismatched_producer;
            std::optional<std::string> first_mismatched_candidate;
            telemetry::Span chunk_span{"analysis.legacy_listing_chunks", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "analysis"};
            const auto reconciliation_started = std::chrono::steady_clock::now();
            if (!snapshot.query) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Legacy listing promotion requires the pinned project Listing query");
                chunk_span.fail(error, "listing_query_dependency");
                span.fail(error, "publish_listing_chunks");
                return std::unexpected(error);
            }

            std::vector<core::contracts::ListingQueryRecord> existing_listing_page;
            std::size_t existing_listing_page_index{};
            std::optional<core::contracts::ListingQueryCursor> existing_listing_cursor;
            bool listing_query_started{};
            bool listing_query_finished{};
            // Walk the already-persisted Listing in indexed pages. Retain only one 512-row page plus the current
            // 16 KiB address scope, so migrated instructions absent from a fresh PE decode survive reanalysis.
            const auto next_existing_instruction = [&]() -> core::Result<std::optional<core::contracts::ListingQueryRecord>> {
                for (;;) {
                    while (existing_listing_page_index < existing_listing_page.size()) {
                        auto record = std::move(existing_listing_page[existing_listing_page_index++]);
                        if (record.module_id != module_id || record.instruction.key.address.space.name() != "ram")
                            continue;
                        if (record.instruction.length == 0U ||
                            record.instruction.length > std::numeric_limits<std::uint32_t>::max())
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "Persisted Listing contains an invalid instruction while reconciling analyzer output"));
                        return std::optional<core::contracts::ListingQueryRecord>{std::move(record)};
                    }
                    if (listing_query_finished)
                        return std::optional<core::contracts::ListingQueryRecord>{};

                    const std::optional<core::Address> start_address =
                        listing_query_started ? std::nullopt
                                               : std::optional<core::Address>{core::Address{core::AddressSpaceId{"ram"}, 0U}};
                    const auto page = snapshot.query->listing_cursor_page(
                        start_address, existing_listing_cursor, core::contracts::maximum_listing_query_page_size,
                        core::contracts::ListingQueryDirection::forward, {},
                        core::contracts::QueryAccessPattern::sequential_scan);
                    if (!page)
                        return std::unexpected(page.error());
                    const bool page_has_records = !page->records.empty();
                    if (page->records.size() > core::contracts::maximum_listing_query_page_size ||
                        page_has_records != page->next_cursor.has_value() || (page->has_more && !page_has_records))
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "Persisted Listing returned an invalid bounded cursor page"));
                    if (page->next_cursor && existing_listing_cursor &&
                        page->next_cursor->address <= existing_listing_cursor->address)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "Persisted Listing cursor did not advance during analyzer reconciliation"));
                    ++project_listing_page_count;
                    existing_listing_page = page->records;
                    existing_listing_page_index = 0U;
                    existing_listing_cursor = page->next_cursor;
                    listing_query_started = true;
                    listing_query_finished = !page->has_more;
                }
            };

            // Keep the adapter's instruction handoff to one aligned scope while preserving the normal commit lane.
            const auto flush_scope = [&]() -> core::Result<void> {
                if (!active_scope)
                    return {};
                if (scope_instructions.empty()) {
                    active_scope.reset();
                    active_scope_needs_publication = false;
                    return {};
                }
                const bool scope_has_removed_owned_instructions = removed_owned_scopes.contains(*active_scope);
                if (!active_scope_needs_publication && !scope_has_removed_owned_instructions) {
                    ++unchanged_scope_count;
                    scope_instructions.clear();
                    active_scope.reset();
                    return {};
                }
                const auto scope_start = *active_scope;
                const auto scope_end = scope_start + listing::instruction_chunk_scope_size - 1U;
                listing::InstructionChunkHeader header{
                    core::AddressSpaceId{"ram"}, module_id, scope_start, scope_end, std::string{listing_producer},
                    std::string{listing_candidate}, effective_primary_sha256,
                    legacy_context.decoder_specification_fingerprint()};
                const auto chunk_publication_started = std::chrono::steady_clock::now();
                auto event = listing::publish_instruction_chunk(
                    *object_store, config.id, header, scope_instructions,
                    replacement_semantics, correlation);
                chunk_publication_duration_ms += std::chrono::duration<double, std::milli>(
                                                     std::chrono::steady_clock::now() - chunk_publication_started)
                                                     .count();
                if (!event)
                    return std::unexpected(event.error());
                // The event remains in the normal session commit batch; publishing the object first makes it safe to
                // retry or abandon this unlocked analysis attempt without ever recording a dangling reference.
                promoted_mutations.push_back(std::move(*event));
                published_scopes.insert(scope_start);
                ++chunk_event_count;
                scope_instructions.clear();
                active_scope.reset();
                active_scope_needs_publication = false;
                return {};
            };

            auto existing_instruction_result = next_existing_instruction();
            if (!existing_instruction_result) {
                chunk_span.fail(existing_instruction_result.error(), "read_existing_listing");
                span.fail(existing_instruction_result.error(), "publish_listing_chunks");
                return std::unexpected(existing_instruction_result.error());
            }
            auto existing_instruction = std::move(*existing_instruction_result);
            auto local_instruction = legacy_context.instructions().begin();
            const auto local_instruction_end = legacy_context.instructions().end();
            const auto matches_target_owner = [&](const core::contracts::ListingQueryRecord& record) {
                return record.module_id == module_id && record.producer_id == listing_producer &&
                       record.candidate_identity == listing_candidate;
            };
            struct ListingPayloadDifference final {
                std::string field;
                std::string decoded_segment;
                std::string persisted_segment;
                std::string decoded_operand_context;
                std::string persisted_operand_context;
            };
            const auto differing_listing_fields = [](std::string_view left, std::string_view right,
                                                     std::size_t maximum_difference_count) {
                const auto bounded_segment = [](std::string_view segment) {
                    constexpr std::size_t maximum_diagnostic_segment_length{192U};
                    if (segment.size() <= maximum_diagnostic_segment_length)
                        return std::string{segment};
                    return std::string{segment.substr(0U, maximum_diagnostic_segment_length)} + "...";
                };
                const auto operand_context = [&](std::string_view payload, std::string_view field) {
                    constexpr std::size_t maximum_operand_context_length{768U};
                    if (!field.starts_with("operand."))
                        return std::string{};
                    const auto operand_end = field.find('.', std::string_view{"operand."}.size());
                    if (operand_end == std::string_view::npos)
                        return std::string{};
                    const auto prefix = field.substr(0U, operand_end + 1U);
                    std::string context;
                    std::size_t offset{};
                    while (offset < payload.size() && context.size() < maximum_operand_context_length) {
                        const auto end = payload.find(';', offset);
                        const auto segment_end = end == std::string_view::npos ? payload.size() : end + 1U;
                        const auto segment = payload.substr(offset, segment_end - offset);
                        const auto separator = segment.find('=');
                        if (separator != std::string_view::npos && segment.substr(0U, separator).starts_with(prefix))
                            context.append(segment);
                        offset = segment_end;
                    }
                    if (offset < payload.size() && context.size() >= maximum_operand_context_length)
                        context += "...";
                    return context;
                };
                std::vector<ListingPayloadDifference> differences;
                std::size_t left_offset{};
                std::size_t right_offset{};
                while (left_offset < left.size() && right_offset < right.size()) {
                    const auto left_end = left.find(';', left_offset);
                    const auto right_end = right.find(';', right_offset);
                    const auto left_segment_end = left_end == std::string_view::npos ? left.size() : left_end + 1U;
                    const auto right_segment_end = right_end == std::string_view::npos ? right.size() : right_end + 1U;
                    const auto left_segment = left.substr(left_offset, left_segment_end - left_offset);
                    const auto right_segment = right.substr(right_offset, right_segment_end - right_offset);
                    if (left_segment != right_segment) {
                        const auto left_separator = left_segment.find('=');
                        const auto right_separator = right_segment.find('=');
                        if (left_separator == std::string_view::npos || right_separator == std::string_view::npos) {
                            differences.push_back(ListingPayloadDifference{"<payload_length_or_field_order>",
                                                                           bounded_segment(left_segment),
                                                                           bounded_segment(right_segment), {}, {}});
                            if (differences.size() >= maximum_difference_count)
                                return differences;
                            left_offset = left_segment_end;
                            right_offset = right_segment_end;
                            continue;
                        }
                        const auto left_field = left_segment.substr(0U, left_separator);
                        const auto right_field = right_segment.substr(0U, right_separator);
                        // Listing snapshots retain the P-code operation count as diagnostic metadata but do not
                        // materialize the P-code operations into ProjectQuery instructions. Comparing this field
                        // against a fresh decode therefore reports every row as changed forever. P-code is derived
                        // from the canonical instruction bytes and decoder, so it must not trigger scope writes.
                        // Hash-object values are likewise decoder-derived details, not canonical Listing operands.
                        // Across the PE loader and compatibility decoder, a PC-relative operand can be represented
                        // as its signed encoded displacement or its resolved target, and signed immediates can differ
                        // only by sign extension. The visible assembly, typed scalar/address, operand shape, and bytes
                        // remain compared above/below, so rewriting an entire immutable chunk for this hash detail
                        // would create permanent analysis churn without changing Listing semantics.
                        const bool derived_hash_object_value =
                            left_field.starts_with("operand.") && left_field.find(".object.") != std::string_view::npos &&
                            left_field.ends_with(".value");
                        if (left_field != right_field ||
                            (left_field != "pcode_count" && !derived_hash_object_value)) {
                            const bool retain_operand_context = differences.size() + 1U < maximum_difference_count;
                            differences.push_back(ListingPayloadDifference{
                                left_field == right_field ? std::string{left_field} : "<field_order>",
                                bounded_segment(left_segment), bounded_segment(right_segment),
                                retain_operand_context ? operand_context(left, left_field) : std::string{},
                                retain_operand_context ? operand_context(right, right_field) : std::string{}});
                            if (differences.size() >= maximum_difference_count)
                                return differences;
                        }
                    }
                    left_offset = left_segment_end;
                    right_offset = right_segment_end;
                }
                if (left_offset != left.size() || right_offset != right.size())
                    differences.push_back(ListingPayloadDifference{"<payload_length>",
                                                                   bounded_segment(left.substr(left_offset)),
                                                                   bounded_segment(right.substr(right_offset)), {}, {}});
                return differences;
            };
            const auto has_fast_primary_difference = [](const core::Instruction& decoded,
                                                        const core::Instruction& persisted) {
                return decoded.key != persisted.key || decoded.length != persisted.length ||
                       decoded.bytes != persisted.bytes || decoded.mnemonic != persisted.mnemonic ||
                       decoded.assembly != persisted.assembly || decoded.instruction_mask != persisted.instruction_mask ||
                       decoded.architecture != persisted.architecture || decoded.flow.kind != persisted.flow.kind ||
                       decoded.flow.target != persisted.flow.target ||
                       decoded.flow.indirect_target != persisted.flow.indirect_target ||
                       decoded.flow.has_fallthrough != persisted.flow.has_fallthrough ||
                       decoded.flow.terminal != persisted.flow.terminal || decoded.provenance != persisted.provenance;
            };
            while (local_instruction != local_instruction_end || existing_instruction) {
                const bool has_local = local_instruction != local_instruction_end;
                const bool has_existing = existing_instruction.has_value();
                const std::uint64_t local_address = has_local ? local_instruction->first : 0U;
                const std::uint64_t existing_address =
                    has_existing ? existing_instruction->instruction.key.address.offset : 0U;
                core::Instruction instruction;
                bool instruction_needs_publication{};

                if (has_local && has_existing && local_address == existing_address) {
                    auto decoded = core::materialize_decoded_instruction(
                        local_instruction->second.instruction,
                        core::Address{core::AddressSpaceId{"ram"}, local_address});
                    decoded.provenance = std::string{listing_producer};
                    const bool fast_primary_difference =
                        has_fast_primary_difference(decoded, existing_instruction->instruction);
                    std::vector<ListingPayloadDifference> instruction_differences;
                    bool same_instruction = !fast_primary_difference;
                    if (fast_primary_difference) {
                        ++fast_primary_difference_count;
                        // Keep one detailed sample for diagnostics; subsequent obvious differences need no payloads.
                        if (!first_changed_instruction_field) {
                            ++full_payload_comparison_count;
                            const auto decoded_payload = core::events::listing_state_payload(decoded);
                            const auto existing_payload =
                                core::events::listing_state_payload(existing_instruction->instruction);
                            instruction_differences =
                                differing_listing_fields(decoded_payload, existing_payload, 8U);
                        }
                    } else {
                        ++full_payload_comparison_count;
                        const auto decoded_payload = core::events::listing_state_payload(decoded);
                        const auto existing_payload =
                            core::events::listing_state_payload(existing_instruction->instruction);
                        instruction_differences = differing_listing_fields(
                            decoded_payload, existing_payload, first_changed_instruction_field ? 1U : 8U);
                        same_instruction = instruction_differences.empty();
                    }
                    const bool same_owner = matches_target_owner(*existing_instruction);
                    instruction_needs_publication = !same_instruction || !same_owner;
                    if (!same_owner) {
                        ++owner_mismatch_count;
                        if (!first_mismatched_producer) {
                            first_mismatched_producer = existing_instruction->producer_id;
                            first_mismatched_candidate = existing_instruction->candidate_identity;
                        }
                    }
                    if (same_instruction) {
                        // Retain freshly decoded P-code in the bounded scope buffer if another fact in this scope
                        // requires publication. The persisted Listing view intentionally carries no P-code ops.
                        instruction = std::move(decoded);
                        ++preserved_instruction_count;
                    } else {
                        if (!first_changed_instruction_field) {
                            first_changed_instruction_field = instruction_differences.front().field;
                            first_changed_instruction_address = local_address;
                            std::string details;
                            constexpr std::size_t maximum_diagnostic_difference_count{8U};
                            const auto difference_count =
                                std::min(instruction_differences.size(), maximum_diagnostic_difference_count);
                            for (std::size_t index{}; index < difference_count; ++index) {
                                const auto& difference = instruction_differences[index];
                                if (!details.empty())
                                    details.push_back('|');
                                details += "decoded=" + difference.decoded_segment + ";persisted=" +
                                           difference.persisted_segment;
                                if (index == 0U && !difference.decoded_operand_context.empty()) {
                                    details += ";decoded_operand=" + difference.decoded_operand_context +
                                               ";persisted_operand=" + difference.persisted_operand_context;
                                }
                            }
                            if (instruction_differences.size() > difference_count)
                                details += "|...";
                            first_changed_instruction_detail = std::move(details);
                        }
                        instruction = std::move(decoded);
                        ++changed_instruction_count;
                    }
                    ++existing_instruction_count;
                    ++local_instruction;
                    auto next = next_existing_instruction();
                    if (!next) {
                        chunk_span.fail(next.error(), "read_existing_listing");
                        span.fail(next.error(), "publish_listing_chunks");
                        return std::unexpected(next.error());
                    }
                    existing_instruction = std::move(*next);
                } else if (has_existing && (!has_local || existing_address < local_address)) {
                    if (complete_profile && matches_target_owner(*existing_instruction)) {
                        // A complete profile owns this producer scope. If its fresh analysis removed a decoded
                        // instruction (for example, no-return flow repair cleared a call fallthrough), do not carry
                        // the stale row forward. Replace the scope with the surviving decoded rows, or unpublish it
                        // below when no rows remain. Other producers, including migrated Listing data, are retained.
                        removed_owned_scopes.insert(existing_address -
                                                    existing_address % listing::instruction_chunk_scope_size);
                        ++existing_instruction_count;
                        auto next = next_existing_instruction();
                        if (!next) {
                            chunk_span.fail(next.error(), "read_existing_listing");
                            span.fail(next.error(), "publish_listing_chunks");
                            return std::unexpected(next.error());
                        }
                        existing_instruction = std::move(*next);
                        continue;
                    }
                    instruction_needs_publication = !matches_target_owner(*existing_instruction);
                    instruction = std::move(existing_instruction->instruction);
                    ++existing_instruction_count;
                    ++preserved_instruction_count;
                    auto next = next_existing_instruction();
                    if (!next) {
                        chunk_span.fail(next.error(), "read_existing_listing");
                        span.fail(next.error(), "publish_listing_chunks");
                        return std::unexpected(next.error());
                    }
                    existing_instruction = std::move(*next);
                } else {
                    instruction = core::materialize_decoded_instruction(
                        local_instruction->second.instruction,
                        core::Address{core::AddressSpaceId{"ram"}, local_address});
                    instruction.provenance = std::string{listing_producer};
                    instruction_needs_publication = true;
                    ++added_instruction_count;
                    ++local_instruction;
                }

                const auto address = instruction.key.address.offset;
                const auto scope_start = address - address % listing::instruction_chunk_scope_size;
                if (active_scope && *active_scope != scope_start) {
                    if (const auto flushed = flush_scope(); !flushed) {
                        chunk_span.fail(flushed.error(), "publish_scope");
                        span.fail(flushed.error(), "publish_listing_chunks");
                        return std::unexpected(flushed.error());
                    }
                }
                if (!active_scope) {
                    active_scope = scope_start;
                    active_scope_needs_publication = false;
                }
                active_scope_needs_publication = active_scope_needs_publication || instruction_needs_publication;
                scope_instructions.push_back(std::move(instruction));
            }
            if (const auto flushed = flush_scope(); !flushed) {
                chunk_span.fail(flushed.error(), "publish_final_scope");
                span.fail(flushed.error(), "publish_listing_chunks");
                return std::unexpected(flushed.error());
            }
            for (const auto scope_start : removed_owned_scopes) {
                if (published_scopes.contains(scope_start))
                    continue;
                promoted_mutations.push_back(core::events::listing_chunk_unpublished(
                    config.id, "ram", module_id, scope_start,
                    scope_start + listing::instruction_chunk_scope_size - 1U, listing_candidate, listing_producer,
                    effective_primary_sha256, legacy_context.decoder_specification_fingerprint(), correlation));
                ++chunk_event_count;
            }
            const auto reconciliation_duration_ms = std::chrono::duration<double, std::milli>(
                                                         std::chrono::steady_clock::now() - reconciliation_started)
                                                         .count();
            chunk_span.attribute("recode.storage.listing.cursor_page_count",
                                 static_cast<std::int64_t>(project_listing_page_count));
            chunk_span.attribute("recode.storage.listing.existing_instruction_count",
                                 static_cast<std::int64_t>(existing_instruction_count));
            chunk_span.attribute("recode.storage.listing.preserved_instruction_count",
                                 static_cast<std::int64_t>(preserved_instruction_count));
            chunk_span.attribute("recode.storage.listing.added_instruction_count",
                                 static_cast<std::int64_t>(added_instruction_count));
            chunk_span.attribute("recode.storage.listing.changed_instruction_count",
                                 static_cast<std::int64_t>(changed_instruction_count));
            chunk_span.attribute("recode.storage.listing.fast_primary_difference_count",
                                 static_cast<std::int64_t>(fast_primary_difference_count));
            chunk_span.attribute("recode.storage.listing.full_payload_comparison_count",
                                 static_cast<std::int64_t>(full_payload_comparison_count));
            chunk_span.attribute("recode.storage.listing.reconciliation_duration_ms", reconciliation_duration_ms);
            chunk_span.attribute("recode.storage.listing.chunk_publication_duration_ms",
                                 chunk_publication_duration_ms);
            chunk_span.attribute("recode.storage.listing.owner_mismatch_count",
                                 static_cast<std::int64_t>(owner_mismatch_count));
            if (first_changed_instruction_address && first_changed_instruction_field) {
                chunk_span.attribute("recode.storage.listing.first_changed_instruction_address",
                                     static_cast<std::int64_t>(*first_changed_instruction_address));
                chunk_span.attribute("recode.storage.listing.first_changed_instruction_field",
                                     *first_changed_instruction_field);
                if (first_changed_instruction_detail)
                    chunk_span.attribute("recode.storage.listing.first_changed_instruction_detail",
                                         *first_changed_instruction_detail);
            }
            chunk_span.attribute("recode.storage.listing.unchanged_scope_count",
                                 static_cast<std::int64_t>(unchanged_scope_count));
            if (complete_profile) {
                for (const auto old_scope : previous_legacy_scopes) {
                    // Retire any rows emitted by older builds that stored partial-profile instructions as a second
                    // candidate. New output always owns the canonical producer/candidate scope above.
                    promoted_mutations.push_back(core::events::listing_chunk_unpublished(
                        config.id, "ram", module_id, old_scope,
                        old_scope + listing::instruction_chunk_scope_size - 1U, legacy_listing_candidate,
                        legacy_listing_producer, effective_primary_sha256,
                        legacy_context.decoder_specification_fingerprint(), correlation));
                    ++chunk_event_count;
                }
            }
            chunk_span.attribute("recode.storage.listing.chunk_event_count",
                                 static_cast<std::int64_t>(chunk_event_count));
            chunk_span.attribute("recode.storage.listing.scope_count",
                                 static_cast<std::int64_t>(published_scopes.size()));
            {
                const std::array listing_reconciliation_fields{
                    telemetry::Field{"recode.project.id", config.id.value()},
                    telemetry::Field{"recode.analysis.correlation_id", correlation.value()},
                    telemetry::Field{"recode.storage.listing.chunk_event_count",
                                     static_cast<std::int64_t>(chunk_event_count)},
                    telemetry::Field{"recode.storage.listing.reconciliation_duration_ms",
                                     reconciliation_duration_ms},
                    telemetry::Field{"recode.storage.listing.chunk_publication_duration_ms",
                                     chunk_publication_duration_ms},
                    telemetry::Field{"recode.storage.listing.cursor_page_count",
                                     static_cast<std::int64_t>(project_listing_page_count)},
                    telemetry::Field{"recode.storage.listing.existing_instruction_count",
                                     static_cast<std::int64_t>(existing_instruction_count)},
                    telemetry::Field{"recode.storage.listing.preserved_instruction_count",
                                     static_cast<std::int64_t>(preserved_instruction_count)},
                    telemetry::Field{"recode.storage.listing.scope_count",
                                     static_cast<std::int64_t>(published_scopes.size())},
                    telemetry::Field{"recode.storage.listing.added_instruction_count",
                                     static_cast<std::int64_t>(added_instruction_count)},
                    telemetry::Field{"recode.storage.listing.changed_instruction_count",
                                     static_cast<std::int64_t>(changed_instruction_count)},
                    telemetry::Field{"recode.storage.listing.owner_mismatch_count",
                                     static_cast<std::int64_t>(owner_mismatch_count)},
                    telemetry::Field{"recode.storage.listing.fast_primary_difference_count",
                                     static_cast<std::int64_t>(fast_primary_difference_count)},
                    telemetry::Field{"recode.storage.listing.full_payload_comparison_count",
                                     static_cast<std::int64_t>(full_payload_comparison_count)},
                    telemetry::Field{"recode.storage.listing.first_changed_instruction_address",
                                     static_cast<std::int64_t>(first_changed_instruction_address.value_or(0U))},
                    telemetry::Field{"recode.storage.listing.first_changed_instruction_field",
                                     first_changed_instruction_field.value_or("none")},
                    telemetry::Field{"recode.storage.listing.first_changed_instruction_detail",
                                     first_changed_instruction_detail.value_or("none")},
                    telemetry::Field{"recode.storage.listing.first_mismatched_producer",
                                     first_mismatched_producer.value_or("none")},
                    telemetry::Field{"recode.storage.listing.first_mismatched_candidate",
                                     first_mismatched_candidate.value_or("none")}};
                telemetry::log(telemetry::Severity::info, "analysis",
                               "Legacy Listing reconciliation published instruction chunks",
                               listing_reconciliation_fields);
            }
            chunk_span.result("bounded_scopes_prepared");
            if (complete_profile) {
                auto references = std::move(legacy_context).take_references();
                auto prepared_references = prepare_complete_reference_publication(
                    config, std::move(references), option_identity.digest, analyzer_set_fingerprint,
                    legacy_context.decoder_specification_fingerprint(), *read_set_fingerprint, correlation);
                if (!prepared_references) {
                    span.fail("Completed legacy reference output could not be prepared for bounded publication");
                    return std::unexpected(prepared_references.error());
                }
                reference_publication = std::move(*prepared_references);
                const auto analyzer_reference_count = reference_publication->references.size();
                const auto part_count = analyzer_reference_count == 0U
                                            ? 0U
                                            : 1U + (analyzer_reference_count - 1U) /
                                                       core::events::maximum_analyzer_reference_set_part_rows;
                span.attribute("recode.analysis.analyzer_reference_count",
                               static_cast<std::int64_t>(analyzer_reference_count));
                span.attribute("recode.analysis.reference_set_part_count", static_cast<std::int64_t>(part_count));
                span.attribute("recode.analysis.reference_set_event_count",
                               static_cast<std::int64_t>(part_count + 1U));
        }
        }
        if (project_memory_read_count && project_memory_read_bytes) {
            span.attribute("recode.analysis.project_memory_read_count",
                           static_cast<std::int64_t>(project_memory_read_count->load(std::memory_order_relaxed)));
            span.attribute("recode.analysis.project_memory_read_bytes",
                           static_cast<std::int64_t>(project_memory_read_bytes->load(std::memory_order_relaxed)));
        }
        return LegacyAnalysisOutput{legacy_result.executed_analyzers, std::move(input_read_set),
                                    std::move(promoted_mutations), std::move(reference_publication),
                                    unique_legacy_analyzers.size()};
    }

    /// Converts a committed imported prototype using its exact CodeView child type indexes.
    /// @param function Legacy function snapshot with the procedure type index attached by the PDB analyzer.
    /// @param records Indexed PDB nodes that define the procedure return and ordered argument types.
    /// @param type_ids_by_index Canonical type IDs materialized for this procedure's referenced type indexes.
    /// @param compiler_spec_id Target compiler-spec identity retained with the calling convention.
    /// @return Canonical function signature, or no value when the PDB graph is incomplete or the signature requires
    /// instance-member lowering; static member functions use their exact CodeView result and explicit argument types.
    [[nodiscard]] static std::optional<LegacyImportedSignature>
    import_pdb_signature_by_type_index(const legacy::Function& function,
                                       std::span<const legacy::PdbTypeRecord> records,
                                       const std::map<std::uint32_t, std::string>& type_ids_by_index,
                                       const std::string& compiler_spec_id) {
        if (!function.signature_committed || function.signature_source != legacy::SymbolSource::imported ||
            !function.pdb_signature_type_index || function.calling_convention.empty())
            return std::nullopt;
        const auto procedure = std::ranges::find_if(records, [&](const legacy::PdbTypeRecord& record) {
            return record.type_index == *function.pdb_signature_type_index;
        });
        const bool static_member_function = procedure != records.end() && procedure->member_function &&
                                            procedure->element_type_index == 0U;
        if (procedure == records.end() || procedure->kind != "procedure" ||
            (procedure->member_function && !static_member_function) ||
            procedure->return_type_index == 0U || procedure->parameter_type_indices.size() != function.parameters.size())
            return std::nullopt;
        const auto return_type = type_ids_by_index.find(procedure->return_type_index);
        if (return_type == type_ids_by_index.end())
            return std::nullopt;

        LegacyImportedSignature imported;
        imported.signature.return_type = core::DataTypeId{return_type->second};
        imported.signature.calling_convention =
            core::CallingConvention{function.calling_convention, compiler_spec_id};
        imported.signature.variadic = procedure->variadic;
        imported.signature.no_return = function.no_return;
        imported.signature.source = "pdb";
        imported.signature.parameters.reserve(procedure->parameter_type_indices.size());
        for (std::size_t index = 0U; index < procedure->parameter_type_indices.size(); ++index) {
            const auto type = type_ids_by_index.find(procedure->parameter_type_indices[index]);
            if (type == type_ids_by_index.end())
                return std::nullopt;
            const auto& legacy_parameter = function.parameters[index];
            imported.signature.parameters.push_back(core::FunctionParameter{
                .name = legacy_parameter.name.empty() ? "param_" + std::to_string(index + 1U)
                                                      : legacy_parameter.name,
                .type = core::DataTypeId{type->second},
                .ordinal = static_cast<std::uint32_t>(index),
                .indirect = legacy_parameter.indirect,
                .id = "pdb.parameter." + std::to_string(index),
            });
        }
        return imported;
    }

    /// Converts one committed legacy prototype into the canonical project signature model.
    /// @param function Legacy function snapshot whose committed ABI spellings should be retained.
    /// @param known_types Current canonical descriptors indexed by stable type ID and used without replacement.
    /// @param pointer_size Target architecture pointer width in bytes; zero disables pointer-type conversion.
    /// @param compiler_spec_id Target compiler-spec identity retained with the calling convention.
    /// @return Complete canonical signature and any opaque/pointer descriptors it needs, or no value when the
    /// signature is absent or contains a type spelling that cannot be mapped safely.
    [[nodiscard]] static std::optional<LegacyImportedSignature>
    import_legacy_signature(const legacy::Function& function,
                            const std::map<std::string, core::DataTypeDescriptor>& known_types,
                            std::uint32_t pointer_size, const std::string& compiler_spec_id,
                            const core::EntityNamespaceInferencePlan* entity_namespace_plan = nullptr) {
        if (!function.signature_committed || function.return_type.empty() || function.calling_convention.empty())
            return std::nullopt;
        if (function.signature_source == legacy::SymbolSource::analysis && function.parameters.empty()) {
            // An analysis-only empty prototype cannot distinguish a genuine no-argument ABI from parameters that
            // have not been recovered yet. Let native decompilation recover that ABI instead of persisting `void`.
            return std::nullopt;
        }

        std::string signature_source;
        switch (function.signature_source) {
        case legacy::SymbolSource::default_source:
            signature_source = "default";
            break;
        case legacy::SymbolSource::analysis:
            signature_source = "analysis";
            break;
        case legacy::SymbolSource::imported:
            signature_source = "pdb";
            break;
        case legacy::SymbolSource::user_defined:
            signature_source = "user";
            break;
        }
        const auto signature_source_priority =
            static_cast<std::int32_t>(legacy::symbol_source_priority(function.signature_source));

        std::map<std::string, core::DataTypeDescriptor> synthesized_types;
        const auto find_type = [&](std::string_view id) -> const core::DataTypeDescriptor* {
            if (const auto known = known_types.find(std::string{id}); known != known_types.end())
                return &known->second;
            if (const auto staged = synthesized_types.find(std::string{id}); staged != synthesized_types.end())
                return &staged->second;
            return nullptr;
        };
        const auto add_scalar_type = [&](std::string id, std::string name, core::DataTypeKind kind,
                                         std::uint32_t size, bool signed_value = false)
            -> std::optional<core::DataTypeId> {
            if (const auto* existing = find_type(id))
                return existing->kind == kind && existing->size == size ? std::optional{core::DataTypeId{id}}
                                                                         : std::nullopt;
            const auto stable_id = id;
            core::DataTypeDescriptor descriptor;
            descriptor.id = stable_id;
            descriptor.name = std::move(name);
            descriptor.kind = kind;
            descriptor.size = size;
            descriptor.alignment = std::max<std::uint32_t>(size, 1U);
            descriptor.signed_value = signed_value;
            descriptor.source_priority = signature_source_priority;
            synthesized_types.try_emplace(stable_id, std::move(descriptor));
            return core::DataTypeId{stable_id};
        };

        const auto trim = [](std::string value) {
            const auto first = value.find_first_not_of(" \t\r\n");
            if (first == std::string::npos)
                return std::string{};
            const auto last = value.find_last_not_of(" \t\r\n");
            return value.substr(first, last - first + 1U);
        };
        const auto resolve_type = [&](std::string spelling) -> std::optional<core::DataTypeId> {
            spelling = trim(std::move(spelling));
            if (spelling.empty())
                return std::nullopt;
            // CodeView may qualify either side of a pointer (`const wchar_t* const`); remove qualifiers and
            // declarator punctuation before looking up the underlying ABI type.
            std::size_t pointer_depth{};
            std::string base_spelling;
            std::size_t token_begin{};
            // Qualifiers do not alter the value representation imported into the function ABI model.
            const auto append_base_token = [&](std::string_view token) {
                if (token.empty() || token == "const" || token == "volatile" || token == "restrict" ||
                    token == "__restrict" || token == "__restrict__" || token == "__ptr64" ||
                    token == "__unaligned" || token == "__w64" || token == "struct" || token == "class")
                    return;
                if (!base_spelling.empty())
                    base_spelling.push_back(' ');
                base_spelling.append(token);
            };
            // Extract the base token before each pointer/reference marker or whitespace boundary.
            const auto flush_base_token = [&](std::size_t end) {
                if (end > token_begin)
                    append_base_token(std::string_view{spelling}.substr(token_begin, end - token_begin));
            };
            for (std::size_t index = 0; index <= spelling.size(); ++index) {
                const char character = index == spelling.size() ? '\0' : spelling[index];
                if (character == '*' || character == '&' || character == '\0' ||
                    std::isspace(static_cast<unsigned char>(character))) {
                    flush_base_token(index);
                    if (character == '*' || character == '&') {
                        ++pointer_depth;
                        if (character == '&' && index + 1U < spelling.size() && spelling[index + 1U] == '&')
                            ++index;
                    }
                    token_begin = index + 1U;
                }
            }
            const auto base_begin = base_spelling.find_first_not_of(" \t\r\n");
            if (base_begin != std::string::npos)
                base_spelling.erase(0U, base_begin);
            const auto base_end = base_spelling.find_last_not_of(" \t\r\n");
            if (base_end != std::string::npos)
                base_spelling.erase(base_end + 1U);
            std::string normalized = base_spelling;
            for (char& character : normalized)
                if (character >= 'A' && character <= 'Z')
                    character = static_cast<char>(character - 'A' + 'a');

            std::optional<core::DataTypeId> type_id;
            std::string type_lookup_spelling = base_spelling;
            if (type_lookup_spelling.starts_with("::"))
                type_lookup_spelling.erase(0U, 2U);
            if (function.signature_source == legacy::SymbolSource::imported && entity_namespace_plan != nullptr) {
                const auto separator = type_lookup_spelling.rfind("::");
                const auto type_name = separator == std::string::npos
                                           ? std::string_view{type_lookup_spelling}
                                           : std::string_view{type_lookup_spelling}.substr(separator + 2U);
                const auto namespace_name = separator == std::string::npos
                                                ? std::string_view{}
                                                : std::string_view{type_lookup_spelling}.substr(0U, separator);
                auto inferred = entity_namespace_plan->apply(type_name, namespace_name);
                type_lookup_spelling = inferred.namespace_name.empty()
                                           ? std::move(inferred.name)
                                           : inferred.namespace_name + "::" + inferred.name;
            }
            const auto primitive = [&]() -> std::optional<std::string_view> {
                static const std::map<std::string, std::string_view> primitive_ids{
                    {"void", "type.void"},
                    {"char", "type.int1"},
                    {"signed char", "type.int1"},
                    {"unsigned char", "type.uint1"},
                    {"wchar_t", "type.pdb.wchar"},
                    {"char16_t", "type.pdb.char16"},
                    {"char32_t", "type.pdb.char32"},
                    {"char8_t", "type.uint1"},
                    {"hresult", "type.int4"},
                    {"bool", "type.pdb.bool"},
                    {"boolean", "type.pdb.bool"},
                    {"short", "type.int2"},
                    {"short int", "type.int2"},
                    {"signed short", "type.int2"},
                    {"signed short int", "type.int2"},
                    {"unsigned short", "type.uint2"},
                    {"unsigned short int", "type.uint2"},
                    {"int", "type.int4"},
                    {"signed", "type.int4"},
                    {"signed int", "type.int4"},
                    {"long", "type.int4"},
                    {"long int", "type.int4"},
                    {"signed long", "type.int4"},
                    {"signed long int", "type.int4"},
                    {"unsigned", "type.uint4"},
                    {"unsigned int", "type.uint4"},
                    {"unsigned long", "type.uint4"},
                    {"unsigned long int", "type.uint4"},
                    {"__int32", "type.int4"},
                    {"unsigned __int32", "type.uint4"},
                    {"long long", "type.int8"},
                    {"long long int", "type.int8"},
                    {"__int64", "type.int8"},
                    {"unsigned long long", "type.uint8"},
                    {"unsigned long long int", "type.uint8"},
                    {"unsigned __int64", "type.uint8"},
                    {"int1_", "type.int1"},
                    {"uint1_", "type.uint1"},
                    {"int2_", "type.int2"},
                    {"uint2_", "type.uint2"},
                    {"int4_", "type.int4"},
                    {"uint4_", "type.uint4"},
                    {"int8_", "type.int8"},
                    {"uint8_", "type.uint8"},
                    {"float", "type.pdb.float4"},
                    {"double", "type.pdb.float8"},
                };
                const auto found = primitive_ids.find(normalized);
                return found == primitive_ids.end() ? std::nullopt : std::optional{found->second};
            }();
            if (primitive) {
                if (*primitive == "type.pdb.bool")
                    type_id = add_scalar_type(std::string{*primitive}, "bool", core::DataTypeKind::boolean, 1U);
                else if (*primitive == "type.pdb.float4")
                    type_id = add_scalar_type(std::string{*primitive}, "float", core::DataTypeKind::floating_point,
                                              4U);
                else if (*primitive == "type.pdb.float8")
                    type_id = add_scalar_type(std::string{*primitive}, "double", core::DataTypeKind::floating_point,
                                              8U);
                else if (*primitive == "type.pdb.wchar")
                    type_id = add_scalar_type(std::string{*primitive}, "wchar_t",
                                              core::DataTypeKind::unsigned_integer, 2U);
                else if (*primitive == "type.pdb.char16")
                    type_id = add_scalar_type(std::string{*primitive}, "char16_t",
                                              core::DataTypeKind::unsigned_integer, 2U);
                else if (*primitive == "type.pdb.char32")
                    type_id = add_scalar_type(std::string{*primitive}, "char32_t",
                                              core::DataTypeKind::unsigned_integer, 4U);
                else if (find_type(*primitive))
                    type_id = core::DataTypeId{std::string{*primitive}};
            } else {
                const auto map_named_type = [&](const auto& collection) {
                    const auto named = std::ranges::find_if(collection, [&](const auto& item) {
                        const auto qualified = item.second.namespace_name.empty()
                                                   ? item.second.name
                                                   : item.second.namespace_name + "::" + item.second.name;
                        return qualified == type_lookup_spelling &&
                               (item.second.kind == core::DataTypeKind::structure ||
                                item.second.kind == core::DataTypeKind::union_type ||
                                item.second.kind == core::DataTypeKind::enumeration ||
                                item.second.kind == core::DataTypeKind::typedef_type);
                    });
                    if (named != collection.end()) {
                        type_id = core::DataTypeId{named->first};
                        return true;
                    }
                    return false;
                };
                if (!map_named_type(known_types))
                    static_cast<void>(map_named_type(synthesized_types));
                const bool representable_name =
                    !base_spelling.empty() && std::ranges::all_of(base_spelling, [](unsigned char character) {
                        return std::isalnum(character) || character == '_' || character == ':';
                    });
                if (!type_id && representable_name &&
                    (pointer_depth != 0U || function.signature_source != legacy::SymbolSource::imported)) {
                    // Keep analyzer-recovered named types even when no layout is known; imported PDB prototypes stay
                    // conservative for unsupported by-value types, while pointers can safely refer to opaque types.
                    const auto opaque_id =
                        "type." + signature_source + ".signature.opaque." + core::sha256_digest_hex(base_spelling);
                    if (!find_type(opaque_id)) {
                        core::DataTypeDescriptor opaque;
                        opaque.id = opaque_id;
                        opaque.name = base_spelling;
                        opaque.kind = pointer_depth != 0U ? core::DataTypeKind::structure
                                                          : core::DataTypeKind::unknown;
                        opaque.alignment = 1U;
                        opaque.source_priority = signature_source_priority;
                        synthesized_types.try_emplace(opaque.id, std::move(opaque));
                    }
                    type_id = core::DataTypeId{opaque_id};
                }
            }
            if (!type_id)
                return std::nullopt;
            for (std::size_t depth = 0; depth < pointer_depth; ++depth) {
                if (pointer_size == 0U || !std::has_single_bit(pointer_size))
                    return std::nullopt;
                const auto pointer_id = "type." + signature_source + ".signature.pointer." +
                                        core::sha256_digest_hex(type_id->value());
                if (!find_type(pointer_id)) {
                    core::DataTypeDescriptor pointer;
                    pointer.id = pointer_id;
                    pointer.name = function.signature_source == legacy::SymbolSource::imported
                                       ? "PdbSignaturePointer"
                                       : "LegacySignaturePointer";
                    pointer.kind = core::DataTypeKind::pointer;
                    pointer.size = pointer_size;
                    pointer.alignment = pointer_size;
                    pointer.element_type = type_id->value();
                    pointer.source_priority = signature_source_priority;
                    synthesized_types.try_emplace(pointer.id, std::move(pointer));
                }
                type_id = core::DataTypeId{pointer_id};
            }
            return type_id;
        };

        LegacyImportedSignature result;
        const auto return_type = resolve_type(function.return_type);
        if (!return_type)
            return std::nullopt;
        result.signature.return_type = *return_type;
        result.signature.calling_convention =
            core::CallingConvention{function.calling_convention, compiler_spec_id};
        // The legacy PDB adapter marks instance members with Ghidra's __thiscall convention after restoring their
        // hidden receiver, so retain that semantic bit in the canonical ABI model as well.
        result.signature.this_call = function.calling_convention == "__thiscall";
        result.signature.variadic = function.variadic;
        result.signature.no_return = function.no_return;
        result.signature.source = signature_source;
        result.signature.parameters.reserve(function.parameters.size());
        bool zero_based_placeholder_names = function.signature_source == legacy::SymbolSource::analysis &&
                                            !function.parameters.empty();
        for (std::size_t index = 0U; zero_based_placeholder_names && index < function.parameters.size(); ++index)
            zero_based_placeholder_names = function.parameters[index].name == "param_" + std::to_string(index);
        for (std::size_t index = 0; index < function.parameters.size(); ++index) {
            const auto& legacy_parameter = function.parameters[index];
            const auto type = resolve_type(legacy_parameter.type);
            if (!type)
                return std::nullopt;
            const auto ordinal = static_cast<std::uint32_t>(index);
            const auto parameter_name = legacy_parameter.name.empty() || zero_based_placeholder_names
                                            ? "param_" + std::to_string(index + 1U)
                                            : legacy_parameter.name;
            core::FunctionParameter parameter{
                .name = parameter_name,
                .type = *type,
                .ordinal = ordinal,
                .indirect = legacy_parameter.indirect,
                .id = signature_source + ".parameter." + std::to_string(index),
            };
            if (!legacy_parameter.storage.empty() && legacy_parameter.size != 0U) {
                const auto storage_space = legacy_parameter.storage.starts_with("stack") ? "stack" : "register";
                parameter.storage.push_back(core::StorageLocation{
                    storage_space, static_cast<std::uint64_t>(legacy_parameter.storage_offset), legacy_parameter.size});
            }
            result.signature.parameters.push_back(std::move(parameter));
        }
        result.synthesized_types = std::move(synthesized_types);
        return result;
    }

    /// Converts the retained CodeView TPI graph into canonical project type descriptors.
    /// @param records Indexed PDB type nodes, including named declarations and anonymous referenced wrappers.
    /// @param known_types Current project descriptors used to reuse canonical primitive identities.
    /// @param pointer_size Target architecture pointer width in bytes; zero leaves pointer nodes unsupported.
    /// @param signature_type_indices Procedure indexes whose return and parameter type graph must be materialized.
    /// @param data_symbol_type_indices PDB data symbol indexes whose declared object graphs must be materialized.
    /// @return Imported descriptors and generic generated headers for source-compatible declarations.
    [[nodiscard]] static LegacyImportedPdbTypes
    import_pdb_type_graph(std::span<const legacy::PdbTypeRecord> records,
                          const std::map<std::string, core::DataTypeDescriptor>& known_types,
                          std::uint32_t pointer_size,
                          std::span<const std::uint32_t> signature_type_indices = {},
                          std::span<const std::uint32_t> data_symbol_type_indices = {},
                          const core::EntityNamespaceInferencePlan* entity_namespace_plan = nullptr) {
        LegacyImportedPdbTypes result;

        const auto valid_identifier = [](std::string_view name) {
            if (name.empty())
                return false;
            const auto initial = static_cast<unsigned char>(name.front());
            if (!(std::isalpha(initial) != 0 || initial == '_'))
                return false;
            return std::ranges::all_of(name.substr(1U), [](unsigned char character) {
                return std::isalnum(character) != 0 || character == '_';
            });
        };
        const auto valid_namespace = [&](std::string_view name) {
            if (name.empty())
                return true;
            std::size_t begin = 0U;
            while (begin < name.size()) {
                const auto separator = name.find("::", begin);
                const auto end = separator == std::string_view::npos ? name.size() : separator;
                if (!valid_identifier(name.substr(begin, end - begin)))
                    return false;
                if (separator == std::string_view::npos)
                    return true;
                begin = separator + 2U;
            }
            return false;
        };
        const auto qualified_name = [](const legacy::PdbTypeRecord& type) {
            return type.namespace_name.empty() ? type.name : type.namespace_name + "::" + type.name;
        };
        // Keep the stable PDB discovery sequence for manual type layout; source files are grouped by namespace after
        // the bounded type graph has been materialized.
        std::vector<std::string> generated_declaration_type_ids;
        std::set<std::string> composite_scope_names;
        for (const auto& type : records)
            if ((type.kind == "struct" || type.kind == "union" || type.kind == "class") &&
                valid_identifier(type.name) &&
                valid_namespace(type.namespace_name))
                composite_scope_names.insert(qualified_name(type));
        const auto transform_namespace_path = [&](std::string_view source_path) {
            if (entity_namespace_plan == nullptr)
                return std::string{source_path};
            std::string original_prefix;
            std::size_t begin{};
            while (begin < source_path.size()) {
                const auto separator = source_path.find("::", begin);
                const auto end = separator == std::string_view::npos ? source_path.size() : separator;
                const auto component = source_path.substr(begin, end - begin);
                if (!original_prefix.empty())
                    original_prefix += "::";
                original_prefix.append(component);
                const bool composite_scope = composite_scope_names.contains(original_prefix);
                if (composite_scope) {
                    const auto namespace_prefix = source_path.substr(0U, begin == 0U ? 0U : begin - 2U);
                    auto transformed_path = entity_namespace_plan->apply_namespace_path(namespace_prefix);
                    if (!transformed_path.empty())
                        transformed_path += "::";
                    transformed_path.append(source_path.substr(begin));
                    return transformed_path;
                }
                if (separator == std::string_view::npos)
                    break;
                begin = separator + 2U;
            }
            return entity_namespace_plan->apply_namespace_path(source_path);
        };
        const auto source_declarable = [&](const legacy::PdbTypeRecord& type) {
            if (!valid_identifier(type.name) || !valid_namespace(type.namespace_name) || type.nested)
                return false;
            const auto effective_namespace = transform_namespace_path(type.namespace_name);
            // System-library records often describe types already owned by standard headers; redefining those names
            // in a generated project header would make otherwise unrelated function patches fail to compile. Keep
            // the raw __crt check because normalization to crt::... must not broaden declaration eligibility.
            if (type.namespace_name == "std" || type.namespace_name.starts_with("std::") ||
                type.namespace_name == "stdext" || type.namespace_name.starts_with("__crt") ||
                effective_namespace == "std" || effective_namespace.starts_with("std::") ||
                effective_namespace == "stdext" || effective_namespace.starts_with("__crt"))
                return false;
            // CodeView uses `::` for nested and function-local types too; those owner names cannot be defined as
            // namespaces, so retain their descriptors but keep them out of standalone generated headers.
            std::size_t scope_begin = 0U;
            while (scope_begin < type.namespace_name.size()) {
                const auto separator = type.namespace_name.find("::", scope_begin);
                const auto scope_end = separator == std::string::npos ? type.namespace_name.size() : separator;
                if (composite_scope_names.contains(type.namespace_name.substr(0U, scope_end)))
                    return false;
                if (separator == std::string::npos)
                    break;
                scope_begin = separator + 2U;
            }
            // Leading underscores are common in global CRT and ABI records such as `_iobuf`; keeping valid names
            // source-declarable gives them real headers instead of search-only fallback paths.
            return true;
        };

        std::map<std::uint32_t, const legacy::PdbTypeRecord*> by_index;
        std::map<std::uint32_t, std::string> id_by_index;
        std::map<std::string, std::uint32_t> preferred_named_index;
        for (const auto& type : records)
            by_index.emplace(type.type_index, &type);

        // A function signature may refer to a named C++ specialization (for example std::pair<T, U>) whose
        // spelling is intentionally not a C++ identifier. Keep those type identities when reachable from an
        // imported signature, without turning arbitrary template/library records into generated declarations.
        std::set<std::string, std::less<>> signature_reachable_named_types;
        std::set<std::uint32_t> visited_signature_types;
        std::function<void(std::uint32_t)> remember_signature_type_graph;
        remember_signature_type_graph = [&](std::uint32_t index) {
            if (index < 0x1000U || !visited_signature_types.insert(index).second)
                return;
            const auto node = by_index.find(index);
            if (node == by_index.end())
                return;
            const auto& type = *node->second;
            if (!type.name.empty() && valid_namespace(type.namespace_name))
                signature_reachable_named_types.insert(qualified_name(type));
            if (type.element_type_index != 0U)
                remember_signature_type_graph(type.element_type_index);
            if (type.return_type_index != 0U)
                remember_signature_type_graph(type.return_type_index);
            for (const auto parameter_type_index : type.parameter_type_indices)
                remember_signature_type_graph(parameter_type_index);
            for (const auto& field : type.fields)
                remember_signature_type_graph(field.type_index);
        };
        for (const auto signature_index : signature_type_indices) {
            const auto procedure = by_index.find(signature_index);
            if (procedure == by_index.end() || procedure->second->kind != "procedure")
                continue;
            remember_signature_type_graph(procedure->second->return_type_index);
            for (const auto parameter_type_index : procedure->second->parameter_type_indices)
                remember_signature_type_graph(parameter_type_index);
        }

        for (const auto& type : records) {
            const bool nested_aggregate = type.nested && (type.kind == "struct" || type.kind == "union");
            const bool signature_template = signature_reachable_named_types.contains(qualified_name(type));
            // Nested CodeView aggregates and signature-reachable C++ specializations are valid type nodes even
            // though their source spelling cannot be used as a C++ identifier.
            if (type.name.empty() || (!valid_identifier(type.name) && !nested_aggregate && !signature_template) ||
                !valid_namespace(type.namespace_name))
                continue;
            const auto full_name = qualified_name(type);
            const auto id = "type.pdb.named." + core::sha256_digest_hex(full_name);
            id_by_index.emplace(type.type_index, id);
            const auto preferred = preferred_named_index.find(id);
            if (preferred == preferred_named_index.end())
                preferred_named_index.emplace(id, type.type_index);
            else if (by_index.at(preferred->second)->forward_reference && !type.forward_reference)
                preferred->second = type.type_index;
        }
        for (const auto& type : records)
            if (type.name.empty() && (type.kind == "pointer" || type.kind == "array" || type.kind == "procedure"))
                id_by_index.emplace(type.type_index,
                                    "type.pdb.node." + std::to_string(type.type_index));

        /// Maps scalar byte widths to the native Windows ABI alignment used by CodeView's target profile.
        const auto natural_alignment = [pointer_size](std::uint32_t size) {
            return size == 0U ? 1U : std::min(size, pointer_size == 0U ? size : pointer_size);
        };
        /// Uses canonical alignment metadata when available and repairs legacy scalar descriptors that store one byte.
        const std::function<std::uint32_t(std::string_view)> type_alignment = [&](std::string_view id) {
            const core::DataTypeDescriptor* descriptor{};
            if (const auto imported = result.descriptors.find(std::string{id}); imported != result.descriptors.end())
                descriptor = &imported->second;
            else if (const auto known = known_types.find(std::string{id}); known != known_types.end())
                descriptor = &known->second;
            if (!descriptor)
                return 1U;
            if (descriptor->kind == core::DataTypeKind::signed_integer ||
                descriptor->kind == core::DataTypeKind::unsigned_integer ||
                descriptor->kind == core::DataTypeKind::floating_point ||
                descriptor->kind == core::DataTypeKind::enumeration)
                return std::max(descriptor->alignment, natural_alignment(descriptor->size));
            return std::max(1U, descriptor->alignment);
        };

        const auto add_primitive = [&](std::string id, std::string name, core::DataTypeKind kind,
                                       std::uint32_t size, bool signed_value) {
            if (known_types.contains(id) || result.descriptors.contains(id))
                return id;
            core::DataTypeDescriptor type;
            type.id = id;
            type.name = std::move(name);
            type.kind = kind;
            type.size = size;
            // CodeView primitive widths also determine natural enum/member alignment on the target ABI.
            type.alignment = natural_alignment(size);
            type.signed_value = signed_value;
            type.source_priority = 3;
            type.source_archive = "PDB Universal";
            result.descriptors.emplace(id, std::move(type));
            return id;
        };
        std::function<std::optional<std::string>(std::uint32_t)> primitive_id;
        primitive_id = [&](std::uint32_t index) -> std::optional<std::string> {
            std::string id;
            std::string name;
            core::DataTypeKind kind = core::DataTypeKind::unknown;
            std::uint32_t size{};
            bool signed_value{};
            constexpr std::uint32_t simple_kind_mask = 0x00FFU;
            constexpr std::uint32_t simple_mode_mask = 0x0700U;
            const auto simple_kind = index & simple_kind_mask;
            const auto simple_mode = index & simple_mode_mask;
            switch (simple_kind) {
                case 0x0003U:
                    id = "type.void";
                    name = "void_t";
                    kind = core::DataTypeKind::void_type;
                    break;
                case 0x0010U:
                case 0x0068U:
                case 0x0070U:
                    id = "type.int1";
                    name = "int1";
                    kind = core::DataTypeKind::signed_integer;
                    size = 1U;
                    signed_value = true;
                    break;
                case 0x0020U:
                case 0x0069U:
                case 0x007CU:
                    id = "type.uint1";
                    name = "uint1";
                    kind = core::DataTypeKind::unsigned_integer;
                    size = 1U;
                    break;
                case 0x0011U:
                case 0x0072U:
                    id = "type.int2";
                    name = "int2";
                    kind = core::DataTypeKind::signed_integer;
                    size = 2U;
                    signed_value = true;
                    break;
                case 0x0021U:
                case 0x0073U:
                    id = "type.uint2";
                    name = "uint2";
                    kind = core::DataTypeKind::unsigned_integer;
                    size = 2U;
                    break;
                case 0x0071U:
                    id = "type.pdb.wchar";
                    name = "wchar_t";
                    kind = core::DataTypeKind::unsigned_integer;
                    size = 2U;
                    break;
                case 0x007AU:
                    id = "type.pdb.char16";
                    name = "char16_t";
                    kind = core::DataTypeKind::unsigned_integer;
                    size = 2U;
                    break;
                case 0x0074U:
                case 0x0012U:
                case 0x0008U:
                    id = "type.int4";
                    name = "int4";
                    kind = core::DataTypeKind::signed_integer;
                    size = 4U;
                    signed_value = true;
                    break;
                case 0x0075U:
                case 0x0022U:
                    id = "type.uint4";
                    name = "uint4";
                    kind = core::DataTypeKind::unsigned_integer;
                    size = 4U;
                    break;
                case 0x007BU:
                    id = "type.pdb.char32";
                    name = "char32_t";
                    kind = core::DataTypeKind::unsigned_integer;
                    size = 4U;
                    break;
                case 0x0013U:
                case 0x0076U:
                    id = "type.int8";
                    name = "int8";
                    kind = core::DataTypeKind::signed_integer;
                    size = 8U;
                    signed_value = true;
                    break;
                case 0x0023U:
                case 0x0077U:
                    id = "type.uint8";
                    name = "uint8";
                    kind = core::DataTypeKind::unsigned_integer;
                    size = 8U;
                    break;
                case 0x0030U:
                    id = "type.pdb.bool";
                    name = "bool";
                    kind = core::DataTypeKind::boolean;
                    size = 1U;
                    break;
                case 0x0040U:
                    id = "type.pdb.float4";
                    name = "float";
                    kind = core::DataTypeKind::floating_point;
                    size = 4U;
                    break;
                case 0x0041U:
                    id = "type.pdb.float8";
                    name = "double";
                    kind = core::DataTypeKind::floating_point;
                    size = 8U;
                    break;
                default:
                    return std::nullopt;
            }
            const auto scalar_id = add_primitive(std::move(id), std::move(name), kind, size, signed_value);
            if (simple_mode == 0U)
                return scalar_id;

            // Simple CodeView pointers encode their target type and pointer mode in one index instead of an LF_POINTER
            // record; model only pointer widths compatible with this PE so signatures retain exact storage size.
            std::uint32_t encoded_pointer_size{};
            switch (simple_mode) {
                case 0x0100U:
                    encoded_pointer_size = pointer_size;
                    break;
                case 0x0200U:
                case 0x0300U:
                case 0x0400U:
                    encoded_pointer_size = 4U;
                    break;
                case 0x0500U:
                    encoded_pointer_size = 6U;
                    break;
                case 0x0600U:
                    encoded_pointer_size = 8U;
                    break;
                case 0x0700U:
                    encoded_pointer_size = 16U;
                    break;
                default:
                    return std::nullopt;
            }
            if (pointer_size == 0U || encoded_pointer_size != pointer_size)
                return std::nullopt;
            const auto pointer_id = "type.pdb.simple_pointer." + std::to_string(index);
            if (!known_types.contains(pointer_id) && !result.descriptors.contains(pointer_id)) {
                core::DataTypeDescriptor pointer;
                pointer.id = pointer_id;
                pointer.name = "PdbSimplePointer";
                pointer.kind = core::DataTypeKind::pointer;
                pointer.size = encoded_pointer_size;
                pointer.alignment = encoded_pointer_size;
                pointer.element_type = scalar_id;
                pointer.source_priority = 3;
                pointer.source_archive = "PDB Universal";
                result.descriptors.emplace(pointer.id, std::move(pointer));
            }
            return pointer_id;
        };
        std::function<std::optional<std::string>(std::uint32_t)> ensure_type;
        ensure_type = [&](std::uint32_t index) -> std::optional<std::string> {
            if (index == 0x0603U) {
                if (pointer_size == 0U || !std::has_single_bit(pointer_size))
                    return std::nullopt;
                constexpr std::string_view pointer_id{"type.pdb.primitive.void_pointer"};
                if (!known_types.contains(std::string{pointer_id}) &&
                    !result.descriptors.contains(std::string{pointer_id})) {
                    const auto target = primitive_id(0x0003U);
                    if (!target)
                        return std::nullopt;
                    core::DataTypeDescriptor pointer;
                    pointer.id = pointer_id;
                    pointer.name = "PdbVoidPointer";
                    pointer.kind = core::DataTypeKind::pointer;
                    pointer.size = pointer_size;
                    pointer.alignment = pointer_size;
                    pointer.element_type = *target;
                    pointer.source_priority = 3;
                    result.descriptors.emplace(pointer.id, std::move(pointer));
                }
                return std::string{pointer_id};
            }
            if (index < 0x1000U)
                return primitive_id(index);
            const auto node = by_index.find(index);
            if (node == by_index.end())
                return std::nullopt;
            const auto& record = *node->second;
            if (record.kind == "modifier" || record.kind == "bitfield")
                return ensure_type(record.element_type_index);

            const auto mapped_id = id_by_index.find(index);
            if (mapped_id == id_by_index.end())
                return std::nullopt;
            const auto type_id = mapped_id->second;
            if (result.descriptors.contains(type_id))
                return type_id;
            if (record.forward_reference) {
                const auto preferred = preferred_named_index.find(type_id);
                if (preferred == preferred_named_index.end() || preferred->second == index)
                    return std::nullopt;
                return ensure_type(preferred->second);
            }

            core::DataTypeKind kind = core::DataTypeKind::unknown;
            if (record.kind == "struct")
                kind = core::DataTypeKind::structure;
            else if (record.kind == "union")
                kind = core::DataTypeKind::union_type;
            else if (record.kind == "enum")
                kind = core::DataTypeKind::enumeration;
            else if (record.kind == "typedef")
                kind = core::DataTypeKind::typedef_type;
            else if (record.kind == "pointer")
                kind = core::DataTypeKind::pointer;
            else if (record.kind == "array")
                kind = core::DataTypeKind::array;
            else if (record.kind == "procedure")
                kind = core::DataTypeKind::function_definition;
            if (kind == core::DataTypeKind::unknown ||
                ((kind == core::DataTypeKind::pointer) &&
                 (pointer_size == 0U || !std::has_single_bit(pointer_size)))) {
                ++result.skipped_type_count;
                return std::nullopt;
            }

            core::DataTypeDescriptor type;
            type.id = type_id;
            const bool synthetic_nested_name = record.nested && (record.kind == "struct" || record.kind == "union") &&
                                               !valid_identifier(record.name);
            type.name = record.name.empty() ? "PdbFunctionType_" + std::to_string(index)
                                            : synthetic_nested_name ? "PdbNestedType_" + std::to_string(index)
                                                                    : record.name;
            type.namespace_name = record.name.empty() || synthetic_nested_name
                                      ? std::string{}
                                      : transform_namespace_path(record.namespace_name);
            if (entity_namespace_plan != nullptr && !record.name.empty() && !synthetic_nested_name) {
                const auto inferred = entity_namespace_plan->apply(type.name, type.namespace_name);
                type.name = inferred.name;
                type.namespace_name = inferred.namespace_name;
            }
            type.kind = kind;
            type.size = kind == core::DataTypeKind::pointer ? pointer_size : record.size;
            type.alignment = 1U;
            type.source_priority = 3;
            type.source_archive = "PDB Universal";
            type.path = "PDB";
            if (synthetic_nested_name)
                type.comment = "PDB nested declaration: " + qualified_name(record);
            const bool has_generated_declaration =
                ((kind == core::DataTypeKind::structure || kind == core::DataTypeKind::union_type ||
                  kind == core::DataTypeKind::enumeration ||
                  kind == core::DataTypeKind::typedef_type) &&
                 (source_declarable(record) || synthetic_nested_name)) ||
                kind == core::DataTypeKind::function_definition;
            auto [stored, inserted] = result.descriptors.emplace(type_id, std::move(type));
            if (!inserted)
                return type_id;
            auto& descriptor = stored->second;
            if (kind == core::DataTypeKind::pointer || kind == core::DataTypeKind::array ||
                kind == core::DataTypeKind::typedef_type) {
                const auto element = ensure_type(record.element_type_index);
                if (!element) {
                    result.descriptors.erase(stored);
                    ++result.skipped_type_count;
                    return std::nullopt;
                }
                descriptor.element_type = *element;
                descriptor.alignment = type_alignment(*element);
                if (kind == core::DataTypeKind::typedef_type && descriptor.size == 0U) {
                    const auto element_descriptor = result.descriptors.find(*element);
                    const auto known_element = known_types.find(*element);
                    descriptor.size = element_descriptor != result.descriptors.end()
                                          ? element_descriptor->second.size
                                          : known_element != known_types.end() ? known_element->second.size : 0U;
                }
                if (kind == core::DataTypeKind::array) {
                    const auto element_descriptor = result.descriptors.find(*element);
                    const auto known_element = known_types.find(*element);
                    const auto element_size = element_descriptor != result.descriptors.end()
                                                  ? element_descriptor->second.size
                                                  : known_element != known_types.end() ? known_element->second.size : 0U;
                    descriptor.element_count = element_size == 0U ? 0U : descriptor.size / element_size;
                }
            } else if (kind == core::DataTypeKind::enumeration) {
                const auto underlying = ensure_type(record.element_type_index);
                if (!underlying) {
                    result.descriptors.erase(stored);
                    ++result.skipped_type_count;
                    return std::nullopt;
                }
                descriptor.element_type = *underlying;
                descriptor.alignment = type_alignment(*underlying);
                const auto underlying_descriptor = result.descriptors.find(*underlying);
                const auto known_underlying = known_types.find(*underlying);
                if (descriptor.size == 0U)
                    descriptor.size = underlying_descriptor != result.descriptors.end()
                                          ? underlying_descriptor->second.size
                                          : known_underlying != known_types.end() ? known_underlying->second.size : 0U;
                descriptor.signed_value = underlying_descriptor != result.descriptors.end()
                                              ? underlying_descriptor->second.signed_value
                                              : known_underlying != known_types.end() &&
                                                    known_underlying->second.signed_value;
                for (std::size_t ordinal = 0; ordinal < record.enum_values.size(); ++ordinal) {
                    const auto& value = record.enum_values[ordinal];
                    if (!valid_identifier(value.name))
                        continue;
                    descriptor.enum_values.push_back({type_id + ".enum." + std::to_string(ordinal), value.name,
                                                      value.value, static_cast<std::uint32_t>(ordinal), {}});
                }
            } else if (kind == core::DataTypeKind::function_definition) {
                const auto return_type = ensure_type(record.return_type_index);
                if (!return_type) {
                    result.descriptors.erase(stored);
                    ++result.skipped_type_count;
                    return std::nullopt;
                }
                core::DataTypeFunctionSignature signature;
                signature.return_type = *return_type;
                signature.calling_convention = record.calling_convention;
                signature.variadic = record.variadic;
                for (std::size_t ordinal = 0; ordinal < record.parameter_type_indices.size(); ++ordinal) {
                    const auto parameter_type = ensure_type(record.parameter_type_indices[ordinal]);
                    if (!parameter_type) {
                        result.descriptors.erase(stored);
                        ++result.skipped_type_count;
                        return std::nullopt;
                    }
                    const auto parameter_name = "param_" + std::to_string(ordinal + 1U);
                    signature.parameters.push_back({type_id + ".parameter." + std::to_string(ordinal),
                                                    parameter_name, *parameter_type,
                                                    static_cast<std::uint32_t>(ordinal), {}, {}});
                }
                descriptor.function_signature = std::move(signature);
            } else if (kind == core::DataTypeKind::structure || kind == core::DataTypeKind::union_type) {
                std::map<std::string, core::DataTypeField> fields_by_name;
                std::set<std::uint32_t> active_bases;
                std::function<void(const legacy::PdbTypeRecord&, std::uint32_t)> collect_fields;
                collect_fields = [&](const legacy::PdbTypeRecord& aggregate, std::uint32_t base_offset) {
                    if (!active_bases.insert(aggregate.type_index).second)
                        return;
                    for (const auto& field : aggregate.fields) {
                        if (field.static_member || field.virtual_base)
                            continue;
                        if (field.base_class) {
                            const auto base_record = by_index.find(field.type_index);
                            const auto base_id = id_by_index.find(field.type_index);
                            if (base_record == by_index.end() || field.offset >
                                                                          std::numeric_limits<std::uint32_t>::max() -
                                                                              base_offset ||
                                base_id == id_by_index.end())
                                continue;
                            const auto preferred = preferred_named_index.find(base_id->second);
                            const auto* base = preferred == preferred_named_index.end()
                                                   ? base_record->second
                                                   : by_index.at(preferred->second);
                            collect_fields(*base, base_offset + field.offset);
                            continue;
                        }
                        if (!valid_identifier(field.name) ||
                            field.offset > std::numeric_limits<std::uint32_t>::max() - base_offset)
                            continue;
                        const auto field_type = ensure_type(field.type_index);
                        if (!field_type)
                            continue;
                        const auto field_size = [&]() -> std::uint32_t {
                            if (const auto imported = result.descriptors.find(*field_type);
                                imported != result.descriptors.end())
                                return imported->second.size;
                            if (const auto known = known_types.find(*field_type); known != known_types.end())
                                return known->second.size;
                            return 0U;
                        }();
                        if (field_size == 0U)
                            continue;
                        const auto field_id = type_id + ".field." + field.name;
                        fields_by_name.insert_or_assign(
                            field.name, core::DataTypeField{field_id, field.name, *field_type,
                                                            base_offset + field.offset, field_size, field.bit_offset,
                                                            field.bit_size, 0U, {}});
                    }
                    active_bases.erase(aggregate.type_index);
                };
                collect_fields(record, 0U);
                std::vector<core::DataTypeField> ordered_fields;
                ordered_fields.reserve(fields_by_name.size());
                for (auto& [field_name, field] : fields_by_name) {
                    static_cast<void>(field_name);
                    ordered_fields.push_back(std::move(field));
                }
                std::ranges::stable_sort(ordered_fields, [](const auto& left, const auto& right) {
                    return left.offset < right.offset || (left.offset == right.offset && left.name < right.name);
                });
                for (std::size_t ordinal = 0; ordinal < ordered_fields.size(); ++ordinal)
                    ordered_fields[ordinal].ordinal = static_cast<std::uint32_t>(ordinal);
                descriptor.fields = std::move(ordered_fields);
                if (record.packed) {
                    descriptor.alignment = 1U;
                } else {
                    for (const auto& field : descriptor.fields) {
                        descriptor.alignment = std::max(descriptor.alignment, type_alignment(field.type_id));
                    }
                }
            }
            if (has_generated_declaration)
                generated_declaration_type_ids.push_back(type_id);
            return type_id;
        };

        for (const auto& record : records) {
            if (record.name.empty() || record.forward_reference || record.nested ||
                (record.kind != "struct" && record.kind != "union" && record.kind != "enum" &&
                 record.kind != "typedef"))
                continue;
            if (!ensure_type(record.type_index))
                ++result.skipped_type_count;
        }
        for (const auto signature_index : signature_type_indices) {
            const auto procedure = by_index.find(signature_index);
            if (procedure == by_index.end() || procedure->second->kind != "procedure")
                continue;
            const auto remember_signature_type = [&](std::uint32_t type_index) {
                if (const auto type_id = ensure_type(type_index))
                    result.type_ids_by_index.insert_or_assign(type_index, *type_id);
            };
            // Materialize only signature-reachable graph nodes; unrelated anonymous PDB nodes must not flood project
            // types, while each accepted argument keeps its original CodeView identity through promotion.
            remember_signature_type(procedure->second->return_type_index);
            for (const auto parameter_type_index : procedure->second->parameter_type_indices)
                remember_signature_type(parameter_type_index);
        }
        for (const auto data_type_index : data_symbol_type_indices)
            if (const auto type_id = ensure_type(data_type_index))
                result.type_ids_by_index.insert_or_assign(data_type_index, *type_id);

        std::map<std::string, std::vector<std::string>, std::less<>> type_ids_by_namespace;
        for (const auto& type_id : generated_declaration_type_ids) {
            const auto descriptor = result.descriptors.find(type_id);
            if (descriptor != result.descriptors.end())
                type_ids_by_namespace[descriptor->second.namespace_name].push_back(type_id);
        }
        constexpr std::size_t maximum_members_per_file{512U};
        const auto stable_hash = [](std::string_view value) noexcept {
            std::uint64_t hash{14695981039346656037ULL};
            for (const unsigned char character : value) {
                hash ^= character;
                hash *= 1099511628211ULL;
            }
            return hash;
        };
        const auto stable_suffix = [&](std::string_view value) {
            std::array<char, 16U> digits{};
            const auto [end, error] = std::to_chars(digits.data(), digits.data() + digits.size(), stable_hash(value), 16);
            const auto encoded = error == std::errc{} ? std::string{digits.data(), end} : std::string{"00000000"};
            return encoded.substr(encoded.size() > 8U ? encoded.size() - 8U : 0U);
        };
        std::unordered_set<std::string> occupied_type_paths;
        std::map<std::string, std::size_t, std::less<>> generated_file_index_by_namespace_shard;
        std::vector<std::string> all_function_type_ids;
        for (const auto& type_id : generated_declaration_type_ids) {
            const auto descriptor = result.descriptors.find(type_id);
            if (descriptor != result.descriptors.end() &&
                descriptor->second.kind == core::DataTypeKind::function_definition)
                all_function_type_ids.push_back(type_id);
        }

        for (const auto& [name_space, type_ids] : type_ids_by_namespace) {
            const auto shard_count = type_ids.size() / maximum_members_per_file +
                                    (type_ids.size() % maximum_members_per_file == 0U ? 0U : 1U);
            std::vector<std::uint16_t> shard_occupancy(shard_count);
            for (const auto& type_id : type_ids) {
                std::size_t shard{};
                if (shard_count > 1U) {
                    const auto first = static_cast<std::size_t>(stable_hash(type_id) % shard_count);
                    bool allocated{};
                    for (std::size_t probe{}; probe < shard_count; ++probe) {
                        const auto candidate = (first + probe) % shard_count;
                        if (shard_occupancy[candidate] >= maximum_members_per_file)
                            continue;
                        shard = candidate;
                        ++shard_occupancy[candidate];
                        allocated = true;
                        break;
                    }
                    if (!allocated)
                        throw std::length_error{"PDB generated type namespace exhausted its planned shards"};
                }
                const auto namespace_key = name_space + "\x1f" + std::to_string(shard);
                const auto existing = generated_file_index_by_namespace_shard.find(namespace_key);
                std::size_t file_index{};
                if (existing == generated_file_index_by_namespace_shard.end()) {
                    const auto components = core::generated_source_namespace_path(name_space);
                    auto header_name = shard_count == 1U ? components.back() + ".h"
                                                         : "part_" + (shard < 10U ? std::string{"00"}
                                                                                 : shard < 100U ? std::string{"0"}
                                                                                                : std::string{}) +
                                                               std::to_string(shard) + ".h";
                    auto relative_path = core::generated_source_type_header_relative_path(
                        "types/pdb", components, header_name, namespace_key);
                    auto path_text = relative_path.generic_string();
                    auto folded_path = path_text;
                    for (auto& character : folded_path)
                        if (character >= 'A' && character <= 'Z')
                            character = static_cast<char>(character - 'A' + 'a');
                    if (!occupied_type_paths.emplace(folded_path).second) {
                        relative_path.replace_filename(relative_path.stem().string() + "__" + stable_suffix(name_space) +
                                                       relative_path.extension().string());
                        path_text = relative_path.generic_string();
                        folded_path = path_text;
                        for (auto& character : folded_path)
                            if (character >= 'A' && character <= 'Z')
                                character = static_cast<char>(character - 'A' + 'a');
                        occupied_type_paths.emplace(std::move(folded_path));
                    }

                    core::GeneratedSourceFile generated_file;
                    generated_file.relative_path = std::move(path_text);
                    generated_file.id = "generated-source:" + generated_file.relative_path;
                    generated_file.kind = core::GeneratedSourceFileKind::header;
                    generated_file.order_mode = core::GeneratedSourceOrderMode::manual;
                    file_index = result.generated_source_files.size();
                    result.generated_source_files.push_back(std::move(generated_file));
                    generated_file_index_by_namespace_shard.emplace(namespace_key, file_index);
                } else {
                    file_index = existing->second;
                }
                result.generated_source_files[file_index].members.push_back(
                    {core::GeneratedSourceEntityKind::data_type, type_id,
                     core::GeneratedSourceEntityRole::declaration});
            }
        }

        constexpr std::size_t maximum_function_type_owner_relations{1'000'000U};
        bool function_type_owner_tracking_complete{true};
        std::vector<core::GeneratedTypeFunctionOwner> function_type_owners;
        const auto collect_function_type_use = [&](std::string owner_id, std::string_view referenced_type_id,
                                                   std::vector<core::GeneratedTypeFunctionOwner>& destination) {
            if (!function_type_owner_tracking_complete)
                return;
            std::string current{referenced_type_id};
            std::unordered_set<std::string> visited;
            for (std::size_t depth{}; depth < 32U && !current.empty() && visited.emplace(current).second; ++depth) {
                const auto descriptor = result.descriptors.find(current);
                if (descriptor == result.descriptors.end())
                    return;
                const auto& type = descriptor->second;
                if (type.kind == core::DataTypeKind::function_definition) {
                    if (destination.size() >= maximum_function_type_owner_relations) {
                        // Do not retain an incomplete edge set; otherwise a shared function type could look private.
                        function_type_owner_tracking_complete = false;
                        destination.clear();
                        return;
                    }
                    destination.push_back({owner_id, type.id});
                    return;
                }
                if (type.kind != core::DataTypeKind::pointer && type.kind != core::DataTypeKind::array &&
                    type.kind != core::DataTypeKind::typedef_type)
                    return;
                current = type.element_type;
            }
        };
        for (const auto& type_id : generated_declaration_type_ids) {
            if (!function_type_owner_tracking_complete)
                break;
            const auto descriptor = result.descriptors.find(type_id);
            if (descriptor == result.descriptors.end())
                continue;
            const auto& type = descriptor->second;
            for (const auto& field : type.fields)
                collect_function_type_use(type.id, field.type_id, function_type_owners);
            if (type.kind == core::DataTypeKind::function_definition && type.function_signature) {
                collect_function_type_use(type.id, type.function_signature->return_type, function_type_owners);
                for (const auto& parameter : type.function_signature->parameters)
                    collect_function_type_use(type.id, parameter.type_id, function_type_owners);
            }
        }
        for (const auto type_index : signature_type_indices) {
            if (!function_type_owner_tracking_complete)
                break;
            const auto type = id_by_index.find(type_index);
            if (type != id_by_index.end())
                collect_function_type_use("symbol.function." + std::to_string(type_index), type->second,
                                          function_type_owners);
        }
        for (const auto type_index : data_symbol_type_indices) {
            if (!function_type_owner_tracking_complete)
                break;
            const auto type = id_by_index.find(type_index);
            if (type != id_by_index.end())
                collect_function_type_use("symbol.data." + std::to_string(type_index), type->second,
                                          function_type_owners);
        }
        if (function_type_owner_tracking_complete)
            core::localize_unique_generated_function_types(result.generated_source_files, all_function_type_ids,
                                                           function_type_owners);
        std::erase_if(result.generated_source_files, [](const auto& file) { return file.members.empty(); });
        return result;
    }

    /// Prepares a complete successful profile's analyzer-owned rows for bounded part publication.
    /// @param config Project and stable primary-artifact identity captured before analysis.
    /// @param legacy_references Moved context rows; only rows explicitly marked analyzer-owned are retained.
    /// @param option_digest Canonical identity of the effective complete analyzer profile.
    /// @param analyzer_set_fingerprint Stable identity of the exact successfully completed analyzer registry.
    /// @param decoder_identity Identity of the compiled Sleigh bytes used to produce the references.
    /// @param read_set_fingerprint Fingerprint of the immutable primary artifact and decoder input partitions.
    /// @param correlation Operation identity shared with the containing analysis event batch.
    /// @return Run metadata and one moved, deterministically ordered legacy-reference vector, or invalid row limits.
    [[nodiscard]] static core::Result<LegacyReferenceSetPublication> prepare_complete_reference_publication(
        const ProjectConfig& config, std::vector<legacy::Reference> legacy_references,
        std::string_view option_digest, std::string_view analyzer_set_fingerprint,
        std::string_view decoder_identity, std::string_view read_set_fingerprint,
        const core::CorrelationId& correlation) {
        constexpr std::string_view producer_id{"legacy.data-scalar-reference-profile"};
        std::erase_if(legacy_references, [](const auto& reference) { return !reference.analysis_source; });
        for (const auto& reference : legacy_references)
            if (reference.operand_index && *reference.operand_index > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Legacy analyzer reference operand index exceeds the project reference schema"));

        // Sorting the moved legacy rows before chunking makes each part boundary stable without constructing a second
        // full vector of canonical references solely to sort their hash identities.
        std::ranges::sort(legacy_references, [](const auto& left, const auto& right) {
            return std::tie(left.source, left.target, left.kind, left.operand_index, left.stack_offset,
                            left.flow_override, left.access) <
                   std::tie(right.source, right.target, right.kind, right.operand_index, right.stack_offset,
                            right.flow_override, right.access);
        });
        const auto unique_end = std::unique(legacy_references.begin(), legacy_references.end(),
                                            [](const auto& left, const auto& right) {
                                                return std::tie(left.source, left.target, left.kind,
                                                                left.operand_index, left.stack_offset,
                                                                left.flow_override, left.access) ==
                                                       std::tie(right.source, right.target, right.kind,
                                                                right.operand_index, right.stack_offset,
                                                                right.flow_override, right.access);
                                            });
        legacy_references.erase(unique_end, legacy_references.end());

        std::string producer_material{"legacy-reference-profile-semantics.v1"};
        for (const auto component : {option_digest, analyzer_set_fingerprint, decoder_identity}) {
            producer_material += std::to_string(component.size());
            producer_material.push_back(':');
            producer_material.append(component);
        }
        std::string producer_version{"legacy-reference-profile.v1:"};
        producer_version += core::sha256_digest_hex(producer_material);
        auto scope = artifact_key_for(config);
        auto set_id = core::events::analyzer_reference_set_publication_id(
            scope, producer_id, producer_version, read_set_fingerprint, correlation);
        return LegacyReferenceSetPublication{config.id, std::move(set_id), std::move(scope),
                                             std::string{producer_id}, std::move(producer_version),
                                             std::string{read_set_fingerprint}, std::move(legacy_references)};
    }

    /// Converts and encodes one ordered slice without duplicating the complete legacy reference vector.
    /// @param publication Prepared producer scope, inputs, and complete sorted legacy row vector.
    /// @param part_index Zero-based part position within `part_count`.
    /// @param part_count Complete part count recorded by every part and the final manifest.
    /// @param correlation Operation identity shared with the complete analysis run.
    /// @return One bounded part draft, or a diagnostic when a reference cannot fit the project schema.
    [[nodiscard]] static core::Result<core::events::EventDraft> make_reference_set_part(
        const LegacyReferenceSetPublication& publication, std::size_t part_index, std::size_t part_count,
        const core::CorrelationId& correlation) {
        constexpr std::size_t part_row_limit = core::events::maximum_analyzer_reference_set_part_rows;
        const auto expected_part_count = publication.references.empty()
                                             ? 0U
                                             : 1U + (publication.references.size() - 1U) / part_row_limit;
        if (part_count != expected_part_count || part_index >= part_count ||
            part_index > std::numeric_limits<std::size_t>::max() / part_row_limit)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Reference-set part coordinates do not match the prepared publication"));

        const auto first = part_index * part_row_limit;
        const auto count = std::min(part_row_limit, publication.references.size() - first);
        const auto provenance = core::events::analyzer_reference_provenance(
            publication.scope, publication.producer_id);
        std::vector<core::Reference> canonical_rows;
        canonical_rows.reserve(count);
        for (std::size_t index = first; index < first + count; ++index) {
            const auto& legacy_reference = publication.references[index];
            core::Reference reference;
            reference.source = core::Address{core::AddressSpaceId{"ram"}, legacy_reference.source};
            reference.target = core::Address{core::AddressSpaceId{"ram"}, legacy_reference.target};
            reference.kind = convert_reference_kind(legacy_reference.kind);
            reference.origin = core::ReferenceOrigin::analysis;
            if (legacy_reference.kind == legacy::ReferenceKind::stack || legacy_reference.stack_offset)
                reference.location_kind = core::ReferenceLocationKind::stack;
            else if (legacy_reference.kind == legacy::ReferenceKind::external)
                reference.location_kind = core::ReferenceLocationKind::external;
            if (legacy_reference.operand_index)
                reference.operand_index = static_cast<std::uint32_t>(*legacy_reference.operand_index);
            // Legacy reference rows do not expose a primary-target choice; avoid inventing ordering precedence.
            reference.primary = false;
            reference.source_reference = legacy_reference.source == legacy_reference.target;
            if (legacy_reference.flow_override == legacy::FlowOverride::call_return)
                reference.flow_override = core::FlowOverride{reference.source, "call_return", std::nullopt};
            reference.stack_offset = legacy_reference.stack_offset;
            reference.external = legacy_reference.kind == legacy::ReferenceKind::external;
            // Entry-point evidence is not retained in the legacy Reference value, so it stays explicitly unknown.
            reference.entry_point = false;
            reference.provenance = provenance;
            reference.access = convert_reference_access(legacy_reference.access);
            reference.id = core::events::analyzer_reference_row_id(
                publication.scope, publication.producer_id, reference);
            canonical_rows.push_back(std::move(reference));
        }
        std::ranges::sort(canonical_rows, {}, [](const auto& reference) { return reference.id.value(); });
        return core::events::analyzer_reference_set_part(
            publication.project, publication.set_id, part_index, part_count, publication.scope,
            publication.producer_id, publication.producer_version, publication.read_set_fingerprint,
            canonical_rows, correlation);
    }

    /// Encodes the manifest that activates every prepared part as one exact producer scope replacement.
    /// @param publication Prepared producer scope, inputs, and complete sorted legacy row vector.
    /// @param part_payload_sha256 Digests of the exact encoded part payloads in publication order.
    /// @param correlation Operation identity shared with the complete analysis run.
    /// @return Atomic activation event draft, including an empty manifest when the complete set has no rows.
    [[nodiscard]] static core::Result<core::events::EventDraft> make_reference_set_manifest(
        const LegacyReferenceSetPublication& publication, std::span<const std::string> part_payload_sha256,
        const core::CorrelationId& correlation) {
        return core::events::analyzer_reference_set_manifest(
            publication.project, publication.set_id, publication.scope, publication.producer_id,
            publication.producer_version, publication.read_set_fingerprint, publication.references.size(),
            part_payload_sha256, correlation);
    }

    /// Returns the stable primary-artifact identity used to scope durable analyzer reference replacements.
    /// @param config Project identity and primary artifact metadata captured when the project was opened.
    /// @return Content digest when available, otherwise the stable project/artifact identity pair.
    [[nodiscard]] static std::string artifact_key_for(const ProjectConfig& config) {
        return config.primary_artifact.sha256.empty() ? config.id.value() + ":" + config.primary_artifact.id.value()
                                                      : config.primary_artifact.sha256;
    }

    /// Maps a legacy reference kind into the stable core query vocabulary.
    /// @param kind Legacy relation category recorded by an analyzer.
    /// @return Semantically corresponding project reference category.
    [[nodiscard]] static core::ReferenceKind convert_reference_kind(legacy::ReferenceKind kind) noexcept {
        switch (kind) {
            case legacy::ReferenceKind::fallthrough:
                return core::ReferenceKind::fallthrough;
            case legacy::ReferenceKind::conditional_jump:
                return core::ReferenceKind::conditional_jump;
            case legacy::ReferenceKind::unconditional_jump:
                return core::ReferenceKind::unconditional_jump;
            case legacy::ReferenceKind::conditional_call:
                return core::ReferenceKind::conditional_call;
            case legacy::ReferenceKind::unconditional_call:
                return core::ReferenceKind::unconditional_call;
            case legacy::ReferenceKind::computed_jump:
                return core::ReferenceKind::computed_jump;
            case legacy::ReferenceKind::computed_call:
                return core::ReferenceKind::computed_call;
            case legacy::ReferenceKind::data:
                return core::ReferenceKind::data;
            case legacy::ReferenceKind::scalar:
                return core::ReferenceKind::scalar;
            case legacy::ReferenceKind::stack:
                return core::ReferenceKind::stack;
            case legacy::ReferenceKind::external:
                return core::ReferenceKind::external;
            case legacy::ReferenceKind::parameter:
                return core::ReferenceKind::parameter;
            case legacy::ReferenceKind::indirection:
                return core::ReferenceKind::indirection;
        }
        return core::ReferenceKind::data;
    }

    /// Maps a legacy memory-access direction into the query-visible project value.
    /// @param access Access direction retained by Ghidra-compatible reference analysis.
    /// @return Corresponding stable project reference access.
    [[nodiscard]] static core::ReferenceAccess convert_reference_access(legacy::ReferenceAccess access) noexcept {
        switch (access) {
            case legacy::ReferenceAccess::unspecified:
                return core::ReferenceAccess::unspecified;
            case legacy::ReferenceAccess::read:
                return core::ReferenceAccess::read;
            case legacy::ReferenceAccess::write:
                return core::ReferenceAccess::write;
            case legacy::ReferenceAccess::read_write:
                return core::ReferenceAccess::read_write;
        }
        return core::ReferenceAccess::unspecified;
    }

    /// Counts every address represented by a normalized function-body range without wrapping at address-space limits.
    /// @param ranges Canonical inclusive ranges from the temporary legacy analysis context.
    /// @param expanded_byte_count Exact fallback retained by contexts that materialize legacy byte sets.
    /// @return Total body bytes, saturated at the maximum integer value when the represented extent overflows.
    [[nodiscard]] static std::uint64_t function_body_byte_count(
        std::span<const legacy::AddressRange> ranges, std::uint64_t expanded_byte_count) noexcept {
        if (ranges.empty())
            return expanded_byte_count;
        std::uint64_t total{};
        for (const auto& range : ranges) {
            const auto difference = range.end - range.start;
            if (difference == std::numeric_limits<std::uint64_t>::max())
                return std::numeric_limits<std::uint64_t>::max();
            const auto range_bytes = difference + 1U;
            if (range_bytes > std::numeric_limits<std::uint64_t>::max() - total)
                return std::numeric_limits<std::uint64_t>::max();
            total += range_bytes;
        }
        return total;
    }

    /// Counts every address represented by a normalized function-body range without wrapping at address-space limits.
    /// @param body Canonical inclusive body ranges from the durable project snapshot.
    /// @return Total body bytes, saturated at the maximum integer value when the represented extent overflows.
    [[nodiscard]] static std::uint64_t function_body_byte_count(const core::AddressRangeSet& body) noexcept {
        std::uint64_t total{};
        for (const auto& range : body.ranges()) {
            const auto difference = range.end.offset - range.start.offset;
            if (difference == std::numeric_limits<std::uint64_t>::max())
                return std::numeric_limits<std::uint64_t>::max();
            const auto range_bytes = difference + 1U;
            if (range_bytes > std::numeric_limits<std::uint64_t>::max() - total)
                return std::numeric_limits<std::uint64_t>::max();
            total += range_bytes;
        }
        return total;
    }

    /// Returns a stable versioned digest and enabled/disabled counts for every effective legacy option field.
    /// @param options Fully configured options after profile defaults and sidecar discovery have been applied.
    /// @return A path-safe digest plus counts of enabled and disabled boolean option fields.
    [[nodiscard]] static EffectiveOptionIdentity effective_option_identity(const legacy::AnalysisOptions& options) {
        EffectiveOptionIdentity result;
        std::string canonical{"legacy-analysis-options.v1\n"};
        const auto append = [&canonical](std::string_view name, std::string_view value) {
            // Length-prefixing prevents textual paths and future string settings from becoming ambiguous.
            canonical.append(name).push_back('=');
            canonical += std::to_string(value.size());
            canonical.push_back(':');
            canonical.append(value);
            canonical.push_back('\n');
        };
        const std::array<std::pair<std::string_view, bool>, 58> boolean_options{{
            {"respect_execute_flag", options.respect_execute_flag},
            {"disassemble_entry_points", options.disassemble_entry_points},
            {"function_start_search", options.function_start_search},
            {"function_start_after_code", options.function_start_after_code},
            {"function_start_after_data", options.function_start_after_data},
            {"subroutine_references", options.subroutine_references},
            {"reference", options.reference},
            {"data_reference", options.data_reference},
            {"scalar_operand_references", options.scalar_operand_references},
            {"stack", options.stack},
            {"constant_propagation", options.constant_propagation},
            {"non_returning_functions", options.non_returning_functions},
            {"known_non_returning_functions", options.known_non_returning_functions},
            {"discovered_non_returning_functions", options.discovered_non_returning_functions},
            {"create_analysis_bookmarks", options.create_analysis_bookmarks},
            {"seed_provider_functions", options.seed_provider_functions},
            {"allow_shared_function_body", options.allow_shared_function_body},
            {"create_only_thunks", options.create_only_thunks},
            {"create_stack_parameters", options.create_stack_parameters},
            {"aggressive_instruction_finder", options.aggressive_instruction_finder},
            {"apply_data_archives", options.apply_data_archives},
            {"ascii_strings", options.ascii_strings},
            {"call_convention_id", options.call_convention_id},
            {"call_fixup_installer", options.call_fixup_installer},
            {"condense_filler_bytes", options.condense_filler_bytes},
            {"create_address_tables", options.create_address_tables},
            {"decompiler_parameter_id", options.decompiler_parameter_id},
            {"decompiler_switch_analysis", options.decompiler_switch_analysis},
            {"demangler_microsoft", options.demangler_microsoft},
            {"embedded_media", options.embedded_media},
            {"external_entry_references", options.external_entry_references},
            {"function_id", options.function_id},
            {"pdb_msdia", options.pdb_msdia},
            {"pdb_universal", options.pdb_universal},
            {"shared_return_calls", options.shared_return_calls},
            {"shared_return_assume_contiguous_functions_only", options.shared_return_assume_contiguous_functions_only},
            {"shared_return_allow_conditional_jumps", options.shared_return_allow_conditional_jumps},
            {"variadic_function_signature_override", options.variadic_function_signature_override},
            {"windows_pe_x86_propagate_external_parameters", options.windows_pe_x86_propagate_external_parameters},
            {"windows_resource_reference", options.windows_resource_reference},
            {"x86_constant_reference", options.x86_constant_reference},
            {"ascii_require_null_termination", options.ascii_require_null_termination},
            {"ascii_allow_middle_references", options.ascii_allow_middle_references},
            {"ascii_allow_existing_substrings", options.ascii_allow_existing_substrings},
            {"ascii_search_accessible_memory", options.ascii_search_accessible_memory},
            {"ascii_force_model_reload", options.ascii_force_model_reload},
            {"ascii_create_one_time", options.ascii_create_one_time},
            {"filler_auto_detect", options.filler_auto_detect},
            {"address_table_create_bookmarks", options.address_table_create_bookmarks},
            {"address_table_auto_label", options.address_table_auto_label},
            {"address_table_relocation_guide", options.address_table_relocation_guide},
            {"address_table_allow_offcuts", options.address_table_allow_offcuts},
            {"apply_source_language_archives", options.apply_source_language_archives},
            {"demangler_apply_function_signatures", options.demangler_apply_function_signatures},
            {"demangler_apply_namespaces", options.demangler_apply_namespaces},
            {"demangler_error_on_remaining_chars", options.demangler_error_on_remaining_chars},
            {"demangler_use_encoded_anonymous_namespace", options.demangler_use_encoded_anonymous_namespace},
            {"demangler_apply_udt_argument_type_tag", options.demangler_apply_udt_argument_type_tag}}};
        result.enabled_boolean_count = static_cast<std::size_t>(
            std::ranges::count_if(boolean_options, [](const auto& option) { return option.second; }));
        result.disabled_boolean_count = boolean_options.size() - result.enabled_boolean_count;
        for (const auto& [name, enabled] : boolean_options)
            append(name, enabled ? "true" : "false");

        const auto append_number = [&append](std::string_view name, auto value) {
            append(name, std::to_string(value));
        };
        append_number("non_return_threshold", options.non_return_threshold);
        append_number("maximum_disassembly_instructions", options.maximum_disassembly_instructions);
        append_number("maximum_events", options.maximum_events);
        append_number("aggressive_minimum_functions", options.aggressive_minimum_functions);
        append_number("ascii_minimum_length", options.ascii_minimum_length);
        append_number("ascii_alignment", options.ascii_alignment);
        append_number("ascii_end_alignment", options.ascii_end_alignment);
        append_number("filler_minimum_length", options.filler_minimum_length);
        append_number("filler_byte", options.filler_byte);
        append_number("address_table_minimum_entries", options.address_table_minimum_entries);
        append_number("address_table_alignment", options.address_table_alignment);
        append_number("address_table_pointer_alignment", options.address_table_pointer_alignment);
        append_number("address_table_pointer_shift", options.address_table_pointer_shift);
        append_number("address_table_minimum_pointer_address", options.address_table_minimum_pointer_address);
        append_number("address_table_maximum_distance", options.address_table_maximum_distance);
        append_number("function_id_minimum_instructions", options.function_id_minimum_instructions);
        append_number("function_id_maximum_matches", options.function_id_maximum_matches);
        append_number("decompiler_timeout_ms", options.decompiler_timeout.count());
        append("pattern_root", options.pattern_root.generic_string());
        append("no_return_names_file", options.no_return_names_file.generic_string());
        append("ascii_model_file", options.ascii_model_file.generic_string());
        append("pdb_path", options.pdb_path.generic_string());
        append("source_language", options.source_language);
        for (std::size_t index = 0; index < options.data_archive_paths.size(); ++index)
            append("data_archive_path." + std::to_string(index), options.data_archive_paths[index].generic_string());
        for (std::size_t index = 0; index < options.fid_database_paths.size(); ++index)
            append("fid_database_path." + std::to_string(index), options.fid_database_paths[index].generic_string());
        result.digest = "legacy-analysis-options-sha256-v1:" + core::sha256_digest_hex(canonical);
        return result;
    }

    /// Enables the established analyzer profile while leaving optional PDB discovery to the caller.
    /// The event budget remains unbounded by default so binaries are not rejected solely for producing many events.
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
        options.undefined_function_coverage = true;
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
    }
};

} // namespace recode::runtime::project::analysis
