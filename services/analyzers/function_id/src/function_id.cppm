// Module purpose: Matches native function bodies against packed Function ID databases and applies compatible names,
// symbols, and bookmarks. The analyzer owns event-scoped match caching while the neighboring function_id module owns
// the immutable database format, relocation-aware hashing, and scoring rules.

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
    /// @param context Analysis state containing function bodies, decoded instructions, relocation records, and options.
    /// @param events Scheduled changes that caused this callback; the current selected function map is authoritative.
    /// @param cancellation Cooperative stop signal checked between function hashes.
    /// @return No direct value; matching names, symbols, and bookmarks are applied to `context`.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;

private:
    /// Identifies option values that change FID eligibility or the markup applied to a cached match.
    struct RunSettings final {
        /// Minimum decoded instruction count before the analyzer queries a function body.
        std::uint32_t minimum_instruction_count{};
        /// Maximum number of names copied from a database match to the program symbols.
        std::size_t maximum_names_per_match{};
        /// Whether a valid match also creates the analyzer's bookmark.
        bool create_analysis_bookmarks{};

        /// Supports exact invalidation when caller-visible FID behavior settings change.
        friend bool operator==(const RunSettings&, const RunSettings&) = default;
    };

    /// Stores stable body evidence and the merged database answer for one selected function entry.
    struct IdentificationCacheEntry final {
        /// Ordered instruction starts that produced the cached hash; the PE image and decoder are immutable per context.
        std::vector<Address> instruction_starts;
        /// Merged database result, or empty when the current body has no matching record.
        std::optional<fid::IdentificationResult> result;
    };

    /// Identifies one immutable database file for cache invalidation.
    struct DatabaseFileState {
        /// Canonical candidate path used to locate the packed FID database.
        std::filesystem::path path;
        /// File size observed before database loading; zero represents a failed metadata query.
        std::uintmax_t size{};
        /// Last-write timestamp observed before database loading; default represents a failed query.
        std::filesystem::file_time_type modified{};

        /// Compares path and filesystem metadata without opening the database.
        friend bool operator==(const DatabaseFileState&, const DatabaseFileState&) = default;
    };

    /// Reuses immutable parsed databases until configured paths or file metadata change.
    [[nodiscard]] bool ensure_databases(const std::vector<std::filesystem::path>&, CancellationToken&);

    /// Analysis context whose append-only function events are covered by the cached identification state.
    const AnalysisContext* indexed_context_{};
    /// Latest options for which every selected function has been considered.
    std::optional<RunSettings> indexed_settings_;
    /// Generation incremented whenever the immutable database set is reloaded.
    std::uint64_t database_generation_{};
    /// Database generation represented by the per-function identification cache.
    std::uint64_t indexed_database_generation_{};
    /// Forces a complete scan after initialization, invalidation, or interrupted work.
    bool full_scan_required_{true};
    /// Reuses exact body matches and database answers across metadata-only function events.
    std::unordered_map<Address, IdentificationCacheEntry> identification_cache_;
    /// File metadata used to invalidate parsed database objects.
    std::vector<DatabaseFileState> database_files_;
    /// Parsed immutable FID databases used to identify eligible function hashes.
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

/// Applies one best match unless Ghidra's trusted-symbol rule suppresses all FID markup.
/// @param context Analysis state that owns symbols, source priorities, and bookmarks.
/// @param function Function whose exact entry is being considered for FID markup.
/// @param result Database matches and their score details for the function's current body hash.
/// @return True when a trusted existing symbol suppressed the candidate's entire FID markup operation.
/// @remarks With the default option, imported or user-defined symbols at the entry suppress FID labels and bookmarks;
/// enabling `function_id_always_apply_labels` opts into Ghidra's override behavior.
[[nodiscard]] bool apply_match(AnalysisContext& context, const Function& function,
                               const fid::IdentificationResult& result) {
    if (result.names.empty()) {
        return false;
    }
    if (!context.options().function_id_always_apply_labels &&
        std::ranges::any_of(context.symbols(), [&](const SymbolRecord& symbol) {
            return symbol.address == function.entry &&
                   symbol_source_priority(symbol.source) >= symbol_source_priority(SymbolSource::imported);
        })) {
        // Ghidra ApplyFidEntriesCommand exits before adding either labels or a bookmark for trusted entry symbols.
        return true;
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
    return false;
}

} // namespace

