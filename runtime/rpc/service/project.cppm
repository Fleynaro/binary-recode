// Module purpose: This module maps project status and workspace values and orchestrates create, close, and
// initialization endpoints through narrow lifecycle callbacks.
export module recode.runtime.rpc.service.project;

import recode.core;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.observability.telemetry;
import std;

export namespace recode::runtime::rpc::service {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;
using recode::runtime::rpc::RpcError;

/// Default bounded number of function summaries returned during workspace startup.
inline constexpr std::size_t default_workspace_function_page_size{512U};
/// Maximum bounded number of function summaries returned by one workspace/load call.
inline constexpr std::size_t maximum_workspace_function_page_size{4096U};

/// Owns the stable project-lifecycle fields used by status and workspace DTOs.
struct ProjectStatusSnapshot final {
    /// Whether the project is currently open for requests.
    bool open{};
    /// Whether initial analysis has completed for the project.
    bool analyzed{};
    /// Identity of the project described by this status snapshot.
    std::string id;
    /// Name used to identify, display, or resolve this value.
    std::string name;
    /// Text representing the root path in this project status snapshot.
    std::string root_path;
    /// Text representing the binary path in this project status snapshot.
    std::string binary_path;
    /// Processor architecture identifier reported for the primary binary.
    std::string architecture;
    /// Compiler specification used to interpret calling conventions and storage.
    std::string compiler;
};

/// Holds one bounded workspace response snapshot assembled under the backend request lock.
struct WorkspaceSnapshot final {
    /// Project identity that scopes this value or operation.
    ProjectStatusSnapshot project;
    /// Identity of the binary image loaded into the project.
    std::string image_id;
    /// Text representing the image name in this workspace snapshot.
    std::string image_name;
    /// Processor architecture identifier associated with the workspace image.
    std::string architecture;
    /// Text representing the image base in this workspace snapshot.
    std::string image_base;
    /// Text representing the preferred image base in this workspace snapshot.
    std::string preferred_image_base;
    /// Text representing the image end in this workspace snapshot.
    std::string image_end;
    /// Projected function records owned or indexed by this value.
    JsonValue::Array functions;
    /// Number of function summaries in the full project catalog.
    std::size_t function_count{};
    /// Zero-based offset of the first summary in this response.
    std::size_t function_offset{};
    /// Whether this response contains the complete function catalog.
    bool functions_complete{true};
    /// First function with a body, retained separately so startup can open code without loading the full catalog.
    JsonValue initial_function;
};

/// Provides narrow lifecycle callbacks and current snapshots to project endpoints.
/// The callbacks borrow BackendService and are valid only for the serialized RPC call.
struct ProjectRpcContext final {
    /// Whether the context has an open project session.
    bool project_open{};
    /// Callback that returns the current project status snapshot.
    std::function<ProjectStatusSnapshot()> current_project;
    /// Callback that returns one bounded page of the current workspace function summaries.
    std::function<WorkspaceSnapshot(std::size_t, std::size_t)> current_workspace;
    /// Callback that opens a project from the supplied RPC parameters.
    std::function<void(const JsonValue&)> open_project;
    /// Callback that closes the active project session.
    std::function<void()> close_project;
    /// Callback that retrieves and clears the last project-cleanup error.
    std::function<std::string()> take_cleanup_error;
    /// Callback that returns the current generated-source tree.
    std::function<JsonValue()> source_tree;
    /// Callback that starts/reuses background function generation and may defer a large imported tree for workspace-open responses.
    std::function<JsonValue()> source_tree_background;
};

/// Owns project and workspace endpoint validation, lifecycle orchestration, and response mapping.
class ProjectRpcService final {
public:
    /// Serializes the current project lifecycle state while preserving the closed-state wire shape.
    /// @param project Project identity that scopes this operation.
    [[nodiscard]] static JsonValue status(const ProjectStatusSnapshot& project) {
        if (!project.open)
            return object({{"state", "closed"}, {"analysisStatus", "not-analyzed"}});
        return object({{"state", "open"},
                       {"analysisStatus", project.analyzed ? "ready" : "not-analyzed"},
                       {"project", object({{"id", project.id},
                                           {"name", project.name},
                                           {"rootPath", project.root_path},
                                           {"binaryPath", project.binary_path},
                                           {"architecture", project.architecture},
                                           {"compiler", project.compiler},
                                           {"analysisComplete", project.analyzed}})}});
    }

    /// Returns the image, bounded function page, build, and project status fields for one workspace snapshot.
    /// @param snapshot Immutable project snapshot at the revision being analyzed.
    [[nodiscard]] static JsonValue workspace_load(const WorkspaceSnapshot& snapshot) {
        telemetry::Span span{"rpc.project.workspace_load", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "project"};
        const auto total_count = std::max(snapshot.function_count, snapshot.functions.size());
        span.attribute("recode.project.function_count", static_cast<std::int64_t>(total_count));
        span.attribute("recode.project.function_page_offset", static_cast<std::int64_t>(snapshot.function_offset));
        span.attribute("recode.project.function_page_limit", static_cast<std::int64_t>(snapshot.functions.size()));
        span.attribute("recode.project.function_page_complete", snapshot.functions_complete);
        auto result = object(
            {{"image", object({{"imageId", snapshot.image_id},
                               {"name", snapshot.image_name.empty() ? "workspace" : snapshot.image_name},
                               {"architecture", snapshot.architecture.empty() ? "unknown" : snapshot.architecture},
                               {"imageBase", snapshot.image_base},
                               {"preferredImageBase", snapshot.preferred_image_base},
                               {"imageEnd", snapshot.image_end}})},
             {"functions", snapshot.functions},
             {"functionCount", static_cast<std::int64_t>(total_count)},
             {"functionOffset", static_cast<std::int64_t>(snapshot.function_offset)},
             {"functionsComplete", snapshot.functions_complete},
             {"backendVersion", "recode-cpp23/1.0"},
             {"backendBuildTimestamp", RECODE_BACKEND_BUILD_TIMESTAMP},
             {"project", status(snapshot.project)}});
        if (!snapshot.initial_function.is_null())
            result.object().emplace("initialFunction", snapshot.initial_function);
        span.result("loaded");
        return result;
    }

