// Module purpose: This module owns one project's event history, commit lane, projections, lock, and analysis lifecycle
// so mutations remain serialized. It commits direct project entities and schedules bounded native analysis waves from
// newly committed trigger events. Decompilation requests capture an immutable query revision so their function root
// and provider lookups remain consistent while queued native work runs.
export module recode.runtime.project.session;

import std;

import recode.core;
import analyzer;
import recode.runtime.event_bus;
import recode.runtime.analysis.registry;
import recode.runtime.analysis.scheduler;
import recode.runtime.analysis.trigger_index;
import recode.runtime.event_store.log;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.storage.projection;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.objects.store;
import recode.runtime.workers.pool;
import recode.observability.telemetry;
import recode.service.decompiler;
import recode.service.pe_loader;
import recode.service.sleigh;
import recode.service.analyzers.entry_materialization;
import recode.runtime.project.config;
import recode.runtime.project.state;
import recode.runtime.project.loading.primary_binary_loader;
import recode.runtime.project.analysis.coordinator;
import recode.runtime.project.analysis.legacy_analysis_adapter;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;

namespace recode::runtime::project::detail {

namespace core = recode::core;

/// Gives imported initialized bytes precedence while retaining PE section metadata and fallback reads.
class LayeredMemoryProvider final : public core::contracts::IMemoryProvider {
public:
    /// Combines a parsed executable image with the memory bytes captured by a project migration.
    /// @param base Immutable PE image used for section metadata and reads outside imported overlays.
    /// @param overlays Exact memory slices that take precedence over the original PE image.
    LayeredMemoryProvider(std::shared_ptr<const core::contracts::IMemoryProvider> base,
                          std::vector<ProjectMemoryOverlaySegment> overlays)
        : base_(std::move(base)), overlays_(std::move(overlays)) {
        std::ranges::sort(overlays_, {}, [](const auto& overlay) {
            return std::pair{overlay.start.space.name(), overlay.start.offset};
        });
    }

    /// Returns a stable identity for the base image and every imported overlay segment.
    /// @return Versioned fingerprint, or the base provider's diagnostic when unavailable.
    [[nodiscard]] core::Result<std::string> content_fingerprint() const override {
        const auto base_fingerprint = base_->content_fingerprint();
        if (!base_fingerprint)
            return std::unexpected(base_fingerprint.error());
        std::string identity = "project-memory-overlay.v1\n" + *base_fingerprint + "\n";
        for (const auto& overlay : overlays_) {
            identity.append(overlay.start.space.name());
            identity.push_back(':');
            identity.append(std::to_string(overlay.start.offset));
            identity.push_back(':');
            identity.append(core::sha256_digest_hex(std::span<const core::Byte>{overlay.bytes}));
            identity.push_back('\n');
        }
        return "project-memory-overlay-sha256-v1-" + core::sha256_digest_hex(identity);
    }

    /// Reads a mapped PE range and replaces any overlapping bytes with the imported memory snapshot.
    /// @param address Starting address of the requested memory read.
    /// @param size Number of bytes to read.
    /// @return Exact layered bytes, or the base provider's address/range diagnostic.
    [[nodiscard]] core::Result<core::Bytes> read(core::Address address, std::size_t size) const override {
        if (size > std::numeric_limits<std::uint64_t>::max() - address.offset)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Migrated memory read exceeds the address space"));
        auto result = base_->read(address, size);
        if (!result)
            return std::unexpected(result.error());
        auto bytes = result->values();
        const auto read_end = address.offset + static_cast<std::uint64_t>(size);
        for (const auto& overlay : overlays_) {
            if (overlay.start.space != address.space || overlay.bytes.empty() ||
                overlay.bytes.size() > std::numeric_limits<std::uint64_t>::max() - overlay.start.offset)
                continue;
            const auto overlay_end = overlay.start.offset + static_cast<std::uint64_t>(overlay.bytes.size());
            const auto overlap_start = std::max(address.offset, overlay.start.offset);
            const auto overlap_end = std::min(read_end, overlay_end);
            if (overlap_start >= overlap_end)
                continue;
            const auto overlay_offset = static_cast<std::size_t>(overlap_start - overlay.start.offset);
            const auto result_offset = static_cast<std::size_t>(overlap_start - address.offset);
            const auto overlap_size = static_cast<std::size_t>(overlap_end - overlap_start);
            // Replace only the intersecting slice so imported bytes preserve the original address layout.
            std::copy_n(overlay.bytes.begin() + static_cast<std::ptrdiff_t>(overlay_offset), overlap_size,
                        bytes.begin() + static_cast<std::ptrdiff_t>(result_offset));
        }
        return core::Bytes{std::move(bytes)};
    }

    /// Returns the PE region containing the requested address.
    /// @param address Address whose containing region is requested.
    /// @return Base-image region when mapped, otherwise no value.
    [[nodiscard]] std::optional<core::MemoryRegion> region_at(core::Address address) const override {
        return base_->region_at(std::move(address));
    }

    /// Returns the PE section map used to classify code, read-only data, and writable ranges.
    /// @return Owned mapped-region snapshots from the base image.
    [[nodiscard]] std::vector<core::MemoryRegion> regions() const override {
        return base_->regions();
    }

    /// Preserves any volatile-range declarations from the wrapped provider.
    /// @return Volatile ranges reported by the base provider.
    [[nodiscard]] std::vector<core::AddressRange> volatile_ranges() const override {
        return base_->volatile_ranges();
    }

private:
    /// Immutable PE provider retained for reads outside imported snapshots and section classification.
    std::shared_ptr<const core::contracts::IMemoryProvider> base_;
    /// Ordered imported memory ranges whose saved contents override original executable bytes.
    std::vector<ProjectMemoryOverlaySegment> overlays_;
};

} // namespace recode::runtime::project::detail