/// Returns FidAnalyzer's `FUNCTION_ID_ANALYSIS.before()` priority and function lifecycle events.
AnalyzerDescriptor FunctionIdAnalyzer::descriptor() const {
    return {"Function ID", 799, {EventKind::function_added, EventKind::function_changed}, {}};
}

/// Uses the existing autonomous Function ID hasher/database instead of duplicating either subsystem.
/// @param context Analysis state containing function bodies, decoded instructions, relocation records, and options.
/// @param events Scheduled changes that caused this callback; the current selected function map is authoritative.
/// @param cancellation Cooperative stop signal checked between function hashes.
/// @return No direct value; matching names, symbols, and bookmarks are applied to `context`.
void FunctionIdAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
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
    span.attribute("recode.analyzer.always_apply_fid_labels", context.options().function_id_always_apply_labels);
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
    std::size_t cached_body_reuses{};
    std::size_t cached_match_reuses{};
    std::size_t no_match_functions{};
    std::size_t matched_functions{};
    std::size_t trusted_symbol_exclusions{};
    double best_score_sum{};
    float best_score_max{};
    bool cancelled = false;
    if (!context.options().function_id) {
        // If FID is enabled again later, its first scheduled callback must not inherit stale per-run coverage.
        full_scan_required_ = true;
        span.result("disabled");
        return;
    }
    std::vector<std::filesystem::path> paths;
    collect_database_paths(context, paths);
    span.attribute("recode.analyzer.discovered_database_count", static_cast<std::int64_t>(paths.size()));
    if (paths.empty()) {
        full_scan_required_ = true;
        span.result("no_database_paths");
        telemetry::log(telemetry::Severity::warning, "analyzer", "Function ID has no usable database paths",
                       std::array{telemetry::Field{"recode.analyzer.configured_database_path_count",
                                                   static_cast<std::int64_t>(context.options().fid_database_paths.size())}});
        return;
    }
    if (!ensure_databases(paths, cancellation)) {
        full_scan_required_ = true;
        span.attribute("recode.analyzer.database_count", static_cast<std::int64_t>(databases_.size()));
        span.result(cancellation.is_cancelled() ? "cancelled_during_database_load" : "database_load_failed");
        return;
    }
    span.attribute("recode.analyzer.database_count", static_cast<std::int64_t>(databases_.size()));
    const bool context_changed = indexed_context_ != &context;
    if (context_changed) {
        // A cache belongs to one immutable PE image and decoder context even when the analyzer instance is reused.
        indexed_context_ = &context;
        indexed_settings_.reset();
        indexed_database_generation_ = database_generation_;
        identification_cache_.clear();
        full_scan_required_ = true;
    } else if (indexed_database_generation_ != database_generation_) {
        // New database contents can add or remove matches for every previously hashed body.
        indexed_database_generation_ = database_generation_;
        identification_cache_.clear();
        full_scan_required_ = true;
    }
    const RunSettings settings{
        .minimum_instruction_count = context.options().function_id_minimum_instructions,
        .maximum_names_per_match = context.options().function_id_maximum_matches,
        .create_analysis_bookmarks = context.options().create_analysis_bookmarks,
    };
    if (!indexed_settings_ || *indexed_settings_ != settings) {
        // Threshold and output-option changes can affect functions absent from the triggering event batch.
        full_scan_required_ = true;
    }
    bool full_scan = full_scan_required_;
    std::vector<Address> function_entries;
    if (!full_scan) {
        std::set<Address> affected_entries;
        if (events.empty()) {
            // A missing event address list cannot prove that the accumulated function map was fully considered.
            full_scan = true;
        }
        for (const auto& event : events) {
            if (event.removed || (event.kind != EventKind::function_added && event.kind != EventKind::function_changed) ||
                event.addresses.empty()) {
                full_scan = true;
                break;
            }
            for (const Address entry : event.addresses) {
                if (context.functions().contains(entry)) {
                    affected_entries.insert(entry);
                } else {
                    // Removed or carved entries cannot retain a stale answer for a later address reuse.
                    identification_cache_.erase(entry);
                }
            }
        }
        if (!full_scan) {
            function_entries.assign(affected_entries.begin(), affected_entries.end());
        }
    }
    if (full_scan) {
        function_entries.reserve(context.functions().size());
        for (const auto& [entry, function] : context.functions()) {
            static_cast<void>(function);
            function_entries.push_back(entry);
        }
        // A rare fallback may follow removals; discard only entries no longer present in the selected function map.
        for (auto cached = identification_cache_.begin(); cached != identification_cache_.end();) {
            if (!context.functions().contains(cached->first)) {
                cached = identification_cache_.erase(cached);
            } else {
                ++cached;
            }
        }
    }
    const auto work_function_count = function_entries.size();
    const std::string progress_phase = full_scan ? "hashing all eligible function bodies"
                                                 : "rechecking affected function bodies";
    span.attribute("recode.analyzer.full_function_scan", full_scan);
    span.attribute("recode.analyzer.scheduled_function_count", static_cast<std::int64_t>(work_function_count));
    const auto relocation_list = relocations(context);
    span.attribute("recode.analyzer.relocation_count", static_cast<std::int64_t>(relocation_list.size()));
    const fid::RelocationIndex relocation_index{relocation_list};
    span.attribute("recode.analyzer.relocation_index_range_count",
                   static_cast<std::int64_t>(relocation_index.range_count()));
    const fid::ProgramInfo program{{language_id(context)}, std::nullopt, std::nullopt, false};
    std::size_t functions_examined{};
    std::size_t instructions_examined{};
    for (const Address entry : function_entries) {
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        const auto* function = context.function_at(entry);
        if (function == nullptr) {
            identification_cache_.erase(entry);
            continue;
        }
        ++functions_examined;
        if ((functions_examined % 512U) == 0U) {
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Function ID",
                .phase = progress_phase,
                .completed = functions_examined,
                .total = work_function_count,
                .instructions_examined = instructions_examined,
                .functions_examined = functions_examined,
            });
        }
        if (function->external) {
            identification_cache_.erase(entry);
            ++external_exclusions;
            continue;
        }
        if (function->thunk || function->thunk_target.has_value()) {
            identification_cache_.erase(entry);
            ++thunk_exclusions;
            continue;
        }
        if (function->instruction_starts.size() < context.options().function_id_minimum_instructions) {
            identification_cache_.erase(entry);
            ++short_function_exclusions;
            continue;
        }
        ++eligible_functions;
        const auto cached = identification_cache_.find(entry);
        const bool body_is_unchanged =
            cached != identification_cache_.end() &&
            cached->second.instruction_starts.size() == function->instruction_starts.size() &&
            std::equal(cached->second.instruction_starts.begin(), cached->second.instruction_starts.end(),
                       function->instruction_starts.begin());
        if (body_is_unchanged) {
            // Fixed PE bytes and a stable ordered instruction-start set produce the same FID hash. Reapply cached
            // matches so metadata-only edits still receive the same name-priority and symbol behavior as a full pass.
            ++cached_body_reuses;
            if (cached->second.result) {
                ++cached_match_reuses;
                ++matched_functions;
                const auto best_score = cached->second.result->matches.front().overall_score();
                best_score_sum += best_score;
                best_score_max = std::max(best_score_max, best_score);
                trusted_symbol_exclusions +=
                    apply_match(context, *function, *cached->second.result) ? 1U : 0U;
            } else {
                ++no_match_functions;
            }
            continue;
        }
        std::vector<sleigh_runtime::Instruction> instructions;
        instructions.reserve(function->instruction_starts.size());
        for (const auto address : function->instruction_starts) {
            ++instructions_examined;
            const auto instruction = context.instructions().find(address);
            if (instruction == context.instructions().end()) {
                instructions.clear();
                break;
            }
            instructions.push_back(instruction->second.instruction);
        }
        if (instructions.size() < context.options().function_id_minimum_instructions) {
            identification_cache_.erase(entry);
            ++incomplete_body_exclusions;
            continue;
        }
        const auto hash = fid::Hasher::hash_sleigh_indexed(instructions, relocation_index);
        if (!hash) {
            identification_cache_.erase(entry);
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
            identification_cache_.insert_or_assign(
                entry, IdentificationCacheEntry{
                           .instruction_starts = std::vector<Address>(function->instruction_starts.begin(),
                                                                      function->instruction_starts.end()),
                           .result = std::nullopt,
                       });
            continue;
        }
        ++matched_functions;
        const auto best_score = best.matches.front().overall_score();
        best_score_sum += best_score;
        best_score_max = std::max(best_score_max, best_score);
        std::sort(names.begin(), names.end());
        names.erase(std::unique(names.begin(), names.end()), names.end());
        best.names = std::move(names);
        const auto cached_result = identification_cache_.insert_or_assign(
            entry, IdentificationCacheEntry{
                       .instruction_starts = std::vector<Address>(function->instruction_starts.begin(),
                                                                  function->instruction_starts.end()),
                       .result = std::move(best),
                   }).first;
        trusted_symbol_exclusions += apply_match(context, *function, *cached_result->second.result) ? 1U : 0U;
    }
    context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
        .analyzer = "Function ID",
        .phase = cancelled ? "function identification cancelled"
                 : full_scan ? "full function identification complete"
                             : "affected function identification complete",
        .completed = functions_examined,
        .total = work_function_count,
        .instructions_examined = instructions_examined,
        .functions_examined = functions_examined,
    });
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
    span.attribute("recode.analyzer.cached_body_reuses", static_cast<std::int64_t>(cached_body_reuses));
    span.attribute("recode.analyzer.cached_match_reuses", static_cast<std::int64_t>(cached_match_reuses));
    span.attribute("recode.analyzer.no_match_functions", static_cast<std::int64_t>(no_match_functions));
    span.attribute("recode.analyzer.matched_functions", static_cast<std::int64_t>(matched_functions));
    span.attribute("recode.analyzer.trusted_symbol_exclusions",
                   static_cast<std::int64_t>(trusted_symbol_exclusions));
    span.attribute("recode.analyzer.best_score_max", best_score_max);
    span.attribute("recode.analyzer.best_score_average",
                   matched_functions == 0U ? 0.0 : best_score_sum / static_cast<double>(matched_functions));
    span.attribute("recode.analyzer.cancelled", cancelled);
    if (cancelled) {
        // A stopped subset cannot certify that every address in the original batch received a current result.
        full_scan_required_ = true;
    } else {
        full_scan_required_ = false;
        indexed_settings_ = settings;
        indexed_database_generation_ = database_generation_;
    }
    span.result(cancelled ? "cancelled" : matched_functions != 0U ? "matched" : "no_match");
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : matched_functions != 0U ? telemetry::Severity::info : telemetry::Severity::debug,
                   "analyzer", cancelled ? "Function ID matching was cancelled" : "Function ID matching completed",
                   std::array{telemetry::Field{"recode.analyzer.database_count",
                                               static_cast<std::int64_t>(databases_.size())},
                              telemetry::Field{"recode.analyzer.matched_functions",
                                               static_cast<std::int64_t>(matched_functions)},
                              telemetry::Field{"recode.analyzer.trusted_symbol_exclusions",
                                               static_cast<std::int64_t>(trusted_symbol_exclusions)},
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
    // Function answers depend on the entire immutable database set, so any reload invalidates the per-body answers.
    ++database_generation_;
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
