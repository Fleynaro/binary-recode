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

/// Holds the names and uniqueness evidence from Ghidra's raw and underscore match-name strategies.
/// @remarks This module does not link the program demangler, so demangler-derived strategies are omitted rather than
/// approximated by parsing decorated names.
struct FunctionIdMatchNameAnalysis final {
    /// Sorted final labels after exact deduplication and leading-underscore comparison.
    std::vector<std::string> names;
    /// Smallest unique-name count across the raw and leading-underscore sets.
    std::size_t most_optimistic_count{};
    /// The final single label when these strategies prove uniqueness; otherwise no value.
    std::optional<std::string> unique_name;
};

/// Resolves exact and underscore-equivalent FID names without approximating Ghidra's demangler behavior.
/// @param candidate_names Raw names returned by equally scoring FID records; duplicates are removed during analysis.
/// @return Sorted final names and uniqueness evidence from raw and underscore strategies.
[[nodiscard]] FunctionIdMatchNameAnalysis analyze_function_id_match_names(
    std::span<const std::string> candidate_names);

class FunctionIdAnalyzer final : public Analyzer {
public:
/// Returns Ghidra's one-time BYTE_ANALYZER trigger and priority for Function ID.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Hashes eligible functions, queries configured databases, and applies native labels/bookmarks.
    /// @param context Analysis state containing function bodies, decoded instructions, relocation records, and options.
    /// @param events Scheduled changes that caused this callback; the current selected function map is authoritative.
    /// @param cancellation Cooperative stop signal checked during body/relation walks and between database lookups.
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
        /// Whether compiler and source-language database filters are bypassed.
        bool ignore_database_filters{};
        /// Normalized source-language identities used to filter candidate library records.
        std::set<std::string> source_languages;

