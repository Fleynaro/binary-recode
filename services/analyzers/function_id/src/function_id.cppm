export module analyzer_function_id;

import analyzer;
import function_id;
import recode.observability.telemetry;
import std;

// Original sources:
// Ghidra/Features/FunctionID/src/main/java/ghidra/feature/fid/analyzer/FidAnalyzer.java
// Ghidra/Features/FunctionID/src/main/java/ghidra/feature/fid/cmd/ApplyFidEntriesCommand.java
// Ghidra/Features/FunctionID/src/main/java/ghidra/feature/fid/service/FidService.java

/// Matches decoded native function bodies against the existing packed Function ID databases.
export namespace recode::analyzer {
class FunctionIdAnalyzer final : public Analyzer {
public:
    /// Returns the byte-analysis priority immediately before Function ID analysis.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Hashes eligible functions, queries configured databases, and applies native labels/bookmarks.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;

private:
    /// Identifies one immutable database file for cache invalidation.
    struct DatabaseFileState {
        std::filesystem::path path;
        std::uintmax_t size{};
        std::filesystem::file_time_type modified{};

        /// Compares path and filesystem metadata without opening the database.
        friend bool operator==(const DatabaseFileState&, const DatabaseFileState&) = default;
    };

    /// Reuses immutable parsed databases until configured paths or file metadata change.
    [[nodiscard]] bool ensure_databases(const std::vector<std::filesystem::path>&, CancellationToken&);

