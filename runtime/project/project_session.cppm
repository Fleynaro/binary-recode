export module recode.runtime.project.session;

import std;
import recode.core;
import analyzer;
import recode.runtime.event_bus;
import recode.runtime.analysis.registry;
import recode.runtime.analysis.scheduler;
import recode.runtime.event_store.log;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.storage.projection;
import recode.runtime.workers.pool;
import recode.runtime.telemetry;
import recode.service.decompiler;
import recode.service.pe_loader;
import pe_loader;
import recode.service.sleigh;
import recode.service.analyzers.entry_materialization;
import recode.runtime.project.config;
import recode.runtime.project.state;

export namespace recode::runtime::project {

namespace core = recode::core;
namespace legacy = recode::analyzer;
namespace pe_service = recode::services::pe_loader;
namespace sleigh_service = recode::services::sleigh;
namespace decompiler_service = recode::services::decompiler;

/// Enables the complete built-in analyzer profile for the facade analysis stage
/// while domain-event adapters are migrated incrementally.
void configure_complete_legacy_profile(legacy::AnalysisContext& context) {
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

/// Owns one project's lifecycle, services, authoritative history, and current projection.
class ProjectSession final : public core::contracts::ICommandHandler,
                             public std::enable_shared_from_this<ProjectSession> {
public:
    /// Opens/recover one project directory and rebuilds its current projection from history.
    static core::Result<std::shared_ptr<ProjectSession>>
    open(ProjectConfig config, std::shared_ptr<workers::WorkerPool> workers, std::shared_ptr<event_bus::EventBus> bus) {
        std::error_code error;
        std::filesystem::create_directories(config.directory, error);
        if (error)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::io_failure, "Unable to create the project directory"));
        auto log = event_store::AppendOnlyLog::open(config.directory / "events.log");
        if (!log)
            return std::unexpected(log.error());
        auto projection_store =
            std::make_shared<storage::SqliteProjectionStore>(config.directory / "projection.sqlite");
        if (const auto opened = projection_store->open(config.id); !opened)
            return std::unexpected(opened.error());
        auto projection = std::make_shared<projections::SoftwareModelProjection>(config.id);
        auto session = std::shared_ptr<ProjectSession>(
            new ProjectSession(std::move(config), std::move(workers), std::move(bus), std::move(*log),
                               std::move(projection_store), std::move(projection)));
        if (const auto registered = session->analyzer_registry_->register_analyzer(
                std::make_shared<recode::services::analyzers::EntryMaterializationAnalyzer>());
            !registered)
            return std::unexpected(registered.error());
        if (const auto rebuilt = session->coordinator_.rebuild(session->config_.id); !rebuilt)
            return std::unexpected(rebuilt.error());
        session->state_.status = ProjectStatus::open;
        session->state_.revision = session->projection_->checkpoint();
        if (session->state_.revision.value == 0) {
            const auto correlation = core::CorrelationId{core::make_identifier("open", session->next_operation_++)};
            const auto created = core::events::project_created(session->config_.id, correlation);
            if (const auto committed = session->commit(std::span{&created, 1}, std::nullopt); !committed)
                return std::unexpected(committed.error());
        }
        return session;
    }

    /// Closes services and makes all later mutation requests fail.
    void close() noexcept {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return;
        state_.status = ProjectStatus::closing;
        if (log_)
            log_->close();
        state_.status = ProjectStatus::closed;
    }

    /// Returns the stable project identity.
    [[nodiscard]] const core::ProjectId& id() const noexcept {
        return config_.id;
    }

    /// Returns the current lifecycle snapshot.
    [[nodiscard]] ProjectState state() const {
        std::scoped_lock lock(mutex_);
        return state_;
    }

    /// Returns the current revision-stamped project query.
    [[nodiscard]] std::shared_ptr<const core::contracts::IProjectQuery> query() const noexcept {
        return projection_;
    }

