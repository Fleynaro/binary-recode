// Module purpose: Owns one disposable event-backed project for RPC tests that need a real ProjectFacade.
// The runtime outlives its facade, and teardown closes the project before removing its isolated durable state.
module;

export module recode.runtime.rpc.tests.scoped_rpc_project;

import recode.runtime.rpc.tests;
import std;

export namespace recode::runtime::rpc::tests {
/// Owns an isolated event-backed project for RPC integration checks that require a real project facade.
class ScopedRpcProject final {
public:
    /// Opens an empty project in a unique temporary directory for one service-boundary test.
    /// @throws std::runtime_error when the event-backed project cannot be opened.
    ScopedRpcProject()
        : directory_(std::filesystem::temp_directory_path() /
                     ("recode-rpc-project-" +
                      std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))),
          runtime_(std::make_shared<recode::runtime::project::RuntimeCore>()) {
        recode::runtime::project::ProjectConfig config;
        config.id = recode::core::ProjectId{"rpc-project-" +
                                    std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())};
        config.directory = directory_;
        auto opened = recode::runtime::api::ProjectFacade::open(runtime_, std::move(config));
        if (!opened) {
            runtime_->shutdown();
            throw std::runtime_error("Could not open RPC test project: " + opened.error().message);
        }
        facade_ = std::move(*opened);
    }

    /// Closes the project and removes its temporary durable event history without throwing during test cleanup.
    ~ScopedRpcProject() {
        if (facade_)
            static_cast<void>(facade_->close());
        if (runtime_)
            runtime_->shutdown();
        facade_.reset();
        runtime_.reset();
        std::error_code ignored;
        std::filesystem::remove_all(directory_, ignored);
    }

    /// Returns the shared API facade used to seed events and serve immutable query snapshots.
    [[nodiscard]] std::shared_ptr<recode::runtime::api::ProjectFacade> facade() const {
        return facade_;
    }

private:
    /// Unique directory containing this helper's project log and projection state.
    std::filesystem::path directory_;
    /// Runtime owner whose event, worker, and session services outlive the project facade.
    std::shared_ptr<recode::runtime::project::RuntimeCore> runtime_;
    /// Facade used by the integration check to read the opened project.
    std::shared_ptr<recode::runtime::api::ProjectFacade> facade_;
};
} // namespace recode::runtime::rpc::tests