export namespace recode::runtime::project {

namespace core = recode::core;
namespace legacy = recode::analyzer;
namespace pe_service = recode::services::pe_loader;
namespace sleigh_service = recode::services::sleigh;
namespace decompiler_service = recode::services::decompiler;
namespace project_loading = recode::runtime::project::loading;
namespace project_analysis = recode::runtime::project::analysis;
namespace storage_objects = recode::runtime::storage::objects;

/// Bounds committed trigger envelopes retained while automatic native analysis is waiting or running.
inline constexpr std::size_t maximum_automatic_analysis_pending_events{4096U};
/// Bounds retained payload bytes so a burst of large analysis events cannot exhaust session memory.
inline constexpr std::size_t maximum_automatic_analysis_pending_payload_bytes{32U * 1024U * 1024U};
/// Stops one automatic drain from looping forever if a producer feedback cycle does not reach quiescence.
inline constexpr std::size_t maximum_automatic_analysis_waves{8U};

/// Reports the durable files and immutable snapshot size produced by one project migration commit.
struct ProjectMigrationCommitSummary final {
    /// Revision assigned to the compact migration event after projection application.
    core::Revision revision;
    /// Canonical NDJSON snapshot length stored in the immutable object store.
    std::uint64_t snapshot_bytes{};
    /// Physical bytes used by the content-addressed immutable snapshot pack.
    std::uint64_t snapshot_stored_bytes{};
    /// Current size of the authoritative append-only event log.
    std::uint64_t events_log_bytes{};
    /// Current SQLite projection database size including active WAL/SHM sidecars.
    std::uint64_t projection_bytes{};
    /// Total immutable object-store file size.
    std::uint64_t object_store_bytes{};
    /// Total `.recode` directory size, including metadata, event log, projections, and immutable objects.
    std::uint64_t project_bytes{};
};

/// Owns one project's lifecycle, services, authoritative history, and current projection.
class ProjectSession final : public core::contracts::ICommandHandler,
                             public std::enable_shared_from_this<ProjectSession> {
public:
    /// Opens/recover one project directory and rebuilds its current projection from history.
    /// @param config Durable project configuration used to open the session.
    /// @param workers Shared worker pool used to schedule asynchronous work.
    /// @param bus Event bus shared by the project sessions.
    static core::Result<std::shared_ptr<ProjectSession>>
    open(ProjectConfig config, std::shared_ptr<workers::WorkerPool> workers, std::shared_ptr<event_bus::EventBus> bus) {
        telemetry::Span open_span{"project.open", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                  "project"};
        open_span.attribute("recode.project.id", config.id.value());
        std::error_code error;
        const auto fail_open = [&open_span, &config](std::string_view stage, const core::Error& diagnostic)
            -> core::Result<std::shared_ptr<ProjectSession>> {
            open_span.attribute("recode.project.open.failure_stage", stage);
            open_span.attribute("recode.project.id", config.id.value());
            open_span.fail(diagnostic, stage);
            telemetry::log_diagnostic(telemetry::Severity::error, "project", stage, diagnostic);
            return std::unexpected(diagnostic);
        };
        const bool directory_existed = std::filesystem::exists(config.directory, error);
        if (error) {
            auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                "Unable to inspect the project directory",
                                                "Verify that the configured project path is accessible.");
            return fail_open("inspect_directory", diagnostic);
        }
        open_span.attribute("recode.project.directory_preexisting", directory_existed);
        std::filesystem::create_directories(config.directory, error);
        if (error) {
            auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                "Unable to create the project directory",
                                                "Verify the configured project path and available disk permissions.");
            return fail_open("create_directory", diagnostic);
        }
        // Whole-project migration snapshots can exceed four GiB even though the store retains only one bounded
        // segment in memory at a time. Give project objects a finite 32 GiB ceiling and compress their independent
        // segments so replayable history does not duplicate multi-gigabyte JSON snapshots on disk.
        storage_objects::ObjectStoreOptions object_store_options;
        object_store_options.codec = storage_objects::ObjectCodec::zstd_frame;
        object_store_options.maximum_object_bytes = 32ULL * 1024ULL * 1024ULL * 1024ULL;
        auto object_store = storage_objects::ObjectStore::open(
            config.directory / "objects", object_store_options);
        if (!object_store)
            return fail_open("object_store", object_store.error());
        telemetry::Span event_log_span{"project.open.event_log", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "project"};
        auto log = event_store::AppendOnlyLog::open(config.directory / "events.log");
        if (!log) {
            event_log_span.fail(log.error().message);
            return fail_open("event_log", log.error());
        }
        event_log_span.result("opened");
        auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
            config.directory / "projection.sqlite", storage::SqliteConnectionOptions{}, *object_store, *log);
        telemetry::Span sqlite_span{"project.open.sqlite", telemetry::current_operation_id(),
                                    telemetry::SpanKind::internal, "project"};
        if (const auto opened = projection_store->open(config.id); !opened) {
            sqlite_span.fail(opened.error().message);
            return fail_open("sqlite_open", opened.error());
        }
        sqlite_span.result("opened");
        auto projection =
            std::make_shared<projections::SoftwareModelProjection>(config.id, projection_store, *object_store);
        auto session = std::shared_ptr<ProjectSession>(
            new ProjectSession(std::move(config), std::move(workers), std::move(bus), std::move(*log),
                               std::move(*object_store), std::move(projection_store), std::move(projection)));
        if (const auto registered = session->analyzer_registry_->register_analyzer(
                std::make_shared<recode::services::analyzers::EntryMaterializationAnalyzer>());
            !registered) {
            return fail_open("register_core_analyzer", registered.error());
        }
        // Recover committed project state before installing optional analyzer-trigger subscriptions.
        telemetry::Span recovery_span{"project.open.recovery", telemetry::current_operation_id(),
                                      telemetry::SpanKind::internal, "project"};
        const auto recovery = session->coordinator_.recover(session->config_.id);
        if (!recovery) {
            recovery_span.fail(recovery.error(), "projection_recovery");
            return fail_open("recovery", recovery.error());
        }
        recovery_span.attribute("recode.projection.recovery.strategy",
                                projections::projection_recovery_strategy_name(recovery->strategy));
        recovery_span.attribute("recode.projection.recovery.events_read_for_memory",
                                static_cast<std::int64_t>(recovery->events_read_for_memory));
        recovery_span.attribute("recode.projection.recovery.events_persisted_to_sqlite",
                                static_cast<std::int64_t>(recovery->events_persisted_to_sqlite));
        recovery_span.result("recovered");
        session->state_.status = ProjectStatus::open;
        session->state_.revision = session->projection_->checkpoint();
        const bool created = session->state_.revision.value == 0U;
        open_span.attribute("recode.project.open.recovery_revision",
                            static_cast<std::int64_t>(session->state_.revision.value));
        if (session->state_.revision.value == 0) {
            const auto correlation = core::CorrelationId{core::make_identifier("open", session->next_operation_++)};
            const auto created = core::events::project_created(session->config_.id, correlation);
            if (const auto committed = session->commit(std::span{&created, 1}, std::nullopt); !committed)
                return fail_open("create_initial_project_event", committed.error());
        }
        if (const auto subscribed = session->subscribe_to_automatic_analysis(); !subscribed)
            return fail_open("analysis_trigger_subscription", subscribed.error());
        open_span.attribute("recode.project.open.created", created);
        open_span.attribute("recode.project.open.revision", static_cast<std::int64_t>(session->state_.revision.value));
        open_span.result(created ? "created" : "reopened");
        telemetry::log(telemetry::Severity::info, "project", "Project session opened",
                       std::array{telemetry::Field{"recode.project.id", session->config_.id.value()},
                                  telemetry::Field{"recode.project.open.created", created},
                                  telemetry::Field{"recode.project.open.directory_preexisting", directory_existed},
                                  telemetry::Field{"recode.project.open.revision",
                                                   static_cast<std::int64_t>(session->state_.revision.value)}});
        return session;
    }

    /// Closes services and makes all later mutation requests fail.
    void close() noexcept {
        telemetry::Span span{"project.close", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "project"};
        span.attribute("recode.project.id", config_.id.value());
        std::unique_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed) {
            span.result("already_closed");
            return;
        }
        const auto previous_status = state_.status;
        state_.status = ProjectStatus::closing;
        // Keep the journal writable until an in-flight coordinator can persist its cancelled terminal marker.
        if (active_analysis_operation_)
            active_analysis_operation_->request_cancel();
        {
            // A copied in-flight callback may outlive unsubscribe, so stop its mailbox before removing the observer.
            std::scoped_lock trigger_lock(automatic_analysis_mutex_);
            automatic_analysis_stopping_ = true;
        }
        if (automatic_analysis_subscription_) {
            bus_->unsubscribe(*automatic_analysis_subscription_);
            automatic_analysis_subscription_.reset();
        }
        if (analysis_running_)
            analysis_finished_.wait(lock, [this] { return !analysis_running_; });
        if (log_)
            log_->close();
        state_.status = ProjectStatus::closed;
        span.attribute("recode.project.close.previous_status", project_status_name(previous_status));
        span.attribute("recode.project.close.revision", static_cast<std::int64_t>(state_.revision.value));
        span.result("closed");
        telemetry::log(telemetry::Severity::info, "project", "Project session closed",
                       std::array{telemetry::Field{"recode.project.id", config_.id.value()},
                                  telemetry::Field{"recode.project.close.revision",
                                                   static_cast<std::int64_t>(state_.revision.value)}});
    }

    /// Removes the weak event-bus observer if the owner releases this session without calling close.
    ~ProjectSession() {
        if (automatic_analysis_subscription_)
            bus_->unsubscribe(*automatic_analysis_subscription_);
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

    /// Reads one bounded project-history page from the durable SQLite event index.
    /// @param filter Backend-validated query, exact filters, snapshot watermark, and page boundary.
    /// @return Newest-first event metadata with a stable next sequence, or the storage diagnostic.
    [[nodiscard]] core::Result<core::events::EventHistoryPage>
    event_history_page(const core::events::EventHistoryFilter& filter) const {
        return projection_store_->event_history_page(filter);
    }

    /// Reads payload bytes only for one event selected in an existing immutable history view.
    /// @param event_id Stable event identity supplied by the selected list item.
    /// @param snapshot_sequence Maximum sequence recorded by the list view.
    /// @return Inspector detail when the item belongs to that view, or an empty optional after invalidation.
    [[nodiscard]] core::Result<std::optional<core::events::EventHistoryDetail>>
    event_history_detail(std::string_view event_id, std::uint64_t snapshot_sequence) const {
        return projection_store_->event_history_detail(event_id, snapshot_sequence);
    }

    /// Reads the complete-history kind/source/target choices without hydrating event pages.
    /// @return Sorted distinct facet values or a storage diagnostic.
    [[nodiscard]] core::Result<core::events::EventHistoryFacets> event_history_facets() const {
        return projection_store_->event_history_facets();
    }

    /// Returns the current revision-stamped project query.
    [[nodiscard]] std::shared_ptr<const core::contracts::IProjectQuery> query() const noexcept {
        return projection_;
    }

    /// Stores one normalized migration snapshot and commits a compact event that makes it replayable.
    /// @param snapshot_path Complete provider-neutral NDJSON snapshot produced before project persistence begins.
    /// @param format_id Stable migration format identity registered by a provider.
    /// @param source_name Display-safe source Program name.
    /// @param source_path Canonical file or folder path selected for migration.
    /// @param source_snapshot_id Provider identity or digest describing the exported source state.
    /// @param entity_counts_json Compact JSON object mapping normalized entity families to exact counts.
    /// @param source_metadata_json Provider-neutral source metadata retained for future readers.
    /// @return Durable revision and measured project storage totals, or a storage/event diagnostic.
    [[nodiscard]] core::Result<ProjectMigrationCommitSummary> import_migration_snapshot(
        const std::filesystem::path& snapshot_path, std::string format_id, std::string source_name,
        std::string source_path, std::string source_snapshot_id, std::string entity_counts_json,
        std::string source_metadata_json) {
        std::scoped_lock lock{mutex_};
        if (state_.status == ProjectStatus::closed || !object_store_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::project_closed, "Project migration requires an open project session"));
        telemetry::Span span{"project.migration.commit_snapshot", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        span.attribute("recode.project.id", config_.id.value());
        span.attribute("recode.migration.format_id", format_id);
        std::ifstream snapshot(snapshot_path, std::ios::binary);
        if (!snapshot)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::io_failure, "The normalized migration snapshot is not readable",
                "Verify temporary-file access and retry the migration."));
        const auto stored = object_store_->write_stream("project-migration", 1U, snapshot);
        if (!stored) {
            span.fail(stored.error(), "write_snapshot_object");
            return std::unexpected(stored.error());
        }
        span.attribute("recode.migration.snapshot_bytes",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(
                           stored->reference.byte_length, std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.migration.snapshot_stored_bytes",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(
                           stored->stored_byte_length, std::numeric_limits<std::int64_t>::max())));
        const auto correlation = core::CorrelationId{core::make_identifier("migration", next_operation_++)};
        const auto event = core::events::project_migration_imported(
            config_.id, std::move(format_id), std::move(source_name), std::move(source_path),
            std::move(source_snapshot_id), stored->reference.object_namespace, stored->reference.object_id.value(),
            stored->reference.schema_version, stored->reference.byte_length, std::move(entity_counts_json),
            std::move(source_metadata_json), correlation);
        const auto committed = commit(std::span{&event, 1U}, std::nullopt);
        if (!committed) {
            span.fail(committed.error(), "commit_migration_event");
            return std::unexpected(committed.error());
        }

        std::error_code error;
        const auto file_size = [&error](const std::filesystem::path& path) -> core::Result<std::uint64_t> {
            if (!std::filesystem::exists(path, error)) {
                if (error)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::io_failure, "Unable to inspect a project migration output file"));
                return 0U;
            }
            const auto size = std::filesystem::file_size(path, error);
            if (error)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::io_failure, "Unable to measure a project migration output file"));
            return size;
        };
        std::uint64_t projection_bytes{};
        for (const auto suffix : {"projection.sqlite", "projection.sqlite-wal", "projection.sqlite-shm"}) {
            const auto size = file_size(config_.directory / suffix);
            if (!size)
                return std::unexpected(size.error());
            projection_bytes += *size;
        }
        std::uint64_t object_store_bytes{};
        for (std::filesystem::recursive_directory_iterator iterator{config_.directory / "objects", error}, end;
             iterator != end && !error; iterator.increment(error)) {
            if (iterator->is_regular_file(error) && !error) {
                const auto size = iterator->file_size(error);
                if (!error)
                    object_store_bytes += size;
            }
        }
        if (error) {
            const auto failure = core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to measure the immutable migration object store");
            span.fail(failure, "measure_object_store");
            return std::unexpected(failure);
        }
        const auto log_bytes = file_size(config_.directory / "events.log");
        if (!log_bytes)
            return std::unexpected(log_bytes.error());
        std::uint64_t project_bytes{};
        const auto metadata_root = config_.directory.parent_path();
        for (std::filesystem::recursive_directory_iterator iterator{metadata_root, error}, end;
             iterator != end && !error; iterator.increment(error)) {
            if (iterator->is_regular_file(error) && !error) {
                const auto size = iterator->file_size(error);
                if (!error)
                    project_bytes += size;
            }
        }
        if (error) {
            const auto failure = core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to measure completed project migration storage");
            span.fail(failure, "measure_project_size");
            return std::unexpected(failure);
        }
        span.attribute("recode.project.migration.revision", static_cast<std::int64_t>(state_.revision.value));
        span.attribute("recode.project.migration.events_log_bytes", static_cast<std::int64_t>(*log_bytes));
        span.attribute("recode.project.migration.projection_bytes", static_cast<std::int64_t>(projection_bytes));
        span.attribute("recode.project.migration.object_store_bytes", static_cast<std::int64_t>(object_store_bytes));
        span.attribute("recode.project.migration.project_bytes", static_cast<std::int64_t>(project_bytes));
        span.result("snapshot_committed");
        return ProjectMigrationCommitSummary{state_.revision, stored->reference.byte_length,
                                             stored->stored_byte_length, *log_bytes, projection_bytes,
                                             object_store_bytes, project_bytes};
    }

private:
    /// Replaces snapshot variables whose storage start is superseded by a source-selected local type.
    /// @param function Immutable function snapshot copied for one decompilation request.
    /// @param overrides Process-local local-variable descriptions derived from the selected source symbol. The function
    /// changes only in this request snapshot; canonical project state remains untouched.
    static void apply_local_variable_overrides(core::FunctionSnapshot& function,
                                               std::vector<core::VariableDescription> overrides) {
        for (auto& override : overrides) {
            if (override.storage.pieces.size() != 1U)
                continue;
            const auto& selected_storage = override.storage.pieces.front();
            std::erase_if(function.variables, [&](const core::VariableDescription& existing) {
                return existing.id == override.id ||
                       (existing.storage.pieces.size() == 1U &&
                        existing.storage.pieces.front().space == selected_storage.space &&
                        existing.storage.pieces.front().offset == selected_storage.offset);
            });
            function.variables.push_back(std::move(override));
        }
    }

