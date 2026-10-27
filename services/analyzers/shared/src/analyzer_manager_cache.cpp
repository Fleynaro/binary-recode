// Module purpose: This implementation owns the Glaze BEVE codec for analyzer-manager continuation state. Isolating
// the codec from the exported scheduler interface keeps third-party stream headers out of consumer module imports,
// while schema and cache-key checks prevent a partial or stale queue from resuming analysis.
module;

#include <glaze/glaze.hpp>

module analyzer_manager;

import std;

namespace recode::analyzer {

/// Reads a scheduler continuation and rejects it before the manager mutates its queue when provenance is stale.
/// @param path Binary scheduler checkpoint paired with an AnalysisContext checkpoint.
/// @param expected_key Cache identity already matched against the completion manifest.
/// @return Scheduler state whose schema and key match the current analysis.
/// @throws std::runtime_error When the file cannot be decoded or belongs to a different cache contract.
AnalyzerPhaseCacheSchedulerState AutoAnalysisManager::read_phase_cache_scheduler(
    const std::filesystem::path& path, std::string_view expected_key) {
    AnalyzerPhaseCacheSchedulerState state;
    std::vector<char> buffer;
    const auto read_error = glz::read_file_beve(state, path.string(), buffer);
    if (read_error) {
        throw std::runtime_error("Unable to read analyzer phase-cache scheduler: " +
                                 glz::format_error(read_error, buffer));
    }
    if (state.schema_version != 5U || state.cache_key != expected_key) {
        throw std::runtime_error("Analyzer phase-cache scheduler schema or key does not match.");
    }
    return state;
}

/// Encodes the deferred callback queue before the manager atomically publishes a complete cache manifest.
/// @param state Scheduler counters, completed analyzer invocation counts, and deferred callback inputs.
/// @param path Temporary binary file that the caller renames after all checkpoint files are written successfully.
/// @return No value; the destination contains one Glaze BEVE scheduler record on success.
/// @throws std::runtime_error When Glaze cannot encode the state or open the destination.
void AutoAnalysisManager::write_phase_cache_scheduler(const AnalyzerPhaseCacheSchedulerState& state,
                                                     const std::filesystem::path& path) {
    std::vector<char> buffer;
    const auto write_error = glz::write_file_beve(state, path.string(), buffer);
    if (write_error) {
        throw std::runtime_error("Unable to write analyzer phase-cache scheduler: " +
                                 glz::format_error(write_error, buffer));
    }
}

} // namespace recode::analyzer
