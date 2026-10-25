// Module purpose: This module adapts the legacy analyzer profile and current replayed function rows into runtime
// contracts. It preserves provider diagnostics, captures candidate evidence, and shadow-imports body-owned names and
// prototypes. Once body authority is cut over, it stops promoting whole-body legacy snapshots and publishes the
// captured body proposals through the session's hypothesis commit lane.
export module recode.runtime.project.analysis.legacy_analysis_adapter;

import analyzer;
import pe_loader;
import recode.core;
import recode.runtime.analysis.read_set_currentness;
import recode.runtime.project.config;
import recode.observability.telemetry;
import std;

namespace recode::runtime::project::analysis {
namespace {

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
            "recode-legacy-inputs-" + recode::core::hypothesis_digest_hex(correlation.value());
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

/// Carries the legacy analyzer outcomes and optional canonical event drafts back to the session commit lane.
/// The vectors own their contents; event publication remains the caller's responsibility.
struct LegacyAnalysisOutput final {
    /// Analyzer identifiers that completed during this run.
    std::vector<std::string> executed_analyzers;
    /// Exact immutable provider partitions consumed by promoted output.
    core::contracts::AnalyzerReadSet input_read_set;
    /// Legacy analysis mutations converted into durable events.
    std::vector<core::events::EventDraft> promoted_mutations;
    /// Typed hypothesis records, recipes, and any complete output replacement produced by this run.
    std::vector<core::events::HypothesisEvent> hypothesis_events;
    /// Unique analyzer count recorded for this legacy analysis output.
    std::size_t unique_analyzer_count{};
};

/// Maps one live legacy function entity to the current immutable body and optional name import.
struct LegacyFunctionImportMapping final {
    /// Legacy entity identity whose latest event-sourced snapshot was imported.
    core::EntityId legacy_entity;
    /// Space-aware entry preserved by the current legacy projection.
    core::Address entry;
    /// Stable body proposition representing only the latest current snapshot.
    core::HypothesisId body_candidate;
    /// Body-owned current name proposition, absent when the source snapshot has no name.
    std::optional<core::HypothesisId> name_candidate;
    /// Body-owned current prototype proposition, absent when the source snapshot has no signature.
    std::optional<core::HypothesisId> prototype_candidate;
};

/// Maps one current legacy type row to the immutable descriptor interpretation imported for a function prototype.
struct LegacyDataTypeImportMapping final {
    /// Stable data-type identity named by a current function return or parameter signature.
    std::string type_id;
    /// Stable hypothesis that retains the complete current descriptor payload.
    core::HypothesisId candidate;
};

/// Explains one legacy function entity that could not be represented without inventing candidate evidence.
struct LegacyFunctionImportSkip final {
    /// Legacy entity retained in compatibility state but not imported as a candidate.
    core::EntityId legacy_entity;
    /// Bounded reason that identifies which required legacy fact is unavailable or unsupported.
    std::string reason;
};

/// Owns the staged candidate events and deterministic entity mappings produced by a current-state import.
struct LegacyFunctionImport final {
    /// Current propositions, supports, and obsolete-support withdrawals staged until the owning project commit.
    std::vector<core::events::EventDraft> candidate_events;
    /// Stable source-entity mappings retained by the accompanying migration manifest.
    std::vector<LegacyFunctionImportMapping> mappings;
    /// Current type rows referenced by imported return or parameter prototypes.
    std::vector<LegacyDataTypeImportMapping> data_type_mappings;
    /// Unique direct or nested type IDs without a current descriptor row and therefore left unresolved.
    std::size_t unresolved_type_reference_count{};
    /// Stable direct or nested type IDs whose referenced descriptor row is absent from the current source projection.
    std::vector<std::string> unresolved_type_ids;
    /// Prior migration-owned activation tags withdrawn because their current source claims were superseded.
    std::size_t withdrawn_support_count{};
    /// Unrepresentable current entities that make the migration status partial and retryable.
    std::vector<LegacyFunctionImportSkip> skipped;
};

/// Pairs one trusted legacy signature with any canonical descriptor nodes needed to represent its pointer types.
struct LegacyImportedSignature final {
    /// Canonical return, parameter, and calling-convention facts mapped from the imported legacy prototype.
    core::FunctionSignature signature;
    /// Opaque named pointees and pointer descriptors absent from the current project type query.
    std::map<std::string, core::DataTypeDescriptor> synthesized_types;
};

/// Carries converted PDB declarations and the generated header binding that owns source-compatible records.
struct LegacyImportedPdbTypes final {
    /// Complete descriptors keyed by canonical ID, including wrappers referenced by named declarations.
    std::map<std::string, core::DataTypeDescriptor> descriptors;
    /// Generated per-type headers and ordered IDs for declarations that can be emitted as C++.
    std::vector<core::DataTypeFileBinding> file_bindings;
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

public:
    /// Runs the requested legacy profile, verifies the default profile, and optionally converts facts to events.
    /// @param config Project artifact, language specification, identity, and legacy-promotion policy.
    /// @param selected_options Optional user-selected profile; an empty value enables the complete default profile.
    /// @param correlation Correlation identity shared by the enclosing analysis run and promoted events.
    /// @param span Active analysis span used for failure reporting and bounded provider-repair attributes.
    /// @param hypothesis_body_authority Whether function-body writes must use candidate hypotheses for this resource.
    /// @param hypothesis_view Pinned hypothesis state used to retain live output tags from the prior complete run.
    /// @param snapshot Immutable project providers and artifact identities captured before compatibility work began.
    /// @param expected_primary_sha256 Digest of the immutable PE image already loaded by the project session.
    /// @param expected_primary_byte_size Exact source-byte length of the PE image already loaded by the project session.
    /// @param expected_sla_fingerprint Exact compiled-SLA identity retained by the project's decoder runtime.
    /// @param progress_handler Best-effort observer for input, analyzer, and result-preparation stages.
    /// @return Executed analyzer identities and promoted events, or a diagnostic when loading or execution fails.
    [[nodiscard]] static core::Result<LegacyAnalysisOutput>
    run(const ProjectConfig& config, std::optional<legacy::AnalysisOptions> selected_options,
        const core::CorrelationId& correlation, telemetry::Span& span,
        const core::contracts::IHypothesisQuery& hypothesis_view, bool hypothesis_body_authority,
        const core::contracts::AnalysisSnapshot& snapshot, std::string_view expected_primary_sha256,
        std::uint64_t expected_primary_byte_size, std::string_view expected_sla_fingerprint,
        legacy::AnalysisProgressHandler progress_handler) {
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
        auto legacy_image = pe::PeLoader::load_file(config.primary_artifact.locator);
        if (!legacy_image) {
            span.fail("Legacy analyzer profile could not load the PE image");
            return std::unexpected(core::Error::make(core::DiagnosticCode::parse_failure,
                                                     "Legacy analyzer profile could not load the primary PE: " +
                                                         legacy_image.error().message));
        }
        if (config.promote_legacy_analysis) {
            const auto loaded_primary_sha256 = core::hypothesis_digest_hex(legacy_image->file_bytes());
            const auto loaded_primary_byte_size = static_cast<std::uint64_t>(legacy_image->file_bytes().size());
            // The compatibility adapter opens the path independently; require byte-for-byte identity with the
            // session image so candidates cannot be attributed to a file replaced during an unlocked analysis run.
            if (expected_primary_sha256.empty() || expected_sla_fingerprint.empty() ||
                config.primary_artifact.sha256 != expected_primary_sha256 ||
                config.primary_artifact.byte_size != expected_primary_byte_size ||
                loaded_primary_sha256 != expected_primary_sha256 ||
                loaded_primary_byte_size != expected_primary_byte_size) {
                span.attribute("recode.analysis.legacy_input_status", "source_identity_mismatch");
                span.fail("Legacy analyzer inputs no longer match the pinned project artifact");
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Legacy analysis source bytes do not match the immutable project artifact identity",
                    "Restore the pinned artifact bytes and retry analysis."));
            }
        }
        legacy::AnalysisContext legacy_context(std::move(*legacy_image), config.sleigh_specification.string());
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
        span.attribute("recode.analysis.primary_artifact_sha256",
                       config.primary_artifact.sha256.empty() ? "unavailable" : config.primary_artifact.sha256);
        span.attribute("recode.analysis.decoder_identity", legacy_context.decoder_identity());

