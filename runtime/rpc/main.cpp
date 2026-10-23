// Module purpose: This executable entry point resolves backend-local configuration, starts the shared RPC services,
// and connects source-generation lifecycle notifications to the selected stdio/HTTP transport.
import std;

import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.http_server;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import recode.runtime.rpc.service.source.tree;
import recode.runtime.storage.sqlite_runtime_configuration;
import recode.observability.telemetry;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;
namespace source = recode::runtime::rpc::service::source;
namespace storage = recode::runtime::storage;

/// Runs stdio JSON-RPC and the authenticated HTTP RPC listener in one backend process.
/// @param argc Number of command-line arguments supplied by the process launcher.
/// @param argv Argument strings; argv[0] identifies the executable directory when the launcher provides it.
/// @return Process exit status from the JSON-RPC server or startup failure handling.
int main(int argc, char** argv) {
    using namespace recode::runtime::rpc;
    using recode::observability::telemetry::initialize;
    using recode::observability::telemetry::shutdown;

    std::filesystem::path environment_file;
    if (argc > 0 && argv != nullptr && argv[0] != nullptr && argv[0][0] != '\0') {
        std::error_code executable_path_error;
        const auto executable_path = std::filesystem::absolute(argv[0], executable_path_error);
        if (!executable_path_error)
            environment_file = executable_path.parent_path() / ".env";
    }
    // Resolve telemetry before service construction so its one-time filter snapshot includes local configuration.
    initialize("recode-backend", environment_file);
    const auto function_generation_configuration = source::load_function_generation_configuration(environment_file);
    const auto sqlite_configuration = storage::load_sqlite_runtime_configuration(environment_file);
    {
        telemetry::Span span{"backend.configuration.function_generation_limit", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        span.attribute("recode.source.tree.generation_limit_source",
                       source::function_generation_limit_source_name(function_generation_configuration.source));
        span.attribute("recode.source.tree.generation_limit_invalid_override",
                       function_generation_configuration.invalid_override);
        span.result(function_generation_configuration.invalid_override ? "invalid_fallback"
                     : function_generation_configuration.source == source::FunctionGenerationLimitSource::default_value
                         ? "default"
                         : "configured");
    }
    if (function_generation_configuration.invalid_override) {
        // Do not log the malformed raw value; the fixed key and fallback are sufficient for local repair.
        telemetry::log(telemetry::Severity::warning, "rpc",
                       "Invalid automatic function-generation limit; the default threshold will be used",
                       std::array{telemetry::Field{"recode.configuration.key",
                                                    std::string{source::automatic_function_generation_limit_environment_variable}},
                                  telemetry::Field{"recode.configuration.source",
                                                   std::string{source::function_generation_limit_source_name(
                                                       function_generation_configuration.source)}},
                                  telemetry::Field{"recode.configuration.fallback",
                                                   static_cast<std::int64_t>(
                                                       source::automatic_function_generation_limit)}});
    }
    {
        telemetry::Span span{"backend.configuration.sqlite", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        span.attribute("recode.storage.sqlite.ram_mode", sqlite_configuration.ram_mode);
        span.attribute("recode.storage.sqlite.mmap_enabled", sqlite_configuration.mmap_enabled);
        span.attribute("recode.configuration.ram_mode.source",
                       storage::sqlite_configuration_source_name(sqlite_configuration.ram_mode_source));
        span.attribute("recode.configuration.ram_mode.invalid_override",
                       sqlite_configuration.invalid_ram_mode_override);
        span.attribute("recode.configuration.mmap.source",
                       storage::sqlite_configuration_source_name(sqlite_configuration.mmap_source));
        span.attribute("recode.configuration.mmap.invalid_override", sqlite_configuration.invalid_mmap_override);
        const bool has_explicit_override =
            sqlite_configuration.ram_mode_source != storage::SqliteConfigurationSource::default_value ||
            sqlite_configuration.mmap_source != storage::SqliteConfigurationSource::default_value;
        span.result(sqlite_configuration.invalid_ram_mode_override || sqlite_configuration.invalid_mmap_override
                        ? "invalid_fallback"
                        : has_explicit_override ? "configured" : "defaults");
    }
    if (sqlite_configuration.invalid_ram_mode_override) {
        // Exclude raw values so executable-adjacent dotenv contents cannot leak into telemetry.
        telemetry::log(telemetry::Severity::warning, "storage",
                       "Invalid SQLite in-memory mode setting; disk-backed projection will be used",
                       std::array{telemetry::Field{"recode.configuration.key",
                                                    std::string{storage::sqlite_ram_mode_environment_variable}},
                                  telemetry::Field{"recode.configuration.source",
                                                   std::string{storage::sqlite_configuration_source_name(
                                                       sqlite_configuration.ram_mode_source)}}});
    }
    if (sqlite_configuration.invalid_mmap_override) {
        telemetry::log(telemetry::Severity::warning, "storage",
                       "Invalid SQLite mmap setting; the enabled default will be used",
                       std::array{telemetry::Field{"recode.configuration.key",
                                                    std::string{storage::sqlite_mmap_enabled_environment_variable}},
                                  telemetry::Field{"recode.configuration.source",
                                                   std::string{storage::sqlite_configuration_source_name(
                                                       sqlite_configuration.mmap_source)}}});
    }
    if (sqlite_configuration.ram_mode) {
        // This lifecycle record confirms volatile projection use without including project paths or data.
        telemetry::log(telemetry::Severity::info, "storage", "SQLite in-memory projection enabled",
                       std::array{telemetry::Field{"recode.storage.sqlite.ram_mode", true},
                                  telemetry::Field{"recode.configuration.source",
                                                   std::string{storage::sqlite_configuration_source_name(
                                                       sqlite_configuration.ram_mode_source)}}});
    }
    if (sqlite_configuration.mmap_enabled && !sqlite_configuration.ram_mode) {
        telemetry::log(telemetry::Severity::info, "storage", "SQLite mmap enabled for file-backed projections",
                       std::array{telemetry::Field{"recode.storage.sqlite.mmap_enabled", true},
                                  telemetry::Field{"recode.configuration.source",
                                                   std::string{storage::sqlite_configuration_source_name(
                                                       sqlite_configuration.mmap_source)}}});
    }

    Transport::configure_binary_stdio();
    Transport transport{std::cin, std::cout, std::cerr};
    BackendService service{function_generation_configuration, sqlite_configuration};
    Server* active_server = nullptr;
    Server server{transport,
                  [&](std::string_view method, const JsonValue& params) { return service.handle(method, params); }};
    active_server = &server;
    service.set_debug_event_publisher([&server](JsonValue params) { server.notify("debug/event", std::move(params)); });
    service.set_analysis_progress_publisher(
        [&server](JsonValue params) { server.notify("analysis/progress", std::move(params)); });
    // Keeps migration progress on the notification channel used by project lifecycle Webviews.
    service.set_migration_progress_publisher(
        [&server](JsonValue params) { server.notify("project/migrationProgress", std::move(params)); });
    // Adds precise generated-file invalidation alongside the server's universal write event.
    server.set_write_completed_hook([&](std::string_view method, const JsonValue& result) {
        if (active_server == nullptr)
            return;
        if (!Server::is_source_change_method(method))
            return;
        active_server->notify("source/changed", object({{"changedFiles", result.at("changedFiles")},
                                                        {"removedFiles", result.at("removedFiles")},
                                                        {"invalidatedFiles", result.at("invalidatedFiles")},
                                                        {"sourceVersion", result.at("sourceVersion")}}));
    });
    HttpServer http_server{server};
    int exit_code = 1;
    try {
        http_server.start();
        exit_code = server.run();
    } catch (const std::exception& error) {
        transport.log(error.what());
    }
    http_server.stop();
    service.shutdown_trace_recording();
    service.shutdown_debugger();
    shutdown();
    return exit_code;
}