public:
    /// Decodes one instruction using the project-scoped decoder.
    /// @param request Address and bytes supplied to the project decoder.
    /// @return Decoded instruction or a diagnostic when the decoder is unavailable or rejects the input.
    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode_instruction(const core::contracts::DecodeRequest& request) const {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed || !decoder_)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_unavailable, "Sleigh decoder is not initialized"));
        return decoder_->decode(request);
    }

    /// Returns the processor register name for a project decoder storage range.
    /// @param space_name Address-space name to register or resolve.
    /// @param offset Register storage offset within the named address space.
    /// @param size Register storage width in bytes.
    [[nodiscard]] std::string register_name(std::string_view space_name, std::uint64_t offset,
                                            std::uint32_t size) const {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed || !decoder_)
            return {};
        return decoder_->register_name(space_name, offset, size);
    }

    /// Commits a complete canonical data-type snapshot through the event log.
    /// @param type Data type descriptor to validate, persist, or render.
    /// @param expected Expected current project revision for optimistic concurrency.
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
    /// @param type Data type descriptor to validate, persist, or render.
    /// @param file Generated data-type file binding to create, update, or remove.
    /// @param expected Expected current project revision for optimistic concurrency.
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
    /// @param file Generated data-type file binding to create, update, or remove.
    /// @param expected Expected current project revision for optimistic concurrency.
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
    /// @param type_id Stable type identity to resolve.
    /// @param expected Expected current project revision for optimistic concurrency.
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
    /// @param file_id Stable identity of the generated file to update or remove.
    /// @param expected Expected current project revision for optimistic concurrency.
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
        // Event drafts must pass through this session's coordinator so revision updates stay serialized.
        const auto commit_callback = [this](std::span<const core::events::EventDraft> drafts,
                                            std::optional<core::Revision> expected) {
            return commit_chunked(drafts, expected);
        };
        // Entry/export bodies use the decoder callback after the loader installs the project's Sleigh instance.
        const auto decode_entry_callback = [this](core::Address entry, const core::CorrelationId& correlation,
                                                  std::optional<core::Address> upper_bound) {
            return decode_entry(entry, correlation, upper_bound);
        };
        auto loaded = project_loading::PrimaryBinaryLoader::load(config_, state_, next_operation_, loader_, workers_,
                                                                 image_, decoder_, decompiler_, architecture_,
                                                                 projection_, span, object_store_, commit_callback,
                                                                 decode_entry_callback);
        // Retain the immutable image as the decompiler's base memory provider when a later migration overlay is added.
        if (loaded)
            decompiler_memory_ = image_;
        return loaded;
    }

    /// Opens the imported executable and binds saved memory to the ordinary native decompiler services.
    /// This setup is derived from the migration snapshot and deliberately commits no per-function or per-instruction
    /// events, preserving the compact migration event history.
    /// @param executable_path Project-local PE materialized from the common migration File Bytes entity.
    /// @param overlays Imported initialized memory slices that override original PE bytes.
    /// @return Preferred image base needed by listing and address rendering, or a load/architecture diagnostic.
    [[nodiscard]] core::Result<std::uint64_t> initialize_migration_decompiler(
        const std::filesystem::path& executable_path, std::vector<ProjectMemoryOverlaySegment> overlays) {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.migration.decompiler_context", operation_id,
                             telemetry::SpanKind::internal, "project"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.migration.memory_overlay_count", static_cast<std::int64_t>(overlays.size()));
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed) {
            const auto error = core::Error::make(core::DiagnosticCode::project_closed, "Project is closed");
            span.fail(error, "project_closed");
            return std::unexpected(error);
        }
        for (const auto& overlay : overlays) {
            if (overlay.start.space.name() != "ram" || overlay.bytes.empty() ||
                overlay.bytes.size() > std::numeric_limits<std::uint64_t>::max() - overlay.start.offset) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Migrated memory contains an invalid address range");
                span.fail(error, "validate_memory_overlays");
                return std::unexpected(error);
            }
        }
        core::BinaryArtifact artifact;
        artifact.id = core::ArtifactId{config_.id.value() + ".migration-image"};
        artifact.display_name = executable_path.filename().string();
        artifact.format = "PE";
        artifact.locator = executable_path.string();
        artifact.primary = true;
        auto loaded = loader_.load(artifact, config_.load_options);
        if (!loaded) {
            span.fail(loaded.error(), "parse_migrated_executable");
            return std::unexpected(loaded.error());
        }
        auto image = loader_.open(executable_path, config_.load_options);
        if (!image) {
            span.fail(image.error(), "open_migrated_memory_image");
            return std::unexpected(image.error());
        }
        std::filesystem::path specification = config_.sleigh_specification;
        if (specification.empty()) {
            const auto& language = loaded->architecture.language_id;
            // The runtime currently bundles native specifications for its supported x86 PE architectures.
            if (language == "x86:LE:64:default")
                specification = std::filesystem::path{SLEIGH_RUNTIME_SPECIFICATION_DIR} / "x86-64.sla";
            else if (language == "x86:LE:32:default")
                specification = std::filesystem::path{SLEIGH_RUNTIME_SPECIFICATION_DIR} / "x86.sla";
            else {
                const auto error = core::Error::make(
                    core::DiagnosticCode::unsupported,
                    "The migrated executable architecture has no configured Sleigh specification",
                    "Use a supported x86 PE project or provide a matching Sleigh specification.");
                span.fail(error, "select_migrated_architecture");
                return std::unexpected(error);
            }
        }
        auto decoder = sleigh_service::SleighService::open(specification, workers_);
        if (!decoder) {
            span.fail(decoder.error(), "open_migrated_decoder");
            return std::unexpected(decoder.error());
        }
        auto layered_memory = std::make_shared<detail::LayeredMemoryProvider>(*image, std::move(overlays));
        image_ = std::move(*image);
        decoder_ = std::move(*decoder);
        architecture_ = std::make_shared<core::ArchitectureDescription>(loaded->architecture);
        decompiler_memory_ = std::move(layered_memory);
        decompiler_ = std::make_shared<decompiler_service::DecompilerService>(specification, projection_,
                                                                              decompiler_memory_, workers_);
        config_.sleigh_specification = specification;
        span.attribute("recode.sleigh.language_id", architecture_->language_id);
        span.attribute("recode.sleigh.sla_filename", specification.filename().string());
        span.result("ready");
        return loaded->details.image_base;
    }

    /// Starts analysis with the established complete native profile.
    [[nodiscard]] core::Result<AnalysisSummary> analyze() {
        return analyze_impl(std::nullopt);
    }

    /// Starts analysis with one caller-selected analyzer option profile.
    /// @param options Options that configure how this operation runs.
    [[nodiscard]] core::Result<AnalysisSummary> analyze(legacy::AnalysisOptions options) {
        return analyze_impl(std::move(options));
    }

    /// Runs the selected analyzer profile while forwarding best-effort progress to its RPC owner.
    /// @param options Effective native analyzer settings selected by the caller.
    /// @param progress_handler Callback for bounded analyzer and project-publication snapshots.
    [[nodiscard]] core::Result<AnalysisSummary>
    analyze(legacy::AnalysisOptions options, legacy::AnalysisProgressHandler progress_handler) {
        return analyze_impl(std::move(options), std::nullopt, true, std::move(progress_handler));
    }

    /// Runs the project analysis lifecycle and commits the selected analyzer results.
    /// @param selected_options Optional compatibility-profile settings selected by the caller.
    /// @param trigger_batch Optional new-event batch for native-only incremental scheduling.
    /// @param include_legacy_profile Whether this run also executes compatibility analyzers.
    /// @param progress_handler Best-effort observer for manual RPC analysis progress.
    [[nodiscard]] core::Result<AnalysisSummary>
    analyze_impl(std::optional<legacy::AnalysisOptions> selected_options,
                 std::optional<core::events::EventBatch> trigger_batch = std::nullopt,
                 bool include_legacy_profile = true,
                 legacy::AnalysisProgressHandler progress_handler = {}) {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.analysis", operation_id, telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.program.id", config_.id.value());
        std::unique_lock lock(mutex_);
        // The coordinator releases this mutex during native and legacy analysis, so one lifecycle status prevents a
        // second run from racing publication against the first run's pinned inputs.
        if (state_.status == ProjectStatus::analyzing) {
            const auto error = core::Error::make(
                core::DiagnosticCode::conflict, "Another project analysis run is still active",
                "Wait for the current analysis run to finish before starting another run.");
            span.fail(error, "analysis_already_active");
            return std::unexpected(error);
        }
        if (state_.status == ProjectStatus::closing || state_.status == ProjectStatus::closed) {
            const auto error = core::Error::make(core::DiagnosticCode::project_closed,
                                                 "Project is closing or closed",
                                                 "Open the project again before starting analysis.");
            span.fail(error, "project_closing");
            return std::unexpected(error);
        }
        {
            const std::scoped_lock trigger_lock(automatic_analysis_mutex_);
            span.attribute("recode.analysis.automatic_scheduler.enabled", automatic_analysis_enabled_);
        }
        // The coordinator borrows this callback so every analysis mutation uses the session commit lane.
        const auto commit_callback = [this, &lock](std::span<const core::events::EventDraft> drafts,
                                                   std::optional<core::Revision> expected) {
            // The terminal-state guard can run during exception unwinding after analyzer work released this lane.
            if (!lock.owns_lock())
                lock.lock();
            return commit_chunked(drafts, expected);
        };
        const auto unlock_commit_lane = [&lock] {
            if (lock.owns_lock())
                lock.unlock();
        };
        const auto relock_commit_lane = [&lock] {
            if (!lock.owns_lock())
                lock.lock();
        };
        auto operation = std::make_shared<core::contracts::OperationControl>();
        active_analysis_operation_ = operation;
        analysis_running_ = true;
        core::Result<AnalysisSummary> result = std::unexpected(
            core::Error::make(core::DiagnosticCode::unknown, "Analysis coordinator did not return a result"));
        try {
            result = project_analysis::AnalysisCoordinator::run(
                config_, state_, next_operation_, *log_, scheduler_, architecture_, projection_, image_, decoder_,
                std::move(selected_options), operation_id, span, unlock_commit_lane, relock_commit_lane,
                commit_callback, std::move(trigger_batch), include_legacy_profile, 0U, operation,
                std::move(progress_handler), object_store_);
        } catch (const std::exception& error) {
            if (!lock.owns_lock())
                lock.lock();
            span.exception("std.exception", error.what());
            result = std::unexpected(core::Error::make(
                core::DiagnosticCode::unknown, "Analysis coordinator raised an exception",
                std::string{error.what()}.substr(0U, 512U)));
        } catch (...) {
            if (!lock.owns_lock())
                lock.lock();
            span.exception("unknown", "Analysis coordinator raised a non-standard exception");
            result = std::unexpected(
                core::Error::make(core::DiagnosticCode::unknown, "Analysis coordinator raised a non-standard exception"));
        }
        analysis_running_ = false;
        active_analysis_operation_.reset();
        analysis_finished_.notify_all();
        // A failed attempt is retryable once the coordinator has returned and this caller again owns the session lane.
        if (!result && state_.status == ProjectStatus::analyzing)
            state_.status = ProjectStatus::ready;
        bool automatic_analysis_activated{};
        bool automatic_analysis_enabled_after_run{};
        if (include_legacy_profile && result) {
            // Do not schedule load deltas while the user's first full profile is still publishing its own changes.
            std::scoped_lock trigger_lock(automatic_analysis_mutex_);
            if (!automatic_analysis_stopping_ && !automatic_analysis_enabled_) {
                automatic_analysis_enabled_ = true;
                automatic_analysis_activated = true;
            }
            automatic_analysis_enabled_after_run = automatic_analysis_enabled_;
        } else {
            const std::scoped_lock trigger_lock(automatic_analysis_mutex_);
            automatic_analysis_enabled_after_run = automatic_analysis_enabled_;
        }
        span.attribute("recode.analysis.automatic_scheduler.enabled_after_run", automatic_analysis_enabled_after_run);
        if (automatic_analysis_activated)
            telemetry::log(telemetry::Severity::info, "analysis",
                           "Automatic native delta analysis enabled after explicit analysis completed",
                           std::array{telemetry::Field{"recode.program.id", config_.id.value()}});
        // A manual pass may have overlapped a queued delta and caused that worker to defer its retained trigger batch.
        if (include_legacy_profile)
            schedule_pending_automatic_analysis();
        return result;
    }
    /// Prepares native decompilation for one function key and uses an imported snapshot when no native row exists.
    /// The request captures one immutable query revision and may outlive this method after worker admission.
    /// @param function Stable function identity whose entry point must resolve in the query or imported fallback.
    /// @param priority Scheduling priority assigned to the work.
    /// @param wait_for_capacity Whether this caller waits for bounded queue capacity.
    /// @param local_variable_overrides Function-scoped local type selections applied only to this request.
    /// @param signature_override Optional ABI snapshot preserving the inferred prototype during local type edits.
    /// @param imported_function Fallback snapshot for a migration entity not represented by per-function events.
    /// @return Queued work, or a failed task when the query, function, or native context is unavailable.
    /// @throws std::exception if worker admission throws before returning a task.
    [[nodiscard]] core::contracts::Task<core::Result<core::Decompilation>>
    decompile(core::FunctionKey function,
              core::contracts::WorkPriority priority = core::contracts::WorkPriority::interactive,
              bool wait_for_capacity = false,
              std::vector<core::VariableDescription> local_variable_overrides = {},
              std::optional<core::FunctionSignature> signature_override = std::nullopt,
              std::optional<core::FunctionSnapshot> imported_function = std::nullopt) {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.decompile.prepare", operation_id, telemetry::SpanKind::internal, "project"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.function.address", core::format_address(function.entry));
        span.attribute("recode.function.address_space", function.entry.space.name());
        span.attribute("recode.function.address_offset_hex", std::format("0x{:x}", function.entry.offset));
        span.attribute("recode.decompile.priority",
                       priority == core::contracts::WorkPriority::interactive ? "interactive"
                       : priority == core::contracts::WorkPriority::analysis  ? "analysis"
                                                                              : "background");
        span.attribute("recode.decompile.wait_for_capacity", wait_for_capacity);
        span.attribute("recode.decompile.signature_override", signature_override.has_value());
        // Capture the function and every later provider lookup from one revision so queued work cannot mix rows from
        // a later publication with the root snapshot selected here.
        const auto query_snapshot = projection_->pinned_snapshot();
        if (!query_snapshot) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "No immutable project query is available for decompilation");
            span.fail(error, "prepare_snapshot");
            return submit_error<core::Result<core::Decompilation>>(error);
        }
        const auto read_revision = query_snapshot->current_revision();
        auto current = query_snapshot->function_at(function.entry);
        // Migration snapshots live in the provider-neutral entity projection instead of one event per function.
        // RPC source materialization passes its selected immutable snapshot through this fallback.
        if (!current && imported_function && config_.primary_artifact.format != "PE")
            current = std::move(imported_function);
        if (!current || !decompiler_) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "No decoded function/decompiler is available");
            span.fail(error, "prepare_snapshot");
            return submit_error<core::Result<core::Decompilation>>(error);
        }
        if (signature_override)
            current->signature = std::move(signature_override);
        core::contracts::DecompileRequest request;
        request.function = *current;
        apply_local_variable_overrides(request.function, std::move(local_variable_overrides));
        request.read_revision = read_revision;
        request.providers =
            core::contracts::ProviderContext{std::static_pointer_cast<const core::contracts::IPCodeDecoder>(decoder_),
                                             decompiler_memory_ ? decompiler_memory_ : image_, query_snapshot,
                                             architecture_};
        auto operation = std::make_shared<core::contracts::OperationControl>();
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.function.id", current->key.entity.value());
        span.attribute("recode.function.address", core::format_address(current->key.entry));
        span.attribute("recode.decompile.route", "direct_function_snapshot");
        try {
            auto task = decompiler_->decompile(std::move(request),
                                               core::contracts::OperationContext{config_.id, read_revision,
                                                                                 operation->cancellation(), operation,
                                                                                 operation_id},
                                               priority, wait_for_capacity);
            // The service returns a task only after the worker accepts it, so this result names admission accurately.
            span.result("queued");
            return task;
        } catch (const std::exception& error) {
            span.exception("std.exception", error.what());
            throw;
        } catch (...) {
            span.exception("unknown", "Decompilation submission threw a non-standard exception");
            throw;
        }
    }

    /// Queues decompilation for one complete function snapshot while preferring any newer canonical project row.
    /// @param function Immutable function snapshot selected by the project or imported migration projection.
    /// @param priority Scheduling class assigned to the native decompilation.
    /// @param wait_for_capacity Whether submission waits for bounded worker-queue capacity.
    /// @param local_variable_overrides Function-scoped local type selections applied only to this native request.
    /// @param signature_override Optional ABI snapshot that preserves an inferred prototype during local type edits.
    /// @return A queued decompilation task, or a failed task when the snapshot or native services are unavailable.
    [[nodiscard]] core::contracts::Task<core::Result<core::Decompilation>>
    decompile(core::FunctionSnapshot function,
              core::contracts::WorkPriority priority = core::contracts::WorkPriority::interactive,
              bool wait_for_capacity = false,
              std::vector<core::VariableDescription> local_variable_overrides = {},
              std::optional<core::FunctionSignature> signature_override = std::nullopt) {
        auto key = function.key;
        return decompile(std::move(key), priority, wait_for_capacity, std::move(local_variable_overrides),
                         std::move(signature_override), std::move(function));
    }

    /// Decompiles function snapshots in bounded worker-pool waves and preserves their input order.
    /// Each consumer span is valid only during its callback, so no project-sized result vector is retained.
    /// @param functions Immutable function snapshots to decompile as one batch.
    /// @param consume_wave Callback receiving the first input index and one bounded result span.
    /// @return Success after all waves are consumed, or a submission, worker, or consumer diagnostic.
    [[nodiscard]] core::Result<void> decompile_batch(std::span<const core::FunctionSnapshot> functions,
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
        std::array<std::size_t, 4> status_counts{};
        std::size_t returned_error_count{};
        std::size_t task_exception_count{};
        std::size_t submission_exception_count{};
        std::size_t consumer_failure_count{};
        double consume_wave_duration_ms{};
        std::uint64_t aggregate_c_output_bytes{};
        std::uint64_t aggregate_high_pcode_bytes{};
        std::uint64_t aggregate_control_flow_bytes{};
        std::uint64_t aggregate_instruction_count{};
        std::uint64_t aggregate_markup_node_count{};
        std::uint64_t aggregate_warning_record_count{};
        std::uint64_t aggregate_warning_comment_count{};
        std::uint64_t aggregate_error_count{};
        std::size_t functions_with_warnings{};
        std::size_t functions_with_errors{};
        std::uint64_t maximum_function_c_output_bytes{};
        bool aggregate_size_saturated{};
        const auto add_saturated = [&aggregate_size_saturated](std::uint64_t& total, std::uint64_t increment) {
            if (increment > std::numeric_limits<std::uint64_t>::max() - total) {
                total = std::numeric_limits<std::uint64_t>::max();
                aggregate_size_saturated = true;
            } else {
                total += increment;
            }
        };
        std::string failure_stage{"none"};
        const auto status_index = [](core::DecompilationStatus status) {
            switch (status) {
                case core::DecompilationStatus::complete:
                    return 0U;
                case core::DecompilationStatus::timeout:
                    return 1U;
                case core::DecompilationStatus::cancelled:
                    return 2U;
                case core::DecompilationStatus::failed:
                    return 3U;
            }
            return 3U;
        };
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
                    ++submission_exception_count;
                    failure_stage = "submission_exception";
                    break;
                } catch (...) {
                    submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Batch decompilation could not queue a worker task");
                    ++submission_exception_count;
                    failure_stage = "submission_exception";
                    break;
                }
            }
            std::vector<core::Result<core::Decompilation>> wave_results;
            wave_results.reserve(tasks.size());
            for (const auto& task : tasks) {
                try {
                    auto result = task.get();
                    if (!result) {
                        ++returned_error_count;
                        if (failure_stage == "none")
                            failure_stage = "task_returned_error";
                    }
                    if (!result && !submission_error)
                        submission_error = result.error();
                    wave_results.push_back(std::move(result));
                } catch (const std::exception& error) {
                    ++task_exception_count;
                    if (failure_stage == "none")
                        failure_stage = "task_exception";
                    if (!submission_error)
                        submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable, error.what());
                    wave_results.push_back(std::unexpected(*submission_error));
                } catch (...) {
                    ++task_exception_count;
                    if (failure_stage == "none")
                        failure_stage = "task_exception";
                    if (!submission_error)
                        submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                             "Batch decompilation worker raised an unknown exception");
                    wave_results.push_back(std::unexpected(*submission_error));
                }
            }
            // Shared futures retain their results until destruction, so release them before conversion/output work.
            tasks.clear();
            if (submission_error) {
                span.attribute("recode.decompiler.batch.failure_stage", failure_stage);
                span.attribute("recode.decompiler.batch.returned_error_count",
                               static_cast<std::int64_t>(returned_error_count));
                span.attribute("recode.decompiler.batch.task_exception_count",
                               static_cast<std::int64_t>(task_exception_count));
                span.attribute("recode.decompiler.batch.submission_exception_count",
                               static_cast<std::int64_t>(submission_exception_count));
                span.fail(*submission_error, failure_stage);
                return std::unexpected(std::move(*submission_error));
            }
            std::vector<core::Decompilation> completed_wave;
            completed_wave.reserve(wave_results.size());
            for (auto& result : wave_results) {
                completed_wave.push_back(std::move(*result));
                const auto& decompilation = completed_wave.back();
                ++status_counts[status_index(decompilation.status)];
                add_saturated(aggregate_c_output_bytes, decompilation.c_source.size());
                add_saturated(aggregate_high_pcode_bytes, decompilation.high_pcode.size());
                add_saturated(aggregate_control_flow_bytes, decompilation.control_flow_text.size());
                add_saturated(aggregate_instruction_count, decompilation.raw_instructions.size());
                add_saturated(aggregate_markup_node_count, decompilation.markup_nodes.size());
                add_saturated(aggregate_warning_record_count, decompilation.output_warning_record_count);
                add_saturated(aggregate_warning_comment_count, decompilation.output_warning_comment_count);
                add_saturated(aggregate_error_count, decompilation.output_error_count);
                maximum_function_c_output_bytes =
                    std::max<std::uint64_t>(maximum_function_c_output_bytes, decompilation.c_source.size());
                functions_with_warnings += static_cast<std::size_t>(decompilation.output_warning_comment_count != 0U);
                functions_with_errors += static_cast<std::size_t>(decompilation.output_error_count != 0U);
                if (decompilation.status != core::DecompilationStatus::complete)
                    ++non_complete_count;
            }
            const auto consume_started_at = std::chrono::steady_clock::now();
            auto consumed = consume_wave(offset, completed_wave);
            consume_wave_duration_ms +=
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - consume_started_at)
                    .count();
            if (!consumed) {
                ++consumer_failure_count;
                failure_stage = "consume_wave";
                span.attribute("recode.decompiler.batch.failure_stage", failure_stage);
                span.fail(consumed.error(), failure_stage);
                return std::unexpected(consumed.error());
            }
        }
        span.attribute("recode.decompiler.batch_completed_count", static_cast<std::int64_t>(functions.size()));
        span.attribute("recode.decompiler.batch_non_complete_count", static_cast<std::int64_t>(non_complete_count));
        span.attribute("recode.decompiler.batch_status.complete_count", static_cast<std::int64_t>(status_counts[0]));
        span.attribute("recode.decompiler.batch_status.timeout_count", static_cast<std::int64_t>(status_counts[1]));
        span.attribute("recode.decompiler.batch_status.cancelled_count", static_cast<std::int64_t>(status_counts[2]));
        span.attribute("recode.decompiler.batch_status.failed_count", static_cast<std::int64_t>(status_counts[3]));
        span.attribute("recode.decompiler.batch.returned_error_count",
                       static_cast<std::int64_t>(returned_error_count));
        span.attribute("recode.decompiler.batch.task_exception_count",
                       static_cast<std::int64_t>(task_exception_count));
        span.attribute("recode.decompiler.batch.submission_exception_count",
                       static_cast<std::int64_t>(submission_exception_count));
        span.attribute("recode.decompiler.batch.consumer_failure_count",
                       static_cast<std::int64_t>(consumer_failure_count));
        span.attribute("recode.decompiler.batch.consume_wave_duration_ms", consume_wave_duration_ms);
        span.attribute("recode.decompiler.batch.aggregate_c_output_bytes",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_c_output_bytes,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_high_pcode_bytes",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_high_pcode_bytes,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_control_flow_bytes",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_control_flow_bytes,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_instruction_count",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_instruction_count,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_markup_node_count",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_markup_node_count,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_warning_record_count",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_warning_record_count,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_warning_comment_count",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_warning_comment_count,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_error_count",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_error_count,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.functions_with_warnings",
                       static_cast<std::int64_t>(functions_with_warnings));
        span.attribute("recode.decompiler.batch.functions_with_errors",
                       static_cast<std::int64_t>(functions_with_errors));
        span.attribute("recode.decompiler.batch.maximum_function_c_output_bytes",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(maximum_function_c_output_bytes,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_size_saturated", aggregate_size_saturated);
        span.result(non_complete_count == 0 ? "completed" : "completed_with_non_complete_results");
        telemetry::log(
            telemetry::Severity::info, "decompiler", "Function decompilation batch returned all function results",
            std::array{
                telemetry::Field{"recode.decompiler.batch_function_count", static_cast<std::int64_t>(functions.size())},
                telemetry::Field{"recode.decompiler.batch_wave_size", static_cast<std::int64_t>(wave_size)},
                telemetry::Field{"recode.decompiler.batch_non_complete_count",
                                 static_cast<std::int64_t>(non_complete_count)},
                telemetry::Field{"recode.decompiler.batch_status.complete_count",
                                 static_cast<std::int64_t>(status_counts[0])},
                telemetry::Field{"recode.decompiler.batch_status.timeout_count",
                                 static_cast<std::int64_t>(status_counts[1])},
                telemetry::Field{"recode.decompiler.batch_status.cancelled_count",
                                 static_cast<std::int64_t>(status_counts[2])},
                telemetry::Field{"recode.decompiler.batch_status.failed_count",
                                 static_cast<std::int64_t>(status_counts[3])},
                telemetry::Field{"recode.decompiler.batch.consume_wave_duration_ms", consume_wave_duration_ms},
                telemetry::Field{"recode.decompiler.batch.aggregate_c_output_bytes",
                                 static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_c_output_bytes,
                                                                                   std::numeric_limits<std::int64_t>::max()))},
                telemetry::Field{"recode.decompiler.batch.aggregate_warning_comment_count",
                                 static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_warning_comment_count,
                                                                                   std::numeric_limits<std::int64_t>::max()))},
                telemetry::Field{"recode.decompiler.batch.aggregate_error_count",
                                 static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_error_count,
                                                                                   std::numeric_limits<std::int64_t>::max()))},
                telemetry::Field{"recode.decompiler.batch.functions_with_warnings",
                                 static_cast<std::int64_t>(functions_with_warnings)},
                telemetry::Field{"recode.decompiler.batch.functions_with_errors",
                                 static_cast<std::int64_t>(functions_with_errors)}});
        return {};
    }

    /// Executes the command contract through the same project commit lane used by facade calls.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle(const core::contracts::CommandRequest& request) override {
        telemetry::Span span{"command.handle", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "project"};
        const auto command_kind = core::contracts::command_kind_name(request.payload);
        span.attribute("recode.project.id", request.project.value());
        span.attribute("recode.command.id", request.id.value());
        span.attribute("recode.command.correlation_id", request.correlation.value());
        span.attribute("recode.command.kind", command_kind);
        span.attribute("recode.command.execution_mode",
                       request.mode == core::contracts::ExecutionMode::queued ? "queued" : "inline");
        span.attribute("recode.command.priority",
                       request.priority == core::contracts::WorkPriority::interactive ? "interactive"
                       : request.priority == core::contracts::WorkPriority::analysis  ? "analysis"
                                                                                      : "background");
        if (request.causation)
            span.attribute("recode.command.causation_id", request.causation->value());
        if (request.expected_revision)
            span.attribute("recode.command.expected_revision",
                           static_cast<std::int64_t>(request.expected_revision->value));
        try {
            auto response = std::visit([&](const auto& command) { return handle_command(command, request); },
                                       request.payload);
            if (!response) {
                span.fail(response.error(), "command_execution");
                telemetry::log_diagnostic(telemetry::Severity::warning, "project", "command_execution",
                                          response.error());
                return std::unexpected(response.error());
            }
            const auto status = core::contracts::command_status_name(response->status);
            span.attribute("recode.command.status", status);
            span.attribute("recode.command.appended_event_count",
                           static_cast<std::int64_t>(response->appended_events.size()));
            span.attribute("recode.command.diagnostic_count", static_cast<std::int64_t>(response->diagnostics.size()));
            if (response->committed_revision)
                span.attribute("recode.command.committed_revision",
                               static_cast<std::int64_t>(response->committed_revision->value));
            span.result(status);
            const auto severity = response->status == core::contracts::CommandStatus::failed ||
                                          response->status == core::contracts::CommandStatus::rejected
                                      ? telemetry::Severity::warning
                                  : response->appended_events.empty() ? telemetry::Severity::debug
                                                                      : telemetry::Severity::info;
            std::vector<telemetry::Field> completion_fields{
                telemetry::Field{"recode.project.id", request.project.value()},
                telemetry::Field{"recode.command.id", request.id.value()},
                telemetry::Field{"recode.command.kind", std::string{command_kind}},
                telemetry::Field{"recode.command.execution_mode",
                                 std::string{request.mode == core::contracts::ExecutionMode::queued ? "queued"
                                                                                                    : "inline"}},
                telemetry::Field{"recode.command.status", std::string{status}},
                telemetry::Field{"recode.command.appended_event_count",
                                 static_cast<std::int64_t>(response->appended_events.size())},
                telemetry::Field{"recode.command.diagnostic_count",
                                 static_cast<std::int64_t>(response->diagnostics.size())}};
            if (response->committed_revision)
                completion_fields.emplace_back(telemetry::Field{
                    "recode.command.committed_revision", static_cast<std::int64_t>(response->committed_revision->value)});
            telemetry::log(severity, "project", "Typed project command completed", completion_fields);
            return response;
        } catch (const std::exception& error) {
            span.exception("std.exception", error.what());
            throw;
        } catch (...) {
            span.exception("unknown", "Typed command handler threw a non-standard exception");
            throw;
        }
    }