    std::vector<DatabaseFileState> database_files_;
    std::vector<fid::Database> databases_;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Adds every configured `.fidb` file or directory entry to the query list.
void collect_database_paths(const AnalysisContext& context, std::vector<std::filesystem::path>& result) {
    const auto add_path = [&](const std::filesystem::path& path) {
        std::error_code error;
        if (std::filesystem::is_regular_file(path, error) && path.extension() == ".fidb") {
            result.push_back(path);
        } else if (!error && std::filesystem::is_directory(path, error)) {
            std::filesystem::directory_iterator entries(path, error);
            for (const auto& entry : entries) {
                std::error_code entry_error;
                if (entry.is_regular_file(entry_error) && !entry_error && entry.path().extension() == ".fidb") {
                    result.push_back(entry.path());
                }
            }
        }
    };
    if (context.options().fid_database_paths.empty()) {
#if defined(ANALYZER_FUNCTION_ID_DATA_DIR)
        add_path(std::filesystem::path{ANALYZER_FUNCTION_ID_DATA_DIR});
#endif
    } else {
        for (const auto& path : context.options().fid_database_paths) {
            add_path(path);
        }
    }
    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
}

/// Converts PE base-relocation evidence into the existing Function ID relocation type.
[[nodiscard]] std::vector<fid::Relocation> relocations(const AnalysisContext& context) {
    std::vector<fid::Relocation> result;
    for (const auto& block : context.image().relocations()) {
        for (const auto& entry : block.entries) {
            if (entry.type == 0) {
                continue;
            }
            // IMAGE_REL_BASED_HIGH/LOW are 16-bit relocations, HIGHLOW and HIGHADJ
            // cover 32-bit fields, and DIR64 is the only 64-bit base relocation.
            const auto width = entry.type == 1 || entry.type == 2   ? 2U
                               : entry.type == 3 || entry.type == 4 ? 4U
                               : entry.type == 10                   ? 8U
                                                                    : 0U;
            if (width == 0U) {
                continue;
            }
            result.push_back(fid::Relocation{entry.target_va, width});
        }
    }
    return result;
}

/// Returns the Function ID language identifier used by Ghidra's database filters.
[[nodiscard]] std::string language_id(const AnalysisContext& context) {
    return context.image().coff_header().machine == pe::Machine::amd64 ? "x86:LE:64:default" : "x86:LE:32:default";
}

/// Applies one best match using the native context's existing symbol and bookmark mutations.
void apply_match(AnalysisContext& context, const Function& function, const fid::IdentificationResult& result) {
    if (result.names.empty()) {
        return;
    }
    const auto limit = std::min<std::size_t>(context.options().function_id_maximum_matches, result.names.size());
    const auto multiple = result.names.size() > 1U;
    const auto prefix = multiple ? "Library Function - Multiple Matches,  " : "Library Function - Single Match,  ";
    for (std::size_t index = 0; index < limit; ++index) {
        static_cast<void>(context.add_symbol(
            SymbolRecord{function.entry, function.name, result.names[index], {}, "function_id", false, index == 0}));
    }
    if (!multiple || (!result.matches.empty() && result.matches.front().overall_score() >= 30.0F)) {
        static_cast<void>(context.set_function_name(function.entry, result.names.front()));
    }
    if (context.options().create_analysis_bookmarks) {
        static_cast<void>(context.add_bookmark(
            Bookmark{function.entry, "Function ID Analyzer", std::string(prefix) + result.names.front()}));
    }
}

} // namespace

/// Returns FidAnalyzer's `FUNCTION_ID_ANALYSIS.before()` priority and function lifecycle events.
AnalyzerDescriptor FunctionIdAnalyzer::descriptor() const {
    return {"Function ID", 799, {EventKind::function_added, EventKind::function_changed}, {}};
}

/// Uses the existing autonomous Function ID hasher/database instead of duplicating either subsystem.
void FunctionIdAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent>,
                                 CancellationToken& cancellation) {
    telemetry::Span span{"analyzer.function_id", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                         "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().function_id);
    span.attribute("recode.analyzer.machine", pe::machine_name(context.image().coff_header().machine));
    span.attribute("recode.analyzer.language_id", language_id(context));
    span.attribute("recode.analyzer.minimum_instruction_count",
                   static_cast<std::int64_t>(context.options().function_id_minimum_instructions));
    span.attribute("recode.analyzer.maximum_names_per_match",
                   static_cast<std::int64_t>(context.options().function_id_maximum_matches));
    span.attribute("recode.analyzer.configured_database_path_count",
                   static_cast<std::int64_t>(context.options().fid_database_paths.size()));
    std::size_t eligible_functions{};
    std::size_t external_exclusions{};
    std::size_t thunk_exclusions{};
    std::size_t short_function_exclusions{};
    std::size_t incomplete_body_exclusions{};
    std::size_t hash_failures{};
    std::size_t database_queries{};
    std::size_t database_matches{};
    std::size_t no_match_functions{};
    std::size_t matched_functions{};
    double best_score_sum{};
    float best_score_max{};
    bool cancelled = false;
    if (!context.options().function_id) {
        span.result("disabled");
        return;
    }
    std::vector<std::filesystem::path> paths;
    collect_database_paths(context, paths);
    span.attribute("recode.analyzer.discovered_database_count", static_cast<std::int64_t>(paths.size()));
    if (paths.empty()) {
        span.result("no_database_paths");
        telemetry::log(telemetry::Severity::warning, "analyzer", "Function ID has no usable database paths",
                       std::array{telemetry::Field{"recode.analyzer.configured_database_path_count",
                                                   static_cast<std::int64_t>(context.options().fid_database_paths.size())}});
        return;
    }
    if (!ensure_databases(paths, cancellation)) {
        span.attribute("recode.analyzer.database_count", static_cast<std::int64_t>(databases_.size()));
        span.result(cancellation.is_cancelled() ? "cancelled_during_database_load" : "database_load_failed");
        return;
    }
    span.attribute("recode.analyzer.database_count", static_cast<std::int64_t>(databases_.size()));
    const auto relocation_list = relocations(context);
    span.attribute("recode.analyzer.relocation_count", static_cast<std::int64_t>(relocation_list.size()));
    const fid::ProgramInfo program{{language_id(context)}, std::nullopt, std::nullopt, false};
    for (const auto& [entry, function] : context.functions()) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        if (function.external) {
            ++external_exclusions;
            continue;
        }
        if (function.thunk || function.thunk_target.has_value()) {
            ++thunk_exclusions;
            continue;
        }
        if (function.instruction_starts.size() < context.options().function_id_minimum_instructions) {
            ++short_function_exclusions;
            continue;
        }
        ++eligible_functions;
        std::vector<sleigh_runtime::Instruction> instructions;
        instructions.reserve(function.instruction_starts.size());
        for (const auto address : function.instruction_starts) {
            const auto instruction = context.instructions().find(address);
            if (instruction == context.instructions().end()) {
                instructions.clear();
                break;
            }
            instructions.push_back(instruction->second.instruction);
        }
        if (instructions.size() < context.options().function_id_minimum_instructions) {
            ++incomplete_body_exclusions;
            continue;
        }
        const auto hash = fid::Hasher::hash_sleigh(instructions, relocation_list);
        if (!hash) {
            ++hash_failures;
            continue;
        }
        const fid::FunctionContext query{*hash, {}, {}};
        std::vector<std::string> names;
        fid::IdentificationResult best;
        bool has_match = false;
        for (const auto& database : databases_) {
            ++database_queries;
            const auto identified = database.identify(query, program);
            if (!identified || identified->names.empty() || identified->matches.empty()) {
                continue;
            }
            ++database_matches;
            if (!has_match || identified->matches.front().overall_score() > best.matches.front().overall_score()) {
                best = *identified;
                has_match = true;
            }
            names.insert(names.end(), identified->names.begin(), identified->names.end());
        }
        if (!has_match) {
            ++no_match_functions;
            continue;
        }
        ++matched_functions;
        const auto best_score = best.matches.front().overall_score();
        best_score_sum += best_score;
        best_score_max = std::max(best_score_max, best_score);
        std::sort(names.begin(), names.end());
        names.erase(std::unique(names.begin(), names.end()), names.end());
        best.names = std::move(names);
        apply_match(context, function, best);
        (void)entry;
    }
    span.attribute("recode.analyzer.function_count", static_cast<std::int64_t>(context.functions().size()));
    span.attribute("recode.analyzer.eligible_function_count", static_cast<std::int64_t>(eligible_functions));
    span.attribute("recode.analyzer.external_exclusions", static_cast<std::int64_t>(external_exclusions));
    span.attribute("recode.analyzer.thunk_exclusions", static_cast<std::int64_t>(thunk_exclusions));
    span.attribute("recode.analyzer.short_function_exclusions", static_cast<std::int64_t>(short_function_exclusions));
    span.attribute("recode.analyzer.incomplete_body_exclusions",
                   static_cast<std::int64_t>(incomplete_body_exclusions));
    span.attribute("recode.analyzer.hash_failures", static_cast<std::int64_t>(hash_failures));
    span.attribute("recode.analyzer.database_queries", static_cast<std::int64_t>(database_queries));
    span.attribute("recode.analyzer.database_matches", static_cast<std::int64_t>(database_matches));
    span.attribute("recode.analyzer.no_match_functions", static_cast<std::int64_t>(no_match_functions));
    span.attribute("recode.analyzer.matched_functions", static_cast<std::int64_t>(matched_functions));
    span.attribute("recode.analyzer.best_score_max", best_score_max);
    span.attribute("recode.analyzer.best_score_average",
                   matched_functions == 0U ? 0.0 : best_score_sum / static_cast<double>(matched_functions));
    span.attribute("recode.analyzer.cancelled", cancelled);
    span.result(cancelled ? "cancelled" : matched_functions != 0U ? "matched" : "no_match");
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : matched_functions != 0U ? telemetry::Severity::info : telemetry::Severity::debug,
                   "analyzer", cancelled ? "Function ID matching was cancelled" : "Function ID matching completed",
                   std::array{telemetry::Field{"recode.analyzer.database_count",
                                               static_cast<std::int64_t>(databases_.size())},
                              telemetry::Field{"recode.analyzer.matched_functions",
                                               static_cast<std::int64_t>(matched_functions)},
                              telemetry::Field{"recode.analyzer.no_match_functions",
                                               static_cast<std::int64_t>(no_match_functions)}});
}