        /// Supports exact invalidation when caller-visible FID behavior settings change.
        friend bool operator==(const RunSettings&, const RunSettings&) = default;
    };

    /// Stores stable body evidence and the merged database answer for one selected function entry.
    struct IdentificationCacheEntry final {
        /// Ordered instruction starts that produced the cached hash; the PE image and decoder are immutable per context.
        std::vector<Address> instruction_starts;
        /// Stable Function ID digest reused for both lookup and call-family relation scoring.
        std::optional<fid::HashQuad> hash;
        /// Remembers failed or ineligible body hashing so a neighboring function does not retry the same body.
        bool hash_computed{};
        /// Call-family evidence used by Ghidra's parent/child relation score for this entry.
        std::vector<fid::HashQuad> children;
        std::vector<fid::HashQuad> parents;
        /// Distinguishes an analyzed negative result from a body that has not yet been queried.
        bool identification_computed{};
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
    /// Thunk entries grouped by their direct destination for Ghidra-compatible parent-family lookup.
    std::unordered_map<Address, std::vector<Address>> thunk_entries_by_target_;
    /// Direct thunk destination last indexed for each entry; supports incremental index updates.
    std::unordered_map<Address, Address> indexed_thunk_targets_;
    /// Context represented by the reverse-thunk index.
    const AnalysisContext* thunk_indexed_context_{};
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

enum class MatchApplicationOutcome : std::uint8_t { applied, trusted_symbol_excluded, low_score_ambiguous_excluded };

/// Applies one best match unless Ghidra's trusted-symbol or low-score ambiguity rule suppresses all FID markup.
/// @param context Analysis state that owns symbols, source priorities, and bookmarks.
/// @param function Function whose exact entry is being considered for FID markup.
/// @param result Database matches and their score details for the function's current body hash.
/// @return Why markup was or was not applied.
/// @remarks With the default option, imported or user-defined symbols at the entry suppress FID labels and bookmarks;
/// enabling `function_id_always_apply_labels` opts into Ghidra's override behavior.
[[nodiscard]] MatchApplicationOutcome apply_match(AnalysisContext& context, const Function& function,
                                                  const fid::IdentificationResult& result) {
    if (result.names.empty()) {
        return MatchApplicationOutcome::applied;
    }
    if (!context.options().function_id_always_apply_labels &&
        std::ranges::any_of(context.symbols(), [&](const SymbolRecord& symbol) {
            return symbol.address == function.entry &&
                   symbol_source_priority(symbol.source) >= symbol_source_priority(SymbolSource::imported);
        })) {
        // Ghidra ApplyFidEntriesCommand exits before adding either labels or a bookmark for trusted entry symbols.
        return MatchApplicationOutcome::trusted_symbol_excluded;
    }
    const auto name_analysis = analyze_function_id_match_names(result.names);
    if (name_analysis.most_optimistic_count > 1U && !result.matches.empty() &&
        result.matches.front().overall_score() < 30.0F) {
        // ApplyFidEntriesCommand exits before adding labels or a bookmark when its best name analysis is still
        // ambiguous below the multiple-name threshold. Previously native applied those outputs and only gated rename.
        return MatchApplicationOutcome::low_score_ambiguous_excluded;
    }
    const auto limit = std::min<std::size_t>(context.options().function_id_maximum_matches, name_analysis.names.size());
    const auto multiple = !name_analysis.unique_name.has_value();
    const auto prefix = multiple ? "Library Function - Multiple Matches,  " : "Library Function - Single Match,  ";
    for (std::size_t index = 0; index < limit; ++index) {
        // Multiple candidates are alternatives, so none may displace the current primary name by insertion order.
        static_cast<void>(context.add_symbol(
            SymbolRecord{function.entry, function.name, name_analysis.names[index], {}, "function_id", false,
                         !multiple && index == 0U}));
    }
    if (name_analysis.unique_name) {
        // Ghidra's FidAnalyzer calls AutoAnalysisManager.functionModifierChanged() for FID locations after applying
        // names. Revisit the name-sensitive Call-Fixup Installer even though its normal byte/function phase (601)
        // precedes FID (799). The scoped floor keeps the reanalysis limited to this and later analyzer phases.
        AnalysisContext::ScopedEventPriorityFloor reanalysis_scope{context, 601};
        static_cast<void>(context.set_function_name(function.entry, *name_analysis.unique_name));
    }
    if (context.options().create_analysis_bookmarks) {
        static_cast<void>(context.add_bookmark(
            Bookmark{function.entry, "Function ID Analyzer", std::string(prefix) + name_analysis.names.front()}));
    }
    return MatchApplicationOutcome::applied;
}

/// Identifies Ghidra ReferenceType values for which `isCall()` is true.
[[nodiscard]] bool is_call_reference(ReferenceKind kind) noexcept {
    return kind == ReferenceKind::conditional_call || kind == ReferenceKind::unconditional_call ||
           kind == ReferenceKind::computed_call;
}

/// Follows a local thunk chain to the function Ghidra's `getThunkedFunction(true)` would hash.
[[nodiscard]] const Function* resolve_thunk_target(const AnalysisContext& context, const Function* function) {
    std::set<Address> visited;
    while (function != nullptr && (function->thunk || function->thunk_target.has_value())) {
        if (!visited.insert(function->entry).second || !function->thunk_target.has_value()) {
            return nullptr;
        }
        function = context.function_at(*function->thunk_target);
    }
    return function;
}

/// Converts the source-language option to Ghidra's exact set semantics; an empty set means no language filters match.
[[nodiscard]] std::set<std::string> source_language_ids(const AnalysisOptions& options) {
    std::set<std::string> result;
    std::istringstream input{options.source_language};
    std::string value;
    while (std::getline(input, value, ',')) {
        const auto begin = value.find_first_not_of(" \t\r\n");
        if (begin == std::string::npos) {
            continue;
        }
        const auto end = value.find_last_not_of(" \t\r\n");
        result.insert(value.substr(begin, end - begin + 1U));
    }
    return result;
}

} // namespace

/// Resolves candidate names using Ghidra's raw-name and underscore-only stages in sorted order.
/// @param candidate_names Raw names from equally scoring database records; exact duplicates are removed first.
/// @return Final names and the best uniqueness count available without a program-specific demangler.
FunctionIdMatchNameAnalysis analyze_function_id_match_names(std::span<const std::string> candidate_names) {
    const std::set<std::string> raw_names{candidate_names.begin(), candidate_names.end()};
    FunctionIdMatchNameAnalysis result;
    if (raw_names.empty()) {
        return result;
    }

    std::set<std::string> similar_names;
    for (const auto& raw_name : raw_names) {
        const auto first_non_underscore = raw_name.find_first_not_of('_');
        similar_names.emplace(first_non_underscore == std::string::npos ? std::string{}
                                                                        : raw_name.substr(first_non_underscore));
    }
    result.most_optimistic_count = std::min(raw_names.size(), similar_names.size());

    // Ghidra prefers the lexically first raw spelling when all candidates share one underscore-insensitive base.
    if (raw_names.size() == 1U || similar_names.size() == 1U) {
        result.names.push_back(*raw_names.begin());
    } else if (raw_names.size() > similar_names.size()) {
        result.names.assign(similar_names.begin(), similar_names.end());
    } else {
        result.names.assign(raw_names.begin(), raw_names.end());
    }
    if (result.names.size() == 1U) {
        result.unique_name = result.names.front();
    }
    return result;
}