        std::unique_ptr<LegacyInputStaging> staged_inputs;
        if (config.promote_legacy_analysis) {
            // Bind the primary PE and loaded decoder, then add each explicitly consumed external file to the same
            // complete read set before the analyzer manager receives its private copy.
            auto artifact_read = recode::runtime::analysis::capture_artifact_content_read(
                snapshot, "primary", config.primary_artifact.id.value());
            if (!artifact_read) {
                span.fail(artifact_read.error(), "legacy_artifact_read_capture");
                return std::unexpected(artifact_read.error());
            }
            auto decoder_read = recode::runtime::analysis::capture_decoder_configuration_read(snapshot);
            if (!decoder_read) {
                span.fail(decoder_read.error(), "legacy_decoder_read_capture");
                return std::unexpected(decoder_read.error());
            }
            input_read_set.partitions.push_back(std::move(*artifact_read));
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
        const auto legacy_result = legacy_manager.analyze();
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
            "legacy-analyzer-set-sha256-v1:" + core::hypothesis_digest_hex(analyzer_set_material);
        span.attribute("recode.analysis.legacy_analyzer_set_digest", analyzer_set_fingerprint);
        // The registry schedules all 34 built-ins for memory events; optional analyzers still count when disabled
        // because their analyze methods run as no-ops. Enabling PDB Universal therefore does not change this count.
        constexpr std::size_t expected_complete_profile_analyzers = 34U;
        if (!selected_options && unique_legacy_analyzers.size() != expected_complete_profile_analyzers) {
            span.fail("Legacy analyzer profile did not execute the complete analyzer set");
            telemetry::log(telemetry::Severity::error, "analysis", "Legacy analyzer profile was incomplete",
                           std::array{telemetry::Field{"recode.program.id", config.id.value()},
                                      telemetry::Field{"recode.analysis.analyzer_count",
                                                       static_cast<std::int64_t>(unique_legacy_analyzers.size())},
                                      telemetry::Field{"recode.analysis.expected_analyzer_count",
                                                       static_cast<std::int64_t>(expected_complete_profile_analyzers)}});
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Complete legacy analyzer profile executed " +
                                                         std::to_string(unique_legacy_analyzers.size()) +
                                                         " unique analyzers; expected " +
                                                         std::to_string(expected_complete_profile_analyzers)));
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
        std::vector<core::events::HypothesisEvent> hypothesis_events;
        if (config.promote_legacy_analysis) {
            // Preserve legacy Listing/Function semantics by translating them into the durable event model.
            promoted_mutations.reserve(legacy_context.functions().size() + legacy_context.instructions().size());
            std::map<std::string, core::DataTypeDescriptor> signature_types;
            if (snapshot.query)
                for (auto& type : snapshot.query->data_types())
                    signature_types.try_emplace(type.id, std::move(type));
            std::size_t imported_signature_count{};
            std::size_t unsupported_signature_count{};
            std::set<std::string> emitted_signature_type_ids;
            std::vector<std::uint32_t> pdb_signature_type_indices;
            std::size_t selected_profile_body_rows_preserved{};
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
            auto pdb_type_graph = import_pdb_type_graph(
                legacy_context.pdb_types(), signature_types,
                snapshot.architecture ? snapshot.architecture->pointer_size : 0U, pdb_signature_type_indices,
                pdb_data_symbol_type_indices);
            span.attribute("recode.analysis.pdb_type_graph_node_count",
                           static_cast<std::int64_t>(legacy_context.pdb_types().size()));
            span.attribute("recode.analysis.pdb_imported_type_count",
                           static_cast<std::int64_t>(pdb_type_graph.descriptors.size()));
            const auto emitted_pdb_type_count = std::accumulate(
                pdb_type_graph.file_bindings.begin(), pdb_type_graph.file_bindings.end(), std::size_t{},
                [](std::size_t count, const auto& binding) { return count + binding.type_ids.size(); });
            span.attribute("recode.analysis.pdb_emitted_type_count",
                           static_cast<std::int64_t>(emitted_pdb_type_count));
            span.attribute("recode.analysis.pdb_skipped_type_count",
                           static_cast<std::int64_t>(pdb_type_graph.skipped_type_count));
            for (auto& [type_id, type] : pdb_type_graph.descriptors) {
                const auto existing = signature_types.find(type_id);
                bool changed = existing == signature_types.end();
                if (existing != signature_types.end()) {
                    type.revision = existing->second.revision;
                    changed = core::events::encode_data_type(type) !=
                              core::events::encode_data_type(existing->second);
                }
                signature_types.insert_or_assign(type_id, type);
                if (changed)
                    promoted_mutations.push_back(core::events::type_state_changed(config.id, type, correlation));
            }
            std::map<std::string, core::DataTypeFileBinding> imported_type_files;
            for (auto& binding : pdb_type_graph.file_bindings)
                imported_type_files.emplace(binding.id, std::move(binding));
            if (snapshot.query)
                for (const auto& current : snapshot.query->data_type_files())
                    if (current.id == "type-file.pdb-universal" && !imported_type_files.contains(current.id)) {
                        // Replace the former all-types umbrella binding so functions stop including unrelated PDB
                        // declarations while individually bound headers become canonical.
                        auto retired = current;
                        retired.type_ids.clear();
                        imported_type_files.emplace(retired.id, std::move(retired));
                    }
            for (const auto& [file_id, binding] : imported_type_files) {
                bool binding_changed = true;
                if (snapshot.query)
                    for (const auto& current : snapshot.query->data_type_files())
                        if (current.id == file_id) {
                            binding_changed = current.relative_path != binding.relative_path ||
                                              current.type_ids != binding.type_ids ||
                                              current.readonly != binding.readonly;
                            break;
                        }
                if (binding_changed)
                    promoted_mutations.push_back(core::events::type_file_state_changed(config.id, binding, correlation));
            }
            for (const auto& [entry, legacy_function] : legacy_context.functions()) {
                core::FunctionSnapshot function;
                function.key = core::FunctionKey{core::EntityId{core::make_identifier("function", entry)},
                                                 core::Address{core::AddressSpaceId{"ram"}, entry}};
                function.name = legacy_function.name.empty() ? "FUN_" + std::to_string(entry) : legacy_function.name;
                // PDB namespace ownership survives legacy promotion so the project and decompiler can keep a method
                // basename distinct from its containing class or C++ namespace.
                function.namespace_name = legacy_function.namespace_name;
                function.analysis_status = "analyzed";
                function.no_return = legacy_function.no_return;
                const auto current_function = snapshot.query
                                                  ? snapshot.query->function_at(function.key.entry)
                                                  : std::nullopt;
                if (current_function && current_function->signature &&
                    current_function->signature->source == "user") {
                    // A trusted PDB may refine analyzer output, but it must not replace an explicit user prototype.
                    function.signature = current_function->signature;
                } else {
                    auto imported_signature = import_pdb_signature_by_type_index(
                        legacy_function, legacy_context.pdb_types(), pdb_type_graph.type_ids_by_index,
                        snapshot.architecture ? snapshot.architecture->compiler_spec_id : std::string{});
                    if (!imported_signature)
                        imported_signature = import_pdb_signature(
                            legacy_function, signature_types,
                            snapshot.architecture ? snapshot.architecture->pointer_size : 0U,
                            snapshot.architecture ? snapshot.architecture->compiler_spec_id : std::string{});
                    if (imported_signature) {
                        function.signature = imported_signature->signature;
                        for (auto& [type_id, type] : imported_signature->synthesized_types) {
                            const auto [known, inserted] = signature_types.try_emplace(type_id, std::move(type));
                            static_cast<void>(known);
                            if (inserted && emitted_signature_type_ids.insert(type_id).second)
                                promoted_mutations.push_back(core::events::type_state_changed(
                                    config.id, signature_types.at(type_id), correlation));
                        }
                        ++imported_signature_count;
                    } else if (legacy_function.signature_committed &&
                               legacy_function.signature_source == legacy::SymbolSource::imported) {
                        // Do not publish a partial prototype when either exact TPI references or safe text conversion
                        // cannot represent every part of the accepted PDB signature.
                        ++unsupported_signature_count;
                    }
                }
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
                bool complete_instruction_evidence = !legacy_function.instruction_starts.empty();
                if (!complete_profile && !hypothesis_body_authority && complete_instruction_evidence) {
                    for (const auto instruction_start : legacy_function.instruction_starts) {
                        const auto decoded = legacy_context.instructions().find(instruction_start);
                        if (decoded == legacy_context.instructions().end() || decoded->second.instruction.length == 0U ||
                            decoded->second.instruction.bytes.size() != decoded->second.instruction.length) {
                            complete_instruction_evidence = false;
                            break;
                        }
                    }
                }
                if (hypothesis_body_authority || (!complete_profile && !complete_instruction_evidence)) {
                    if (!hypothesis_body_authority && !complete_profile)
                        ++selected_profile_body_rows_preserved;
                    // A selected profile can carry fresh metadata while its rebuilt PE map still contains unrelated
                    // one-byte provider seeds. Preserve the existing body unless this run decoded the full row.
                    promoted_mutations.push_back(
                        core::events::function_metadata_changed(config.id, function, correlation, "legacy-analyzer"));
                } else if (!function.body.empty()) {
                    promoted_mutations.push_back(
                        core::events::function_state_changed(config.id, function, correlation, "legacy-analyzer"));
                }
            }
            span.attribute("recode.analysis.selected_profile_body_rows_preserved",
                           static_cast<std::int64_t>(selected_profile_body_rows_preserved));
            span.attribute("recode.analysis.pdb_function_signature_count",
                           static_cast<std::int64_t>(imported_signature_count));
            span.attribute("recode.analysis.pdb_function_signature_unsupported_count",
                           static_cast<std::int64_t>(unsupported_signature_count));
            span.attribute("recode.analysis.pdb_signature_type_count",
                           static_cast<std::int64_t>(emitted_signature_type_ids.size()));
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
            // Function state is promoted above, while global PDB names require independent symbol events to survive
            // the temporary legacy analysis context and remain address-searchable after the project commit.
            for (const auto& pdb_symbol : legacy_context.pdb_symbols()) {
                if (pdb_symbol.function)
                    continue;
                core::Symbol symbol;
                symbol.id = core::EntityId{core::make_identifier("pdb", pdb_symbol.address)};
                symbol.address = core::Address{core::AddressSpaceId{"ram"}, pdb_symbol.address};
                symbol.name = pdb_symbol.name;
                symbol.namespace_name = pdb_symbol.namespace_name;
                symbol.kind = core::SymbolKind::data;
                symbol.primary = true;
                symbol.source = core::SymbolSource::pdb;
                symbol.source_priority = 3;
                if (const auto type = pdb_type_graph.type_ids_by_index.find(pdb_symbol.type_index);
                    type != pdb_type_graph.type_ids_by_index.end())
                    symbol.data_type = core::DataTypeId{type->second};
                promoted_mutations.push_back(core::events::symbol_state_changed(config.id, symbol, correlation));
            }
            for (const auto& [address, record] : legacy_context.instructions()) {
                const auto native_address = core::Address{core::AddressSpaceId{"ram"}, address};
                auto instruction = core::materialize_decoded_instruction(record.instruction, native_address);
                instruction.provenance = "legacy-analyzer";
                promoted_mutations.push_back(core::events::listing_state_changed(config.id, instruction, correlation));
            }
            const bool function_body_analysis_selected =
                complete_profile || has_function_body_analyzer(legacy_context.options());
            const auto proposals = candidate_proposals(legacy_context, function_body_analysis_selected);
            span.attribute("recode.analysis.final_map_candidate_projection_enabled", function_body_analysis_selected);
            if (complete_profile) {
                // A complete profile can retire omitted prior candidates; selected profiles cannot make that claim.
                const auto read_set_fingerprint = core::contracts::analyzer_read_set_fingerprint(input_read_set);
                if (!read_set_fingerprint) {
                    span.fail(read_set_fingerprint.error(), "legacy_read_set_encoding");
                    return std::unexpected(read_set_fingerprint.error());
                }
                // Producer semantics include the effective profile, completed analyzer registry, and the exact
                // loaded decoder. The durable read-set separately binds project artifact and decoder partitions.
                std::string producer_material{"legacy-candidate-profile-semantics.v2"};
                for (const auto component : {std::string_view{option_identity.digest},
                                             std::string_view{analyzer_set_fingerprint},
                                             std::string_view{legacy_context.decoder_identity()}}) {
                    producer_material += std::to_string(component.size());
                    producer_material.push_back(':');
                    producer_material.append(component);
                }
                const auto producer_version =
                    "legacy-candidate-profile.v2:" + core::hypothesis_digest_hex(producer_material);
                auto candidate_publication = make_complete_candidate_publication(
                    config, proposals, hypothesis_view, correlation, producer_version, *read_set_fingerprint);
                if (!candidate_publication) {
                    span.fail("Completed legacy candidate publication could not be encoded");
                    return std::unexpected(candidate_publication.error());
                }
                hypothesis_events = std::move(*candidate_publication);
                auto reference_publication = make_complete_reference_publication(
                    config, legacy_context.references(), option_identity.digest, analyzer_set_fingerprint,
                    legacy_context.decoder_identity(), *read_set_fingerprint, correlation);
                if (!reference_publication) {
                    span.fail("Completed legacy reference output could not be encoded");
                    return std::unexpected(reference_publication.error());
                }
                promoted_mutations.push_back(std::move(*reference_publication));
                const auto analyzer_reference_count = static_cast<std::size_t>(std::ranges::count_if(
                    legacy_context.references(), [](const auto& reference) { return reference.analysis_source; }));
                span.attribute("recode.analysis.analyzer_reference_count",
                               static_cast<std::int64_t>(analyzer_reference_count));
                span.attribute("recode.analysis.reference_set_event_count", static_cast<std::int64_t>(1));
                const auto publication = std::ranges::find_if(hypothesis_events, [](const auto& event) {
                    return std::holds_alternative<core::events::HypothesisProducerPublicationSet>(event);
                });
                span.attribute("recode.analysis.producer_publication_set_count",
                               static_cast<std::int64_t>(publication == hypothesis_events.end() ? 0U : 1U));
                if (publication != hypothesis_events.end())
                    span.attribute(
                        "recode.analysis.producer_output_activation_count",
                        static_cast<std::int64_t>(
                            std::get<core::events::HypothesisProducerPublicationSet>(*publication).activations.size()));
            } else {
                auto candidate_mutations = candidate_hypothesis_mutations(config, proposals, correlation);
                if (!candidate_mutations) {
                    span.fail("Legacy function candidates could not be encoded for shadow publication");
                    return std::unexpected(candidate_mutations.error());
                }
                promoted_mutations.insert(promoted_mutations.end(),
                                          std::make_move_iterator(candidate_mutations->begin()),
                                          std::make_move_iterator(candidate_mutations->end()));
            }
            span.attribute("recode.analysis.function_candidate_count", static_cast<std::int64_t>(proposals.size()));
        }
        return LegacyAnalysisOutput{legacy_result.executed_analyzers, std::move(input_read_set),
                                    std::move(promoted_mutations), std::move(hypothesis_events),
                                    unique_legacy_analyzers.size()};
    }