    /// Decodes one bounded instruction with the project-owned Sleigh instance.
    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode_instruction(const core::contracts::DecodeRequest& request) const {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed || !decoder_)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_unavailable, "Sleigh decoder is not initialized"));
        return decoder_->decode(request);
    }

    /// Returns the processor register name for a project decoder storage range.
    [[nodiscard]] std::string register_name(std::string_view space_name, std::uint64_t offset,
                                            std::uint32_t size) const {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed || !decoder_)
            return {};
        return decoder_->register_name(space_name, offset, size);
    }

    /// Commits a complete canonical data-type snapshot through the event log.
    [[nodiscard]] core::Result<core::Revision> upsert_data_type(core::DataTypeDescriptor type,
                                                                std::optional<core::Revision> expected = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        // Type revisions are optimistic-concurrency revisions of the canonical
        // DTO, not the global event-log sequence. Native seeded types may have
        // a DTO revision ahead of the project command sequence.
        const auto requested_name = type.name;
        const auto current_type = projection_->data_type(type.id);
        type.revision = current_type ? current_type->revision + 1 : state_.revision.value + 1;
        type.name = requested_name;
        const auto correlation = core::CorrelationId{core::make_identifier("type", next_operation_++)};
        const auto event = core::events::type_state_changed(config_.id, type, correlation);
        const auto committed = commit(std::span{&event, 1}, expected);
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Commits a type snapshot and its generated-file binding in one event batch.
    [[nodiscard]] core::Result<core::Revision>
    upsert_data_type_with_file(core::DataTypeDescriptor type, std::optional<core::DataTypeFileBinding> file,
                               std::optional<core::Revision> expected = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        const auto correlation = core::CorrelationId{core::make_identifier("type-batch", next_operation_++)};
        const auto count = file ? 2U : 1U;
        const auto requested_name = type.name;
        const auto current_type = projection_->data_type(type.id);
        type.revision = current_type ? current_type->revision + 1 : state_.revision.value + 1;
        type.name = requested_name;
        if (file) {
            const auto current_file = projection_->data_type_files();
            const auto existing =
                std::ranges::find_if(current_file, [&](const auto& candidate) { return candidate.id == file->id; });
            file->revision = existing == current_file.end() ? state_.revision.value + count : existing->revision + 1;
        }
        std::vector<core::events::EventDraft> events;
        events.push_back(core::events::type_state_changed(config_.id, type, correlation));
        if (file)
            events.push_back(core::events::type_file_state_changed(config_.id, *file, correlation));
        const auto committed = commit(events, expected);
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Commits an ordered generated type-file binding through the event log.
    [[nodiscard]] core::Result<core::Revision>
    upsert_data_type_file(core::DataTypeFileBinding file, std::optional<core::Revision> expected = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        file.revision = state_.revision.value + 1;
        const auto correlation = core::CorrelationId{core::make_identifier("type-file", next_operation_++)};
        const auto event = core::events::type_file_state_changed(config_.id, file, correlation);
        const auto committed = commit(std::span{&event, 1}, expected);
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Commits a canonical data-type removal through the event log.
    [[nodiscard]] core::Result<core::Revision> remove_data_type(std::string type_id,
                                                                std::optional<core::Revision> expected = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        const auto correlation = core::CorrelationId{core::make_identifier("type-remove", next_operation_++)};
        const auto event = core::events::type_removed(config_.id, std::move(type_id), correlation);
        const auto committed = commit(std::span{&event, 1}, expected);
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Commits a generated type-file removal through the event log.
    [[nodiscard]] core::Result<core::Revision>
    remove_data_type_file(std::string file_id, std::optional<core::Revision> expected = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        const auto correlation = core::CorrelationId{core::make_identifier("type-file-remove", next_operation_++)};
        const auto event = core::events::type_file_removed(config_.id, std::move(file_id), correlation);
        const auto committed = commit(std::span{&event, 1}, expected);
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Loads the primary PE, materializes regions, decodes the entry body, and commits all state changes.
    [[nodiscard]] core::Result<LoadSummary> load_primary_binary() {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.load", operation_id, telemetry::SpanKind::internal, "project"};
        span.attribute("recode.program.id", config_.id.value());
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed) {
            span.fail("Project is closed");
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        }
        state_.status = ProjectStatus::loading;
        const auto correlation = core::CorrelationId{core::make_identifier("load", next_operation_++)};
        auto loaded = loader_.load(config_.primary_artifact, config_.load_options);
        if (!loaded) {
            state_.status = ProjectStatus::failed;
            span.fail("PE load failed");
            return std::unexpected(loaded.error());
        }
        auto image = loader_.open(config_.primary_artifact.locator, config_.load_options);
        if (!image) {
            state_.status = ProjectStatus::failed;
            span.fail("PE image open failed");
            return std::unexpected(image.error());
        }
        image_ = std::move(*image);
        architecture_ = std::make_shared<core::ArchitectureDescription>(loaded->architecture);
        std::vector<core::events::EventDraft> drafts;
        drafts.push_back(core::events::project_inputs_changed(config_.id, config_.primary_artifact, correlation));
        for (const auto& region : image_->regions())
            drafts.push_back(core::events::memory_state_changed(config_.id, region, correlation));
        for (const auto& symbol : loaded->exported_symbols)
            drafts.push_back(core::events::symbol_state_changed(config_.id, symbol, correlation));
        for (const auto& symbol : loaded->imported_symbols)
            drafts.push_back(core::events::symbol_state_changed(config_.id, symbol, correlation));
        if (const auto committed = commit(drafts, std::nullopt); !committed) {
            state_.status = ProjectStatus::failed;
            span.fail("Initial project facts could not be committed");
            return std::unexpected(committed.error());
        }
        if (config_.sleigh_specification.empty())
            config_.sleigh_specification = std::filesystem::path(SLEIGH_RUNTIME_SPECIFICATION_DIR) / "x86-64.sla";
        auto decoder = sleigh_service::SleighService::open(config_.sleigh_specification, workers_);
        if (!decoder) {
            span.fail("Sleigh specification could not be loaded");
            return std::unexpected(decoder.error());
        }
        decoder_ = std::move(*decoder);
        auto entry = image_->entry_point();
        if (!entry) {
            span.fail("PE entry point could not be resolved");
            return std::unexpected(entry.error());
        }

        /// Couples one PE export-derived function snapshot with its bounded decode batch.
        struct FunctionSeed {
            core::FunctionSnapshot function;
            core::contracts::DecodeBatchResult body;
        };
        std::vector<FunctionSeed> seeds;
        std::set<core::Address> function_boundaries{*entry};
        for (const auto& symbol : loaded->exported_symbols)
            if (symbol.address && image_->is_executable(*symbol.address))
                function_boundaries.insert(*symbol.address);
        std::set<core::Address> seed_addresses;
        // Each executable PE export is a deterministic seed; duplicate RVAs are
        // intentionally coalesced before event creation.
        const auto add_seed = [&](core::Address address, std::string name) -> core::Result<void> {
            if (!image_->is_executable(address) || !seed_addresses.insert(address).second)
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
            state_.status = ProjectStatus::failed;
            span.fail("PE entry-point decode failed");
            return std::unexpected(seeded.error());
        }
        for (const auto& symbol : loaded->exported_symbols)
            if (symbol.address && !symbol.name.empty())
                if (const auto seeded = add_seed(*symbol.address, symbol.name); !seeded) {
                    state_.status = ProjectStatus::failed;
                    span.fail("Exported-function decode failed");
                    return std::unexpected(seeded.error());
                }

        if (!seeds.empty()) {
            std::vector<core::events::EventDraft> listing;
            std::set<core::Address> materialized_addresses;
            std::size_t decoded_instructions{};
            for (auto& seed : seeds) {
                decoded_instructions += seed.body.instructions.size();
                for (const auto& decoded_instruction : seed.body.instructions) {
                    const auto instruction = core::materialize_decoded_instruction(
                        decoded_instruction, core::Address{seed.function.key.entry.space, decoded_instruction.address});
                    if (instruction.length == 0 || !materialized_addresses.insert(instruction.key.address).second)
                        continue;
                    listing.push_back(core::events::listing_state_changed(config_.id, instruction, correlation));
                }
                listing.push_back(
                    core::events::function_state_changed(config_.id, seed.function, correlation, "sleigh"));
            }
            if (const auto committed = commit(listing, std::nullopt); !committed) {
                span.fail("Decoded project facts could not be committed");
                return std::unexpected(committed.error());
            }
            decompiler_ = std::make_shared<decompiler_service::DecompilerService>(config_.sleigh_specification,
                                                                                  projection_, image_, workers_);
            state_.status = ProjectStatus::ready;
            span.attribute("recode.pe.region_count", static_cast<std::int64_t>(image_->regions().size()));
            span.attribute("recode.sleigh.instruction_count", static_cast<std::int64_t>(decoded_instructions));
            span.attribute("recode.function.seed_count", static_cast<std::int64_t>(seeds.size()));
            span.result("ok");
            telemetry::log(
                telemetry::Severity::info, "project", "Primary binary loaded",
                std::array{
                    telemetry::Field{"recode.program.id", config_.id.value()},
                    telemetry::Field{"recode.pe.region_count", static_cast<std::int64_t>(image_->regions().size())},
                    telemetry::Field{"recode.function.seed_count", static_cast<std::int64_t>(seeds.size())},
                    telemetry::Field{"recode.sleigh.instruction_count",
                                     static_cast<std::int64_t>(decoded_instructions)}});
            return LoadSummary{
                state_.revision,      image_->regions().size(),   image_->parsed_image().optional_header().image_base,
                decoded_instructions, seeds.front().function.key, {}};
        }
        state_.status = ProjectStatus::ready;
        span.attribute("recode.pe.region_count", static_cast<std::int64_t>(image_->regions().size()));
        span.result("ok");
        telemetry::log(
            telemetry::Severity::info, "project", "Primary binary loaded without function seeds",
            std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                       telemetry::Field{"recode.pe.region_count", static_cast<std::int64_t>(image_->regions().size())},
                       telemetry::Field{"recode.function.seed_count", std::int64_t{0}}});
        return LoadSummary{state_.revision,
                           image_->regions().size(),
                           image_->parsed_image().optional_header().image_base,
                           0,
                           std::nullopt,
                           {}};
    }

    /// Starts analysis with the established complete native profile.
    [[nodiscard]] core::Result<AnalysisSummary> analyze() {
        return analyze_impl(std::nullopt);
    }

    /// Starts analysis with one caller-selected analyzer option profile.
    [[nodiscard]] core::Result<AnalysisSummary> analyze(legacy::AnalysisOptions options) {
        return analyze_impl(std::move(options));
    }

    /// Runs the project analysis lifecycle and commits the selected analyzer results.
    [[nodiscard]] core::Result<AnalysisSummary> analyze_impl(std::optional<legacy::AnalysisOptions> selected_options) {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.analysis", operation_id, telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.program.id", config_.id.value());
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed) {
            span.fail("Project is closed");
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        }
        // RPC workspace initialization may seed generated type records through
        // the same event store after the load snapshot was captured. Reconcile
        // the lifecycle revision immediately before the analysis transaction so
        // the start marker cannot use a stale optimistic-concurrency value.
        const auto current_revision = log_->last_revision(config_.id);
        if (!current_revision) {
            span.fail("Project revision could not be read");
            return std::unexpected(current_revision.error());
        }
        if (state_.revision.value != current_revision->value)
            state_.revision = *current_revision;
        state_.status = ProjectStatus::analyzing;
        const auto run = core::AnalysisRunId{core::make_identifier("analysis", next_operation_++)};
        const auto correlation = core::CorrelationId{core::make_identifier("analysis-correlation", next_operation_++)};
        const auto started = core::events::analysis_run_state_changed(config_.id, run, "started", correlation);
        if (const auto committed = commit(std::span{&started, 1}, state_.revision); !committed) {
            span.fail("Analysis start could not be committed");
            return std::unexpected(committed.error());
        }
        auto history = log_->read(config_.id, core::Revision{1});
        if (!history) {
            span.fail("Project event history could not be read");
            return std::unexpected(history.error());
        }
        core::contracts::AnalysisSnapshot snapshot;
        snapshot.project = config_.id;
        snapshot.revision = state_.revision;
        snapshot.scope = core::contracts::AnalysisScope::project;
        snapshot.resources = core::ResourceSetIdentity{
            config_.primary_artifact.sha256,
            {core::ResourceIdentity{"primary", config_.primary_artifact.id.value(), config_.primary_artifact.sha256, 0,
                                    "PE", "", true, config_.primary_artifact.locator}}};
        snapshot.architecture = architecture_;
        snapshot.query = projection_;
        snapshot.memory = image_;
        snapshot.decoder = decoder_;
        auto operation = std::make_shared<core::contracts::OperationControl>();
        auto report =
            scheduler_.run(snapshot, core::events::EventBatch{history->events},
                           core::contracts::OperationContext{config_.id, state_.revision, operation->cancellation(),
                                                             operation, operation_id});
        if (!report) {
            span.fail("Dependency-aware analysis scheduler failed");
            return std::unexpected(report.error());
        }
        auto legacy_image = pe::PeLoader::load_file(config_.primary_artifact.locator);
        if (!legacy_image) {
            span.fail("Legacy analyzer profile could not load the PE image");
            return std::unexpected(core::Error::make(core::DiagnosticCode::parse_failure,
                                                     "Legacy analyzer profile could not load the primary PE: " +
                                                         legacy_image.error().message));
        }
        legacy::AnalysisContext legacy_context(std::move(*legacy_image), config_.sleigh_specification.string());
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
                std::array{telemetry::Field{"recode.program.id", config_.id.value()},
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
                           std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                      telemetry::Field{"recode.analysis.analyzer_count",
                                                       static_cast<std::int64_t>(unique_legacy_analyzers.size())},
                                      telemetry::Field{"recode.analysis.expected_analyzer_count", std::int64_t{34}}});
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Complete legacy analyzer profile executed " +
                                                         std::to_string(unique_legacy_analyzers.size()) +
                                                         " unique analyzers; expected 34"));
        }
        std::size_t repaired_provider_function_count = 0;
        if (config_.promote_legacy_analysis) {
            // PE unwind entries start as one-byte placeholders; complete them
            // only at the boundary that publishes analyzer facts to consumers.
            std::vector<legacy::Address> incomplete_provider_entries;
            for (const auto& [entry, function] : legacy_context.functions()) {
                if (function.provider_end && function.body.size() == 1U)
                    incomplete_provider_entries.push_back(entry);
            }
            for (const auto entry : incomplete_provider_entries)
                repaired_provider_function_count += legacy_context.rebuild_function_body(entry) ? 1U : 0U;
            if (repaired_provider_function_count > 0) {
                span.attribute("recode.analysis.repaired_provider_function_count",
                               static_cast<std::int64_t>(repaired_provider_function_count));
                telemetry::log(
                    telemetry::Severity::debug, "analysis", "Rebuilt provider-bounded function bodies for promotion",
                    std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                               telemetry::Field{"recode.analysis.repaired_provider_function_count",
                                                static_cast<std::int64_t>(repaired_provider_function_count)}});
            }
        }
        std::vector<core::events::EventDraft> promoted_mutations;
        if (config_.promote_legacy_analysis) {
            // The legacy context is the compatibility implementation of
            // Ghidra's Listing/Function model. When requested by a production
            // runtime consumer, promote its facts into the durable event log
            // instead of exposing an ephemeral side channel.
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
                // Legacy successors are block-start addresses; convert both directions to the stable event IDs.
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
                        core::events::function_state_changed(config_.id, function, correlation, "legacy-analyzer"));
            }
            for (const auto& [address, record] : legacy_context.instructions()) {
                const auto native_address = core::Address{core::AddressSpaceId{"ram"}, address};
                auto instruction = core::materialize_decoded_instruction(record.instruction, native_address);
                instruction.provenance = "legacy-analyzer";
                promoted_mutations.push_back(core::events::listing_state_changed(config_.id, instruction, correlation));
            }
        }
        report->executed_analyzers.insert(report->executed_analyzers.end(), legacy_result.executed_analyzers.begin(),
                                          legacy_result.executed_analyzers.end());
        std::ranges::sort(report->executed_analyzers);
        report->executed_analyzers.erase(std::ranges::unique(report->executed_analyzers).begin(),
                                         report->executed_analyzers.end());
        if (!report->commands.empty() || !promoted_mutations.empty()) {
            std::vector<core::events::EventDraft> mutations;
            mutations.reserve(report->commands.size() + promoted_mutations.size());
            for (const auto& command : report->commands)
                mutations.push_back(core::events::EventDraft{
                    config_.id, command.aggregate_kind, command.aggregate_id, command.event_type, 1, correlation,
                    std::nullopt, command.source_service,
                    "mutation-" + command.aggregate_kind + "-" + command.aggregate_id + "-" + command.event_type,
                    command.payload});
            mutations.insert(mutations.end(), std::make_move_iterator(promoted_mutations.begin()),
                             std::make_move_iterator(promoted_mutations.end()));
            if (const auto committed = commit(mutations, state_.revision); !committed) {
                state_.status = ProjectStatus::failed;
                span.fail("Analysis result commit failed");
                return std::unexpected(committed.error());
            }
        }
        const auto finished = core::events::analysis_run_state_changed(config_.id, run, "completed", correlation);
        if (const auto committed = commit(std::span{&finished, 1}, state_.revision); !committed) {
            span.fail("Analysis completion could not be committed");
            return std::unexpected(committed.error());
        }
        state_.status = ProjectStatus::ready;
        span.attribute("recode.analysis.analyzer_count", static_cast<std::int64_t>(report->executed_analyzers.size()));
        span.attribute("recode.analysis.diagnostic_count", static_cast<std::int64_t>(report->diagnostics.size()));
        span.attribute("recode.analysis.legacy_analyzer_count",
                       static_cast<std::int64_t>(unique_legacy_analyzers.size()));
        span.result("ok");
        telemetry::log(telemetry::Severity::info, "analysis", "Project analysis completed",
                       std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                  telemetry::Field{"recode.analysis.analyzer_count",
                                                   static_cast<std::int64_t>(report->executed_analyzers.size())},
                                  telemetry::Field{"recode.analysis.diagnostic_count",
                                                   static_cast<std::int64_t>(report->diagnostics.size())},
                                  telemetry::Field{"recode.analysis.legacy_analyzer_count",
                                                   static_cast<std::int64_t>(unique_legacy_analyzers.size())}});
        return AnalysisSummary{run, report->read_revision, state_.revision, report->executed_analyzers,
                               report->diagnostics};
    }

    /// Queues native decompilation of one current function snapshot at the requested priority.
    ///
    /// `function` identifies the current snapshot; `priority` controls worker scheduling, and
    /// `wait_for_capacity` blocks only this caller while a full queue drains.
    /// It returns a task; a missing function snapshot produces a failed task.
    /// The request is queued as one worker operation and may outlive this method call.
    [[nodiscard]] core::contracts::Task<core::Result<core::Decompilation>>
    decompile(core::FunctionKey function,
              core::contracts::WorkPriority priority = core::contracts::WorkPriority::interactive,
              bool wait_for_capacity = false) {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.decompile.prepare", operation_id, telemetry::SpanKind::internal, "project"};
        auto current = projection_->function_at(function.entry);
        if (!current || !decompiler_) {
            span.fail("No current function/decompiler is available");
            return submit_error<core::Result<core::Decompilation>>(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "No decoded function/decompiler is available"));
        }
        core::contracts::DecompileRequest request;
        request.function = *current;
        request.read_revision = projection_->checkpoint();
        request.providers =
            core::contracts::ProviderContext{std::static_pointer_cast<const core::contracts::IPCodeDecoder>(decoder_),
                                             image_, projection_, architecture_};
        auto operation = std::make_shared<core::contracts::OperationControl>();
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.function.id", current->key.entity.value());
        span.attribute("recode.function.address", static_cast<std::int64_t>(current->key.entry.offset));
        span.result("queued");
        return decompiler_->decompile(std::move(request),
                                      core::contracts::OperationContext{config_.id, projection_->checkpoint(),
                                                                        operation->cancellation(), operation,
                                                                        operation_id},
                                      priority, wait_for_capacity);
    }

    /// Decompiles function keys in bounded worker-pool waves and preserves their input order.
    ///
    /// `functions` are submitted in order and `consume_wave` receives each bounded result span with its first index.
    /// It returns an error on submission, worker, or consumer failure after draining the active wave.
    /// The consumer span is valid only for its call, so no project-sized result vector is retained.
    [[nodiscard]] core::Result<void> decompile_batch(std::span<const core::FunctionKey> functions,
                                                     const core::contracts::DecompilationBatchConsumer& consume_wave) {
        telemetry::Span span{"project.decompile.batch", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        span.attribute("recode.decompiler.batch_function_count", static_cast<std::int64_t>(functions.size()));
        if (functions.empty()) {
            span.result("empty");
            return {};
        }
        if (!consume_wave) {
            span.fail("Batch result consumer is unavailable");
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Batch decompilation requires a result consumer"));
        }
        const auto wave_size = std::max<std::size_t>(1, std::min(workers_->worker_count(), workers_->queue_capacity()));
        span.attribute("recode.decompiler.batch_wave_size", static_cast<std::int64_t>(wave_size));
        std::size_t non_complete_count{};
        for (std::size_t offset = 0; offset < functions.size(); offset += wave_size) {
            const auto count = std::min(wave_size, functions.size() - offset);
            std::vector<core::contracts::Task<core::Result<core::Decompilation>>> tasks;
            tasks.reserve(count);
            std::optional<core::Error> submission_error;
            for (std::size_t index = 0; index < count; ++index) {
                try {
                    tasks.push_back(
                        decompile(functions[offset + index], core::contracts::WorkPriority::background, true));
                } catch (const std::exception& error) {
                    submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable, error.what());
                    break;
                } catch (...) {
                    submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Batch decompilation could not queue a worker task");
                    break;
                }
            }
            std::vector<core::Result<core::Decompilation>> wave_results;
            wave_results.reserve(tasks.size());
            for (const auto& task : tasks) {
                try {
                    auto result = task.get();
                    if (!result && !submission_error)
                        submission_error = result.error();
                    wave_results.push_back(std::move(result));
                } catch (const std::exception& error) {
                    if (!submission_error)
                        submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable, error.what());
                    wave_results.push_back(std::unexpected(*submission_error));
                } catch (...) {
                    if (!submission_error)
                        submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                             "Batch decompilation worker raised an unknown exception");
                    wave_results.push_back(std::unexpected(*submission_error));
                }
            }
            // Shared futures retain their results until destruction, so release them before conversion/output work.
            tasks.clear();
            if (submission_error) {
                span.fail("A bounded batch failed to submit or decompile");
                return std::unexpected(std::move(*submission_error));
            }
            std::vector<core::Decompilation> completed_wave;
            completed_wave.reserve(wave_results.size());
            for (auto& result : wave_results) {
                completed_wave.push_back(std::move(*result));
                if (completed_wave.back().status != core::DecompilationStatus::complete)
                    ++non_complete_count;
            }
            auto consumed = consume_wave(offset, completed_wave);
            if (!consumed) {
                span.fail("Batch result consumer rejected a completed wave");
                return std::unexpected(consumed.error());
            }
        }
        span.attribute("recode.decompiler.batch_completed_count", static_cast<std::int64_t>(functions.size()));
        span.attribute("recode.decompiler.batch_non_complete_count", static_cast<std::int64_t>(non_complete_count));
        span.result(non_complete_count == 0 ? "completed" : "completed_with_non_complete_results");
        telemetry::log(
            telemetry::Severity::info, "decompiler", "Function decompilation batch returned all function results",
            std::array{
                telemetry::Field{"recode.decompiler.batch_function_count", static_cast<std::int64_t>(functions.size())},
                telemetry::Field{"recode.decompiler.batch_wave_size", static_cast<std::int64_t>(wave_size)},
                telemetry::Field{"recode.decompiler.batch_non_complete_count",
                                 static_cast<std::int64_t>(non_complete_count)}});
        return {};
    }

    /// Executes the command contract through the same project commit lane used by facade calls.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle(const core::contracts::CommandRequest& request) override {
        return std::visit([&](const auto& command) { return handle_command(command, request); }, request.payload);
    }

