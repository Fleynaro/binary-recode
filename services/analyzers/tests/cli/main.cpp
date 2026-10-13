// Module purpose: This translation unit provides the operating-system entry point for the analyzer benchmark CLI and
// delegates all parsing, telemetry, analyzer setup, and reporting to the named runner module.
import analyzer_cli_runner;

/// Starts the analyzer benchmark CLI with the operating-system command line.
/// @param argc Number of process arguments.
/// @param argv Process argument strings owned by the runtime.
/// @return Runner exit status; non-zero identifies configuration or analysis failure.
int main(int argc, char* argv[]) {
    return recode::analyzer::cli::run_cli(argc, argv);
}
