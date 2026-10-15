// Module Purpose: Maps the provider-neutral trace recorder into the stable JSON-RPC request and response contract.
// The backend retains coordinator and project ownership; this adapter validates recorder DTOs and serializes bounded results.
export module recode.runtime.rpc.service.trace_recording_rpc;

import recode.core;
import recode.observability.telemetry;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.trace_recording;
import std;

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;
namespace trace_model = recode::core::trace_recording;

export namespace recode::runtime::rpc::service {
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::RpcError;
using recode::runtime::rpc::TraceRecordingCoordinator;
using recode::runtime::rpc::object;

/// Adapts provider-neutral recording sessions to the trace-recorder RPC DTOs while borrowing backend-owned state.
/// Project paths are copied for the request; the coordinator remains owned by `BackendService`.
class TraceRecordingRpcService final {
public:
    /// Binds the recorder adapter to a coordinator and the active project identity.
    /// @param coordinator Backend-owned lifecycle coordinator used to inspect and control one recording session.
    /// @param binary_path Active project binary path used by the target picker; empty means no project binary.
    /// @param architecture Active project architecture shown with the project binary target.
    /// @param project_root Active project root used to derive the default trace directory; empty means no project.
    TraceRecordingRpcService(TraceRecordingCoordinator& coordinator, std::string binary_path, std::string architecture,
                             std::string project_root)
        : coordinator_(coordinator), binary_path_(std::move(binary_path)), architecture_(std::move(architecture)),
          project_root_(std::move(project_root)) {}

private:
    /// Converts a UTF-8 RPC path to the current platform's filesystem representation.
    /// @param value Path text received from the frontend.
    /// @return Platform-native path used by the recorder request.
    [[nodiscard]] static std::filesystem::path trace_path(std::string_view value) {
        return std::filesystem::u8path(value.begin(), value.end());
    }

    /// Converts a filesystem path to UTF-8 for stable frontend transport.
    /// @param value Filesystem path returned by a provider or project target.
    /// @return Generic UTF-8 path spelling suitable for JSON transport.
    [[nodiscard]] static std::string path_utf8(const std::filesystem::path& value) {
        const auto encoded = value.generic_u8string();
        return {reinterpret_cast<const char*>(encoded.data()), encoded.size()};
    }

    /// Parses provider-defined setting values as bounded opaque strings.
    /// @param value Optional provider configuration member; null selects provider defaults.
    /// @return Validated provider settings with original string values preserved.
    /// @throws RpcError When the member is not an object or contains an invalid key or value.
    [[nodiscard]] static trace_model::ProviderConfiguration trace_provider_configuration(const JsonValue* value) {
        trace_model::ProviderConfiguration configuration;
        if (value == nullptr || value->is_null())
            return configuration;
        if (!value->is_object())
            throw RpcError{-32602, "providerConfiguration must be an object."};
        for (const auto& [key, setting] : value->object()) {
            if (key.empty() || key.size() > 64U || !setting.is_string() || setting.string().size() > 32768U)
                throw RpcError{-32602, "Provider settings must have short keys and string values."};
            configuration.emplace(key, setting.string());
        }
        return configuration;
    }

    /// Parses a required array of bounded non-empty strings for arguments or module filters.
    /// @param object Object that contains the optional array field.
    /// @param key Field name used in validation diagnostics.
    /// @param allow_empty_values Whether empty strings are meaningful entries for this field.
    /// @return Validated string entries, or an empty array when the field is absent.
    /// @throws RpcError When the value is not a bounded array of accepted strings.
    [[nodiscard]] static std::vector<std::string> trace_string_array(const JsonValue& object, std::string_view key,
                                                                     bool allow_empty_values = true) {
        const auto* value = object.find(key);
        if (value == nullptr)
            return {};
        if (!value->is_array() || value->array().size() > 512U)
            throw RpcError{-32602, std::string(key) + " must be an array with at most 512 entries."};
        std::vector<std::string> result;
        result.reserve(value->array().size());
        for (const auto& item : value->array()) {
            if (!item.is_string() || item.string().size() > 32768U || (!allow_empty_values && item.string().empty()))
                throw RpcError{-32602, std::string(key) + " contains an invalid string entry."};
            result.push_back(item.string());
        }
        return result;
    }