private:
    /// Constructs a session from already-open infrastructure components.
    ProjectSession(ProjectConfig config, std::shared_ptr<workers::WorkerPool> workers,
                   std::shared_ptr<event_bus::EventBus> bus, std::shared_ptr<event_store::AppendOnlyLog> log,
                   std::shared_ptr<storage::SqliteProjectionStore> projection_store,
                   std::shared_ptr<projections::SoftwareModelProjection> projection)
        : config_(std::move(config)), workers_(std::move(workers)), bus_(std::move(bus)), log_(std::move(log)),
          projection_store_(std::move(projection_store)), projection_(std::move(projection)),
          coordinator_(log_, projection_, projection_store_, bus_),
          analyzer_registry_(std::make_shared<analysis::AnalyzerRegistry>()), scheduler_(analyzer_registry_, workers_) {
    }

    /// Appends drafts and applies them through the coordinator while updating lifecycle revision.
    [[nodiscard]] core::Result<core::contracts::AppendResult> commit(std::span<const core::events::EventDraft> drafts,
                                                                     std::optional<core::Revision> expected) {
        telemetry::Span span{"project.event_commit", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "event_bus"};
        span.attribute("recode.event.count", static_cast<std::int64_t>(drafts.size()));
        auto committed = coordinator_.commit(config_.id, drafts, expected);
        if (committed) {
            state_.revision = committed->committed_revision;
            span.result("ok");
        } else {
            span.fail("Project event batch commit failed");
        }
        return committed;
    }

    /// Decodes a bounded entry-point window using the canonical Sleigh service.
    [[nodiscard]] core::Result<core::contracts::DecodeBatchResult>
    decode_entry(core::Address entry, const core::CorrelationId&, std::optional<core::Address> upper_bound) const {
        if (!decoder_)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_unavailable, "Sleigh decoder is not initialized"));
        core::contracts::DecodeBatchResult result;
        // The x86-64 SLA requires the same processor context used by the
        // Sleigh contract tests; an empty context silently selects legacy
        // 16-bit decoding for a PE32+ image.
        const core::ProcessorContext context{{{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}}};
        std::set<core::Address> pending{entry};
        std::set<core::Address> visited;
        while (!pending.empty() && result.instructions.size() < 256U) {
            const auto address = *pending.begin();
            pending.erase(pending.begin());
            if (!visited.insert(address).second)
                continue;
            if (upper_bound && address >= *upper_bound)
                continue;
            auto bytes = image_->read(address, 16);
            if (!bytes)
                continue;
            core::contracts::DecodeRequest request{address, std::move(*bytes), context};
            auto decoded = decoder_->decode(request);
            if (!decoded)
                continue;
            result.instructions.push_back(std::move(*decoded));
            const auto& instruction = result.instructions.back();
            if (instruction.flow.terminal || instruction.length == 0)
                continue;
            const auto next = instruction.address + instruction.length;
            if (instruction.flow.has_fallthrough && (!upper_bound || next < upper_bound->offset))
                pending.insert(core::Address{entry.space, next});
            if (instruction.flow.target && (instruction.flow.kind == core::FlowKind::branch ||
                                            instruction.flow.kind == core::FlowKind::conditional_branch)) {
                const core::Address target{entry.space, instruction.flow.target->offset};
                if ((!upper_bound || target < *upper_bound) && target.offset >= entry.offset)
                    pending.insert(target);
            }
        }
        std::ranges::sort(result.instructions,
                          [](const auto& left, const auto& right) { return left.address < right.address; });
        return result;
    }

    /// Returns a completed task containing a deterministic error without exposing a null task.
    template <class T> [[nodiscard]] core::contracts::Task<T> submit_error(core::Error error) {
        auto submitted = workers_->submit(
            config_.id, core::contracts::WorkPriority::interactive,
            [error = std::move(error)](core::contracts::CancellationToken) { return T{std::unexpected(error)}; });
        if (!submitted)
            throw std::runtime_error(submitted.error().message);
        return std::move(*submitted);
    }

    /// Handles one typed command payload and maps the result into a response.
    template <class Command>
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const Command&, const core::contracts::CommandRequest& request) {
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::rejected,
                                                std::nullopt,
                                                {},
                                                std::nullopt,
                                                {core::Diagnostic{core::Severity::warning,
                                                                  core::DiagnosticCode::unsupported,
                                                                  "Command is not enabled by this project session",
                                                                  {},
                                                                  {}}}};
    }

    /// Dispatches the primary-load command through the lifecycle method.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::LoadPrimaryBinary&, const core::contracts::CommandRequest& request) {
        auto loaded = load_primary_binary();
        if (!loaded)
            return std::unexpected(loaded.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{loaded->revision},
                                                {},
                                                loaded->revision,
                                                {}};
    }

    /// Dispatches the analysis-start command through the lifecycle method.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::StartAnalysis&, const core::contracts::CommandRequest& request) {
        auto summary = analyze();
        if (!summary)
            return std::unexpected(summary.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{summary->committed_revision},
                                                {},
                                                summary->committed_revision,
                                                {}};
    }

    /// Routes a source-priority function rename through a durable function event.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::RenameFunction& command, const core::contracts::CommandRequest& request) {
        auto current = projection_->function_at(command.function.entry);
        if (!current)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Cannot rename an unknown function"));
        current->name = command.name;
        const auto draft = core::events::function_state_changed(config_.id, *current, request.correlation,
                                                                command.source, request.id.value());
        const auto committed = commit(std::span{&draft, 1}, request.expected_revision);
        if (!committed)
            return std::unexpected(committed.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{*current},
                                                {},
                                                committed->committed_revision,
                                                {}};
    }

    /// Persists a user-assigned function signature so subsequent decompilations receive the updated prototype.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::AssignFunctionSignature& command,
                   const core::contracts::CommandRequest& request) {
        auto current = projection_->function_at(command.function.entry);
        if (!current)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Cannot update an unknown function"));
        current->signature = command.signature;
        current->no_return = command.signature.no_return;
        const auto draft =
            core::events::function_state_changed(config_.id, *current, request.correlation, "user", request.id.value());
        const auto committed = commit(std::span{&draft, 1}, request.expected_revision);
        if (!committed)
            return std::unexpected(committed.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{*current},
                                                {},
                                                committed->committed_revision,
                                                {}};
    }

    /// Routes a user-created function through the same function projection event as analysis output.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::CreateFunction& command, const core::contracts::CommandRequest& request) {
        const auto draft = core::events::function_state_changed(config_.id, command.function, request.correlation,
                                                                "user", request.id.value());
        const auto committed = commit(std::span{&draft, 1}, request.expected_revision);
        if (!committed)
            return std::unexpected(committed.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{command.function},
                                                {},
                                                committed->committed_revision,
                                                {}};
    }

    /// Runs a selected decompilation synchronously when explicitly requested as an inline command.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::DecompileFunction& command, const core::contracts::CommandRequest& request) {
        auto result = decompile(command.function).get();
        if (!result)
            return std::unexpected(result.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{std::move(*result)},
                                                {},
                                                projection_->checkpoint(),
                                                {}};
    }

    /// Closes a session only after the command has passed through its owning project handler.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::CloseProject&, const core::contracts::CommandRequest& request) {
        close();
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{std::monostate{}},
                                                {},
                                                projection_->checkpoint(),
                                                {}};
    }

    ProjectConfig config_;
    mutable std::mutex mutex_;
    ProjectState state_;
    std::shared_ptr<workers::WorkerPool> workers_;
    std::shared_ptr<event_bus::EventBus> bus_;
    std::shared_ptr<event_store::AppendOnlyLog> log_;
    std::shared_ptr<storage::SqliteProjectionStore> projection_store_;
    std::shared_ptr<projections::SoftwareModelProjection> projection_;
    projections::ProjectionCoordinator coordinator_;
    std::shared_ptr<analysis::AnalyzerRegistry> analyzer_registry_;
    analysis::AnalysisScheduler scheduler_;
    pe_service::PeLoaderService loader_;
    std::shared_ptr<pe_service::PeImage> image_;
    std::shared_ptr<sleigh_service::SleighService> decoder_;
    std::shared_ptr<decompiler_service::DecompilerService> decompiler_;
    std::shared_ptr<const core::ArchitectureDescription> architecture_;
    std::uint64_t next_operation_{1};
};

} // namespace recode::runtime::project
