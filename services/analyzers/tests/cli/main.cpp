// Module purpose: This translation unit provides the operating-system entry point for the analyzer benchmark CLI and
// delegates all parsing, telemetry, analyzer setup, and reporting to the named runner module.
import analyzer_cli_runner;
import recode.observability.telemetry;
import std;

/// Starts the analyzer benchmark CLI with the operating-system command line.
/// @param argc Number of process arguments.
/// @param argv Process argument strings owned by the runtime.
/// @return Runner exit status; non-zero identifies configuration or analysis failure.
int main(int argc, char* argv[]) {
    bool telemetry_enabled = true;
    // Provider setup precedes CLI parsing, so recognize this one opt-out token here before any SDK exporter is created.
    for (int index = 1; index < argc; ++index) {
        if (argv[index] != nullptr && std::string_view{argv[index]} == "--no-telemetry") {
            telemetry_enabled = false;
            break;
        }
    }
    // The runner creates aggregate spans when enabled; disabled benchmark passes keep the same analysis path without
    // flooding a saturated collector or blocking on exporter retries.
    recode::observability::telemetry::initialize("recode-analyzer-cli", {}, telemetry_enabled);
    const int exit_code = recode::analyzer::cli::run_cli(argc, argv);
    recode::observability::telemetry::shutdown();
    return exit_code;
}