    /// Parses an optional JSON integer without accepting fractional or string coercions.
    /// @param object JSON object containing the optional numeric field.
    /// @param key Field name used in validation diagnostics.
    /// @return Exact signed integer value, or no value when the field is absent or null.
    /// @throws RpcError When the value is fractional, not numeric, or outside the signed range.
    [[nodiscard]] static std::optional<std::int64_t> trace_optional_integer(const JsonValue& object,
                                                                            std::string_view key) {
        const auto* value = object.find(key);
        if (value == nullptr || value->is_null())
            return std::nullopt;
        if (!value->is_number())
            throw RpcError{-32602, std::string(key) + " must be an integer."};
        try {
            const auto parsed = value->integer();
            if (const auto* floating = std::get_if<double>(&value->storage());
                floating != nullptr && std::trunc(*floating) != *floating)
                throw RpcError{-32602, std::string(key) + " must be an integer."};
            return parsed;
        } catch (const RpcError&) {
            throw;
        } catch (...) {
            throw RpcError{-32602, std::string(key) + " is outside the supported integer range."};
        }
    }

    /// Parses an optional decimal uint64 field without losing precision in JSON numbers.
    /// @param object JSON object containing the optional decimal string field.
    /// @param key Field name used in validation diagnostics.
    /// @return Parsed unsigned value, or no value when the field is absent or null.
    /// @throws RpcError When the value is not a bounded decimal string or exceeds uint64.
    [[nodiscard]] static std::optional<std::uint64_t> trace_optional_uint64(const JsonValue& object,
                                                                            std::string_view key) {
        const auto* value = object.find(key);
        if (value == nullptr || value->is_null())
            return std::nullopt;
        if (!value->is_string() || value->string().empty() || value->string().size() > 20U)
            throw RpcError{-32602, std::string(key) + " must be a decimal uint64 string."};
        std::uint64_t parsed{};
        const auto& text = value->string();
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), parsed, 10);
        if (error != std::errc{} || end != text.data() + text.size())
            throw RpcError{-32602, std::string(key) + " must be a decimal uint64 string."};
        return parsed;
    }

    /// Converts a JSON recording request into the portable core model after enforcing DTO shape and range constraints.
    /// @param value Request object decoded from the traceRecorder RPC payload.
    /// @return A provider-neutral request with validated target, output, limits, and options.
    /// @throws RpcError When any required field is malformed or outside its supported range.
    [[nodiscard]] static trace_model::RecordingRequest parse_trace_recording_request(const JsonValue& value) {
        trace_model::RecordingRequest request;
        const auto& target = required_object(value, "target");
        const auto kind = required_string(target, "kind");
        if (kind == "launch") {
            trace_model::LaunchTarget launch;
            launch.executable = trace_path(required_string(target, "executable"));
            launch.arguments = trace_string_array(target, "arguments");
            if (const auto* directory = target.find("workingDirectory");
                directory != nullptr && !directory->is_null()) {
                if (!directory->is_string())
                    throw RpcError{-32602, "workingDirectory must be a string."};
                launch.working_directory = trace_path(directory->string());
            }
            if (const auto* inherit = target.find("inheritEnvironment"); inherit != nullptr) {
                if (!inherit->is_boolean())
                    throw RpcError{-32602, "inheritEnvironment must be a boolean."};
                launch.inherit_environment = inherit->boolean();
            }
            if (const auto* environment = target.find("environment"); environment != nullptr) {
                if (!environment->is_object() || environment->object().size() > 256U)
                    throw RpcError{-32602, "environment must be an object with at most 256 entries."};
                for (const auto& [key, entry] : environment->object()) {
                    if (key.empty() || key.find_first_of("=\r\n") != std::string::npos || !entry.is_string() ||
                        entry.string().size() > 32768U)
                        throw RpcError{-32602, "environment contains an invalid name or value."};
                    launch.environment.emplace(key, entry.string());
                }
            }
            request.target = std::move(launch);
        } else if (kind == "attach") {
            const auto process_id = trace_optional_integer(target, "processId");
            if (!process_id || *process_id <= 0 ||
                static_cast<std::uint64_t>(*process_id) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "processId must be a positive 32-bit integer."};
            request.target = trace_model::AttachTarget{static_cast<std::uint32_t>(*process_id)};
        } else {
            throw RpcError{-32602, "target.kind must be launch or attach."};
        }

        request.output_directory = trace_path(required_string(value, "outputDirectory"));
        request.trace_name = required_string(value, "traceName");
        const auto naming = required_string(value, "namingStrategy");
        if (naming == "explicit")
            request.naming_strategy = trace_model::OutputNamingStrategy::explicit_name;
        else if (naming == "numeric")
            request.naming_strategy = trace_model::OutputNamingStrategy::numeric_sequence;
        else if (naming == "timestamp")
            request.naming_strategy = trace_model::OutputNamingStrategy::timestamp;
        else
            throw RpcError{-32602, "namingStrategy must be explicit, numeric, or timestamp."};
        // Older Webview clients omit this optional retention preference, so the domain default removes the log.
        if (const auto* keep_log = value.find("keepDiagnosticLog"); keep_log != nullptr) {
            if (!keep_log->is_boolean())
                throw RpcError{-32602, "keepDiagnosticLog must be a boolean."};
            request.keep_diagnostic_log = keep_log->boolean();
        }
        const auto retention = required_string(value, "retentionMode");
        if (retention == "full")
            request.retention_mode = trace_model::RetentionMode::full;
        else if (retention == "rolling")
            request.retention_mode = trace_model::RetentionMode::rolling;
        else
            throw RpcError{-32602, "retentionMode must be full or rolling."};
        if (const auto duration = trace_optional_integer(value, "maximumDurationMs"); duration) {
            if (*duration < 0)
                throw RpcError{-32602, "maximumDurationMs cannot be negative."};
            if (*duration > 0)
                request.maximum_duration = std::chrono::milliseconds{*duration};
        }
        request.maximum_file_size_bytes = trace_optional_uint64(value, "maximumFileSizeBytes");
        if (const auto* children = value.find("recordChildren"); children != nullptr) {
            if (!children->is_boolean())
                throw RpcError{-32602, "recordChildren must be a boolean."};
            request.record_children = children->boolean();
        }
        request.module_filters = trace_string_array(value, "moduleFilters", false);
        request.provider_configuration = trace_provider_configuration(value.find("providerConfiguration"));
        return request;
    }

    /// Maps portable lifecycle states to stable camel-case JSON values.
    /// @param state Provider-neutral recording lifecycle value.
    /// @return Stable wire spelling consumed by trace-recorder clients.
    [[nodiscard]] static std::string_view trace_state_name(trace_model::RecordingState state) noexcept {
        switch (state) {
            case trace_model::RecordingState::idle:
                return "idle";
            case trace_model::RecordingState::preparing:
                return "preparing";
            case trace_model::RecordingState::launching:
                return "launching";
            case trace_model::RecordingState::attaching:
                return "attaching";
            case trace_model::RecordingState::initializing:
                return "initializing";
            case trace_model::RecordingState::recording:
                return "recording";
            case trace_model::RecordingState::stopping:
                return "stopping";
            case trace_model::RecordingState::finalizing:
                return "finalizing";
            case trace_model::RecordingState::completed:
                return "completed";
            case trace_model::RecordingState::failed:
                return "failed";
            case trace_model::RecordingState::cancelled:
                return "cancelled";
        }
        return "failed";
    }

    /// Maps portable completion reasons to stable JSON values.
    /// @param reason Provider-neutral reason that ended a recording.
    /// @return Stable wire spelling consumed by trace-recorder clients.
    [[nodiscard]] static std::string_view trace_completion_reason_name(trace_model::CompletionReason reason) noexcept {
        switch (reason) {
            case trace_model::CompletionReason::unspecified:
                return "unspecified";
            case trace_model::CompletionReason::manual_stop:
                return "manualStop";
            case trace_model::CompletionReason::duration_limit_reached:
                return "durationLimitReached";
            case trace_model::CompletionReason::trace_size_limit_reached:
                return "traceSizeLimitReached";
            case trace_model::CompletionReason::target_exited:
                return "targetExited";
            case trace_model::CompletionReason::recorder_failed:
                return "recorderFailed";
            case trace_model::CompletionReason::cancelled:
                return "cancelled";
            case trace_model::CompletionReason::backend_shutdown:
                return "backendShutdown";
        }
        return "unspecified";
    }

    /// Maps provider health to stable, portable frontend status values.
    /// @param health Provider-reported health classification.
    /// @return Stable wire spelling independent of provider implementation names.
    [[nodiscard]] static std::string_view trace_health_name(trace_model::ProviderHealth health) noexcept {
        switch (health) {
            case trace_model::ProviderHealth::ready:
                return "ready";
            case trace_model::ProviderHealth::not_found:
                return "notFound";
            case trace_model::ProviderHealth::requires_elevation:
                return "requiresElevation";
            case trace_model::ProviderHealth::invalid_configuration:
                return "invalidConfiguration";
            case trace_model::ProviderHealth::unsupported:
                return "unsupported";
        }
        return "unsupported";
    }

    /// Maps one capability support level to its stable frontend representation.
    /// @param support Provider capability support classification.
    /// @return Stable wire spelling understood by the configuration form.
    [[nodiscard]] static std::string_view
    trace_capability_support_name(trace_model::CapabilitySupport support) noexcept {
        switch (support) {
            case trace_model::CapabilitySupport::native:
                return "native";
            case trace_model::CapabilitySupport::emulated:
                return "emulated";
            case trace_model::CapabilitySupport::unsupported:
                return "unsupported";
        }
        return "unsupported";
    }

    /// Maps capability input metadata to a small renderer vocabulary.
    /// @param input Provider-declared editor input kind.
    /// @return Stable wire spelling for the matching frontend control.
    [[nodiscard]] static std::string_view trace_capability_input_name(trace_model::CapabilityInputKind input) noexcept {
        switch (input) {
            case trace_model::CapabilityInputKind::none:
                return "none";
            case trace_model::CapabilityInputKind::toggle:
                return "toggle";
            case trace_model::CapabilityInputKind::number:
                return "number";
            case trace_model::CapabilityInputKind::choice:
                return "choice";
            case trace_model::CapabilityInputKind::path:
                return "path";
            case trace_model::CapabilityInputKind::token_list:
                return "tokenList";
        }
        return "none";
    }

    /// Serializes provider identity, health, capabilities, and optional companion output metadata.
    /// @param provider Provider description returned by the recorder implementation.
    /// @return Stable camel-case metadata for the Trace Recorder Webview contract.
    [[nodiscard]] static JsonValue trace_provider_json(const trace_model::ProviderMetadata& provider) {
        JsonValue::Array capabilities;
        for (const auto& capability : provider.capabilities) {
            JsonValue::Array choices;
            for (const auto& choice : capability.choices)
                choices.push_back(
                    object({{"value", choice.value}, {"label", choice.label}, {"description", choice.description}}));
            auto encoded = object({{"id", capability.id},
                                   {"group", capability.group},
                                   {"label", capability.label},
                                   {"description", capability.description},
                                   {"support", std::string{trace_capability_support_name(capability.support)}},
                                   {"inputKind", std::string{trace_capability_input_name(capability.input_kind)}},
                                   {"advanced", capability.advanced},
                                   {"choices", JsonValue{std::move(choices)}}});
            if (capability.minimum)
                encoded.object().emplace("minimum", *capability.minimum);
            if (capability.maximum)
                encoded.object().emplace("maximum", *capability.maximum);
            capabilities.push_back(std::move(encoded));
        }
        auto result = object({{"id", provider.id},
                              {"label", provider.label},
                              {"description", provider.description},
                              {"artifactExtension", provider.artifact_extension},
                              {"health", std::string{trace_health_name(provider.health)}},
                              {"healthMessage", provider.health_message},
                              {"capabilities", JsonValue{std::move(capabilities)}}});
        // Providers without a sidecar keep the older, smaller DTO and cannot expose a meaningless UI option.
        if (!provider.diagnostic_log_extension.empty())
            result.object().emplace("diagnosticLogExtension", provider.diagnostic_log_extension);
        return result;
    }

    /// Serializes a generic target without leaking provider command-line details.
    /// @param target Validated launch or attach target owned by the recording snapshot.
    /// @return JSON target DTO that omits provider-specific command details.
    [[nodiscard]] static JsonValue trace_target_json(const trace_model::RecordingTarget& target) {
        if (const auto* launch = std::get_if<trace_model::LaunchTarget>(&target)) {
            JsonValue::Array arguments;
            for (const auto& argument : launch->arguments)
                arguments.emplace_back(argument);
            return object({{"kind", "launch"},
                           {"executable", path_utf8(launch->executable)},
                           {"arguments", JsonValue{std::move(arguments)}},
                           {"workingDirectory", path_utf8(launch->working_directory)}});
        }
        return object(
            {{"kind", "attach"},
             {"processId", static_cast<std::int64_t>(std::get<trace_model::AttachTarget>(target).process_id)}});
    }

    /// Serializes live progress and completed results for the recorder editor.
    /// @param snapshot Current or terminal provider-neutral recording state.
    /// @return Stable JSON DTO including bounded progress, paths, and diagnostics.
    [[nodiscard]] static JsonValue trace_snapshot_json(const trace_model::RecordingSnapshot& snapshot) {
        JsonValue::Array children;
        for (const auto& child : snapshot.child_traces)
            children.emplace_back(path_utf8(child));
        const auto started_at =
            snapshot.started_at.time_since_epoch().count() == 0
                ? std::int64_t{}
                : std::chrono::duration_cast<std::chrono::milliseconds>(snapshot.started_at.time_since_epoch()).count();
        auto target = trace_target_json(snapshot.target);
        if (snapshot.target_process_id)
            target.object().emplace("processId", static_cast<std::int64_t>(*snapshot.target_process_id));
        return object(
            {{"sessionId", snapshot.session_id},
             {"providerId", snapshot.provider_id},
             {"target", std::move(target)},
             {"state", std::string{trace_state_name(snapshot.state)}},
             {"outputTrace", path_utf8(snapshot.output_trace)},
             {"startedAtUnixMs", started_at},
             {"elapsedMs", snapshot.elapsed.count()},
             {"sizeBytes", std::to_string(snapshot.size_bytes)},
             {"maximumDurationMs",
              snapshot.maximum_duration ? JsonValue{snapshot.maximum_duration->count()} : JsonValue{}},
             {"maximumFileSizeBytes", snapshot.maximum_file_size_bytes
                                          ? JsonValue{std::to_string(*snapshot.maximum_file_size_bytes)}
                                          : JsonValue{}},
             {"retentionMode", snapshot.retention_mode == trace_model::RetentionMode::rolling ? "rolling" : "full"},
             {"completionReason", std::string{trace_completion_reason_name(snapshot.completion_reason)}},
             {"childTraces", JsonValue{std::move(children)}},
             {"diagnostic", snapshot.diagnostic}});
    }

    /// Converts a required JSON string member to a validated value.
    /// @param value Object that contains the required field.
    /// @param key Key identifying the required string field.
    /// @return The non-empty string value.
    /// @throws RpcError When the object or field is absent, wrongly typed, or empty.
    [[nodiscard]] static std::string required_string(const JsonValue& value, std::string_view key) {
        const auto* member = value.find(key);
        if (member == nullptr || !member->is_string() || member->string().empty())
            throw RpcError{-32602, "Missing or invalid parameter: " + std::string(key)};
        return member->string();
    }

    /// Returns a required object member after validating the containing parameter bag.
    /// @param value JSON value containing the required object field.
    /// @param key Key identifying the nested object field.
    /// @return A reference to the nested JSON object, valid while `value` remains alive.
    /// @throws RpcError When the containing value or requested member is not an object.
    [[nodiscard]] static const JsonValue& required_object(const JsonValue& value, std::string_view key) {
        const auto* member = value.find(key);
        if (member == nullptr || !member->is_object())
            throw RpcError{-32602, "Missing or invalid object parameter: " + std::string(key)};
        return *member;
    }

    /// Maps a portable validation or provider error into a stable JSON-RPC failure response.
    /// @param error Provider-neutral failure with code, diagnostic, and remediation details.
    /// @return This function does not return; it throws the corresponding RPC error.
    /// @throws RpcError Every invocation, with a stable JSON-RPC code and bounded diagnostic fields.
    [[noreturn]] static void throw_trace_recording_error(const core::Error& error) {
        std::int64_t code = -32000;
        if (error.code == core::DiagnosticCode::invalid_argument)
            code = -32602;
        else if (error.code == core::DiagnosticCode::conflict)
            code = -32009;
        else if (error.code == core::DiagnosticCode::unsupported ||
                 error.code == core::DiagnosticCode::resource_unavailable)
            code = -32002;
        throw RpcError{
            code, error.message,
            object({{"diagnosticCode", static_cast<std::int64_t>(error.code)}, {"remediation", error.remediation}})};
    }