/// Reuses parsed immutable Function ID databases while preserving path and file-change behavior.
bool FunctionIdAnalyzer::ensure_databases(const std::vector<std::filesystem::path>& paths,
                                          CancellationToken& cancellation) {
    telemetry::Span span{"analyzer.function_id.database_load", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.database_path_count", static_cast<std::int64_t>(paths.size()));
    std::vector<DatabaseFileState> files;
    files.reserve(paths.size());
    for (const auto& path : paths) {
        std::error_code size_error;
        std::error_code time_error;
        const auto size = std::filesystem::file_size(path, size_error);
        const auto modified = std::filesystem::last_write_time(path, time_error);
        files.push_back(
            DatabaseFileState{path, size_error ? 0U : size, time_error ? std::filesystem::file_time_type{} : modified});
    }
    if (files == database_files_ && !databases_.empty()) {
        span.attribute("recode.analyzer.database_count", static_cast<std::int64_t>(databases_.size()));
        span.result("cache_hit");
        return true;
    }
    span.result("loading");

    std::vector<std::future<std::expected<fid::Database, fid::Error>>> pending;
    pending.reserve(paths.size());
    for (const auto& path : paths) {
        if (cancellation.is_cancelled()) {
            span.result("cancelled_before_load_complete");
            return false;
        }
        pending.push_back(std::async(std::launch::async, [path] { return fid::Database::open(path); }));
    }

    std::vector<fid::Database> loaded;
    loaded.reserve(paths.size());
    std::size_t rejected_databases{};
    for (auto& future : pending) {
        auto database = future.get();
        if (database)
            loaded.push_back(std::move(*database));
        else
            ++rejected_databases;
    }
    if (cancellation.is_cancelled()) {
        span.attribute("recode.analyzer.loaded_database_count", static_cast<std::int64_t>(loaded.size()));
        span.result("cancelled_after_load");
        return false;
    }
    database_files_ = std::move(files);
    databases_ = std::move(loaded);
    span.attribute("recode.analyzer.loaded_database_count", static_cast<std::int64_t>(databases_.size()));
    span.attribute("recode.analyzer.rejected_database_count", static_cast<std::int64_t>(rejected_databases));
    const bool loaded_any = !databases_.empty();
    span.result(loaded_any ? rejected_databases == 0U ? "loaded" : "loaded_partial" : "no_valid_database");
    if (rejected_databases != 0U) {
        telemetry::log(loaded_any ? telemetry::Severity::warning : telemetry::Severity::error, "analyzer",
                       "Some configured Function ID databases could not be loaded",
                       std::array{telemetry::Field{"recode.analyzer.rejected_database_count",
                                                   static_cast<std::int64_t>(rejected_databases)},
                                  telemetry::Field{"recode.analyzer.loaded_database_count",
                                                   static_cast<std::int64_t>(databases_.size())}});
    }
    return loaded_any;
}

} // namespace recode::analyzer
