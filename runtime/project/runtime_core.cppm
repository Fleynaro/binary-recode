// Module purpose: This module owns process-wide runtime facilities shared by project sessions, including the worker
// pool and committed-event bus, giving them one lifecycle.
export module recode.runtime.project.runtime_core;

import std;
import recode.core;
import recode.runtime.event_bus;
import recode.runtime.project.config;
import recode.runtime.project.manager;
import recode.runtime.project.session;
import recode.runtime.storage.sqlite_runtime_configuration;
import recode.runtime.workers.pool;

export namespace recode::runtime::project {

namespace storage = recode::runtime::storage;

/// Configures the process-wide native runtime infrastructure.
struct RuntimeConfig {
    /// Shared worker pool used to schedule asynchronous work.
    workers::WorkerPoolConfig worker_pool;
    /// SQLite startup policy applied uniformly to projects opened by this runtime.
    storage::SqliteRuntimeConfiguration sqlite;
};

/// Owns the shared worker pool, event bus, and project manager lifecycle.
class RuntimeCore final {
public:
    /// Starts the runtime infrastructure.
    /// @param config Runtime service configuration used during initialization.
    explicit RuntimeCore(RuntimeConfig config = {})
        : workers_(std::make_shared<workers::WorkerPool>(config.worker_pool)),
          bus_(std::make_shared<event_bus::EventBus>()), manager_(workers_, bus_, std::move(config.sqlite)) {}

    /// Closes projects and then shuts down all worker threads.
    ~RuntimeCore() {
        shutdown();
    }

    /// Prevents copying thread-owning runtime state.
    RuntimeCore(const RuntimeCore& /* Source runtime core whose worker ownership cannot be duplicated. */) = delete;

    /// Prevents copying thread-owning runtime state.
    RuntimeCore&
    operator=(const RuntimeCore& /* Source runtime core whose worker ownership cannot be reassigned. */) = delete;

    /// Opens one project through the shared manager.
    /// @param config Durable project configuration used to open the session.
    [[nodiscard]] core::Result<std::shared_ptr<ProjectSession>> open(ProjectConfig config) {
        return manager_.open(std::move(config));
    }

    /// Returns the process-shared project manager.
    [[nodiscard]] ProjectManager& projects() noexcept {
        return manager_;
    }

    /// Returns the process-shared worker pool for advanced native services.
    [[nodiscard]] std::shared_ptr<workers::WorkerPool> workers() const noexcept {
        return workers_;
    }

    /// Closes projects and shuts down the worker pool once.
    void shutdown() noexcept {
        if (shutdown_)
            return;
        shutdown_ = true;
        manager_.close_all();
        workers_->shutdown();
    }

private:
    /// Worker pool shared by every project opened through this runtime.
    std::shared_ptr<workers::WorkerPool> workers_;
    /// Event bus used to publish committed project changes.
    std::shared_ptr<event_bus::EventBus> bus_;
    /// Project manager that opens and closes sessions using the shared worker pool and event bus.
    ProjectManager manager_;
    /// Whether runtime shutdown has been requested.
    bool shutdown_{};
};

} // namespace recode::runtime::project