public:
    /// Dispatches one trace-recorder RPC method and returns its bounded JSON result.
    /// @param method Stable method name selecting provider metadata, targets, validation, or session lifecycle.
    /// @param params JSON-RPC parameter object supplied by the transport.
    /// @return The method-specific trace-recorder result DTO.
    /// @throws RpcError When validation fails, the provider reports an error, or the method is unknown.
    [[nodiscard]] JsonValue handle(std::string_view method, const JsonValue& params) {
        if (method == "traceRecorder/providers") {
            const auto configuration = trace_provider_configuration(params.find("providerConfiguration"));
            return object({{"provider", trace_provider_json(coordinator_.metadata(configuration))}});
        }
        if (method == "traceRecorder/targets") {
            JsonValue::Array targets;
            if (!binary_path_.empty())
                targets.push_back(
                    object({{"path", binary_path_},
                            {"name", std::filesystem::path(binary_path_).filename().string()},
                            {"architecture", architecture_},
                            {"source", "project"}}));
            const auto output_directory =
                project_root_.empty()
                    ? std::string{}
                    : path_utf8(trace_path(project_root_) / "recode" / "traces");
            return object({{"targets", JsonValue{std::move(targets)}}, {"defaultOutputDirectory", output_directory}});
        }
        if (method == "traceRecorder/processes") {
            const auto processes = coordinator_.processes();
            if (!processes)
                throw RpcError{-32002, processes.error().message};
            JsonValue::Array values;
            values.reserve(processes->size());
            for (const auto& process : *processes)
                values.push_back(object({{"processId", static_cast<std::int64_t>(process.process_id)},
                                         {"name", process.name},
                                         {"executable", path_utf8(process.executable)},
                                         {"architecture", process.architecture},
                                         {"elevated", process.elevated ? JsonValue{*process.elevated} : JsonValue{}}}));
            return object({{"processes", JsonValue{std::move(values)}}});
        }
        if (method == "traceRecorder/validate" || method == "traceRecorder/start") {
            const auto& request_value = required_object(params, "request");
            auto request = parse_trace_recording_request(request_value);
            if (method == "traceRecorder/validate") {
                const auto prepared = coordinator_.validate(std::move(request));
                if (!prepared)
                    throw_trace_recording_error(prepared.error());
                return object({{"valid", true}, {"outputTrace", path_utf8(prepared->output_trace)}});
            }
            core::contracts::OperationContext context;
            context.operation_id = telemetry::current_operation_id();
            const auto started = coordinator_.start(std::move(request), std::move(context));
            if (!started)
                throw_trace_recording_error(started.error());
            return trace_snapshot_json(*started);
        }
        if (method == "traceRecorder/stop") {
            const auto session_id = required_string(params, "sessionId");
            const auto stopped = coordinator_.stop(session_id);
            if (!stopped)
                throw_trace_recording_error(stopped.error());
            return trace_snapshot_json(*stopped);
        }
        if (method == "traceRecorder/status") {
            const auto snapshot = coordinator_.snapshot();
            if (const auto* session_id = params.find("sessionId");
                session_id != nullptr && (!session_id->is_string() || (!session_id->string().empty() &&
                                                                       session_id->string() != snapshot.session_id)))
                throw RpcError{-32002, "The trace recording session is no longer available."};
            return trace_snapshot_json(snapshot);
        }
        throw RpcError{-32601, "Unknown trace recorder method: " + std::string(method)};
    }


private:
    /// Borrowed recorder lifecycle owner; its lifetime exceeds this request-scoped adapter.
    TraceRecordingCoordinator& coordinator_;
    /// Copied active binary path used only for project target presentation.
    std::string binary_path_;
    /// Copied target architecture shown to the trace-recorder project target picker.
    std::string architecture_;
    /// Copied active project root used only to present the default trace output directory.
    std::string project_root_;
};

} // namespace recode::runtime::rpc::service