    /// Optionally opens the supplied project descriptor before returning the generated source tree.
    /// @param params Workspace initialization parameters.
    /// @param context Current project state and narrow open/tree callbacks.
    /// @return The generated source tree for the active or newly opened project.
    /// @throws RpcError when the descriptor is malformed or a required callback is missing.
    [[nodiscard]] static JsonValue workspace_initialize(const JsonValue& params, const ProjectRpcContext& context) {
        telemetry::Span span{"rpc.project.workspace_initialize", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "project"};
        span.attribute("recode.project.open_before", context.project_open);
        const auto* descriptor = params.find("project");
        if (descriptor != nullptr && !descriptor->is_object()) {
            span.attribute("rpc.error.code", static_cast<std::int64_t>(-32602));
            span.attribute("recode.project.lifecycle_action", "rejected_invalid_descriptor");
            span.fail("Workspace initialization project descriptor must be an object");
            throw RpcError{-32602, "project must be an object"};
        }
        if (!context.project_open && descriptor != nullptr) {
            require_callback(static_cast<bool>(context.open_project), "Project open callback is not configured");
            span.attribute("recode.project.lifecycle_action", "open_requested_project");
            context.open_project(*descriptor);
        } else {
            span.attribute("recode.project.lifecycle_action", context.project_open ? "reuse_open_project"
                                                                                    : "no_project_descriptor");
        }
        const auto& source_tree = context.source_tree_background ? context.source_tree_background : context.source_tree;
        require_callback(static_cast<bool>(source_tree), "Source tree callback is not configured");
        auto result = source_tree();
        span.attribute("recode.project.open_after",
                       context.current_project ? context.current_project().open : context.project_open);
        span.result("workspace_initialized");
        return result;
    }

    /// Opens the required project descriptor and maps the resulting lifecycle state.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @param context RPC context containing the project services needed by this endpoint.
    [[nodiscard]] static JsonValue create(const JsonValue& params, const ProjectRpcContext& context) {
        telemetry::Span span{"rpc.project.create", telemetry::current_operation_id(), telemetry::SpanKind::server,
                             "project"};
        const auto* descriptor = params.find("project");
        if (descriptor == nullptr || !descriptor->is_object()) {
            span.attribute("rpc.error.code", static_cast<std::int64_t>(-32602));
            span.attribute("recode.project.lifecycle_action", "rejected_invalid_descriptor");
            span.fail("Project create requires an object descriptor");
            throw RpcError{-32602, "Missing or invalid object parameter: project"};
        }
        require_callback(static_cast<bool>(context.open_project), "Project open callback is not configured");
        require_callback(static_cast<bool>(context.current_project), "Project state callback is not configured");
        context.open_project(*descriptor);
        const auto project = context.current_project();
        span.attribute("recode.project.open_after", project.open);
        span.attribute("recode.project.analysis_complete", project.analyzed);
        span.result("created_or_opened");
        return status(project);
    }

    /// Closes the active project, reports cleanup failure, and serializes the closed state.
    /// @param context RPC context containing the project services needed by this endpoint.
    [[nodiscard]] static JsonValue close(const ProjectRpcContext& context) {
        telemetry::Span span{"rpc.project.close", telemetry::current_operation_id(), telemetry::SpanKind::server,
                             "project"};
        span.attribute("recode.project.open_before", context.project_open);
        require_callback(static_cast<bool>(context.close_project), "Project close callback is not configured");
        require_callback(static_cast<bool>(context.take_cleanup_error), "Project cleanup callback is not configured");
        require_callback(static_cast<bool>(context.current_project), "Project state callback is not configured");
        context.close_project();
        auto failure = context.take_cleanup_error();
        if (!failure.empty()) {
            span.attribute("recode.project.cleanup_status", "failed");
            span.fail(failure);
            throw RpcError{-32001, std::move(failure)};
        }
        const auto project = context.current_project();
        span.attribute("recode.project.open_after", project.open);
        span.attribute("recode.project.cleanup_status", "complete");
        span.result("closed");
        return status(project);
    }

private:
    /// Rejects an incomplete backend adapter before invoking any lifecycle callback.
    /// @param configured Configured text value to parse into structured settings.
    /// @param diagnostic Diagnostic value to serialize or return.
    static void require_callback(bool configured, std::string_view diagnostic) {
        if (!configured)
            throw std::logic_error(std::string{diagnostic});
    }
};

} // namespace recode::runtime::rpc::service