private:
    /// Constructs a session from already-open infrastructure components.
    /// @param config Durable project configuration used to open the session.
    /// @param workers Shared worker pool used to schedule asynchronous work.
    /// @param bus Event bus shared by the project sessions.
    /// @param log Append-only event log that persists project changes.
    /// @param object_store Immutable project objects referenced by durable listing chunk events.
    /// @param projection_store SQLite projection store used by the project commit coordinator.
    /// @param projection Projection that receives committed event state.
    ProjectSession(ProjectConfig config, std::shared_ptr<workers::WorkerPool> workers,
                   std::shared_ptr<event_bus::EventBus> bus, std::shared_ptr<event_store::AppendOnlyLog> log,
                   std::shared_ptr<storage_objects::ObjectStore> object_store,
                   std::shared_ptr<storage::SqliteProjectionStore> projection_store,
                   std::shared_ptr<projections::SoftwareModelProjection> projection)
        : config_(std::move(config)), workers_(std::move(workers)), bus_(std::move(bus)), log_(std::move(log)),
          object_store_(std::move(object_store)), projection_store_(std::move(projection_store)),
          projection_(std::move(projection)),
          coordinator_(log_, projection_, projection_store_, bus_),
          analyzer_registry_(std::make_shared<recode::runtime::analysis::AnalyzerRegistry>()),
          scheduler_(analyzer_registry_, workers_) {
        automatic_analysis_enabled_ = config_.automatic_analysis_enabled;
    }

    /// Builds the stable event trigger index and subscribes only after recovery and migration have completed.
    /// @return Success after the project-scoped subscription is installed, or the registry validation error.
    [[nodiscard]] core::Result<void> subscribe_to_automatic_analysis() {
        telemetry::Span span{"project.analysis.trigger_subscription", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.program.id", config_.id.value());
        const auto ordered = analyzer_registry_->ordered();
        // A broken prerequisite graph must keep the session from opening with silent or partial automatic coverage.
        if (!ordered) {
            span.fail("Automatic analysis trigger registry is invalid");
            return std::unexpected(ordered.error());
        }
        for (const auto& analyzer : *ordered)
            automatic_analysis_trigger_index_.add(analyzer.descriptor);

        // The event bus retains only a weak capture so a subscriber cannot keep a closed project alive.
        const std::weak_ptr<ProjectSession> weak_session = weak_from_this();
        automatic_analysis_subscription_ = bus_->subscribe(
            config_.id, [weak_session](const core::events::EventEnvelope& event) {
                if (const auto session = weak_session.lock())
                    session->accept_automatic_analysis_event(event);
            });
        span.attribute("recode.analysis.automatic_scheduler.enabled", automatic_analysis_enabled_);
        span.result(automatic_analysis_enabled_ ? "enabled" : "deferred_until_explicit_analysis");
        return {};
    }

    /// Coalesces a newly committed envelope into the bounded automatic-analysis mailbox.
    /// @param event One committed event envelope delivered after durable append and projection application.
    void accept_automatic_analysis_event(const core::events::EventEnvelope& event) {
        bool trigger_overflow{};
        {
            std::scoped_lock lock(automatic_analysis_mutex_);
            // Unsubscribe cannot retract callbacks already copied for delivery, so close wins at the mailbox boundary.
            if (automatic_analysis_stopping_ || !automatic_analysis_enabled_)
                return;

            // Project commits are serialized, so the global sequence is a compact at-least-once delivery cursor.
            if (event.global_sequence > automatic_analysis_last_seen_sequence_) {
                automatic_analysis_last_seen_sequence_ = event.global_sequence;
                if (!automatic_analysis_trigger_index_.triggered(std::span{&event, 1U}).empty()) {
                    automatic_analysis_last_trigger_sequence_ = event.global_sequence;
                    const auto event_payload_size = event.payload.size();
                    if (automatic_analysis_pending_events_.size() < maximum_automatic_analysis_pending_events &&
                        event_payload_size <= maximum_automatic_analysis_pending_payload_bytes -
                                                  automatic_analysis_pending_payload_bytes_) {
                        automatic_analysis_pending_events_.push_back(event);
                        automatic_analysis_pending_payload_bytes_ += event_payload_size;
                    } else {
                        // A full-history native refresh is safer than silently dropping a causative trigger.
                        automatic_analysis_pending_events_.clear();
                        automatic_analysis_pending_payload_bytes_ = 0U;
                        automatic_analysis_full_refresh_required_ = true;
                        trigger_overflow = true;
                    }
                }
            }
        }
        if (trigger_overflow)
            telemetry::log(telemetry::Severity::warning, "analysis",
                           "Automatic analysis trigger mailbox overflowed; a full native refresh was retained",
                           std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                      telemetry::Field{"recode.analysis.pending_event_limit",
                                                       static_cast<std::int64_t>(
                                                           maximum_automatic_analysis_pending_events)}});
        schedule_pending_automatic_analysis();
    }

    /// Submits at most one mailbox drain without blocking the project commit lane.
    void schedule_pending_automatic_analysis() {
        std::uint64_t submission_sequence{};
        {
            std::scoped_lock lock(automatic_analysis_mutex_);
            // Only one job owns draining; arrivals during that job stay in the mailbox for its next wave.
            if (automatic_analysis_stopping_ || automatic_analysis_worker_scheduled_ ||
                (automatic_analysis_pending_events_.empty() && !automatic_analysis_full_refresh_required_))
                return;
            automatic_analysis_worker_scheduled_ = true;
            submission_sequence = automatic_analysis_last_seen_sequence_;
        }

        // The bounded deferred lane absorbs ordinary queue saturation without blocking the event callback; if both
        // lanes reject work, a later event or manual analysis completion retries the retained mailbox.
        const std::weak_ptr<ProjectSession> weak_session = weak_from_this();
        auto submitted = workers_->submit(
            config_.id, core::contracts::WorkPriority::background,
            [weak_session](core::contracts::CancellationToken cancellation) {
                if (const auto session = weak_session.lock())
                    session->run_automatic_analysis_waves(cancellation);
            },
            telemetry::capture_context(), false, true);
        if (!submitted) {
            bool retry_after_concurrent_delivery{};
            {
                std::scoped_lock lock(automatic_analysis_mutex_);
                automatic_analysis_worker_scheduled_ = false;
                retry_after_concurrent_delivery =
                    !automatic_analysis_stopping_ &&
                    automatic_analysis_last_seen_sequence_ > submission_sequence &&
                    (!automatic_analysis_pending_events_.empty() || automatic_analysis_full_refresh_required_);
            }
            telemetry::log(telemetry::Severity::warning, "analysis",
                           "Automatic analysis was deferred by worker queue backpressure",
                           std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                      telemetry::Field{"recode.error.code",
                                                       static_cast<std::int64_t>(submitted.error().code)}});
            // A new commit that arrived while the bounded queue rejected this submission is a fresh retry signal.
            if (retry_after_concurrent_delivery)
                schedule_pending_automatic_analysis();
        }
    }

    /// Drains bounded delta waves until no registered analyzer matches a newly committed event.
    /// @param cancellation Worker-pool cancellation token checked between complete analysis waves.
    void run_automatic_analysis_waves(core::contracts::CancellationToken cancellation) {
        const auto operation_id = telemetry::make_operation_id();
        telemetry::Span span{"project.analysis.post_commit_delta", operation_id, telemetry::SpanKind::internal,
                             "analysis"};
        span.attribute("recode.program.id", config_.id.value());
        std::size_t completed_waves{};

        while (completed_waves < maximum_automatic_analysis_waves) {
            if (cancellation.stop_requested()) {
                // Do not consume a pending delta after pool shutdown; close owns final cleanup of this session.
                std::scoped_lock lock(automatic_analysis_mutex_);
                automatic_analysis_worker_scheduled_ = false;
                span.result("cancelled_between_waves");
                return;
            }

            core::events::EventBatch batch;
            bool full_refresh{};
            std::uint64_t drained_through_trigger_sequence{};
            {
                std::scoped_lock lock(automatic_analysis_mutex_);
                if (automatic_analysis_stopping_) {
                    automatic_analysis_worker_scheduled_ = false;
                    span.result("session_closing");
                    return;
                }
                if (automatic_analysis_pending_events_.empty() && !automatic_analysis_full_refresh_required_) {
                    automatic_analysis_worker_scheduled_ = false;
                    span.attribute("recode.analysis.wave_count", static_cast<std::int64_t>(completed_waves));
                    span.result("quiescent");
                    return;
                }
                full_refresh = std::exchange(automatic_analysis_full_refresh_required_, false);
                if (full_refresh) {
                    // The full-history refresh subsumes every queued envelope and avoids an unbounded retained batch.
                    automatic_analysis_pending_events_.clear();
                    automatic_analysis_pending_payload_bytes_ = 0U;
                } else {
                    batch.events.swap(automatic_analysis_pending_events_);
                    automatic_analysis_pending_payload_bytes_ = 0U;
                }
                drained_through_trigger_sequence = automatic_analysis_last_trigger_sequence_;
            }

            span.attribute("recode.analysis.wave.event_count", static_cast<std::int64_t>(batch.events.size()));
            auto trigger_batch = full_refresh ? std::optional<core::events::EventBatch>{}
                                              : std::optional<core::events::EventBatch>{batch};
            auto result = analyze_impl(std::nullopt, std::move(trigger_batch), false);
            if (!result) {
                bool retry_after_newer_triggers{};
                {
                    std::scoped_lock lock(automatic_analysis_mutex_);
                    if (full_refresh) {
                        automatic_analysis_full_refresh_required_ = true;
                        automatic_analysis_pending_events_.clear();
                        automatic_analysis_pending_payload_bytes_ = 0U;
                    } else {
                        std::size_t restored_payload_bytes{};
                        for (const auto& event : batch.events)
                            restored_payload_bytes += event.payload.size();
                        if (automatic_analysis_pending_events_.size() + batch.events.size() <=
                                maximum_automatic_analysis_pending_events &&
                            restored_payload_bytes <= maximum_automatic_analysis_pending_payload_bytes -
                                                          automatic_analysis_pending_payload_bytes_) {
                            // Put the failed earlier wave before newer arrivals to retain causal event order.
                            automatic_analysis_pending_events_.insert(automatic_analysis_pending_events_.begin(),
                                                                      std::make_move_iterator(batch.events.begin()),
                                                                      std::make_move_iterator(batch.events.end()));
                            automatic_analysis_pending_payload_bytes_ += restored_payload_bytes;
                        } else {
                            automatic_analysis_pending_events_.clear();
                            automatic_analysis_pending_payload_bytes_ = 0U;
                            automatic_analysis_full_refresh_required_ = true;
                        }
                    }
                    // Retry once when a newer causative commit arrived during this failed wave; otherwise leave the
                    // failed trigger retained for the next external/manual retry instead of spinning on one error.
                    retry_after_newer_triggers =
                        automatic_analysis_last_trigger_sequence_ > drained_through_trigger_sequence;
                    automatic_analysis_worker_scheduled_ = false;
                }
                span.fail(result.error(), "delta_wave");
                telemetry::log(telemetry::Severity::warning, "analysis",
                               "Automatic analysis wave failed and its trigger batch was retained",
                               std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                          telemetry::Field{"recode.error.code",
                                                           static_cast<std::int64_t>(result.error().code)},
                                          telemetry::Field{"recode.analysis.wave_index",
                                                           static_cast<std::int64_t>(completed_waves)}});
                if (retry_after_newer_triggers)
                    schedule_pending_automatic_analysis();
                return;
            }
            ++completed_waves;
        }

        bool pending_work{};
        {
            std::scoped_lock lock(automatic_analysis_mutex_);
            automatic_analysis_worker_scheduled_ = false;
            pending_work = !automatic_analysis_pending_events_.empty() || automatic_analysis_full_refresh_required_;
        }
        span.attribute("recode.analysis.wave_count", static_cast<std::int64_t>(completed_waves));
        span.attribute("recode.analysis.pending_after_wave_limit", pending_work);
        if (pending_work)
            telemetry::log(telemetry::Severity::warning, "analysis",
                           "Automatic analysis reached its bounded wave limit with triggers retained",
                           std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                      telemetry::Field{"recode.analysis.wave_limit",
                                                       static_cast<std::int64_t>(maximum_automatic_analysis_waves)}});
        span.result(pending_work ? "wave_limit" : "quiescent");
        // Continue a finite causal chain in another worker task so one drain never monopolizes a worker indefinitely.
        if (pending_work)
            schedule_pending_automatic_analysis();
    }

    /// Appends drafts and applies them through the coordinator while updating lifecycle revision.
    /// @param drafts Event drafts to append and apply in one commit.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::contracts::AppendResult> commit(std::span<const core::events::EventDraft> drafts,
                                                                     std::optional<core::Revision> expected) {
        telemetry::Span span{"project.event_commit", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "event_bus"};
        span.attribute("recode.event.count", static_cast<std::int64_t>(drafts.size()));
        // Shutdown rejects user/project writes but keeps exactly one cancelled run marker writable until analysis exits.
        const bool cancelled_run_terminal = drafts.size() == 1U &&
                                            drafts.front().event_type == "AnalysisRunStateChanged" &&
                                            drafts.front().idempotency_key.ends_with("-cancelled");
        // A closing project must still persist its terminal cancellation event so observers can finish the run.
        if (state_.status == ProjectStatus::closed ||
            (state_.status == ProjectStatus::closing && !cancelled_run_terminal)) {
            const auto error = core::Error::make(core::DiagnosticCode::project_closed,
                                                 "Project is closed or closing",
                                                 "Retry the operation after opening the project again.");
            span.fail(error, "project_shutdown");
            return std::unexpected(error);
        }
        auto committed = coordinator_.commit(config_.id, drafts, expected);
        if (committed) {
            state_.revision = committed->committed_revision;
            span.result("ok");
        } else {
            span.fail("Project event batch commit failed");
        }
        return committed;
    }

    /// Publishes a potentially large logical operation as bounded visible chunks and tracks its completed prefix.
    /// @param drafts Ordered event drafts whose stable idempotency keys make a partial retry safe.
    /// @param expected Expected current project revision checked before the first chunk when supplied.
    /// @return Compact final revision/count summary or a diagnostic that identifies a committed partial operation.
    [[nodiscard]] core::Result<core::contracts::ChunkedCommitSummary>
    commit_chunked(std::span<const core::events::EventDraft> drafts, std::optional<core::Revision> expected) {
        telemetry::Span span{"project.event_commit_chunked", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "event_bus"};
        span.attribute("recode.project.id", config_.id.value());
        span.attribute("recode.event.count", static_cast<std::int64_t>(drafts.size()));
        const bool cancelled_run_terminal = drafts.size() == 1U &&
                                            drafts.front().event_type == "AnalysisRunStateChanged" &&
                                            drafts.front().idempotency_key.ends_with("-cancelled");
        if (state_.status == ProjectStatus::closed ||
            (state_.status == ProjectStatus::closing && !cancelled_run_terminal)) {
            const auto error = core::Error::make(core::DiagnosticCode::project_closed,
                                                 "Project is closed or closing",
                                                 "Retry the operation after opening the project again.");
            span.fail(error, "project_shutdown");
            return std::unexpected(error);
        }
        auto committed = coordinator_.commit_chunked(config_.id, drafts, expected);
        // A later frame can fail after earlier frames became visible; read the actual projection checkpoint so the
        // lifecycle state keeps the successfully published prefix instead of reporting its pre-operation revision.
        state_.revision = projection_->checkpoint();
        if (!committed) {
            span.attribute("recode.project.revision.visible", static_cast<std::int64_t>(state_.revision.value));
            span.fail(committed.error(), "chunked_commit");
            return std::unexpected(committed.error());
        }
        span.attribute("recode.project.revision.previous",
                       static_cast<std::int64_t>(committed->previous_revision.value));
        span.attribute("recode.project.revision.committed",
                       static_cast<std::int64_t>(committed->committed_revision.value));
        span.attribute("recode.project.commit.chunk_count", static_cast<std::int64_t>(committed->chunk_count));
        span.attribute("recode.project.commit.event_count",
                       static_cast<std::int64_t>(committed->committed_event_count));
        span.result("published");
        return committed;
    }

    /// Decodes a bounded entry-point window using the canonical Sleigh service.
    /// @param entry Function entry address to decode.
    /// @param upper_bound Optional exclusive address bound for the decode range.
    [[nodiscard]] core::Result<core::contracts::DecodeBatchResult> decode_entry(
        core::Address entry,
        const core::CorrelationId& /* Correlation identity attached to decoded instructions and emitted events. */,
        std::optional<core::Address> upper_bound) const {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.decode_entry", operation_id, telemetry::SpanKind::internal, "sleigh"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.decode.entry", core::format_address(entry));
        span.attribute("recode.decode.entry_space", entry.space.name());
        span.attribute("recode.decode.entry_offset_hex", std::format("0x{:x}", entry.offset));
        span.attribute("recode.decode.upper_bound", upper_bound ? core::format_address(*upper_bound) : "unbounded");
        if (upper_bound) {
            span.attribute("recode.decode.upper_bound_space", upper_bound->space.name());
            span.attribute("recode.decode.upper_bound_offset_hex", std::format("0x{:x}", upper_bound->offset));
        }
        span.attribute("recode.decode.processor_context", "x86_64_pe32_plus");
        span.attribute("recode.decode.instruction_limit", std::int64_t{256});
        if (!decoder_) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Sleigh decoder is not initialized");
            span.fail(error, "decoder_acquisition");
            return std::unexpected(error);
        }
        core::contracts::DecodeBatchResult result;
        // The x86-64 SLA requires the same processor context used by the
        // Sleigh contract tests; an empty context silently selects legacy
        // 16-bit decoding for a PE32+ image.
        const core::ProcessorContext context{{{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}}};
        std::set<core::Address> pending{entry};
        std::set<core::Address> visited;
        std::size_t image_read_failures{};
        std::size_t decode_failures{};
        std::size_t upper_bound_rejections{};
        std::size_t lower_bound_rejections{};
        std::size_t terminal_stops{};
        std::size_t zero_length_stops{};
        std::size_t trace_sample_count{};
        std::size_t trace_samples_suppressed{};
        std::string trace_samples;
        constexpr std::size_t maximum_trace_samples = 12U;
        const auto sample_address = [&](std::string_view reason, const core::Address& address) {
            if (!telemetry::enabled(telemetry::Severity::trace, "sleigh"))
                return;
            if (trace_sample_count >= maximum_trace_samples) {
                ++trace_samples_suppressed;
                return;
            }
            if (!trace_samples.empty())
                trace_samples.push_back(';');
            trace_samples.append(reason);
            trace_samples.push_back(':');
            trace_samples.append(core::format_address(address));
            ++trace_sample_count;
        };
        while (!pending.empty() && result.instructions.size() < 256U) {
            const auto address = *pending.begin();
            pending.erase(pending.begin());
            if (!visited.insert(address).second)
                continue;
            if (upper_bound && address >= *upper_bound) {
                ++upper_bound_rejections;
                sample_address("upper_bound", address);
                continue;
            }
            auto bytes = image_->read(address, 16);
            if (!bytes) {
                ++image_read_failures;
                sample_address("image_read_failed", address);
                continue;
            }
            core::contracts::DecodeRequest request{address, std::move(*bytes), context};
            auto decoded = decoder_->decode(request);
            if (!decoded) {
                ++decode_failures;
                sample_address("decode_failed", address);
                continue;
            }
            result.instructions.push_back(std::move(*decoded));
            const auto& instruction = result.instructions.back();
            if (instruction.flow.terminal) {
                ++terminal_stops;
                continue;
            }
            if (instruction.length == 0) {
                ++zero_length_stops;
                continue;
            }
            const auto next = instruction.address + instruction.length;
            if (instruction.flow.has_fallthrough) {
                const core::Address fallthrough{entry.space, next};
                if (!upper_bound || fallthrough < *upper_bound)
                    pending.insert(fallthrough);
                else {
                    ++upper_bound_rejections;
                    sample_address("fallthrough_upper_bound", fallthrough);
                }
            }
            if (instruction.flow.target && (instruction.flow.kind == core::FlowKind::branch ||
                                            instruction.flow.kind == core::FlowKind::conditional_branch)) {
                const core::Address target{entry.space, instruction.flow.target->offset};
                if (upper_bound && target >= *upper_bound) {
                    ++upper_bound_rejections;
                    sample_address("branch_upper_bound", target);
                } else if (target.offset < entry.offset) {
                    ++lower_bound_rejections;
                    sample_address("branch_before_entry", target);
                } else {
                    pending.insert(target);
                }
            }
        }
        const bool instruction_limit_reached = result.instructions.size() >= 256U && !pending.empty();
        const auto stop_reason = result.instructions.empty() ? "no_decoded_instructions"
                                 : instruction_limit_reached ? "instruction_cap_reached"
                                                             : "window_exhausted";
        std::ranges::sort(result.instructions,
                          [](const auto& left, const auto& right) { return left.address < right.address; });
        span.attribute("recode.decode.visited_address_count", static_cast<std::int64_t>(visited.size()));
        span.attribute("recode.decode.instruction_count", static_cast<std::int64_t>(result.instructions.size()));
        span.attribute("recode.decode.image_read_failure_count", static_cast<std::int64_t>(image_read_failures));
        span.attribute("recode.decode.instruction_decode_failure_count", static_cast<std::int64_t>(decode_failures));
        span.attribute("recode.decode.upper_bound_rejection_count", static_cast<std::int64_t>(upper_bound_rejections));
        span.attribute("recode.decode.lower_bound_rejection_count", static_cast<std::int64_t>(lower_bound_rejections));
        span.attribute("recode.decode.terminal_stop_count", static_cast<std::int64_t>(terminal_stops));
        span.attribute("recode.decode.zero_length_stop_count", static_cast<std::int64_t>(zero_length_stops));
        span.attribute("recode.decode.pending_address_count", static_cast<std::int64_t>(pending.size()));
        span.attribute("recode.decode.instruction_limit_reached", instruction_limit_reached);
        span.attribute("recode.decode.stop_reason", stop_reason);
        span.result(result.instructions.empty() ? "no_decoded_instructions" : stop_reason);
        telemetry::log(telemetry::Severity::debug, "sleigh", "Entry-point decode window completed",
                       std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                  telemetry::Field{"recode.decode.entry", core::format_address(entry)},
                                  telemetry::Field{"recode.decode.stop_reason", std::string{stop_reason}},
                                  telemetry::Field{"recode.decode.visited_address_count",
                                                   static_cast<std::int64_t>(visited.size())},
                                  telemetry::Field{"recode.decode.instruction_count",
                                                   static_cast<std::int64_t>(result.instructions.size())},
                                  telemetry::Field{"recode.decode.image_read_failure_count",
                                                   static_cast<std::int64_t>(image_read_failures)},
                                  telemetry::Field{"recode.decode.instruction_decode_failure_count",
                                                   static_cast<std::int64_t>(decode_failures)},
                                  telemetry::Field{"recode.decode.pending_address_count",
                                                   static_cast<std::int64_t>(pending.size())},
                                  telemetry::Field{"recode.decode.instruction_limit_reached",
                                                   instruction_limit_reached}});
        telemetry::log(telemetry::Severity::trace, "sleigh", "Entry-point decode decision samples",
                       std::array{telemetry::Field{"recode.decode.decision_samples", std::move(trace_samples)},
                                  telemetry::Field{"recode.decode.decision_sample_limit",
                                                   static_cast<std::int64_t>(maximum_trace_samples)},
                                  telemetry::Field{"recode.decode.decision_samples_suppressed",
                                                   static_cast<std::int64_t>(trace_samples_suppressed)},
                                  telemetry::Field{"recode.decode.decision_samples_truncated",
                                                   trace_samples_suppressed > 0U}});
        return result;
    }

    /// Returns a completed task containing a deterministic error without exposing a null task.
    /// @param error Failure value to format or propagate.
    template <class T> [[nodiscard]] core::contracts::Task<T> submit_error(core::Error error) {
        auto submitted = workers_->submit(
            config_.id, core::contracts::WorkPriority::interactive,
            [error = std::move(error)](core::contracts::CancellationToken) { return T{std::unexpected(error)}; });
        if (!submitted)
            throw std::runtime_error(submitted.error().message);
        return std::move(*submitted);
    }

    /// Handles one typed command payload and maps the result into a response.
    /// @param request Typed request containing the caller's inputs for this operation.
    template <class Command>
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const Command& /* Command variant rejected when no specialized handler is available. */,
                   const core::contracts::CommandRequest& request) {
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
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse> handle_command(
        const core::contracts::LoadPrimaryBinary& /* Request to load the project's primary binary artifact. */,
        const core::contracts::CommandRequest& request) {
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
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::StartAnalysis& /* Request to start the project's configured analysis run. */,
                   const core::contracts::CommandRequest& request) {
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

    /// Persists a user rename in the direct function snapshot event stream.
    /// @param command Typed rename request containing the function entry and replacement name.
    /// @param request Typed command metadata containing correlation, idempotency, and revision expectations.
    /// @return Completed command response or the commit diagnostic.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::RenameFunction& command, const core::contracts::CommandRequest& request) {
        auto current = projection_->function_at(command.function.entry);
        if (!current)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Cannot rename an unknown function"));
        current->name = command.name;
        const auto draft = core::events::function_state_changed(config_.id, *current, request.correlation,
                                                                 command.source, request.id.value());
        const auto committed = commit(std::span{&draft, 1U}, request.expected_revision);
        if (!committed)
            return std::unexpected(committed.error());
        return core::contracts::CommandResponse{request.id, core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{*current}, {},
                                                committed->committed_revision, {}};
    }

    /// Persists a user-assigned function signature so subsequent decompilations receive the updated prototype.
    /// @param command Typed command variant handled by this overload.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::AssignFunctionSignature& command,
                   const core::contracts::CommandRequest& request) {
        auto current = projection_->function_at(command.function.entry);
        if (!current)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Cannot update an unknown function"));
        current->signature = command.signature;
        current->signature_state = core::FactState::present;
        current->no_return = command.signature.no_return;
        const auto draft = core::events::function_state_changed(config_.id, *current, request.correlation, "user",
                                                                request.id.value());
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

    /// Persists a user-selected typed-data candidate without replacing other candidates at the same address.
    /// @param command Typed data definition requested by the user.
    /// @param request Correlation, command identity, and revision fence for the durable edit.
    /// @return The selected DataObject snapshot and committed revision, or a validation/commit diagnostic.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::DefineData& command, const core::contracts::CommandRequest& request) {
        auto data = command.data;
        if (data.id.value().empty() || data.range.start.space != data.range.end.space ||
            data.range.start.offset > data.range.end.offset)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Typed data requires a stable identity and a valid inclusive range in one address space"));
        if (std::to_underlying(data.type_state) > std::to_underlying(core::FactState::present) ||
            std::to_underlying(data.value_state) > std::to_underlying(core::FactState::present) ||
            std::to_underlying(data.selection) > std::to_underlying(core::CandidateSelectionState::selected))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Typed data contains an unsupported fact or selection state"));
        if ((data.type_state == core::FactState::present && data.type.value().empty()) ||
            (data.value_state == core::FactState::present && data.value.empty()))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "A present typed-data fact must contain its type identity or non-empty value"));
        // Defining data is an explicit user decision; same-range candidates remain indexed under their own IDs.
        data.selection = core::CandidateSelectionState::selected;
        telemetry::Span span{"project.data_object.define", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        span.attribute("recode.data_object.selection", std::string{"selected"});
        const auto draft = core::events::data_object_state_changed(config_.id, data, request.correlation, "user",
                                                                   request.id.value());
        const auto committed = commit(std::span{&draft, 1U}, request.expected_revision);
        if (!committed) {
            span.fail(committed.error(), "commit_data_object");
            return std::unexpected(committed.error());
        }
        span.result("committed");
        return core::contracts::CommandResponse{request.id, core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{std::move(data)},
                                                {committed->batch.events.front().event_id},
                                                committed->committed_revision, {}};
    }

    /// Replaces a function's explicitly committed local-variable set in one function-entity event.
    /// @param command Function identity and complete committed variable set to persist.
    /// @param request Correlation, command identity, and revision fence for the durable edit.
    /// @return The updated FunctionSnapshot and committed revision, or a validation/commit diagnostic.
    [[nodiscard]] core::Result<core::contracts::CommandResponse> handle_command(
        const core::contracts::AssignFunctionVariables& command, const core::contracts::CommandRequest& request) {
        telemetry::Span span{"project.function.assign_variables", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        span.attribute("recode.function.id", command.function.entity.value());
        span.attribute("recode.function.committed_variable_count",
                       static_cast<std::int64_t>(command.variables.size()));
        const auto fail = [&span](const core::Error& error, std::string_view stage)
            -> core::Result<core::contracts::CommandResponse> {
            span.fail(error, stage);
            return std::unexpected(error);
        };
        const auto candidates = projection_->function_candidates_at(command.function.entry);
        if (!candidates)
            return fail(candidates.error(), "resolve_function_candidates");
        auto current = std::ranges::find_if(*candidates, [&](const core::FunctionSnapshot& function) {
            return function.key.entity == command.function.entity;
        });
        if (current == candidates->end())
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "Cannot update variables for an unknown function"),
                        "resolve_function_identity");
        auto updated = *current;
        updated.variables = command.variables;
        std::set<std::string> variable_ids;
        for (auto& variable : updated.variables) {
            if (variable.id.value().empty() || !variable_ids.insert(variable.id.value()).second)
                return fail(core::Error::make(
                                core::DiagnosticCode::invalid_argument,
                                "Committed function variables require unique, non-empty stable identities"),
                            "validate_variable_identity");
            if (std::to_underlying(variable.name_state) > std::to_underlying(core::FactState::present) ||
                std::to_underlying(variable.type_state) > std::to_underlying(core::FactState::present) ||
                std::to_underlying(variable.storage_state) > std::to_underlying(core::FactState::present) ||
                std::to_underlying(variable.live_ranges_state) > std::to_underlying(core::FactState::present) ||
                (variable.name_state == core::FactState::present && variable.name.empty()) ||
                (variable.type_state == core::FactState::present && variable.type.value().empty()) ||
                (variable.storage_state == core::FactState::present && variable.storage.pieces.empty()) ||
                (variable.live_ranges_state == core::FactState::present && variable.live_ranges.empty()))
                return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                              "Committed function variable facts have inconsistent knowledge states"),
                            "validate_variable_facts");
            if (std::ranges::any_of(variable.live_ranges, [](const core::AddressRange& range) {
                    return range.start.space != range.end.space || range.start.offset > range.end.offset;
                }))
                return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                              "Committed function variable contains an invalid live range"),
                            "validate_variable_ranges");
            // A concrete field is stronger evidence than an omitted state; canonicalize it before event serialization.
            variable.committed = true;
            if (!variable.name.empty())
                variable.name_state = core::FactState::present;
            if (!variable.type.value().empty())
                variable.type_state = core::FactState::present;
            if (!variable.storage.pieces.empty())
                variable.storage_state = core::FactState::present;
            if (!variable.live_ranges.empty())
                variable.live_ranges_state = core::FactState::present;
        }
        updated.variables_state = updated.variables.empty() ? core::FactState::empty : core::FactState::present;
        const auto draft = core::events::function_state_changed(config_.id, updated, request.correlation, "user",
                                                                 request.id.value());
        const auto committed = commit(std::span{&draft, 1U}, request.expected_revision);
        if (!committed)
            return fail(committed.error(), "commit_function_variables");
        span.result("committed");
        telemetry::log(telemetry::Severity::info, "project", "Persisted committed function variables",
                       std::array{telemetry::Field{"recode.function.id", command.function.entity.value()},
                                  telemetry::Field{"recode.function.committed_variable_count",
                                                   static_cast<std::int64_t>(updated.variables.size())}});
        return core::contracts::CommandResponse{request.id, core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{std::move(updated)},
                                                {committed->batch.events.front().event_id},
                                                committed->committed_revision, {}};
    }

    /// Appends a tombstone and removes only the requested typed-data candidate from current state.
    /// @param command Stable identity of the typed-data candidate being removed.
    /// @param request Correlation, command identity, and revision fence for the durable edit.
    /// @return Committed revision or a missing-candidate/storage diagnostic.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::RemoveDataObject& command, const core::contracts::CommandRequest& request) {
        const auto candidates = projection_->data_objects();
        if (std::ranges::none_of(candidates, [&](const core::DataObject& data) { return data.id == command.data_object; }))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Cannot remove an unknown typed-data candidate"));
        telemetry::Span span{"project.data_object.remove", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        const auto draft = core::events::data_object_removed(config_.id, command.data_object, request.correlation,
                                                             request.id.value());
        const auto committed = commit(std::span{&draft, 1U}, request.expected_revision);
        if (!committed) {
            span.fail(committed.error(), "remove_data_object");
            return std::unexpected(committed.error());
        }
        span.result("removed");
        return core::contracts::CommandResponse{request.id, core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{committed->committed_revision},
                                                {committed->batch.events.front().event_id},
                                                committed->committed_revision, {}};
    }

    /// Commits one sparse instruction overlay after checking its immutable publication precondition.
    /// @param command Typed instruction edit or history-preserving toggle.
    /// @param request Command metadata containing the caller's revision fence and correlation identity.
    /// @return Completed command response with the revision that made the overlay visible.
    /// @throws Returns a conflict before append when the selected base publication is stale or absent.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::SetInstructionOverride& command,
                   const core::contracts::CommandRequest& request) {
        const auto& value = command.override_value;
        const bool toggles_history = value.operation == core::events::InstructionOverrideOperation::revert ||
                                     value.operation == core::events::InstructionOverrideOperation::restore;
        if (value.override_identity.empty() || value.override_identity.size() > 256U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Instruction override identity must contain 1 through 256 bytes"));
        if (toggles_history) {
            if (value.target_override_identity.empty() || value.target_override_identity.size() > 256U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Undo and redo require a target override identity of at most 256 bytes"));
        } else {
            if (value.module_identity.empty() || value.base_producer_identity.empty() ||
                value.base_candidate_identity.empty() || value.candidate_identity.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Instruction overrides require a complete candidate scope"));
            if (value.operation == core::events::InstructionOverrideOperation::replace ||
                value.operation == core::events::InstructionOverrideOperation::alternative) {
                if (!value.instruction || value.instruction->key.address != value.address ||
                    value.instruction->length == 0U || value.instruction->bytes.size() != value.instruction->length)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "Replacement instructions must contain nonempty bytes and match the selected address"));
            }
            if (value.operation == core::events::InstructionOverrideOperation::set_mask &&
                value.instruction_mask.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Instruction masks must contain at least one byte"));
            if (value.operation == core::events::InstructionOverrideOperation::set_context &&
                value.processor_context.values.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Processor context overrides must contain named values"));

            auto lookup = projection_->lookup_listing_address(value.address);
            if (!lookup)
                return std::unexpected(lookup.error());
            const auto base = std::ranges::find_if(lookup->candidates, [&](const auto& candidate) {
                const auto candidate_base = candidate.base_candidate_identity.empty()
                                                ? candidate.candidate_identity
                                                : candidate.base_candidate_identity;
                const auto candidate_publication = candidate.base_publication_identity.empty()
                                                       ? candidate.publication_identity
                                                       : candidate.base_publication_identity;
                const auto candidate_producer = candidate.base_producer_identity.empty()
                                                    ? candidate.producer_id
                                                    : candidate.base_producer_identity;
                return candidate.instruction.key.address == value.address &&
                       candidate.module_id == value.module_identity &&
                       candidate_base == value.base_candidate_identity &&
                       (value.operation == core::events::InstructionOverrideOperation::alternative
                            ? candidate.candidate_identity == candidate_base
                            : candidate.candidate_identity == value.candidate_identity) &&
                       candidate_producer == value.base_producer_identity &&
                       (value.base_publication_identity.empty() ||
                        candidate_publication == value.base_publication_identity);
            });
            if (base == lookup->candidates.end())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Instruction override base candidate or publication is no longer active",
                    "Refresh the candidate list and retry the edit against its current base publication."));
            if (value.operation == core::events::InstructionOverrideOperation::set_mask &&
                value.instruction_mask.size() != base->instruction.length)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Instruction mask length must match the selected instruction boundary"));
            if (value.operation == core::events::InstructionOverrideOperation::alternative &&
                std::ranges::any_of(lookup->candidates, [&](const auto& candidate) {
                    return candidate.candidate_identity == value.candidate_identity;
                }))
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Instruction alternative identity is already active"));
        }

        // A fresh checkpoint is captured when a caller omitted its fence; commit_locked still serializes competing edits.
        const auto expected = request.expected_revision.value_or(projection_->checkpoint());
        const auto draft = core::events::instruction_override_changed(config_.id, value, request.correlation);
        const auto committed = commit(std::span{&draft, 1U}, expected);
        if (!committed)
            return std::unexpected(committed.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{committed->committed_revision},
                                                {committed->batch.events.front().event_id},
                                                committed->committed_revision,
                                                {}};
    }

    /// Persists a newly created function as a direct complete snapshot event.
    /// @param command Typed request containing the complete function snapshot to add.
    /// @param request Typed command metadata containing correlation, idempotency, and revision expectations.
    /// @return Completed command response or the commit diagnostic.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::CreateFunction& command, const core::contracts::CommandRequest& request) {
        const auto draft = core::events::function_state_changed(config_.id, command.function, request.correlation,
                                                                 "user", request.id.value());
        const auto committed = commit(std::span{&draft, 1U}, request.expected_revision);
        if (!committed)
            return std::unexpected(committed.error());
        return core::contracts::CommandResponse{request.id, core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{command.function}, {},
                                                committed->committed_revision, {}};
    }

    /// Runs a selected decompilation synchronously when explicitly requested as an inline command.
    /// @param command Typed command variant handled by this overload.
    /// @param request Typed request containing the caller's inputs for this operation.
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
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::CloseProject& /* Request to close this project session. */,
                   const core::contracts::CommandRequest& request) {
        close();
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{std::monostate{}},
                                                {},
                                                projection_->checkpoint(),
                                                {}};
    }

    /// The config associated with this project session.
    ProjectConfig config_;
    /// Mutex that protects the associated mutable state from concurrent access.
    mutable std::mutex mutex_;
    /// Wakes close() after the active coordinator commits a terminal state and releases its shared operation handle.
    std::condition_variable analysis_finished_;
    /// True from coordinator entry until analyze_impl has reacquired the session lock after every exit.
    bool analysis_running_{};
    /// Cancellation handle shared with the coordinator so close() can stop unlocked analyzer work.
    std::shared_ptr<core::contracts::OperationControl> active_analysis_operation_;
    /// Mutable project state updated as events are committed.
    ProjectState state_;
    /// Worker pool that runs analysis and decompilation work for the project.
    std::shared_ptr<workers::WorkerPool> workers_;
    /// Event bus used to publish committed project changes.
    std::shared_ptr<event_bus::EventBus> bus_;
    /// Project-scoped observer identity removed when this session closes or is destroyed.
    std::optional<core::contracts::SubscriptionId> automatic_analysis_subscription_;
    /// Maps committed event types to registered native analyzers that should run after a commit.
    recode::runtime::analysis::TriggerIndex automatic_analysis_trigger_index_;
    /// Mutex that protects the bounded pending-trigger mailbox and its scheduling lifecycle.
    mutable std::mutex automatic_analysis_mutex_;
    /// Newly committed trigger envelopes waiting for one native analysis delta wave.
    std::vector<core::events::EventEnvelope> automatic_analysis_pending_events_;
    /// Sum of payload bytes retained by the pending automatic trigger mailbox.
    std::size_t automatic_analysis_pending_payload_bytes_{};
    /// Highest project event sequence already considered by the trigger observer for at-least-once deduplication.
    std::uint64_t automatic_analysis_last_seen_sequence_{};
    /// Latest matching trigger accepted by the mailbox, used to detect new work without retrying one failed wave forever.
    std::uint64_t automatic_analysis_last_trigger_sequence_{};
    /// Requests one full native refresh after the bounded pending mailbox cannot retain every causative event.
    bool automatic_analysis_full_refresh_required_{};
    /// Indicates that a worker currently owns or is queued to drain the trigger mailbox.
    bool automatic_analysis_worker_scheduled_{};
    /// Keeps a fresh onboarding project idle until its first explicit full analysis profile.
    bool automatic_analysis_enabled_{true};
    /// Prevents new scheduling after close even when EventBus already copied a callback for delivery.
    bool automatic_analysis_stopping_{};
    /// Append-only event log that persists committed project changes.
    std::shared_ptr<event_store::AppendOnlyLog> log_;
    /// Project-local object store shared by publication and both replay projections.
    std::shared_ptr<storage_objects::ObjectStore> object_store_;
    /// SQLite store that persists the current project projections.
    std::shared_ptr<storage::SqliteProjectionStore> projection_store_;
    /// Software-model projection updated by committed events.
    std::shared_ptr<projections::SoftwareModelProjection> projection_;
    /// Commit coordinator that serializes event and projection updates.
    projections::ProjectionCoordinator coordinator_;
    /// Registry used to look up project analyzers.
    std::shared_ptr<recode::runtime::analysis::AnalyzerRegistry> analyzer_registry_;
    /// Analysis scheduler that runs registered analyzers.
    recode::runtime::analysis::AnalysisScheduler scheduler_;
    /// PE loader used to materialize the primary binary.
    pe_service::PeLoaderService loader_;
    /// Binary image associated with the selected process or project.
    std::shared_ptr<pe_service::PeImage> image_;
    /// Memory provider consumed by decompilation; migrated sessions layer saved memory over the original PE image.
    std::shared_ptr<const core::contracts::IMemoryProvider> decompiler_memory_;
    /// P-code decoder used to interpret instruction bytes.
    std::shared_ptr<sleigh_service::SleighService> decoder_;
    /// Decompiler service used to lift analyzed functions.
    std::shared_ptr<decompiler_service::DecompilerService> decompiler_;
    /// Architecture resolved for the active project image.
    std::shared_ptr<const core::ArchitectureDescription> architecture_;
    /// Next operation sequence number allocated by this project session.
    std::uint64_t next_operation_{1};
};

} // namespace recode::runtime::project