/// Returns FidAnalyzer's `FUNCTION_ID_ANALYSIS.before()` byte events and one-time analysis contract.
AnalyzerDescriptor FunctionIdAnalyzer::descriptor() const {
    AnalyzerDescriptor descriptor{"Function ID", 799, {EventKind::memory_added, EventKind::external_added}, {}};
    descriptor.one_time = true;
    return descriptor;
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
    span.attribute("recode.analyzer.ignore_database_filters", context.options().function_id_ignore_database_filters);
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
    std::size_t low_score_ambiguous_exclusions{};
    double best_score_sum{};
    float best_score_max{};
    bool cancelled = false;
    const auto record_match_application = [&](MatchApplicationOutcome outcome) {
        trusted_symbol_exclusions += outcome == MatchApplicationOutcome::trusted_symbol_excluded ? 1U : 0U;
        low_score_ambiguous_exclusions += outcome == MatchApplicationOutcome::low_score_ambiguous_excluded ? 1U : 0U;
    };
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
        thunk_entries_by_target_.clear();
        indexed_thunk_targets_.clear();
        thunk_indexed_context_ = &context;
        full_scan_required_ = true;
    } else if (indexed_database_generation_ != database_generation_) {
        // New database contents can add or remove matches for every previously hashed body.
        indexed_database_generation_ = database_generation_;
        identification_cache_.clear();
        full_scan_required_ = true;
    }
    const auto source_languages = source_language_ids(context.options());
    const RunSettings settings{
        .minimum_instruction_count = context.options().function_id_minimum_instructions,
        .maximum_names_per_match = context.options().function_id_maximum_matches,
        .create_analysis_bookmarks = context.options().create_analysis_bookmarks,
        .ignore_database_filters = context.options().function_id_ignore_database_filters,
        .source_languages = source_languages,
    };
    if (!indexed_settings_ || *indexed_settings_ != settings) {
        // Threshold and output-option changes can affect functions absent from the triggering event batch.
        full_scan_required_ = true;
        for (auto& [entry, cached] : identification_cache_) {
            static_cast<void>(entry);
            cached.identification_computed = false;
            cached.children.clear();
            cached.parents.clear();
            cached.result.reset();
        }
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

    const auto remove_thunk_index_entry = [&](Address entry) {
        const auto indexed_target = indexed_thunk_targets_.find(entry);
        if (indexed_target == indexed_thunk_targets_.end()) {
            return;
        }
        const auto target = thunk_entries_by_target_.find(indexed_target->second);
        if (target != thunk_entries_by_target_.end()) {
            std::erase(target->second, entry);
            if (target->second.empty()) {
                thunk_entries_by_target_.erase(target);
            }
        }
        indexed_thunk_targets_.erase(indexed_target);
    };
    const auto index_thunk_entry = [&](Address entry) {
        remove_thunk_index_entry(entry);
        const auto* function = context.function_at(entry);
        if (function == nullptr || !function->thunk_target.has_value()) {
            return;
        }
        indexed_thunk_targets_.insert_or_assign(entry, *function->thunk_target);
        auto& entries = thunk_entries_by_target_[*function->thunk_target];
        entries.push_back(entry);
        std::sort(entries.begin(), entries.end());
        entries.erase(std::unique(entries.begin(), entries.end()), entries.end());
    };
    const bool event_coverage_is_incomplete = events.empty() ||
        std::ranges::any_of(events, [](const AnalysisEvent& event) { return event.addresses.empty(); });
    if (thunk_indexed_context_ != &context || (full_scan && event_coverage_is_incomplete)) {
        thunk_entries_by_target_.clear();
        indexed_thunk_targets_.clear();
        thunk_indexed_context_ = &context;
        for (const auto& [entry, function] : context.functions()) {
            if (function.thunk_target.has_value()) {
                indexed_thunk_targets_.emplace(entry, *function.thunk_target);
                thunk_entries_by_target_[*function.thunk_target].push_back(entry);
            }
        }
    } else {
        for (const auto& event : events) {
            for (const Address entry : event.addresses) {
                index_thunk_entry(entry);
            }
        }
    }

    if (!full_scan) {
        // A changed body or call edge affects its own FID family and the one-hop callers/callees whose
        // relation scores include its hash. Recheck those neighbors while keeping metadata-only events cheap.
        std::set<Address> expanded(function_entries.begin(), function_entries.end());
        for (const Address entry : function_entries) {
            const auto* function = context.function_at(entry);
            if (function == nullptr) {
                continue;
            }
            for (const Address instruction : function->instruction_starts) {
                const auto* outgoing = context.reference_indices_from(instruction);
                if (outgoing == nullptr) {
                    continue;
                }
                for (const auto reference_index : *outgoing) {
                    if (reference_index >= context.references().size()) {
                        continue;
                    }
                    const auto& reference = context.references()[reference_index];
                    if (!is_call_reference(reference.kind)) {
                        continue;
                    }
                    if (const auto* target = resolve_thunk_target(context, context.function_containing(reference.target))) {
                        expanded.insert(target->entry);
                    }
                }
            }

            std::vector<Address> incoming_targets{entry};
            if (const auto thunk_entries = thunk_entries_by_target_.find(entry);
                thunk_entries != thunk_entries_by_target_.end()) {
                incoming_targets.insert(incoming_targets.end(), thunk_entries->second.begin(),
                                        thunk_entries->second.end());
            }
            for (const Address target : incoming_targets) {
                const auto* incoming = context.reference_indices_to(target);
                if (incoming == nullptr) {
                    continue;
                }
                for (const auto reference_index : *incoming) {
                    if (reference_index >= context.references().size()) {
                        continue;
                    }
                    const auto& reference = context.references()[reference_index];
                    if (!is_call_reference(reference.kind)) {
                        continue;
                    }
                    if (const auto* parent = context.function_containing(reference.source)) {
                        expanded.insert(parent->entry);
                    }
                }
            }
        }
        function_entries.assign(expanded.begin(), expanded.end());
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
    const fid::ProgramInfo program{
        .language_id = language_id(context),
        .compiler_spec = std::string{"windows"},
        .source_languages = source_languages,
        .ignore_database_filters = context.options().function_id_ignore_database_filters,
    };
    std::size_t functions_examined{};
    std::size_t instructions_examined{};
    std::size_t functions_hashed{};
    std::size_t relation_hash_requests{};
    std::size_t call_relations_observed{};
    const auto hash_function = [&](const Function& function) -> std::optional<fid::HashQuad> {
        auto starts = std::vector<Address>(function.instruction_starts.begin(), function.instruction_starts.end());
        auto& cached = identification_cache_[function.entry];
        if (cached.instruction_starts != starts) {
            cached = IdentificationCacheEntry{.instruction_starts = std::move(starts)};
        }
        if (cached.hash_computed) {
            return cached.hash;
        }
        cached.hash_computed = true;
        ++functions_hashed;
        if (function.external || function.instruction_starts.size() < 4U) {
            return std::nullopt;
        }
        std::vector<sleigh_runtime::Instruction> instructions;
        instructions.reserve(function.instruction_starts.size());
        std::size_t instruction_index{};
        for (const Address address : function.instruction_starts) {
            if ((instruction_index++ % 256U) == 0U && cancellation.is_cancelled()) {
                cancelled = true;
                // A partial body walk is not a reusable negative hash result.
                cached.hash_computed = false;
                return std::nullopt;
            }
            ++instructions_examined;
            const auto instruction = context.instructions().find(address);
            if (instruction == context.instructions().end()) {
                instructions.clear();
                break;
            }
            auto decoded = instruction->second.instruction;
            // Ghidra InstructionDB.getOperandType adds ADDRESS when the operand has a primary listing reference.
            // FunctionID uses ADDRESS|SCALAR to omit address values from the specific hash. Apply that listing
            // overlay only to whole scalar operands; a Scalar nested in a DYNAMIC operand (such as LEA [R8 + 1])
            // remains a value and must not be treated as an address.
            for (const auto reference_index : instruction->second.reference_indices) {
                if (reference_index >= context.references().size()) {
                    continue;
                }
                const auto& reference = context.references()[reference_index];
                if (!reference.operand_index || *reference.operand_index >= decoded.operands.size()) {
                    continue;
                }
                for (auto& object : decoded.operands[*reference.operand_index].objects) {
                    if (object.kind == sleigh_runtime::Operand::HashObject::Kind::scalar && object.whole_scalar) {
                        object.address_scalar = true;
                    }
                }
            }
            instructions.push_back(std::move(decoded));
        }
        if (instructions.size() != function.instruction_starts.size()) {
            ++incomplete_body_exclusions;
            return std::nullopt;
        }
        if (instructions.size() < 4U) {
            return std::nullopt;
        }
        const auto hash = fid::Hasher::hash_sleigh_indexed(instructions, relocation_index);
        if (cancellation.is_cancelled()) {
            cancelled = true;
            // The underlying hasher has no stop parameter, so discard its output if cancellation arrived mid-call.
            cached.hash.reset();
            cached.hash_computed = false;
            return std::nullopt;
        }
        if (!hash) {
            ++hash_failures;
            return std::nullopt;
        }
        cached.hash = *hash;
        return cached.hash;
    };
    const auto call_family = [&](const Function& function, std::vector<fid::HashQuad>& children,
                                 std::vector<fid::HashQuad>& parents) {
        std::map<std::uint64_t, fid::HashQuad> unique_children;
        std::map<std::uint64_t, fid::HashQuad> unique_parents;
        std::set<Address> visited_child_targets;
        // Return before exposing a partial family; the caller will preserve retry coverage after cancellation.
        for (const Address instruction : function.instruction_starts) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                return;
            }
            const auto* outgoing = context.reference_indices_from(instruction);
            if (outgoing == nullptr) {
                continue;
            }
            for (const auto reference_index : *outgoing) {
                if (cancellation.is_cancelled()) {
                    cancelled = true;
                    return;
                }
                if (reference_index >= context.references().size()) {
                    continue;
                }
                const auto& reference = context.references()[reference_index];
                if (!is_call_reference(reference.kind) || !visited_child_targets.insert(reference.target).second) {
                    continue;
                }
                ++call_relations_observed;
                const auto* target = resolve_thunk_target(context, context.function_containing(reference.target));
                if (target == nullptr) {
                    continue;
                }
                ++relation_hash_requests;
                const auto hash = hash_function(*target);
                if (hash) {
                    unique_children.insert_or_assign(hash->full_hash, *hash);
                }
                if (cancelled || cancellation.is_cancelled()) {
                    cancelled = true;
                    return;
                }
            }
        }

        std::set<Address> visited_parents;
        std::set<Address> parent_reference_targets{function.entry};
        if (const auto thunk_entries = thunk_entries_by_target_.find(function.entry);
            thunk_entries != thunk_entries_by_target_.end()) {
            parent_reference_targets.insert(thunk_entries->second.begin(), thunk_entries->second.end());
        }
        for (const Address target : parent_reference_targets) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                return;
            }
            const auto* incoming = context.reference_indices_to(target);
            if (incoming == nullptr) {
                continue;
            }
            for (const auto reference_index : *incoming) {
                if (cancellation.is_cancelled()) {
                    cancelled = true;
                    return;
                }
                if (reference_index >= context.references().size()) {
                    continue;
                }
                const auto& reference = context.references()[reference_index];
                if (!is_call_reference(reference.kind)) {
                    continue;
                }
                const auto* parent = context.function_containing(reference.source);
                if (parent == nullptr || !visited_parents.insert(parent->entry).second) {
                    continue;
                }
                ++call_relations_observed;
                ++relation_hash_requests;
                const auto hash = hash_function(*parent);
                if (hash) {
                    unique_parents.insert_or_assign(hash->full_hash, *hash);
                }
                if (cancelled || cancellation.is_cancelled()) {
                    cancelled = true;
                    return;
                }
            }
        }
        children.reserve(unique_children.size());
        for (auto& [hash_value, hash] : unique_children) {
            static_cast<void>(hash_value);
            children.push_back(std::move(hash));
        }
        parents.reserve(unique_parents.size());
        for (auto& [hash_value, hash] : unique_parents) {
            static_cast<void>(hash_value);
            parents.push_back(std::move(hash));
        }
    };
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
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
        }
        if (function->external) {
            auto& cached = identification_cache_[entry];
            cached.identification_computed = false;
            cached.result.reset();
            ++external_exclusions;
            continue;
        }
        if (function->thunk || function->thunk_target.has_value()) {
            auto& cached = identification_cache_[entry];
            cached.identification_computed = false;
            cached.result.reset();
            ++thunk_exclusions;
            continue;
        }
        if (function->instruction_starts.size() < context.options().function_id_minimum_instructions) {
            auto& cached = identification_cache_[entry];
            cached.identification_computed = false;
            cached.result.reset();
            ++short_function_exclusions;
            continue;
        }
        ++eligible_functions;
        const auto hash = hash_function(*function);
        if (cancellation.is_cancelled()) {
            auto& interrupted = identification_cache_[entry];
            interrupted.hash.reset();
            interrupted.hash_computed = false;
            cancelled = true;
        }
        if (cancelled) {
            break;
        }
        if (!hash) {
            auto& cached = identification_cache_[entry];
            cached.children.clear();
            cached.parents.clear();
            cached.identification_computed = true;
            cached.result.reset();
            ++no_match_functions;
            continue;
        }
        std::vector<fid::HashQuad> children;
        std::vector<fid::HashQuad> parents;
        call_family(*function, children, parents);
        if (cancelled) {
            break;
        }
        auto& cached = identification_cache_[entry];
        const bool answer_is_unchanged = cached.identification_computed && cached.hash == hash &&
                                         cached.children == children && cached.parents == parents;
        if (answer_is_unchanged) {
            // Body hashes alone are not enough: Ghidra scores FID candidates with the current caller/callee family.
            ++cached_body_reuses;
            if (cached.result) {
                ++cached_match_reuses;
                ++matched_functions;
                const auto best_score = cached.result->matches.front().overall_score();
                best_score_sum += best_score;
                best_score_max = std::max(best_score_max, best_score);
                record_match_application(apply_match(context, *function, *cached.result));
            } else {
                ++no_match_functions;
            }
            continue;
        }
        const fid::FunctionContext query{*hash, children, parents};
        std::vector<fid::Match> all_matches;
        for (const auto& database : databases_) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            ++database_queries;
            const auto identified = database.identify(query, program);
            if (cancellation.is_cancelled()) {
                // Discard this database's completed answer rather than caching a partially aggregated result set.
                cancelled = true;
                break;
            }
            if (!identified || identified->matches.empty()) {
                continue;
            }
            ++database_matches;
            all_matches.insert(all_matches.end(), identified->matches.begin(), identified->matches.end());
        }
        if (cancelled) {
            break;
        }
        cached.children = std::move(children);
        cached.parents = std::move(parents);
        cached.identification_computed = true;
        cached.result.reset();
        if (all_matches.empty()) {
            ++no_match_functions;
            continue;
        }
        std::stable_sort(all_matches.begin(), all_matches.end(), [](const fid::Match& left, const fid::Match& right) {
            return left.overall_score() > right.overall_score();
        });
        const float highest_score = all_matches.front().overall_score();
        fid::IdentificationResult best{.hash = *hash};
        for (const auto& match : all_matches) {
            if (match.overall_score() != highest_score) {
                break;
            }
            best.names.push_back(match.function.name);
            best.matches.push_back(match);
        }
        std::sort(best.names.begin(), best.names.end());
        best.names.erase(std::unique(best.names.begin(), best.names.end()), best.names.end());
        ++matched_functions;
        const auto best_score = highest_score;
        best_score_sum += best_score;
        best_score_max = std::max(best_score_max, best_score);
        cached.result = std::move(best);
        record_match_application(apply_match(context, *function, *cached.result));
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
    span.attribute("recode.analyzer.functions_hashed", static_cast<std::int64_t>(functions_hashed));
    span.attribute("recode.analyzer.relation_hash_requests", static_cast<std::int64_t>(relation_hash_requests));
    span.attribute("recode.analyzer.call_relations_observed", static_cast<std::int64_t>(call_relations_observed));
    span.attribute("recode.analyzer.database_queries", static_cast<std::int64_t>(database_queries));
    span.attribute("recode.analyzer.database_matches", static_cast<std::int64_t>(database_matches));
    span.attribute("recode.analyzer.cached_body_reuses", static_cast<std::int64_t>(cached_body_reuses));
    span.attribute("recode.analyzer.cached_match_reuses", static_cast<std::int64_t>(cached_match_reuses));
    span.attribute("recode.analyzer.no_match_functions", static_cast<std::int64_t>(no_match_functions));
    span.attribute("recode.analyzer.matched_functions", static_cast<std::int64_t>(matched_functions));
    span.attribute("recode.analyzer.trusted_symbol_exclusions",
                   static_cast<std::int64_t>(trusted_symbol_exclusions));
    span.attribute("recode.analyzer.low_score_ambiguous_exclusions",
                   static_cast<std::int64_t>(low_score_ambiguous_exclusions));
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
                              telemetry::Field{"recode.analyzer.low_score_ambiguous_exclusions",
                                               static_cast<std::int64_t>(low_score_ambiguous_exclusions)},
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