    /// Converts a committed imported prototype using its exact CodeView child type indexes.
    /// @param function Legacy function snapshot with the procedure type index attached by the PDB analyzer.
    /// @param records Indexed PDB nodes that define the procedure return and ordered argument types.
    /// @param type_ids_by_index Canonical type IDs materialized for this procedure's referenced type indexes.
    /// @param compiler_spec_id Target compiler-spec identity retained with the calling convention.
    /// @return Canonical function signature, or no value when the PDB graph is incomplete or not an ordinary
    /// procedure; member functions fall through to the spelling-based path to preserve constructor return handling.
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
        if (procedure == records.end() || procedure->kind != "procedure" || procedure->member_function ||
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

    /// Converts one committed imported legacy prototype into the canonical project signature model.
    /// @param function Legacy function snapshot whose signature source and ABI spellings were accepted by an importer.
    /// @param known_types Current canonical descriptors indexed by stable type ID and used without replacement.
    /// @param pointer_size Target architecture pointer width in bytes; zero disables pointer-type conversion.
    /// @param compiler_spec_id Target compiler-spec identity retained with the calling convention.
    /// @return Complete canonical signature and any opaque/pointer descriptors it needs, or no value when the
    /// signature is absent, not imported, or contains a type spelling that cannot be mapped safely.
    [[nodiscard]] static std::optional<LegacyImportedSignature>
    import_pdb_signature(const legacy::Function& function,
                         const std::map<std::string, core::DataTypeDescriptor>& known_types,
                         std::uint32_t pointer_size, const std::string& compiler_spec_id) {
        if (!function.signature_committed || function.signature_source != legacy::SymbolSource::imported ||
            function.return_type.empty() || function.calling_convention.empty())
            return std::nullopt;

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
            descriptor.source_priority = 3;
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
                        return qualified == base_spelling &&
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
                if (!type_id && pointer_depth != 0U &&
                    std::ranges::all_of(base_spelling, [](unsigned char character) {
                        return std::isalnum(character) || character == '_' || character == ':';
                    })) {
                    // Preserve named pointer ABI classes when PDB exposes no layout; no object size is invented.
                    const auto opaque_id = "type.pdb.signature.opaque." + core::hypothesis_digest_hex(base_spelling);
                    if (!find_type(opaque_id)) {
                        core::DataTypeDescriptor opaque;
                        opaque.id = opaque_id;
                        opaque.name = base_spelling;
                        opaque.kind = core::DataTypeKind::structure;
                        opaque.alignment = 1U;
                        opaque.source_priority = 3;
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
                const auto pointer_id = "type.pdb.signature.pointer." +
                                        core::hypothesis_digest_hex(type_id->value());
                if (!find_type(pointer_id)) {
                    core::DataTypeDescriptor pointer;
                    pointer.id = pointer_id;
                    pointer.name = "PdbSignaturePointer";
                    pointer.kind = core::DataTypeKind::pointer;
                    pointer.size = pointer_size;
                    pointer.alignment = pointer_size;
                    pointer.element_type = type_id->value();
                    pointer.source_priority = 3;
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
        result.signature.source = "pdb";
        result.signature.parameters.reserve(function.parameters.size());
        for (std::size_t index = 0; index < function.parameters.size(); ++index) {
            const auto& legacy_parameter = function.parameters[index];
            const auto type = resolve_type(legacy_parameter.type);
            if (!type)
                return std::nullopt;
            const auto ordinal = static_cast<std::uint32_t>(index);
            result.signature.parameters.push_back(core::FunctionParameter{
                .name = legacy_parameter.name.empty() ? "param_" + std::to_string(index + 1U) : legacy_parameter.name,
                .type = *type,
                .ordinal = ordinal,
                .indirect = legacy_parameter.indirect,
                .id = "pdb.parameter." + std::to_string(index),
            });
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
    /// @return Imported descriptors and a generated header binding for source-compatible declarations.
    [[nodiscard]] static LegacyImportedPdbTypes
    import_pdb_type_graph(std::span<const legacy::PdbTypeRecord> records,
                          const std::map<std::string, core::DataTypeDescriptor>& known_types,
                          std::uint32_t pointer_size,
                          std::span<const std::uint32_t> signature_type_indices = {},
                          std::span<const std::uint32_t> data_symbol_type_indices = {}) {
        constexpr std::string_view pdb_header_id{"type-file.pdb-universal"};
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
        /// Assigns one deterministic source file per emitted PDB type so unrelated declarations cannot break a user
        /// function's include graph; namespace directories keep generated files browsable in the project tree.
        const auto file_binding_for = [](const core::DataTypeDescriptor& type) {
            const auto digest = core::hypothesis_digest_hex(type.id);
            std::string relative_path{"types/pdb/"};
            std::size_t namespace_begin = 0U;
            while (namespace_begin < type.namespace_name.size()) {
                const auto separator = type.namespace_name.find("::", namespace_begin);
                const auto namespace_end = separator == std::string::npos ? type.namespace_name.size() : separator;
                relative_path.append(type.namespace_name, namespace_begin, namespace_end - namespace_begin);
                relative_path.push_back('/');
                if (separator == std::string::npos)
                    break;
                namespace_begin = separator + 2U;
            }
            relative_path += type.name + "_" + digest.substr(0U, 12U) + ".h";
            return core::DataTypeFileBinding{"type-file.pdb." + digest, std::move(relative_path), {type.id}, true,
                                             0U};
        };
        std::set<std::string> composite_scope_names;
        for (const auto& type : records)
            if ((type.kind == "struct" || type.kind == "union") && valid_identifier(type.name) &&
                valid_namespace(type.namespace_name))
                composite_scope_names.insert(qualified_name(type));
        const auto source_declarable = [&](const legacy::PdbTypeRecord& type) {
            if (!valid_identifier(type.name) || !valid_namespace(type.namespace_name) || type.nested)
                return false;
            // System-library records often describe types already owned by standard headers; redefining those names
            // in a generated project header would make otherwise unrelated function patches fail to compile.
            if (type.namespace_name == "std" || type.namespace_name.starts_with("std::") ||
                type.namespace_name == "stdext" || type.namespace_name.starts_with("__crt"))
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
        for (const auto& type : records) {
            by_index.emplace(type.type_index, &type);
            const bool nested_aggregate = type.nested && (type.kind == "struct" || type.kind == "union");
            // Nested CodeView template aggregates such as `cached<int>` are valid layout nodes even though their
            // source spelling cannot be used as a C++ identifier; retain an identity so containing fields resolve.
            if (type.name.empty() || (!valid_identifier(type.name) && !nested_aggregate) ||
                !valid_namespace(type.namespace_name))
                continue;
            const auto full_name = qualified_name(type);
            const auto id = "type.pdb.named." + core::hypothesis_digest_hex(full_name);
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
            type.namespace_name = record.name.empty() || synthetic_nested_name ? std::string{} : record.namespace_name;
            type.kind = kind;
            type.size = kind == core::DataTypeKind::pointer ? pointer_size : record.size;
            type.alignment = 1U;
            type.source_priority = 3;
            type.source_archive = "PDB Universal";
            type.path = "PDB";
            if (synthetic_nested_name)
                type.comment = "PDB nested declaration: " + qualified_name(record);
            if ((kind == core::DataTypeKind::structure || kind == core::DataTypeKind::union_type ||
                 kind == core::DataTypeKind::enumeration || kind == core::DataTypeKind::typedef_type) &&
                (source_declarable(record) || synthetic_nested_name))
                type.file_id = file_binding_for(type).id;
            if (kind == core::DataTypeKind::function_definition)
                type.file_id = file_binding_for(type).id;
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
                        if (field_size == 0U ||
                            (kind == core::DataTypeKind::union_type && field.bit_size != 0U))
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
        std::map<std::string, core::DataTypeFileBinding> file_bindings;
        for (const auto& [type_id, type] : result.descriptors) {
            static_cast<void>(type_id);
            if (type.file_id.empty() || !type.file_id.starts_with("type-file.pdb."))
                continue;
            file_bindings.emplace(type.file_id, file_binding_for(type));
        }
        result.file_bindings.reserve(file_bindings.size());
        for (auto& [unused, binding] : file_bindings) {
            static_cast<void>(unused);
            result.file_bindings.push_back(std::move(binding));
        }
        return result;
    }

    /// Converts a complete successful legacy profile's analyzer-owned references into one durable replacement set.
    /// @param config Project and stable primary-artifact identity captured before compatibility analysis.
    /// @param legacy_references Full temporary context rows; only rows explicitly marked analyzer-owned are published.
    /// @param option_digest Canonical identity of the effective complete analyzer profile.
    /// @param analyzer_set_fingerprint Stable identity of the exact successfully completed analyzer registry.
    /// @param decoder_identity Identity of the compiled Sleigh bytes used to produce the references.
    /// @param read_set_fingerprint Fingerprint of the immutable primary artifact and decoder input partitions.
    /// @param correlation Operation identity shared with the containing analysis event batch.
    /// @return One bounded complete-set event, including an empty set when the successful profile found no rows.
    [[nodiscard]] static core::Result<core::events::EventDraft> make_complete_reference_publication(
        const ProjectConfig& config, std::span<const legacy::Reference> legacy_references,
        std::string_view option_digest, std::string_view analyzer_set_fingerprint,
        std::string_view decoder_identity, std::string_view read_set_fingerprint,
        const core::CorrelationId& correlation) {
        constexpr std::string_view producer_id{"legacy.data-scalar-reference-profile"};
        const auto scope = artifact_key_for(config);
        const auto provenance = core::events::analyzer_reference_provenance(scope, producer_id);
        std::vector<core::Reference> references;
        references.reserve(legacy_references.size());
        for (const auto& legacy_reference : legacy_references) {
            if (!legacy_reference.analysis_source)
                continue;

            core::Reference reference;
            reference.source = core::Address{core::AddressSpaceId{"ram"}, legacy_reference.source};
            reference.target = core::Address{core::AddressSpaceId{"ram"}, legacy_reference.target};
            reference.kind = convert_reference_kind(legacy_reference.kind);
            if (legacy_reference.operand_index) {
                if (*legacy_reference.operand_index > std::numeric_limits<std::uint32_t>::max())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "Legacy analyzer reference operand index exceeds the project reference schema"));
                reference.operand_index = static_cast<std::uint32_t>(*legacy_reference.operand_index);
            }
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
            reference.id = core::events::analyzer_reference_row_id(scope, producer_id, reference);
            references.push_back(std::move(reference));
        }
        std::ranges::sort(references, {}, [](const auto& reference) { return reference.id.value(); });

        std::string producer_material{"legacy-reference-profile-semantics.v1"};
        for (const auto component : {option_digest, analyzer_set_fingerprint, decoder_identity}) {
            producer_material += std::to_string(component.size());
            producer_material.push_back(':');
            producer_material.append(component);
        }
        const auto producer_version =
            "legacy-reference-profile.v1:" + core::hypothesis_digest_hex(producer_material);
        return core::events::analyzer_reference_set_state_changed(
            config.id, scope, std::string{producer_id}, producer_version, std::string{read_set_fingerprint},
            references, correlation);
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

    /// Builds a typed completed candidate set while retaining activation IDs for outputs still owned by its producer.
    /// @param config Project and artifact identity that scopes every candidate proposition.
    /// @param proposals Complete candidate observations from the successful legacy profile.
    /// @param hypothesis_view Pinned registry view containing the prior complete output set, if any.
    /// @param correlation Operation identity used to mint fresh tags for newly observed output.
    /// @param producer_version Semantic version of candidate construction and decoder behavior.
    /// @param read_set_fingerprint Stable fingerprint of the binary, decoder, and completed profile input set.
    /// @return Ordered records, recipes, and exactly one producer/scope replacement set.
    [[nodiscard]] static core::Result<std::vector<core::events::HypothesisEvent>> make_complete_candidate_publication(
        const ProjectConfig& config, std::span<const legacy::FunctionCandidateProposal> proposals,
        const core::contracts::IHypothesisQuery& hypothesis_view, const core::CorrelationId& correlation,
        std::string producer_version, std::string read_set_fingerprint) {
        if (producer_version.empty() || read_set_fingerprint.empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "A completed candidate publication requires a version and a pinned input fingerprint"));

        const auto candidate_drafts = candidate_hypothesis_mutations(config, proposals, correlation);
        if (!candidate_drafts)
            return std::unexpected(candidate_drafts.error());

        constexpr std::string_view producer_id{"legacy.function-candidate-profile"};
        const core::ScopeRef scope{"resource:" + artifact_key_for(config)};
        const auto prior_outputs = hypothesis_view.producer_publication_activations(producer_id, scope);
        std::map<core::DerivationId, core::SupportActivationId> prior_tags;
        for (const auto& [derivation, activation] : prior_outputs)
            prior_tags.emplace(derivation, activation);

        std::vector<core::events::HypothesisEvent> result;
        result.reserve(candidate_drafts->size());
        std::vector<core::events::HypothesisSupportActivation> output_activations;
        for (const auto& draft : *candidate_drafts) {
            auto event =
                core::events::decode_hypothesis_event_payload(draft.event_type, draft.schema_version, draft.payload);
            if (!event)
                return std::unexpected(event.error());
            const auto* activation = std::get_if<core::events::HypothesisSupportActivation>(&*event);
            if (activation == nullptr) {
                result.push_back(std::move(*event));
                continue;
            }

            // The publication-set reducer itself installs fresh tags, so individual activation events are omitted.
            const auto prior = prior_tags.find(activation->derivation_id);
            if (prior != prior_tags.end()) {
                output_activations.push_back({activation->derivation_id, prior->second});
            } else {
                const auto tag_material = correlation.value() + ":" + std::to_string(hypothesis_view.revision().value) +
                                          ":" + activation->derivation_id.value();
                const core::SupportActivationId fresh_tag{
                    std::string{producer_id} + ":activation:v1:" + core::hypothesis_digest_hex(tag_material)};
                output_activations.push_back({activation->derivation_id, fresh_tag});
            }
        }

        result.emplace_back(core::events::HypothesisProducerPublicationSet{
            std::string{producer_id}, std::move(producer_version), scope, std::move(read_set_fingerprint),
            std::move(output_activations)});
        return result;
    }

    /// Converts already captured analyzer proposals without loading a binary or running the lossy selected map.
    /// @param config Project and artifact identity used to scope candidate subjects.
    /// @param proposals Immutable pre-carving discoveries supplied by deterministic callers or the legacy context.
    /// @param correlation Operation identity shared with the enclosing event batch.
    /// @return Ordered record/recipe/activation drafts, or a diagnostic for invalid or oversized candidate evidence.
    [[nodiscard]] static core::Result<std::vector<core::events::EventDraft>>
    candidate_events(const ProjectConfig& config, std::span<const legacy::FunctionCandidateProposal> proposals,
                     const core::CorrelationId& correlation) {
        return candidate_hypothesis_mutations(config, proposals, correlation);
    }

    /// Returns the stable resource key shared by candidate subjects, scopes, and analysis read fingerprints.
    /// @param config Project identity and primary artifact metadata captured at open time.
    /// @return Artifact content digest when available, otherwise the stable project/artifact identity pair.
    [[nodiscard]] static std::string artifact_key_for(const ProjectConfig& config) {
        return config.primary_artifact.sha256.empty() ? config.id.value() + ":" + config.primary_artifact.id.value()
                                                      : config.primary_artifact.sha256;
    }

    /// Imports only the latest current legacy function snapshots, preserving exact decoded-byte evidence.
    /// @param config Project/artifact identity that scopes every imported body and name subject.
    /// @param functions Current materialized legacy functions after event replay, never historical revisions.
    /// @param instructions Current decoded instructions used to verify each claimed instruction start.
    /// @param data_types Current type descriptors reachable from live return and parameter signatures.
    /// @param current_hypotheses Pinned hypothesis view used to avoid re-importing an already-supported exact snapshot.
    /// @param previously_imported_type_ids Type IDs recorded by the preceding manifest, including IDs no longer
    /// reachable from current signatures.
    /// @param correlation Correlation identity shared by the enclosing migration commit.
    /// @return Candidate events, source mappings, and explicit skips for facts that cannot be imported safely.
    [[nodiscard]] static core::Result<LegacyFunctionImport> import_current_function_state(
        const ProjectConfig& config, std::span<const core::FunctionSnapshot> functions,
        std::span<const core::Instruction> instructions, std::span<const core::DataTypeDescriptor> data_types,
        const core::contracts::IHypothesisQuery& current_hypotheses,
        std::span<const std::string> previously_imported_type_ids, const core::CorrelationId& correlation) {
        LegacyFunctionImport result;
        std::vector<const core::FunctionSnapshot*> ordered_functions;
        ordered_functions.reserve(functions.size());
        for (const auto& function : functions)
            ordered_functions.push_back(&function);
        std::ranges::sort(ordered_functions, [](const auto* left, const auto* right) {
            return std::tie(left->key.entry, left->key.entity) < std::tie(right->key.entry, right->key.entity);
        });

        std::map<core::Address, const core::Instruction*> instructions_by_address;
        for (const auto& instruction : instructions)
            instructions_by_address.try_emplace(instruction.key.address, &instruction);

        const auto artifact_key = config.primary_artifact.sha256.empty()
                                      ? config.id.value() + ":" + config.primary_artifact.id.value()
                                      : config.primary_artifact.sha256;
        const core::ScopeRef scope{"resource:" + artifact_key};
        const auto eligible_values = current_hypotheses.eligible_hypotheses();
        const std::set<core::HypothesisId> eligible{eligible_values.begin(), eligible_values.end()};
        std::set<std::string> referenced_type_ids;
        for (const auto* function : ordered_functions)
            if (function->signature) {
                referenced_type_ids.insert(function->signature->return_type.value());
                for (const auto& parameter : function->signature->parameters)
                    referenced_type_ids.insert(parameter.type.value());
            }
        std::map<std::string, const core::DataTypeDescriptor*> descriptors_by_id;
        for (const auto& type : data_types)
            descriptors_by_id.try_emplace(type.id, &type);
        std::set<std::string> pending_type_ids = referenced_type_ids;
        std::set<std::string> reachable_type_ids;
        std::set<std::string> unresolved_type_ids;
        std::vector<const core::DataTypeDescriptor*> ordered_types;
        ordered_types.reserve(referenced_type_ids.size());
        while (!pending_type_ids.empty()) {
            // Ordered work-set processing makes descriptor discovery stable even when source rows arrive unordered.
            const auto type_id = *pending_type_ids.begin();
            pending_type_ids.erase(pending_type_ids.begin());
            if (!reachable_type_ids.insert(type_id).second)
                continue;
            const auto descriptor = descriptors_by_id.find(type_id);
            if (descriptor == descriptors_by_id.end()) {
                // Preserve dangling descriptor identities for the manifest instead of fabricating a type candidate.
                unresolved_type_ids.insert(type_id);
                continue;
            }
            ordered_types.push_back(descriptor->second);
            append_referenced_data_type_ids(*descriptor->second, pending_type_ids);
        }
        std::ranges::sort(ordered_types, {}, [](const auto* type) { return type->id; });
        result.unresolved_type_ids.assign(unresolved_type_ids.begin(), unresolved_type_ids.end());
        result.unresolved_type_reference_count = result.unresolved_type_ids.size();
        std::map<std::string, core::HypothesisRecord> type_records;
        std::vector<core::events::EventDraft> type_events;
        std::vector<core::events::EventDraft> stale_support_events;
        std::set<core::SupportActivationId> withdrawn_supports;
        std::set<core::HypothesisId> recorded_types;
        std::set<core::DerivationId> recorded_type_derivations;
        std::set<core::SupportActivationId> activated_type_supports;
        for (const auto* type : ordered_types) {
            auto record =
                core::HypothesisRecord::create(core::HypothesisIdentity{"DataTypeHypothesis.v1",
                                                                        data_type_subject(artifact_key, type->id),
                                                                        core::events::encode_data_type(*type),
                                                                        scope,
                                                                        {}});
            type_records.try_emplace(type->id, record);
            result.data_type_mappings.push_back(LegacyDataTypeImportMapping{type->id, record.id});
            const auto existing = current_hypotheses.hypothesis(record.id);
            const bool is_current =
                existing && existing->canonical_key == record.canonical_key && eligible.contains(record.id);
            if (const auto withdrawn = append_stale_migration_support_withdrawals(
                    current_hypotheses, data_type_subject(artifact_key, type->id), "DataTypeHypothesis.v1", scope,
                    record.id, "legacy-current-data-type-import.v1", "legacy-current-type:v1:", config.id, correlation,
                    stale_support_events, withdrawn_supports);
                !withdrawn)
                return std::unexpected(withdrawn.error());
            if (is_current)
                continue;

            if (!existing && recorded_types.insert(record.id).second) {
                auto draft = core::events::hypothesis_recorded(config.id, record, correlation, "legacy-migration");
                if (!draft)
                    return std::unexpected(draft.error());
                type_events.push_back(std::move(*draft));
            }
            const auto derivation =
                core::DerivationRecord::create(record.id, "legacy-current-data-type-import.v1", {}, scope);
            if (!current_hypotheses.derivation(derivation.id) &&
                recorded_type_derivations.insert(derivation.id).second) {
                auto draft = core::events::derivation_recorded(config.id, derivation, correlation, "legacy-migration");
                if (!draft)
                    return std::unexpected(draft.error());
                type_events.push_back(std::move(*draft));
            }
            const auto activation = core::SupportActivationId{"legacy-current-type:v1:" + derivation.id.value()};
            const auto active = current_hypotheses.active_activations_of(derivation.id);
            if (std::ranges::find(active, activation) == active.end() &&
                activated_type_supports.insert(activation).second) {
                auto draft = core::events::support_activated(config.id, derivation.id, activation, correlation,
                                                             "legacy-migration");
                if (!draft)
                    return std::unexpected(draft.error());
                type_events.push_back(std::move(*draft));
            }
        }
        std::set<std::string> types_to_reconcile = reachable_type_ids;
        types_to_reconcile.insert(previously_imported_type_ids.begin(), previously_imported_type_ids.end());
        for (const auto& type_id : types_to_reconcile) {
            if (type_records.contains(type_id))
                continue;
            // Removed or newly unreachable descriptors cannot keep their prior migration-owned support alive.
            if (const auto withdrawn = append_stale_migration_support_withdrawals(
                    current_hypotheses, data_type_subject(artifact_key, type_id), "DataTypeHypothesis.v1", scope,
                    std::nullopt, "legacy-current-data-type-import.v1", "legacy-current-type:v1:", config.id,
                    correlation, stale_support_events, withdrawn_supports);
                !withdrawn)
                return std::unexpected(withdrawn.error());
        }
        std::vector<legacy::FunctionCandidateProposal> proposals;
        proposals.reserve(ordered_functions.size());
        std::vector<core::events::EventDraft> prototype_events;
        std::set<core::HypothesisId> recorded_prototypes;
        std::set<core::DerivationId> recorded_prototype_derivations;
        std::set<core::SupportActivationId> activated_prototype_supports;
        for (const auto* function : ordered_functions) {
            const auto skip = [&](std::string reason) {
                result.skipped.push_back(LegacyFunctionImportSkip{function->key.entity, std::move(reason)});
            };
            if (function->external || function->body.empty() || function->instruction_starts.empty()) {
                skip("legacy function has no bounded decoded body and instruction starts");
                continue;
            }
            if (function->key.entry.space.name() != "ram") {
                skip("legacy function address space is not representable by the current import adapter");
                continue;
            }

            std::vector<legacy::AddressRange> body_ranges;
            body_ranges.reserve(function->body.ranges().size());
            bool ranges_representable = true;
            for (const auto& range : function->body.ranges()) {
                if (range.start.space != function->key.entry.space || range.end.space != function->key.entry.space ||
                    range.start.offset > range.end.offset ||
                    range.end.offset == std::numeric_limits<std::uint64_t>::max()) {
                    ranges_representable = false;
                    break;
                }
                body_ranges.push_back(legacy::AddressRange{range.start.offset, range.end.offset});
            }
            if (!ranges_representable || body_ranges.empty()) {
                skip("legacy body ranges cannot be represented as ordered same-space intervals");
                continue;
            }

            // The compatibility snapshot treats instruction starts as a set; sort/deduplicate only that set while
            // requiring each referenced instruction to retain exact bytes and remain inside an asserted body range.
            auto starts = function->instruction_starts;
            std::ranges::sort(starts);
            starts.erase(std::unique(starts.begin(), starts.end()), starts.end());
            std::vector<core::FunctionInstructionEvidence> evidence;
            evidence.reserve(starts.size());
            bool complete_evidence = true;
            for (const auto start : starts) {
                const auto decoded = instructions_by_address.find(core::Address{function->key.entry.space, start});
                if (decoded == instructions_by_address.end() || decoded->second->length == 0U ||
                    decoded->second->bytes.size() != decoded->second->length) {
                    complete_evidence = false;
                    break;
                }
                evidence.push_back(core::FunctionInstructionEvidence{start, decoded->second->bytes.values()});
            }
            if (!complete_evidence) {
                skip("one or more legacy instruction starts have no exact decoded-byte evidence");
                continue;
            }

            legacy::FunctionCandidateProposal proposal{function->key.entry.offset,
                                                       function->name,
                                                       std::move(body_ranges),
                                                       std::move(starts),
                                                       "legacy-current-function-import.v1",
                                                       "legacy-current-projection.v1",
                                                       std::move(evidence)};
            const auto payload = encode_function_body(proposal);
            if (!payload)
                return std::unexpected(payload.error());
            const core::Address candidate_entry{function->key.entry.space, proposal.entry};
            const auto body = core::HypothesisRecord::create(
                core::HypothesisIdentity{"FunctionBodyHypothesis.v1",
                                         core::function_body_subject(artifact_key, candidate_entry),
                                         *payload,
                                         scope,
                                         {}});
            const auto producer_digest = core::hypothesis_digest_hex("legacy-current-function-import.v1");
            const auto decoder_digest = core::hypothesis_digest_hex("legacy-current-projection.v1");
            if (const auto withdrawn = append_stale_migration_support_withdrawals(
                    current_hypotheses, core::function_body_subject(artifact_key, candidate_entry),
                    "FunctionBodyHypothesis.v1", scope, body.id,
                    "legacy-function-body.v1:producer:" + producer_digest + ":decoder:" + decoder_digest,
                    "legacy-analysis:v1:", config.id, correlation, stale_support_events, withdrawn_supports);
                !withdrawn)
                return std::unexpected(withdrawn.error());
            std::optional<core::HypothesisRecord> name_record;
            const auto name_subject = core::function_name_subject(artifact_key, candidate_entry);
            if (!proposal.name.empty())
                name_record = core::HypothesisRecord::create(core::HypothesisIdentity{
                    "FunctionNameHypothesis.v1", name_subject, proposal.name, scope, {body.id}});
            if (const auto withdrawn = append_stale_migration_support_withdrawals(
                    current_hypotheses, name_subject, "FunctionNameHypothesis.v1", scope,
                    name_record ? std::optional{name_record->id} : std::nullopt,
                    "legacy-function-name.v1:producer:" + producer_digest + ":decoder:" + decoder_digest,
                    "legacy-analysis:v1:", config.id, correlation, stale_support_events, withdrawn_supports);
                !withdrawn)
                return std::unexpected(withdrawn.error());
            std::optional<core::HypothesisRecord> prototype_record;
            if (function->signature) {
                const auto prototype_subject = core::SubjectRef{
                    "function-prototype.v1:" + core::function_body_subject(artifact_key, candidate_entry).value()};
                auto [prototype_payload, type_references] =
                    encode_function_prototype(*function->signature, type_records);
                type_references.push_back(body.id);
                std::set<std::string> function_type_ids{function->signature->return_type.value()};
                for (const auto& parameter : function->signature->parameters)
                    function_type_ids.insert(parameter.type.value());
                prototype_record = core::HypothesisRecord::create(
                    core::HypothesisIdentity{"FunctionPrototypeHypothesis.v1", prototype_subject,
                                             std::move(prototype_payload), scope, std::move(type_references)});
            }
            if (const auto withdrawn = append_stale_migration_support_withdrawals(
                    current_hypotheses,
                    core::SubjectRef{"function-prototype.v1:" +
                                     core::function_body_subject(artifact_key, candidate_entry).value()},
                    "FunctionPrototypeHypothesis.v1", scope,
                    prototype_record ? std::optional{prototype_record->id} : std::nullopt,
                    "legacy-current-function-prototype-import.v1:", "legacy-current-prototype:v1:", config.id,
                    correlation, stale_support_events, withdrawn_supports);
                !withdrawn)
                return std::unexpected(withdrawn.error());
            const auto name_id = name_record ? std::optional{name_record->id} : std::nullopt;
            const auto prototype_id = prototype_record ? std::optional{prototype_record->id} : std::nullopt;
            const auto existing_body = current_hypotheses.hypothesis(body.id);
            const auto existing_name = name_id ? current_hypotheses.hypothesis(*name_id) : std::nullopt;
            const auto existing_prototype = prototype_id ? current_hypotheses.hypothesis(*prototype_id) : std::nullopt;
            const bool body_is_current =
                existing_body && existing_body->canonical_key == body.canonical_key && eligible.contains(body.id);
            const bool name_is_current =
                !name_record || (existing_name && existing_name->canonical_key == name_record->canonical_key &&
                                 eligible.contains(*name_id));
            const bool prototype_is_current =
                !prototype_record ||
                (existing_prototype && existing_prototype->canonical_key == prototype_record->canonical_key &&
                 eligible.contains(*prototype_id));
            result.mappings.push_back(
                LegacyFunctionImportMapping{function->key.entity, candidate_entry, body.id, name_id, prototype_id});
            if (prototype_record && !prototype_is_current) {
                // Prototype applicability requires the exact current body; a separate recipe records that ownership.
                if (!existing_prototype && recorded_prototypes.insert(prototype_record->id).second) {
                    auto draft = core::events::hypothesis_recorded(config.id, *prototype_record, correlation,
                                                                   "legacy-migration");
                    if (!draft)
                        return std::unexpected(draft.error());
                    prototype_events.push_back(std::move(*draft));
                }
                const auto prototype_derivation = core::DerivationRecord::create(
                    prototype_record->id, "legacy-current-function-prototype-import.v1:" + body.id.value(), {body.id},
                    scope);
                if (!current_hypotheses.derivation(prototype_derivation.id) &&
                    recorded_prototype_derivations.insert(prototype_derivation.id).second) {
                    auto draft = core::events::derivation_recorded(config.id, prototype_derivation, correlation,
                                                                   "legacy-migration");
                    if (!draft)
                        return std::unexpected(draft.error());
                    prototype_events.push_back(std::move(*draft));
                }
                const auto activation =
                    core::SupportActivationId{"legacy-current-prototype:v1:" + prototype_derivation.id.value()};
                const auto active = current_hypotheses.active_activations_of(prototype_derivation.id);
                if (std::ranges::find(active, activation) == active.end() &&
                    activated_prototype_supports.insert(activation).second) {
                    auto draft = core::events::support_activated(config.id, prototype_derivation.id, activation,
                                                                 correlation, "legacy-migration");
                    if (!draft)
                        return std::unexpected(draft.error());
                    prototype_events.push_back(std::move(*draft));
                }
            }
            if (body_is_current && name_is_current)
                continue;

            proposals.push_back(std::move(proposal));
        }

        const auto events = candidate_hypothesis_mutations(config, proposals, correlation);
        if (!events)
            return std::unexpected(events.error());
        result.candidate_events = std::move(type_events);
        result.candidate_events.insert(result.candidate_events.end(),
                                       std::make_move_iterator(stale_support_events.begin()),
                                       std::make_move_iterator(stale_support_events.end()));
        result.candidate_events.insert(result.candidate_events.end(), std::make_move_iterator(events->begin()),
                                       std::make_move_iterator(events->end()));
        result.candidate_events.insert(result.candidate_events.end(), std::make_move_iterator(prototype_events.begin()),
                                       std::make_move_iterator(prototype_events.end()));
        result.withdrawn_support_count = withdrawn_supports.size();
        return result;
    }

private:
    /// Adds every descriptor edge that makes another type interpretation reachable from this node.
    /// @param type Current descriptor whose nested references are being enumerated.
    /// @param referenced_type_ids Ordered work-set destination used to deduplicate cycles and shared subgraphs.
    static void append_referenced_data_type_ids(const core::DataTypeDescriptor& type,
                                                std::set<std::string>& referenced_type_ids) {
        // Pointer, array, and typedef descriptors encode their immediate target in the shared element field.
        if (!type.element_type.empty())
            referenced_type_ids.insert(type.element_type);
        // Aggregate fields name the child descriptor required to interpret each stored field.
        for (const auto& field : type.fields)
            if (!field.type_id.empty())
                referenced_type_ids.insert(field.type_id);
        // Function-definition descriptors have an independent nested signature graph.
        if (type.function_signature) {
            if (!type.function_signature->return_type.empty())
                referenced_type_ids.insert(type.function_signature->return_type);
            for (const auto& parameter : type.function_signature->parameters)
                if (!parameter.type_id.empty())
                    referenced_type_ids.insert(parameter.type_id);
        }
    }

    /// Anchors data-type candidates within one artifact using length-framed resource and type identities.
    /// @param resource_identity Stable artifact digest or project-local artifact key.
    /// @param type_id Stable legacy data-type identity whose current interpretation is imported.
    /// @return Unambiguous versioned subject shared by alternative interpretations of this resource type.
    [[nodiscard]] static core::SubjectRef data_type_subject(std::string_view resource_identity,
                                                            std::string_view type_id) {
        return core::SubjectRef{"data-type.v1:" + std::to_string(resource_identity.size()) + ":" +
                                std::string{resource_identity} + ":" + std::to_string(type_id.size()) + ":" +
                                std::string{type_id}};
    }

    /// Withdraws obsolete activations from this importer while preserving independent evidence for the same subject.
    /// @param hypotheses Pinned support view used to identify existing importer-owned recipes and live assertion tags.
    /// @param subject Exact semantic question whose prior migration candidates are being reconciled.
    /// @param hypothesis_kind Versioned proposition kind that scopes the migration claim.
    /// @param scope Exact artifact scope shared by the current and prior migration claims.
    /// @param current_candidate Candidate retained by the current source snapshot, or no value when that claim
    /// vanished.
    /// @param recipe_key_prefix Exact importer recipe prefix that distinguishes these assertions from other producers.
    /// @param activation_id_prefix Stable activation prefix owned by this migration reducer.
    /// @param project Project identity that owns the support-withdrawal events.
    /// @param correlation Correlation identity shared with the containing migration commit.
    /// @param drafts Destination for withdrawal drafts staged in the same atomic migration batch.
    /// @param withdrawn_supports Batch-wide deduplication set for activations reachable through multiple mappings.
    /// @return Success after every matching active tag is staged, or a diagnostic when a bounded query/event fails.
    [[nodiscard]] static core::Result<void> append_stale_migration_support_withdrawals(
        const core::contracts::IHypothesisQuery& hypotheses, const core::SubjectRef& subject,
        std::string_view hypothesis_kind, const core::ScopeRef& scope,
        const std::optional<core::HypothesisId>& current_candidate, std::string_view recipe_key_prefix,
        std::string_view activation_id_prefix, const core::ProjectId& project, const core::CorrelationId& correlation,
        std::vector<core::events::EventDraft>& drafts, std::set<core::SupportActivationId>& withdrawn_supports) {
        constexpr std::size_t candidate_page_size = 64U;
        constexpr std::size_t recipe_page_size = 64U;
        std::size_t candidate_offset = 0;
        while (true) {
            const auto candidates = hypotheses.hypothesis_candidates(
                subject, std::optional<std::string>{std::string{hypothesis_kind}}, std::optional<core::ScopeRef>{scope},
                candidate_offset, candidate_page_size);
            if (!candidates)
                return std::unexpected(candidates.error());
            for (const auto& summary : candidates->candidates) {
                // Keep the claim made by this source snapshot and consider only other records for withdrawal.
                if (current_candidate && summary.id == *current_candidate)
                    continue;
                std::size_t recipe_offset = 0;
                while (true) {
                    const auto recipes = hypotheses.supporting_derivations(summary.id, recipe_offset, recipe_page_size);
                    if (!recipes)
                        return std::unexpected(recipes.error());
                    for (const auto& derivation_id : recipes->derivation_ids) {
                        const auto derivation = hypotheses.derivation(derivation_id);
                        // Same-subject proofs from analyzers or users are independent evidence and must stay active.
                        if (!derivation || !derivation->recipe_key.starts_with(recipe_key_prefix))
                            continue;
                        for (const auto& activation : hypotheses.active_activations_of(derivation_id)) {
                            // Restrict the retraction to assertion tags created by this migration producer.
                            if (!activation.value().starts_with(activation_id_prefix) ||
                                !withdrawn_supports.insert(activation).second)
                                continue;
                            auto draft =
                                core::events::support_withdrawn(project, activation, correlation, "legacy-migration");
                            if (!draft)
                                return std::unexpected(draft.error());
                            drafts.push_back(std::move(*draft));
                        }
                    }
                    // A zero-item page cannot advance its offset, so stop instead of spinning on a malformed provider.
                    if (recipes->derivation_ids.empty())
                        break;
                    recipe_offset += recipes->derivation_ids.size();
                    if (recipe_offset >= recipes->total_items)
                        break;
                }
            }
            // Candidate alternatives use the bounded query API instead of copying an unbounded subject list.
            if (candidates->candidates.empty())
                break;
            candidate_offset += candidates->candidates.size();
            if (candidate_offset >= candidates->total_items)
                break;
        }
        return {};
    }

    /// Encodes prototype fields and exact references to any available return or parameter type candidates.
    /// @param signature Immutable return, parameter, documentation, and ABI interpretation to preserve.
    /// @param type_records Current descriptor candidates indexed by their stable legacy type ID.
    /// @return Pair of deterministic payload bytes and resolved type hypotheses that become mandatory references.
    [[nodiscard]] static std::pair<std::string, std::vector<core::HypothesisId>>
    encode_function_prototype(const core::FunctionSignature& signature,
                              const std::map<std::string, core::HypothesisRecord>& type_records) {
        std::vector<std::string> referenced_type_ids{signature.return_type.value()};
        for (const auto& parameter : signature.parameters)
            if (std::ranges::find(referenced_type_ids, parameter.type.value()) == referenced_type_ids.end())
                referenced_type_ids.push_back(parameter.type.value());
        std::map<std::string, std::string> fields{
            {"payload_schema", "function-prototype-hypothesis.v1"},
            {"comment", signature.comment},
            {"return_type", signature.return_type.value()},
            {"calling_convention", signature.calling_convention.name},
            {"compiler_spec_id", signature.calling_convention.compiler_spec_id},
            {"variadic", signature.variadic ? "1" : "0"},
            {"no_return", signature.no_return ? "1" : "0"},
            {"inline_hint", signature.inline_hint ? "1" : "0"},
            {"this_call", signature.this_call ? "1" : "0"},
            {"source", signature.source},
            {"return_storage_count", std::to_string(signature.return_storage.size())},
            {"parameter_count", std::to_string(signature.parameters.size())},
            {"type_reference_count", std::to_string(referenced_type_ids.size())}};
        std::vector<core::HypothesisId> required_type_references;
        for (std::size_t index = 0; index < referenced_type_ids.size(); ++index) {
            const auto prefix = "type_reference." + std::to_string(index) + ".";
            fields.emplace(prefix + "type_id", referenced_type_ids[index]);
            const auto type_record = type_records.find(referenced_type_ids[index]);
            if (type_record == type_records.end()) {
                // Retain the source ID as unresolved evidence; a prototype with no descriptor cannot claim that type.
                fields.emplace(prefix + "hypothesis_id", "");
                fields.emplace(prefix + "state", "missing");
            } else {
                fields.emplace(prefix + "hypothesis_id", type_record->second.id.value());
                fields.emplace(prefix + "state", "resolved");
                required_type_references.push_back(type_record->second.id);
            }
        }
        for (std::size_t index = 0; index < signature.return_storage.size(); ++index) {
            const auto prefix = "return_storage." + std::to_string(index) + ".";
            const auto& storage = signature.return_storage[index];
            fields.emplace(prefix + "space", storage.space.name());
            fields.emplace(prefix + "offset", std::to_string(storage.offset));
            fields.emplace(prefix + "size", std::to_string(storage.size));
        }
        for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
            const auto prefix = "parameter." + std::to_string(index) + ".";
            const auto& parameter = signature.parameters[index];
            fields.emplace(prefix + "id", parameter.id);
            fields.emplace(prefix + "name", parameter.name);
            fields.emplace(prefix + "type", parameter.type.value());
            fields.emplace(prefix + "ordinal", std::to_string(parameter.ordinal));
            fields.emplace(prefix + "indirect", parameter.indirect ? "1" : "0");
            fields.emplace(prefix + "comment", parameter.comment);
            fields.emplace(prefix + "storage_count", std::to_string(parameter.storage.size()));
            for (std::size_t piece = 0; piece < parameter.storage.size(); ++piece) {
                const auto storage_prefix = prefix + "storage." + std::to_string(piece) + ".";
                const auto& storage = parameter.storage[piece];
                fields.emplace(storage_prefix + "space", storage.space.name());
                fields.emplace(storage_prefix + "offset", std::to_string(storage.offset));
                fields.emplace(storage_prefix + "size", std::to_string(storage.size));
            }
        }
        return {core::events::encode_fields(fields), std::move(required_type_references)};
    }

    /// Converts legacy inclusive ranges to the portable body schema and retains every decoded instruction's bytes.
    /// @param proposal Complete pre-carving legacy claim whose body identity and decode evidence are being encoded.
    /// @return Versioned, bounded bytes or a diagnostic when ranges or instruction evidence are inconsistent.
    [[nodiscard]] static core::Result<std::string>
    encode_function_body(const legacy::FunctionCandidateProposal& proposal) {
        core::FunctionBodyHypothesisPayload body;
        body.entry = core::Address{core::AddressSpaceId{"ram"}, proposal.entry};
        body.body_ranges.reserve(proposal.body_ranges.size());
        for (const auto& range : proposal.body_ranges) {
            if (range.start > range.end)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "A legacy function candidate has an inverted body range"));
            if (range.end == std::numeric_limits<legacy::Address>::max())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "A legacy function candidate cannot represent an exclusive end beyond the address space"));
            // Legacy ranges include their final byte; the durable hypothesis schema records a half-open end.
            body.body_ranges.push_back(core::FunctionBodyAddressRange{range.start, range.end + 1U});
        }
        body.instruction_starts = proposal.instruction_starts;
        body.instruction_evidence = proposal.instruction_evidence;
        return core::encode_function_body_hypothesis_payload(body);
    }

    /// Identifies profiles whose callbacks can discover or refine executable function bodies.
    /// @param options Effective analyzer options after applying the caller's selected profile.
    /// @return True when final-map rows may represent body-analysis output rather than unrelated provider seeds.
    [[nodiscard]] static bool has_function_body_analyzer(const legacy::AnalysisOptions& options) noexcept {
        return options.disassemble_entry_points || options.function_start_search || options.subroutine_references ||
               options.shared_return_calls || options.aggressive_instruction_finder;
    }

    /// Copies explicit analyzer proposals and adds final-map rows only when the selected profile can analyze bodies.
    /// @param context Legacy analysis context whose pre-carving proposals and selected rows are being combined.
    /// @param include_final_map_projection Whether the run may make a complete claim about every final function row.
    /// @return Owned proposals that preserve alternatives plus the current legacy projection state.
    [[nodiscard]] static std::vector<legacy::FunctionCandidateProposal>
    candidate_proposals(const legacy::AnalysisContext& context, bool include_final_map_projection) {
        auto result = context.function_candidate_proposals();
        if (!include_final_map_projection) {
            // A selected analyzer run starts from the PE loader's fresh placeholder map; publishing every row would
            // let an unrelated one-byte seed replace a richer complete-profile body already active in the project.
            return result;
        }
        result.reserve(result.size() + context.functions().size());
        for (const auto& [entry, function] : context.functions()) {
            std::vector<legacy::AddressRange> ranges = function.body_ranges;
            std::vector<legacy::Address> starts(function.instruction_starts.begin(), function.instruction_starts.end());
            if (starts.empty()) {
                // A one-byte Ghidra overlap placeholder is valid listing state but has no decoded evidence from which
                // to construct a portable body hypothesis; publishing it would fail schema validation downstream.
                continue;
            }
            std::vector<core::FunctionInstructionEvidence> evidence;
            evidence.reserve(starts.size());
            bool complete_instruction_evidence = true;
            for (const auto start : starts) {
                const auto decoded = context.instructions().find(start);
                if (decoded == context.instructions().end() || decoded->second.instruction.length == 0U ||
                    decoded->second.instruction.bytes.size() != decoded->second.instruction.length) {
                    complete_instruction_evidence = false;
                    break;
                }
                evidence.push_back(core::FunctionInstructionEvidence{start, decoded->second.instruction.bytes});
            }
            if (!complete_instruction_evidence)
                continue;
            // The final map is a separate current-state observation; it may be a trimmed version of an earlier claim.
            result.push_back(legacy::FunctionCandidateProposal{entry, function.name, std::move(ranges),
                                                               std::move(starts), "legacy-current-map",
                                                               context.decoder_identity(), std::move(evidence)});
        }
        return result;
    }

    /// Converts one legacy body/name proposal into immutable hypotheses and independently withdrawable support.
    /// @param config Project and artifact identity used to scope candidate subjects.
    /// @param proposals Pre-carving discoveries plus current-map compatibility observations.
    /// @param correlation Operation identity shared with the analysis result commit.
    /// @return Ordered record/recipe/activation drafts, or the first validation or bounded-payload error.
    [[nodiscard]] static core::Result<std::vector<core::events::EventDraft>>
    candidate_hypothesis_mutations(const ProjectConfig& config,
                                   std::span<const legacy::FunctionCandidateProposal> proposals,
                                   const core::CorrelationId& correlation) {
        std::vector<core::events::EventDraft> drafts;
        std::set<core::HypothesisId> recorded_hypotheses;
        std::set<core::DerivationId> recorded_derivations;
        std::set<core::SupportActivationId> activated_supports;
        const auto artifact_key = config.primary_artifact.sha256.empty()
                                      ? config.id.value() + ":" + config.primary_artifact.id.value()
                                      : config.primary_artifact.sha256;
        const core::ScopeRef scope{"resource:" + artifact_key};
        for (const auto& proposal : proposals) {
            auto body_payload = encode_function_body(proposal);
            if (!body_payload)
                return std::unexpected(body_payload.error());
            const auto candidate_entry = core::Address{core::AddressSpaceId{"ram"}, proposal.entry};
            const auto body_subject = core::function_body_subject(artifact_key, candidate_entry);
            const auto name_subject = core::function_name_subject(artifact_key, candidate_entry);
            const auto producer_digest = core::hypothesis_digest_hex(proposal.producer);
            const auto decoder_digest = core::hypothesis_digest_hex(proposal.decoder_identity);
            const auto producer_source = "legacy-candidate:" + producer_digest;
            auto body = core::HypothesisRecord::create(core::HypothesisIdentity{
                "FunctionBodyHypothesis.v1", body_subject, std::move(*body_payload), scope, {}});

            // This local publisher keeps record -> recipe -> activation order so the staged projection can validate
            // exact owners and AND-premises when one analyzer proposal batch is replayed.
            const auto append_supported = [&](const core::HypothesisRecord& record, std::string recipe_kind,
                                              std::vector<core::HypothesisId> premises) -> core::Result<void> {
                if (recorded_hypotheses.insert(record.id).second) {
                    auto draft = core::events::hypothesis_recorded(config.id, record, correlation, producer_source);
                    if (!draft)
                        return std::unexpected(draft.error());
                    drafts.push_back(std::move(*draft));
                }
                const auto recipe_key =
                    "legacy-function-" + recipe_kind + ".v1:producer:" + producer_digest + ":decoder:" + decoder_digest;
                const auto derivation =
                    core::DerivationRecord::create(record.id, recipe_key, std::move(premises), scope);
                if (recorded_derivations.insert(derivation.id).second) {
                    auto draft = core::events::derivation_recorded(config.id, derivation, correlation, producer_source);
                    if (!draft)
                        return std::unexpected(draft.error());
                    drafts.push_back(std::move(*draft));
                }
                const auto activation = core::SupportActivationId{"legacy-analysis:v1:" + derivation.id.value()};
                if (activated_supports.insert(activation).second) {
                    auto draft = core::events::support_activated(config.id, derivation.id, activation, correlation,
                                                                 producer_source);
                    if (!draft)
                        return std::unexpected(draft.error());
                    drafts.push_back(std::move(*draft));
                }
                return {};
            };

            if (const auto body_support = append_supported(body, "body", {}); !body_support)
                return std::unexpected(body_support.error());
            if (!proposal.name.empty()) {
                auto name = core::HypothesisRecord::create(core::HypothesisIdentity{
                    "FunctionNameHypothesis.v1", name_subject, proposal.name, scope, {body.id}});
                if (const auto name_support = append_supported(name, "name", {body.id}); !name_support)
                    return std::unexpected(name_support.error());
            }
        }
        return drafts;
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
        result.digest = "legacy-analysis-options-sha256-v1:" + core::hypothesis_digest_hex(canonical);
        return result;
    }

    /// Enables the established analyzer profile while leaving optional PDB discovery to the caller.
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
