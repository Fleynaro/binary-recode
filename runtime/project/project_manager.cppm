// Module purpose: This module owns open project sessions and coordinates selection and closure through one runtime
// entry point.
export module recode.runtime.project.manager;

import std;

import recode.core;
import recode.runtime.event_bus;
import recode.runtime.project.config;
import recode.runtime.project.session;
import recode.runtime.storage.sqlite_runtime_configuration;
import recode.runtime.workers.pool;
import recode.observability.telemetry;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;

export namespace recode::runtime::project {

namespace storage = recode::runtime::storage;

/// Owns project sessions while sharing one runtime worker pool and event bus.
class ProjectManager final {
public:
    /// Constructs a manager over runtime-owned infrastructure.
    /// @param workers Shared worker pool used to schedule asynchronous work.
    /// @param bus Event bus shared by the project sessions.
    /// @param sqlite_configuration Startup SQLite settings shared by every managed project.
    ProjectManager(std::shared_ptr<workers::WorkerPool> workers, std::shared_ptr<event_bus::EventBus> bus,
                   storage::SqliteRuntimeConfiguration sqlite_configuration = {})
        : workers_(std::move(workers)), bus_(std::move(bus)), sqlite_configuration_(std::move(sqlite_configuration)) {}

    /// Opens or returns the existing project identified by `config.id`.
    /// @param config Durable project configuration used to open the session.
    [[nodiscard]] core::Result<std::shared_ptr<ProjectSession>> open(ProjectConfig config) {
        telemetry::Span span{"project.manager.open", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        span.attribute("recode.project.id", config.id.value());
        std::scoped_lock lock(mutex_);
        if (const auto existing = projects_.find(config.id); existing != projects_.end()) {
            span.attribute("recode.project.open.reused", true);
            span.result("reused");
            telemetry::log(telemetry::Severity::debug, "project", "Reused the open project session",
                           std::array{telemetry::Field{"recode.project.id", config.id.value()},
                                      telemetry::Field{"recode.project.open.reused", true}});
            return existing->second;
        }
        span.attribute("recode.project.open.reused", false);
        auto session = ProjectSession::open(std::move(config), workers_, bus_, sqlite_configuration_);
        if (!session) {
            span.attribute("recode.error.code", core::diagnostic_code_name(session.error().code));
            span.fail("Project session initialization failed");
            return std::unexpected(session.error());
        }
        projects_.emplace((*session)->id(), *session);
        span.attribute("recode.project.id", (*session)->id().value());
        span.result("opened");
        return *session;
    }

    /// Returns one open project session without changing ownership.
    /// @param id Project identity to look up or update.
    [[nodiscard]] std::shared_ptr<ProjectSession> find(const core::ProjectId& id) const {
        std::scoped_lock lock(mutex_);
        const auto iterator = projects_.find(id);
        return iterator == projects_.end() ? nullptr : iterator->second;
    }

    /// Closes and removes one project session.
    /// @param id Project identity to look up or update.
    void close(const core::ProjectId& id) noexcept {
        telemetry::Span span{"project.manager.close", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        span.attribute("recode.project.id", id.value());
        std::shared_ptr<ProjectSession> session;
        {
            std::scoped_lock lock(mutex_);
            const auto iterator = projects_.find(id);
            if (iterator == projects_.end()) {
                span.result("not_found");
                return;
            }
            session = std::move(iterator->second);
            projects_.erase(iterator);
        }
        session->close();
        span.result("closed");
    }

    /// Closes all sessions before runtime worker shutdown.
    void close_all() noexcept {
        telemetry::Span span{"project.manager.close_all", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        std::vector<std::shared_ptr<ProjectSession>> sessions;
        {
            std::scoped_lock lock(mutex_);
            for (auto& [unused, session] : projects_)
                sessions.push_back(std::move(session));
            projects_.clear();
        }
        for (auto& session : sessions)
            session->close();
        span.attribute("recode.project.close.count", static_cast<std::int64_t>(sessions.size()));
        span.result(sessions.empty() ? "empty" : "closed");
        telemetry::log(telemetry::Severity::info, "project", "Project sessions closed",
                       std::array{telemetry::Field{"recode.project.close.count",
                                                   static_cast<std::int64_t>(sessions.size())}});
    }

private:
    /// Worker pool shared by project sessions managed by this instance.
    std::shared_ptr<workers::WorkerPool> workers_;
    /// Event bus used to publish committed project changes.
    std::shared_ptr<event_bus::EventBus> bus_;
    /// Immutable SQLite startup policy passed to each new project session.
    storage::SqliteRuntimeConfiguration sqlite_configuration_;
    /// Mutex that protects the associated mutable state from concurrent access.
    mutable std::mutex mutex_;
    /// Project sessions currently owned by the runtime.
    std::map<core::ProjectId, std::shared_ptr<ProjectSession>> projects_;
};

} // namespace recode::runtime::project
