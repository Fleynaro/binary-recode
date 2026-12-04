// Module purpose: This module coordinates analyzer registration, execution ordering, and publication of analysis facts.
// It bridges individual analyzer implementations to the shared AnalysisContext while preserving cancellation, progress,
// and telemetry boundaries.
export module analyzer_manager;

import analyzer_base;
import analyzer_cancellation_token;
import analyzer_context;
import analyzer_execution_trace;
import analyzer_registry;
import analyzer_types;
import recode.observability.telemetry;
import std;

// MSVC does not emit inline definitions from independently compiled named
// module interfaces unless the owning class is explicitly exported.
#if defined(_MSC_VER)
#define GHIDRA_ANALYZER_MODULE_EXPORT __declspec(dllexport)
#else
#define GHIDRA_ANALYZER_MODULE_EXPORT
#endif

export namespace recode::analyzer {

namespace telemetry = recode::observability::telemetry;

class AutoAnalysisManager;

/// Supplies the aggregate target's feature registrations without making the
/// shared runtime depend on every optional analyzer library.
export void register_builtin_analyzers_impl(AutoAnalysisManager& manager);

/// Coalesces program events and executes eligible analyzers by priority.
export class GHIDRA_ANALYZER_MODULE_EXPORT AutoAnalysisManager final {
private:
    /// Reads and validates the deferred scheduler queue paired with a context checkpoint.
    /// @param path Binary scheduler file written at the cache-phase boundary.
    /// @param expected_key Cache identity already validated against the completion manifest.
    /// @return Scheduler continuation after schema and cache-key validation.
    /// @throws std::runtime_error When Glaze cannot read the file or its schema/key is incompatible.
    [[nodiscard]] static AnalyzerPhaseCacheSchedulerState
    read_phase_cache_scheduler(const std::filesystem::path& path, std::string_view expected_key);

    /// Writes the portable deferred scheduler queue before publishing the completion manifest.
    /// @param state Scheduler counters, completed phase counts, and deferred callback inputs.
    /// @param path Temporary binary file that is renamed only after successful encoding.
    /// @return No value; throws when Glaze cannot encode or open the file.
    static void write_phase_cache_scheduler(const AnalyzerPhaseCacheSchedulerState& state,
                                            const std::filesystem::path& path);

    /// Returns a bounded stable name for event telemetry without exposing address-bearing event payloads.
    /// @param kind Analysis event kind whose stable category is recorded on telemetry.
    /// @return Lowercase category name suitable for a span attribute key.
    [[nodiscard]] static std::string_view event_kind_name(EventKind kind) noexcept {
        switch (kind) {
            case EventKind::memory_added: return "memory_added";
            case EventKind::code_added: return "code_added";
            case EventKind::function_added: return "function_added";
            case EventKind::function_changed: return "function_changed";
            case EventKind::function_body_changed: return "function_body_changed";
            case EventKind::data_added: return "data_added";
            case EventKind::reference_added: return "reference_added";
            case EventKind::constant_added: return "constant_added";
            case EventKind::external_added: return "external_added";
            case EventKind::external_changed: return "external_changed";
            case EventKind::external_entry_added: return "external_entry_added";
            case EventKind::symbol_added: return "symbol_added";
            case EventKind::data_archive_added: return "data_archive_added";
            case EventKind::address_table_added: return "address_table_added";
            case EventKind::embedded_media_added: return "embedded_media_added";
            case EventKind::pdb_symbol_added: return "pdb_symbol_added";
            case EventKind::pdb_type_added: return "pdb_type_added";
            case EventKind::flow_changed: return "flow_changed";
            case EventKind::function_name_changed: return "function_name_changed";
            case EventKind::function_modifier_changed: return "function_modifier_changed";
        }
        return "unknown";
    }

    /// Records a scheduler event cap without narrowing an unbounded sentinel into a negative telemetry value.
    /// @param span Analysis span that owns the event-budget attribute.
    /// @param key Stable attribute name used for the configured event budget.
    /// @param maximum_events Configured cap; the largest size_t value means no policy cap.
    static void record_event_budget(telemetry::Span& span, std::string_view key, std::size_t maximum_events) {
        if (maximum_events == std::numeric_limits<std::size_t>::max()) {
            // Preserve the product default as an explicit, readable state instead of serializing SIZE_MAX as -1.
            span.attribute(key, "unbounded");
        } else if (maximum_events > static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max())) {
            // Keep deliberately large caller-supplied limits accurate when OpenTelemetry's integer type is signed.
            span.attribute(key, std::to_string(maximum_events));
        } else {
            span.attribute(key, static_cast<std::int64_t>(maximum_events));
        }
    }

    /// Resolves each legacy analyzer name to the option that gates its implementation.
    /// @param options Effective configuration snapshot used for this analysis run.
    /// @param analyzer_name Stable descriptor name supplied by the analyzer registry.
    /// @return The effective enablement value, or no value for non-gated lifecycle analyzers.
    [[nodiscard]] static std::optional<bool> analyzer_enabled(const AnalysisOptions& options,
                                                              std::string_view analyzer_name) noexcept {
        if (analyzer_name == "Aggressive Instruction Finder") return options.aggressive_instruction_finder;
        if (analyzer_name == "Apply Data Archives") return options.apply_data_archives;
        if (analyzer_name == "ASCII Strings") return options.ascii_strings;
        if (analyzer_name == "Call Convention ID") return options.call_convention_id;
        if (analyzer_name == "Call-Fixup Installer") return options.call_fixup_installer;
        if (analyzer_name == "Condense Filler Bytes") return options.condense_filler_bytes;
        if (analyzer_name == "Constant Propagation") return options.constant_propagation;
        if (analyzer_name == "Create Address Tables") return options.create_address_tables;
        if (analyzer_name == "Data Reference") return options.data_reference;
        if (analyzer_name == "Decompiler Parameter ID") return options.decompiler_parameter_id;
        if (analyzer_name == "Decompiler Switch Analysis") return options.decompiler_switch_analysis;
        // Keep the live analyzer label and the option key aligned so a disabled demangler is not reported as selected.
        if (analyzer_name == "Demangler Microsoft" || analyzer_name == "Microsoft Demangler")
            return options.demangler_microsoft;
        if (analyzer_name == "Disassemble Entry Points") return options.disassemble_entry_points;
        if (analyzer_name == "Embedded Media") return options.embedded_media;
        if (analyzer_name == "External Entry References") return options.external_entry_references;
        if (analyzer_name == "Function ID") return options.function_id;
        if (analyzer_name == "Function Start Pre Search") return options.function_start_pre_search;
        if (analyzer_name == "Function Start Search" || analyzer_name == "Function Start Search In Functions")
            return options.function_start_search;
        if (analyzer_name == "Function Start Search After Code") return options.function_start_after_code;
        if (analyzer_name == "Function Start Search After Data") return options.function_start_after_data;
        if (analyzer_name == "Undefined Function Coverage") return options.undefined_function_coverage;
        if (analyzer_name == "Data Referenced Function Discovery")
            return options.data_referenced_function_discovery;
        if (analyzer_name == "Non-Returning Functions - Known") return options.known_non_returning_functions;
        if (analyzer_name == "Non-Returning Functions - Discovered") return options.discovered_non_returning_functions;
        if (analyzer_name == "PDB MSDIA") return options.pdb_msdia;
        if (analyzer_name == "PDB Universal") return options.pdb_universal;
        if (analyzer_name == "Reference") return options.reference;
        if (analyzer_name == "Scalar Operand References") return options.scalar_operand_references;
        if (analyzer_name == "Shared Return Calls" ||
            analyzer_name == "Shared Return Calls - Function" ||
            analyzer_name == "Shared Return Calls - Instruction")
            return options.shared_return_calls;
        if (analyzer_name == "Stack") return options.stack;
        if (analyzer_name == "Create Thunks Early")
            return options.subroutine_references && options.create_thunks_early;
        if (analyzer_name == "Subroutine References") return options.subroutine_references;
        if (analyzer_name == "Variadic Function Signature Override") return options.variadic_function_signature_override;
        if (analyzer_name == "WindowsPE x86 Propagate External Parameters")
            return options.windows_pe_x86_propagate_external_parameters;
        if (analyzer_name == "WindowsResourceReference") return options.windows_resource_reference;
        if (analyzer_name == "x86 Constant Reference Analyzer") return options.x86_constant_reference;
        return std::nullopt;
    }

    /// Hashes the ordered analyzer registry contract into a bounded pipeline identity.
    /// @param analyzers Registered implementations whose names, priority and trigger sets define the pipeline.
    /// @return Stable FNV-1a digest string that changes when a registered analyzer contract changes.
    [[nodiscard]] static std::string analyzer_set_identity(const std::vector<std::unique_ptr<Analyzer>>& analyzers) {
        std::uint64_t hash = 14695981039346656037ULL;
        const auto mix = [&hash](unsigned char value) {
            hash ^= value;
            hash *= 1099511628211ULL;
        };
        for (const auto& analyzer : analyzers) {
            const auto descriptor = analyzer->descriptor();
            for (const unsigned char value : descriptor.name) {
                mix(value);
            }
            mix(0U);
            for (unsigned shift = 0; shift < 32; shift += 8) {
                mix(static_cast<unsigned char>((static_cast<std::uint32_t>(descriptor.priority) >> shift) & 0xffU));
            }
            for (const auto trigger : descriptor.triggers) {
                mix(static_cast<unsigned char>(trigger));
            }
            mix(0xfeU);
            if (descriptor.initial_reanalysis_event) {
                mix(static_cast<unsigned char>(*descriptor.initial_reanalysis_event));
            }
            mix(0xfdU);
            for (const auto& [source, callback] : descriptor.callback_event_aliases) {
                mix(static_cast<unsigned char>(source));
                mix(static_cast<unsigned char>(callback));
            }
            mix(0xffU);
        }
        std::ostringstream identity;
        identity << "fnv1a64:" << std::hex << std::setw(16) << std::setfill('0') << hash;
        return identity.str();
    }

    /// Holds bounded before/after artifact counts used to attribute outputs to one analyzer invocation.
    struct ArtifactCounts {
        std::size_t instructions{};
        std::size_t functions{};
        std::size_t references{};
        std::size_t data{};
        std::size_t symbols{};
        std::size_t stack_facts{};
        std::size_t constants{};
        std::size_t bookmarks{};
        std::size_t address_tables{};
        std::size_t embedded_media{};
        std::size_t pdb_symbols{};
        std::size_t pdb_types{};
        std::size_t archives{};
        std::size_t external_entries{};
        std::size_t strings{};
        std::size_t candidate_starts{};
        std::size_t named_functions{};
        std::size_t committed_signatures{};
        std::size_t no_return_functions{};
        std::size_t thunk_functions{};
        std::size_t functions_with_stack_frames{};
        std::size_t flow_overrides{};
        std::size_t external_no_return_symbols{};
    };

    /// Counts current analyzer outputs while keeping names and payloads out of telemetry.
    /// @param context Analysis state whose artifact families are summarized.
    /// @return Bounded counts for before/after mutation comparison.
    [[nodiscard]] static ArtifactCounts artifact_counts(const AnalysisContext& context) {
        // Analyzer callbacks run many times against a growing GTA5-sized context; exact cached aggregates keep
        // progress attribution from rescanning every function and reference before and after each callback.
        const auto& statistics = context.artifact_statistics();
        ArtifactCounts counts{context.instructions_.size(), context.functions_.size(), context.references_.size(),
                              context.data_.size(), context.symbols_.size(), statistics.stack_variables,
                              context.constant_facts_.size(), context.bookmarks_.size(), context.address_tables_.size(),
                              context.embedded_media_.size(), context.pdb_symbols_.size(), context.pdb_types_.size(),
                              context.data_archives_.size(), context.external_entries_.size(), context.strings_.size(),
                              context.potential_function_starts_.size(), context.function_candidate_proposal_count_};
        counts.functions += static_cast<std::size_t>(std::ranges::count_if(
            context.external_symbols_, [](const ExternalSymbol& symbol) { return symbol.function; }));
        counts.named_functions = statistics.named_functions;
        counts.committed_signatures = statistics.committed_signatures;
        counts.no_return_functions = statistics.no_return_functions;
        counts.thunk_functions = statistics.thunk_functions;
        counts.functions_with_stack_frames = statistics.functions_with_stack_frames;
        counts.flow_overrides = statistics.flow_overrides;
        counts.external_no_return_symbols = statistics.external_no_return_symbols;
        return counts;
    }

    /// Converts analyzer scheduler counts into a stable JSONL artifact-family order.
    [[nodiscard]] static std::array<AnalyzerTraceArtifactCount, 23>
    trace_artifact_counts(const ArtifactCounts& counts) {
        return {{{"instructions", static_cast<std::uint64_t>(counts.instructions)},
                 {"functions", static_cast<std::uint64_t>(counts.functions)},
                 {"references", static_cast<std::uint64_t>(counts.references)},
                 {"data", static_cast<std::uint64_t>(counts.data)},
                 {"symbols", static_cast<std::uint64_t>(counts.symbols)},
                 {"stack_facts", static_cast<std::uint64_t>(counts.stack_facts)},
                 {"constants", static_cast<std::uint64_t>(counts.constants)},
                 {"bookmarks", static_cast<std::uint64_t>(counts.bookmarks)},
                 {"address_tables", static_cast<std::uint64_t>(counts.address_tables)},
                 {"embedded_media", static_cast<std::uint64_t>(counts.embedded_media)},
                 {"pdb_symbols", static_cast<std::uint64_t>(counts.pdb_symbols)},
                 {"pdb_types", static_cast<std::uint64_t>(counts.pdb_types)},
                 {"archives", static_cast<std::uint64_t>(counts.archives)},
                 {"external_entries", static_cast<std::uint64_t>(counts.external_entries)},
                 {"strings", static_cast<std::uint64_t>(counts.strings)},
                 {"function_start_candidates", static_cast<std::uint64_t>(counts.candidate_starts)},
                 {"named_functions", static_cast<std::uint64_t>(counts.named_functions)},
                 {"committed_signatures", static_cast<std::uint64_t>(counts.committed_signatures)},
                 {"no_return_functions", static_cast<std::uint64_t>(counts.no_return_functions)},
                 {"thunk_functions", static_cast<std::uint64_t>(counts.thunk_functions)},
                 {"functions_with_stack_frames", static_cast<std::uint64_t>(counts.functions_with_stack_frames)},
                 {"flow_overrides", static_cast<std::uint64_t>(counts.flow_overrides)},
                 {"external_no_return_symbols", static_cast<std::uint64_t>(counts.external_no_return_symbols)}}};
    }

    /// Adds one scheduled analyzer callback's duration, event traffic, and net artifact changes to its row.
    /// @param analyzer Progress row owned by the current analysis run.
    /// @param elapsed Callback-only steady-clock duration, excluding scheduler and result-accounting work.
    /// @param input_event_count Coalesced event records dispatched to this invocation.
    /// @param input_address_count Distinct addresses named by this invocation's event records.
    /// @param output_events Raw state-change records emitted before the next scheduler dispatch.
    /// @param before Artifact collection sizes captured immediately before the callback.
    /// @param after Artifact collection sizes observed after the callback, including partial state on failure.
    static void record_progress_metrics(AnalyzerProgressEntry& analyzer, std::chrono::steady_clock::duration elapsed,
                                        std::size_t input_event_count, std::size_t input_address_count,
                                        const std::vector<AnalysisEvent>& output_events,
                                        const ArtifactCounts& before, const ArtifactCounts& after) {
        add_progress_duration(analyzer, elapsed);
        analyzer.input_event_count += static_cast<std::uint64_t>(input_event_count);
        analyzer.input_address_count += static_cast<std::uint64_t>(input_address_count);
        for (const auto& event : output_events) {
            analyzer.emitted_event_count += event.source_event_count;
        }
        const auto delta = [&](std::size_t after_count, std::size_t before_count) {
            return static_cast<std::int64_t>(after_count) - static_cast<std::int64_t>(before_count);
        };
        analyzer.entity_delta.instructions += delta(after.instructions, before.instructions);
        analyzer.entity_delta.functions += delta(after.functions, before.functions);
        analyzer.entity_delta.references += delta(after.references, before.references);
        analyzer.entity_delta.data_items += delta(after.data, before.data);
        analyzer.entity_delta.symbols += delta(after.symbols, before.symbols);
        analyzer.entity_delta.stack_variables += delta(after.stack_facts, before.stack_facts);
        analyzer.entity_delta.constants += delta(after.constants, before.constants);
        analyzer.entity_delta.bookmarks += delta(after.bookmarks, before.bookmarks);
        analyzer.entity_delta.address_tables += delta(after.address_tables, before.address_tables);
        analyzer.entity_delta.embedded_media += delta(after.embedded_media, before.embedded_media);
        analyzer.entity_delta.pdb_symbols += delta(after.pdb_symbols, before.pdb_symbols);
        analyzer.entity_delta.pdb_types += delta(after.pdb_types, before.pdb_types);
        analyzer.entity_delta.data_archives += delta(after.archives, before.archives);
        analyzer.entity_delta.external_entries += delta(after.external_entries, before.external_entries);
        analyzer.entity_delta.strings += delta(after.strings, before.strings);
        analyzer.entity_delta.function_start_candidates += delta(after.candidate_starts, before.candidate_starts);
    }

    /// Accumulates monotonic callback time without charging scheduler dispatch or progress serialization.
    /// @param analyzer Progress row that owns the elapsed time.
    /// @param elapsed Nonnegative steady-clock interval measured around one analyzer callback.
    static void add_progress_duration(AnalyzerProgressEntry& analyzer, std::chrono::steady_clock::duration elapsed) {
        const auto elapsed_microseconds = std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count();
        if (elapsed_microseconds > 0)
            analyzer.elapsed_microseconds += static_cast<std::uint64_t>(elapsed_microseconds);
    }

    /// Records before counts or signed deltas for every stable artifact family.
    /// @param span Active analyzer invocation span receiving the values.
    /// @param counts Artifact snapshot at the selected boundary.
    /// @param prefix Attribute prefix identifying before-count or output-delta fields.
    /// @param previous Optional prior snapshot; absence records absolute counts.
    static void record_artifact_counts(telemetry::Span& span, const ArtifactCounts& counts, std::string_view prefix,
                                       const ArtifactCounts* previous = nullptr) {
        const auto record = [&](std::string_view family, std::size_t value, std::size_t before = 0U) {
            const std::string key = "recode.analysis." + std::string{prefix} + "." + std::string{family};
            const auto signed_value = previous == nullptr
                                          ? static_cast<std::int64_t>(value)
                                          : static_cast<std::int64_t>(value) - static_cast<std::int64_t>(before);
            span.attribute(key, signed_value);
        };
        record("instructions", counts.instructions, previous == nullptr ? 0U : previous->instructions);
        record("functions", counts.functions, previous == nullptr ? 0U : previous->functions);
        record("references", counts.references, previous == nullptr ? 0U : previous->references);
        record("data", counts.data, previous == nullptr ? 0U : previous->data);
        record("symbols", counts.symbols, previous == nullptr ? 0U : previous->symbols);
        record("stack_facts", counts.stack_facts, previous == nullptr ? 0U : previous->stack_facts);
        record("constants", counts.constants, previous == nullptr ? 0U : previous->constants);
        record("bookmarks", counts.bookmarks, previous == nullptr ? 0U : previous->bookmarks);
        record("address_tables", counts.address_tables, previous == nullptr ? 0U : previous->address_tables);
        record("embedded_media", counts.embedded_media, previous == nullptr ? 0U : previous->embedded_media);
        record("pdb_symbols", counts.pdb_symbols, previous == nullptr ? 0U : previous->pdb_symbols);
        record("pdb_types", counts.pdb_types, previous == nullptr ? 0U : previous->pdb_types);
        record("archives", counts.archives, previous == nullptr ? 0U : previous->archives);
        record("external_entries", counts.external_entries, previous == nullptr ? 0U : previous->external_entries);
        record("strings", counts.strings, previous == nullptr ? 0U : previous->strings);
        record("function_start_candidates", counts.candidate_starts,
               previous == nullptr ? 0U : previous->candidate_starts);
        record("named_functions", counts.named_functions, previous == nullptr ? 0U : previous->named_functions);
        record("committed_signatures", counts.committed_signatures,
               previous == nullptr ? 0U : previous->committed_signatures);
        record("no_return_functions", counts.no_return_functions,
               previous == nullptr ? 0U : previous->no_return_functions);
        record("thunk_functions", counts.thunk_functions, previous == nullptr ? 0U : previous->thunk_functions);
        record("functions_with_stack_frames", counts.functions_with_stack_frames,
               previous == nullptr ? 0U : previous->functions_with_stack_frames);
        record("flow_overrides", counts.flow_overrides, previous == nullptr ? 0U : previous->flow_overrides);
        record("external_no_return_symbols", counts.external_no_return_symbols,
               previous == nullptr ? 0U : previous->external_no_return_symbols);
    }

    /// Records nonzero canonical mutation outcomes and reports whether any state-changing result occurred.
    /// @param span Analyzer invocation span receiving mutation outcome deltas.
    /// @param before Aggregate mutation counters captured before the analyzer ran.
    /// @param after Aggregate mutation counters captured after the analyzer returned.
    /// @return True when at least one mutation applied or refined analysis state.
    [[nodiscard]] static bool record_mutation_deltas(
        telemetry::Span& span,
        const std::map<std::string, AnalysisContext::MutationCounts, std::less<>>& before,
        const std::map<std::string, AnalysisContext::MutationCounts, std::less<>>& after) {
        bool changed = false;
        for (const auto& [family, after_counts] : after) {
            const auto previous = before.find(family);
            const AnalysisContext::MutationCounts empty{};
            const auto& before_counts = previous == before.end() ? empty : previous->second;
            const std::string prefix = "recode.analysis.mutation." + family + ".";
            const auto record = [&span, &prefix](std::string_view outcome, std::size_t current, std::size_t prior) {
                const auto delta = current - prior;
                if (delta != 0U) {
                    span.attribute(prefix + std::string{outcome}, static_cast<std::int64_t>(delta));
                }
            };
            record("attempted", after_counts.attempted, before_counts.attempted);
            record("applied", after_counts.applied, before_counts.applied);
            record("merged", after_counts.merged, before_counts.merged);
            record("duplicate_noop", after_counts.duplicate_noop, before_counts.duplicate_noop);
            record("superseded_by_priority", after_counts.superseded_by_priority,
                   before_counts.superseded_by_priority);
            record("overlap_rejected", after_counts.overlap_rejected, before_counts.overlap_rejected);
            record("rejected", after_counts.rejected, before_counts.rejected);
            changed = changed || after_counts.applied != before_counts.applied ||
                      after_counts.merged != before_counts.merged;
        }
        return changed;
    }

public:
    /// Creates a manager attached to one mutable analysis context.
    explicit AutoAnalysisManager(AnalysisContext& context) : context_(context) {}

    /// Registers one future analyzer implementation.
    void register_analyzer(std::unique_ptr<Analyzer> analyzer) {
        registry_.register_analyzer(std::move(analyzer));
    }

    /// Registers all requested built-in analyzers through the aggregate target adapter.
    void register_builtin_analyzers() {
        register_builtin_analyzers_impl(*this);
    }

    /// Installs a best-effort observer for scheduler stage snapshots.
    /// @param handler Callback that receives small lifecycle snapshots; an empty handler disables progress reporting.
    void set_progress_handler(AnalysisProgressHandler handler) {
        progress_handler_ = std::move(handler);
    }

    /// Requests cancellation of the current or next run.
    void cancel() noexcept {
        cancellation_.cancel();
    }

    /// Runs the event-driven pipeline from the imported PE memory set.
    /// The initial callback is one coalesced memory-added event, matching Ghidra's `blockAdded(AddressSetView)`
    /// scheduling model; entry-point metadata is discovered by the entry-point analyzer from the loaded set.
    /// @return The aggregate analysis status, executed analyzer names, and any bounded scheduler errors.
    [[nodiscard]] AnalysisResult analyze() {
        std::vector<Address> seeds;
        std::vector<AddressRange> memory_ranges;
        for (const auto& region : context_.image().memory_regions()) {
            if (!region.initialized || region.size == 0U) {
                continue;
            }
            std::uint64_t range_size = region.size;
            if (!region.headers && region.section_index && *region.section_index < context_.image().sections().size()) {
                // Ghidra maps section padding up to the section-alignment boundary. The native image keeps exact
                // region sizes for byte reads, while the initial analyzer AddressSet must include that loader range.
                const auto virtual_extent = context_.image().sections()[*region.section_index].virtual_extent;
                if (virtual_extent != 0U) {
                    range_size = virtual_extent;
                }
            }
            const Address end_offset = static_cast<Address>(range_size - 1U);
            if (region.start <= std::numeric_limits<Address>::max() - end_offset) {
                memory_ranges.push_back(AddressRange{region.start, region.start + end_offset});
            }
        }
        std::ranges::sort(memory_ranges, {}, &AddressRange::start);
        std::vector<AddressRange> merged_memory_ranges;
        merged_memory_ranges.reserve(memory_ranges.size());
        for (const AddressRange& range : memory_ranges) {
            if (merged_memory_ranges.empty()) {
                merged_memory_ranges.push_back(range);
                continue;
            }
            auto& previous = merged_memory_ranges.back();
            const bool touches = range.start <= previous.end ||
                                 (previous.end != std::numeric_limits<Address>::max() &&
                                  range.start == previous.end + 1U);
            if (touches) {
                previous.end = std::max(previous.end, range.end);
            } else {
                merged_memory_ranges.push_back(range);
            }
        }
        seeds.reserve(merged_memory_ranges.size());
        for (const AddressRange& range : merged_memory_ranges) {
            seeds.push_back(range.start);
        }
        // Ghidra's `reAnalyzeAll(null)` adds the whole external address space before the loaded image AddressSet.
        // Keep this in a separate range channel so byte analyzers do not try to read it as PE image storage.
        const std::vector<AddressRange> external_memory_ranges{
            AddressRange{0U, static_cast<Address>(std::numeric_limits<std::uint32_t>::max())}};
        seeds.insert(seeds.begin(), 0U);
        return analyze(std::span<const Address>{seeds}, std::span<const AddressRange>{merged_memory_ranges}, true,
                       std::span<const AddressRange>{external_memory_ranges});
    }

    /// Runs the scheduler from explicit seed addresses with deterministic priorities.
    /// @param seeds Point addresses supplied to the initial memory-added event.
    /// @return The aggregate analysis status, executed analyzer names, and any bounded scheduler errors.
    [[nodiscard]] AnalysisResult analyze(std::span<const Address> seeds) {
        return analyze(seeds, std::span<const AddressRange>{});
    }

    /// Runs the scheduler from point seeds and optional complete mapped-block ranges.
    /// @param seeds Point addresses supplied to the initial memory-added event.
    /// @param memory_ranges Inclusive initialized memory blocks corresponding to their start-address seeds.
    /// @return The aggregate analysis status, executed analyzer names, and any bounded scheduler errors.
    // Ported from Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java.
    // Relevant methods: startAnalysis(), scheduleAnalysis(), and the event-driven
    // AnalysisTaskList/AnalysisScheduler dispatch loop.
    [[nodiscard]] AnalysisResult analyze(std::span<const Address> seeds,
                                         std::span<const AddressRange> memory_ranges) {
        return analyze(seeds, memory_ranges, false);
    }

    /// Runs the scheduler with a bulk imported-memory event when requested by the full-image entry point.
    /// @param seeds Initial event point addresses; for bulk image analysis these are memory-set range starts.
    /// @param memory_ranges Inclusive memory-set ranges attached to the initial memory-added event.
    /// @param imported_memory_set True when the input represents one loader-created AddressSet callback.
    [[nodiscard]] AnalysisResult analyze(std::span<const Address> seeds,
                                         std::span<const AddressRange> memory_ranges,
                                         bool imported_memory_set) {
        return analyze(seeds, memory_ranges, imported_memory_set, std::span<const AddressRange>{});
    }

    /// Runs the scheduler with the PE memory set and external-space inputs kept as distinct address-space ranges.
    /// @param seeds Initial event point addresses, including the external-space start when present.
    /// @param memory_ranges Inclusive PE memory-set ranges.
    /// @param imported_memory_set True when the input represents one loader-created AddressSet callback.
    /// @param external_memory_ranges Inclusive external-space ranges carried in that callback.
    [[nodiscard]] AnalysisResult analyze(std::span<const Address> seeds,
                                         std::span<const AddressRange> memory_ranges,
                                         bool imported_memory_set,
                                         std::span<const AddressRange> external_memory_ranges) {
        const std::uint8_t analysis_run_generation = context_.begin_analysis_run();
        telemetry::Span analysis_span{"analysis.legacy_profile", telemetry::current_operation_id(),
                                      telemetry::SpanKind::internal, "analyzer"};
        analysis_span.attribute("recode.analysis.profile", "legacy");
        analysis_span.attribute("recode.analysis.scheduling_policy", "priority_fifo_reentry");
        analysis_span.attribute("recode.analysis.registered_analyzer_count",
                                static_cast<std::int64_t>(registry_.analyzers().size()));
        analysis_span.attribute("recode.analysis.analyzer_set_identity", analyzer_set_identity(registry_.analyzers()));
        analysis_span.attribute("recode.analysis.seed_address_count", static_cast<std::int64_t>(seeds.size()));
        analysis_span.attribute("recode.analysis.run_generation",
                                static_cast<std::int64_t>(analysis_run_generation));
        record_event_budget(analysis_span, "recode.analysis.maximum_events", context_.options().maximum_events);
        /// Identifies one queued analyzer callback; insertion sequence, not its display name, breaks priority ties.
        struct PendingTask {
            /// Registry index used to retrieve the callback and its accumulated events.
            std::size_t index{};
            /// Numeric Ghidra priority; the smallest value is selected first.
            std::int32_t priority{};
            /// Stable display/cache identity, never an execution-queue tie breaker.
            std::string name;
            /// Shared insertion ordinal used for FIFO ordering with other tasks and deferred commands.
            std::uint64_t sequence{};
        };
        /// Holds one delayed command emitted by an analyzer until its configured phase priority is reached.
        struct PendingDisassemblyCommand final {
            /// Queue priority copied from the analyzer's requested Ghidra command boundary.
            std::int32_t priority{};
            /// Stable insertion order used when two delayed commands share the same priority.
            std::uint64_t sequence{};
            /// Analyzer callback that submitted the command; used to group trace output with its companion command.
            std::uint64_t parent_invocation_id{};
            /// Compound command targets retained in their original callback scope.
            std::vector<Address> targets;
        };
        /// Holds one delayed function-creation command emitted by an analyzer until its requested priority boundary.
        struct PendingFunctionCreationCommand final {
            /// Queue priority copied from the currently active analyzer task.
            std::int32_t priority{};
            /// Shared insertion order used to preserve FIFO ordering with callbacks and other commands.
            std::uint64_t sequence{};
            /// Ordered entries executed as one CreateFunctionCmd-equivalent command.
            std::vector<Address> entries;
            /// Analyzer that requested this command, retained for candidate diagnostics.
            std::string producer;
            /// Whether one-byte existing function bodies should be repaired by this command.
            bool repair_placeholders{};
            /// Analyzer callback that submitted the command; zero identifies restored work without a live parent.
            std::uint64_t parent_invocation_id{};
        };
        /// Mirrors Ghidra's global priority queue, whose per-priority lists append and remove FIFO.
        struct TaskOrder {
            /// Places the numerically lowest priority first, preserving insertion order at equal priorities.
            /// @param left First queued callback being compared.
            /// @param right Second queued callback being compared.
            /// @return True when left belongs after right in the priority queue.
            bool operator()(const PendingTask& left, const PendingTask& right) const {
                if (left.priority != right.priority) {
                    return left.priority > right.priority;
                }
                return left.sequence > right.sequence;
            }
        };
        struct DisassemblyCommandOrder {
            /// Places the lowest-priority-number command at the queue front, then preserves insertion order.
            bool operator()(const PendingDisassemblyCommand& left, const PendingDisassemblyCommand& right) const {
                if (left.priority != right.priority) {
                    return left.priority > right.priority;
                }
                return left.sequence > right.sequence;
            }
        };
        struct FunctionCreationCommandOrder {
            /// Places the lowest-priority-number command first, then preserves insertion order.
            bool operator()(const PendingFunctionCreationCommand& left,
                            const PendingFunctionCreationCommand& right) const {
                if (left.priority != right.priority) {
                    return left.priority > right.priority;
                }
                return left.sequence > right.sequence;
            }
        };

        AnalysisResult result;
        std::unique_ptr<AnalyzerJsonlTrace> jsonl_trace;
        std::unique_ptr<AnalyzerJsonlTraceObserverScope> jsonl_trace_observers;
        try {
            jsonl_trace = AnalyzerJsonlTrace::from_environment();
            if (jsonl_trace) {
                jsonl_trace_observers =
                    std::make_unique<AnalyzerJsonlTraceObserverScope>(context_, *jsonl_trace);
                result.jsonl_trace_directory = jsonl_trace->run_directory().string();
                analysis_span.attribute("recode.analysis.jsonl_trace.enabled", true);
                telemetry::log(telemetry::Severity::info, "analyzer", "Native analyzer JSONL tracing enabled",
                               std::array{telemetry::Field{"recode.analysis.jsonl_trace.schema_version",
                                                           std::int64_t{1}}});
            } else {
                analysis_span.attribute("recode.analysis.jsonl_trace.enabled", false);
            }
        } catch (const std::exception& error) {
            result.errors.push_back(std::string{"Analyzer JSONL trace setup failed: "} + error.what());
            analysis_span.fail("Analyzer JSONL trace setup failed");
            telemetry::log(telemetry::Severity::error, "analyzer", "Native analyzer JSONL trace setup failed",
                           std::array{telemetry::Field{"recode.analysis.jsonl_trace.exception_category",
                                                       std::string{"std.exception"}}});
            analysis_span.result("error");
            return result;
        }
        bool trace_failure_reported = false;
        const auto collect_trace_result = [&] {
            if (!jsonl_trace) {
                return;
            }
            result.jsonl_trace_directory = jsonl_trace->run_directory().string();
            result.jsonl_trace_invocation_count = jsonl_trace->invocation_count();
            if (const auto& failure = jsonl_trace->failure_message(); failure && !trace_failure_reported) {
                result.errors.push_back("Analyzer JSONL tracing failed: " + *failure);
                result.completed = false;
                trace_failure_reported = true;
                telemetry::log(telemetry::Severity::error, "analyzer", "Native analyzer JSONL trace write failed",
                               std::array{telemetry::Field{"recode.analysis.jsonl_trace.exception_category",
                                                           std::string{"io_error"}}});
            }
            analysis_span.attribute("recode.analysis.jsonl_trace.invocation_count",
                                    static_cast<std::int64_t>(jsonl_trace->invocation_count()));
        };
        if (cancellation_.is_cancelled()) {
            result.cancelled = true;
            analysis_span.attribute("recode.analysis.cancelled", true);
            analysis_span.attribute("recode.analysis.lifecycle_stage", "before_dispatch");
            telemetry::log(telemetry::Severity::debug, "analyzer", "Legacy analysis was cancelled before dispatch",
                           std::array{telemetry::Field{"recode.analysis.registered_analyzer_count",
                                                       static_cast<std::int64_t>(registry_.analyzers().size())}});
            analysis_span.result("cancelled");
            context_.clear_pending_events();
            for (const auto& analyzer : registry_.analyzers()) {
                try {
                    analyzer->analysis_ended(context_, true, cancellation_);
                } catch (const std::exception&) {
                    analysis_span.exception("std.exception", "analysis_ended exception details omitted");
                    telemetry::log(telemetry::Severity::error, "analyzer", "Analyzer end callback failed after cancellation",
                                   std::array{telemetry::Field{"recode.analysis.analyzer_id",
                                                               analyzer->descriptor().name},
                                              telemetry::Field{"recode.analysis.stage", std::string{"analysis_ended"}},
                                              telemetry::Field{"recode.analysis.exception_category",
                                                               std::string{"std.exception"}}});
                } catch (...) {
                    analysis_span.exception("unknown", "analysis_ended exception details omitted");
                    telemetry::log(telemetry::Severity::error, "analyzer", "Analyzer end callback failed after cancellation",
                                   std::array{telemetry::Field{"recode.analysis.analyzer_id",
                                                               analyzer->descriptor().name},
                                              telemetry::Field{"recode.analysis.stage", std::string{"analysis_ended"}},
                                              telemetry::Field{"recode.analysis.exception_category",
                                                               std::string{"unknown"}}});
                }
            }
            cancellation_.reset();
            collect_trace_result();
            return result;
        }
        // Descriptors are immutable after registration. Snapshot them once so million-event dispatch does not
        // repeatedly allocate each analyzer's trigger set and prerequisite strings.
        std::vector<AnalyzerDescriptor> descriptors;
        descriptors.reserve(registry_.analyzers().size());
        for (const auto& analyzer : registry_.analyzers()) {
            descriptors.push_back(analyzer->descriptor());
        }
        std::size_t prerequisite_failure_count = 0;
        for (const auto& descriptor : descriptors) {
            for (const auto& prerequisite : descriptor.prerequisites) {
                const auto dependency = std::find_if(
                    descriptors.begin(), descriptors.end(),
                    [&](const AnalyzerDescriptor& candidate) { return candidate.name == prerequisite; });
                if (dependency == descriptors.end()) {
                    result.errors.push_back(descriptor.name + ": missing prerequisite analyzer " + prerequisite);
                    ++prerequisite_failure_count;
                } else if (dependency->priority >= descriptor.priority) {
                    result.errors.push_back(descriptor.name +
                                            ": prerequisite must have a higher priority: " + prerequisite);
                    ++prerequisite_failure_count;
                }
            }
        }
        analysis_span.attribute("recode.analysis.prerequisite_failure_count",
                                static_cast<std::int64_t>(prerequisite_failure_count));
        if (!result.errors.empty()) {
            analysis_span.fail("Legacy analyzer prerequisites are invalid");
            analysis_span.attribute("recode.analysis.lifecycle_stage", "prerequisite_validation");
            telemetry::log(telemetry::Severity::warning, "analyzer", "Legacy analyzer setup was rejected",
                           std::array{telemetry::Field{"recode.analysis.prerequisite_failure_count",
                                                       static_cast<std::int64_t>(prerequisite_failure_count)},
                                      telemetry::Field{"recode.analysis.registered_analyzer_count",
                                                       static_cast<std::int64_t>(registry_.analyzers().size())}});
            // A rejected analysis setup is still a completed lifecycle attempt. Ghidra
            // notifies analyzers when a run ends, including runs that cannot start because
            // their analysis graph is invalid.
            for (const auto& analyzer : registry_.analyzers()) {
                try {
                    analyzer->analysis_ended(context_, false, cancellation_);
                } catch (const std::exception& error) {
                    result.errors.push_back(analyzer->descriptor().name + ": analysis-ended: " + error.what());
                    telemetry::log(telemetry::Severity::error, "analyzer", "Analyzer end callback failed after setup rejection",
                                   std::array{telemetry::Field{"recode.analysis.analyzer_id",
                                                               analyzer->descriptor().name},
                                              telemetry::Field{"recode.analysis.stage", std::string{"analysis_ended"}},
                                              telemetry::Field{"recode.analysis.exception_category",
                                                               std::string{"std.exception"}}});
                } catch (...) {
                    result.errors.push_back(analyzer->descriptor().name + ": analysis-ended: unknown exception");
                    telemetry::log(telemetry::Severity::error, "analyzer", "Analyzer end callback failed after setup rejection",
                                   std::array{telemetry::Field{"recode.analysis.analyzer_id",
                                                               analyzer->descriptor().name},
                                              telemetry::Field{"recode.analysis.stage", std::string{"analysis_ended"}},
                                              telemetry::Field{"recode.analysis.exception_category",
                                                               std::string{"unknown"}}});
                }
            }
            cancellation_.reset();
            collect_trace_result();
            return result;
        }
        // The enum may append compatibility event families; size by its terminal value rather than an older subtype.
        constexpr std::size_t event_kind_slots = static_cast<std::size_t>(EventKind::function_modifier_changed) + 1U;
        std::array<std::vector<std::size_t>, event_kind_slots> analyzers_by_event_kind;
        for (std::size_t analyzer_index = 0; analyzer_index < descriptors.size(); ++analyzer_index) {
            for (const EventKind kind : descriptors[analyzer_index].triggers) {
                analyzers_by_event_kind[static_cast<std::size_t>(kind)].push_back(analyzer_index);
            }
        }
        // AnalysisTaskList sorts each subscription list before broadcasting a notification. That alphabetical
        // registration tie-break is distinct from FIFO execution of work already inserted by earlier notifications.
        for (auto& subscribers : analyzers_by_event_kind) {
            std::ranges::stable_sort(subscribers, [&](std::size_t left, std::size_t right) {
                const auto& left_descriptor = descriptors[left];
                const auto& right_descriptor = descriptors[right];
                if (left_descriptor.priority != right_descriptor.priority) {
                    return left_descriptor.priority < right_descriptor.priority;
                }
                return left_descriptor.name < right_descriptor.name;
            });
        }
        std::vector<bool> one_time_completed(descriptors.size(), false);
        for (std::size_t index = 0U; index < descriptors.size(); ++index) {
            one_time_completed[index] = descriptors[index].one_time &&
                                        completed_one_time_analyzers_.contains(descriptors[index].name);
        }
        const char* cache_enabled_value = std::getenv("RECODE_ANALYZER_PHASE_CACHE");
        const bool phase_cache_enabled = cache_enabled_value != nullptr &&
                                         (std::string_view{cache_enabled_value} == "1" ||
                                          std::string_view{cache_enabled_value} == "true" ||
                                          std::string_view{cache_enabled_value} == "on");
        std::filesystem::path phase_cache_root;
        std::filesystem::path phase_cache_directory;
        std::string phase_cache_key;
        std::vector<bool> analyzer_cache_preferred(descriptors.size(), false);
        if (phase_cache_enabled) {
            if (descriptors.empty()) {
                throw std::runtime_error("Analyzer phase caching cannot run with an empty analyzer registry.");
            }
            const char* root_value = std::getenv("RECODE_ANALYZER_PHASE_CACHE_DIRECTORY");
            const char* names_value = std::getenv("RECODE_ANALYZER_PHASE_CACHE_ANALYZERS");
            if (root_value == nullptr || std::string_view{root_value}.empty()) {
                throw std::runtime_error(
                    "RECODE_ANALYZER_PHASE_CACHE_DIRECTORY is required when analyzer phase caching is enabled.");
            }
            if (names_value == nullptr || std::string_view{names_value}.empty()) {
                throw std::runtime_error(
                    "RECODE_ANALYZER_PHASE_CACHE_ANALYZERS must name callbacks or use '*' when caching is enabled.");
            }
            if (context_.analyzer_cache_configuration_identity_.empty()) {
                throw std::runtime_error(
                    "Analyzer phase caching requires a resolved profile identity from the analyzer CLI.");
            }

            std::unordered_set<std::string> included_names;
            std::unordered_set<std::string> excluded_names;
            bool include_every_analyzer{};
            std::string_view remaining_names{names_value};
            while (!remaining_names.empty()) {
                const std::size_t separator = remaining_names.find(',');
                std::string_view token = remaining_names.substr(0U, separator);
                const auto first = token.find_first_not_of(" \t\r\n");
                if (first != std::string_view::npos) {
                    const auto last = token.find_last_not_of(" \t\r\n");
                    token = token.substr(first, last - first + 1U);
                    if (token == "*") {
                        include_every_analyzer = true;
                    } else if (token.front() == '-' || token.front() == '!') {
                        token.remove_prefix(1U);
                        if (token.empty()) {
                            throw std::runtime_error(
                                "Analyzer phase cache exclusions require a complete analyzer name after '-'.");
                        }
                        excluded_names.emplace(token);
                    } else {
                        included_names.emplace(token);
                    }
                }
                if (separator == std::string_view::npos) {
                    break;
                }
                remaining_names.remove_prefix(separator + 1U);
            }
            if (!include_every_analyzer && included_names.empty()) {
                throw std::runtime_error(
                    "Analyzer phase cache selection must include a name or '*' before any exclusions.");
            }
            for (const auto& name : included_names) {
                if (std::ranges::find(descriptors, name, &AnalyzerDescriptor::name) == descriptors.end()) {
                    throw std::runtime_error("Unknown analyzer in RECODE_ANALYZER_PHASE_CACHE_ANALYZERS: " + name);
                }
            }
            for (const auto& name : excluded_names) {
                if (std::ranges::find(descriptors, name, &AnalyzerDescriptor::name) == descriptors.end()) {
                    throw std::runtime_error("Unknown analyzer exclusion in RECODE_ANALYZER_PHASE_CACHE_ANALYZERS: " +
                                             name);
                }
            }
            for (std::size_t index = 0; index < descriptors.size(); ++index) {
                const bool explicitly_named = included_names.contains(descriptors[index].name);
                const auto enabled = analyzer_enabled(context_.options(), descriptors[index].name);
                // An explicit selection may include a disabled descriptor, and wildcard phase selection includes
                // disabled no-op callbacks so they cannot block the first real cacheable task by legacy priority.
                const bool selected_while_enabled =
                    (include_every_analyzer || explicitly_named) && enabled.value_or(true);
                const bool selected_while_disabled =
                    (explicitly_named || include_every_analyzer) && enabled.has_value() && !*enabled;
                const bool selected = !excluded_names.contains(descriptors[index].name) &&
                                      (selected_while_enabled || selected_while_disabled);
                analyzer_cache_preferred[index] = selected;
            }

            // Hash file contents rather than timestamps so a rebuilt analyzer or modified target cannot reuse stale
            // state when copied files preserve their original metadata.
            std::uint64_t digest = 14695981039346656037ULL;
            const auto mix_text = [&](std::string_view value) {
                for (const unsigned char byte : value) {
                    digest ^= byte;
                    digest *= 1099511628211ULL;
                }
            };
            const auto mix_file = [&](const std::filesystem::path& path, bool required) {
                std::ifstream input(path, std::ios::binary);
                if (!input) {
                    if (required) {
                        throw std::runtime_error("Unable to fingerprint analyzer cache input: " + path.string());
                    }
                    return;
                }
                mix_text(path.filename().generic_string());
                // A megabyte-sized stack array can exhaust the default Windows thread stack before hashing starts.
                std::vector<char> buffer(1U << 20U);
                while (input) {
                    input.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
                    const auto count = static_cast<std::size_t>(input.gcount());
                    for (std::size_t index = 0; index < count; ++index) {
                        digest ^= static_cast<unsigned char>(buffer[index]);
                        digest *= 1099511628211ULL;
                    }
                }
                if (!input.eof()) {
                    throw std::runtime_error("Unable to finish fingerprinting analyzer cache input: " + path.string());
                }
            };
            const auto image_path = context_.image().source_path();
            if (image_path.empty()) {
                throw std::runtime_error("Analyzer phase caching requires an executable file-backed PE image.");
            }
            mix_text("analysis-context-cache-schema-10");
            mix_text(context_.analyzer_cache_configuration_identity_);
            mix_file(image_path, true);
            const std::filesystem::path shared_source_directory =
                std::filesystem::path{descriptors.front().implementation_file}.parent_path().parent_path().parent_path() /
                "shared" / "src";
            mix_file(shared_source_directory / "analyzer_manager.cppm", true);
            mix_file(shared_source_directory / "analyzer_context.cppm", true);
            mix_file(shared_source_directory / "analyzer_manager_cache.cpp", true);
            mix_file(shared_source_directory / "analyzer_context_cache.cpp", true);
            mix_file(shared_source_directory / "analyzer_types.cppm", true);
            for (std::size_t index = 0; index < descriptors.size(); ++index) {
                if (!analyzer_cache_preferred[index]) {
                    continue;
                }
                mix_text(descriptors[index].name);
                mix_text(std::to_string(descriptors[index].priority));
                mix_text(descriptors[index].one_time ? "one_time" : "repeatable");
                if (!descriptors[index].implementation_file.empty()) {
                    mix_file(descriptors[index].implementation_file, true);
                } else {
                    throw std::runtime_error("Analyzer descriptor has no implementation source: " +
                                             descriptors[index].name);
                }
            }
            std::ostringstream key_stream;
            key_stream << std::hex << std::setfill('0') << std::setw(16) << digest;
            phase_cache_key = key_stream.str();
            phase_cache_root = std::filesystem::absolute(root_value).lexically_normal();
            phase_cache_directory = phase_cache_root / phase_cache_key;
            std::filesystem::create_directories(phase_cache_root);
            result.cache_enabled = true;
            result.cache_key = phase_cache_key;
            result.cache_directory = phase_cache_directory.string();
            analysis_span.attribute("recode.analysis.phase_cache.enabled", true);
            analysis_span.attribute("recode.analysis.phase_cache.scheduling_policy", "selected_group_first");
            analysis_span.attribute("recode.analysis.phase_cache.cacheable_analyzer_count",
                                    static_cast<std::int64_t>(std::ranges::count(analyzer_cache_preferred, true)));
            analysis_span.attribute("recode.analysis.phase_cache.key", phase_cache_key);
        } else {
            // Keep disabled-by-default behavior identical; malformed opt-in values fail clearly instead of silently
            // giving a user a warm-looking but legacy execution.
            if (cache_enabled_value != nullptr && !std::string_view{cache_enabled_value}.empty() &&
                std::string_view{cache_enabled_value} != "0" && std::string_view{cache_enabled_value} != "false" &&
                std::string_view{cache_enabled_value} != "off") {
                throw std::runtime_error("RECODE_ANALYZER_PHASE_CACHE must be one of 1/true/on or 0/false/off.");
            }
            analysis_span.attribute("recode.analysis.phase_cache.enabled", false);
        }
        std::vector<AnalyzerProgressEntry> analyzer_progress;
        analyzer_progress.reserve(registry_.analyzers().size());
        std::size_t enabled_analyzer_count{};
        for (const auto& descriptor : descriptors) {
            const auto& name = descriptor.name;
            const bool enabled = analyzer_enabled(context_.options(), name).value_or(true);
            analyzer_progress.push_back(AnalyzerProgressEntry{
                .id = name,
                .name = name,
                .state = enabled ? AnalyzerProgressState::pending : AnalyzerProgressState::disabled,
            });
            enabled_analyzer_count += enabled ? 1U : 0U;
        }
        std::set<std::string> completed_analyzers;
        std::optional<std::string> last_completed_analyzer;
        bool progress_observer_available = static_cast<bool>(progress_handler_);
        std::size_t cache_phase_invocation_count = 0;
        const auto publish_progress =
            [&](AnalysisProgressPhase phase, std::string stage, std::string message,
                std::optional<std::string> active_analyzer = std::nullopt) {
                if (!progress_observer_available)
                    return;
                // Count callbacks actually popped from the preferred queue; selected callbacks that run after the
                // one-way boundary are ordinary work and must not look reusable in live progress.
                const std::size_t phase_cache_invocation_count =
                    (result.cache_restored || result.cache_stored) ? result.cacheable_invocations
                                                                  : cache_phase_invocation_count;
                const AnalysisProgressSnapshot snapshot{
                    .phase = phase,
                    .stage = std::move(stage),
                    .message = std::move(message),
                    .analyzers = analyzer_progress,
                    .active_analyzer_id = std::move(active_analyzer),
                    .last_completed_analyzer_id = last_completed_analyzer,
                    .completed_analyzer_count = completed_analyzers.size(),
                    .total_analyzer_count = enabled_analyzer_count,
                    .phase_cache_enabled = phase_cache_enabled,
                    .phase_cache_restored = result.cache_restored,
                    .phase_cache_stored = result.cache_stored,
                    .phase_cache_key = phase_cache_key,
                    .phase_cache_invocation_count = phase_cache_invocation_count,
                    .phase_cache_restore_milliseconds = result.cache_restore_milliseconds,
                    .phase_cache_write_milliseconds = result.cache_write_milliseconds,
                };
                try {
                    progress_handler_(snapshot);
                } catch (const std::exception&) {
                    // A UI or transport observer must never turn a valid analyzer run into a failed analysis.
                    progress_observer_available = false;
                    telemetry::log(
                        telemetry::Severity::warning, "analyzer",
                        "Analysis progress observer failed; continuing without further updates",
                        std::array{telemetry::Field{"recode.analysis.progress_observer_status",
                                                   std::string{"disabled_after_exception"}}});
                } catch (...) {
                    // Treat non-standard observer failures the same way because there is no safe recovery contract.
                    progress_observer_available = false;
                    telemetry::log(
                        telemetry::Severity::warning, "analyzer",
                        "Analysis progress observer failed; continuing without further updates",
                        std::array{telemetry::Field{"recode.analysis.progress_observer_status",
                                                   std::string{"disabled_after_unknown_exception"}}});
                }
            };
        publish_progress(AnalysisProgressPhase::running, "analyzer_pipeline",
                         "The analyzer pipeline is ready to process the executable");
        std::priority_queue<PendingTask, std::vector<PendingTask>, TaskOrder> queue;
        std::priority_queue<PendingTask, std::vector<PendingTask>, TaskOrder> cache_queue;
        std::priority_queue<PendingDisassemblyCommand, std::vector<PendingDisassemblyCommand>,
                            DisassemblyCommandOrder> disassembly_command_queue;
        std::priority_queue<PendingFunctionCreationCommand, std::vector<PendingFunctionCreationCommand>,
                            FunctionCreationCommandOrder> function_creation_command_queue;
        bool cache_phase_open = phase_cache_enabled;
        const auto cache_phase_started = std::chrono::steady_clock::now();
        std::map<std::size_t, std::vector<AnalysisEvent>> pending;
        /// Keeps address uniqueness checks near-linear while event batches accumulate for each analyzer.
        std::map<std::size_t, std::map<std::pair<EventKind, bool>, std::unordered_set<Address>>>
            pending_address_index;
        /// JSONL-only code/reference events emitted by a callback's disassembly command, later combined with its
        /// companion CreateFunctionCmd output to match Ghidra's deferred-command trace scope.
        std::map<std::uint64_t, std::vector<AnalysisEvent>> traced_disassembly_events_by_parent;
        /// The first deferred function-creation command for each parent owns its preceding disassembly mutations,
        /// matching the aggregate command-event grouping already used above.
        std::map<std::uint64_t, std::uint64_t> traced_function_creation_command_ids_by_parent;
        std::set<std::uint64_t> trace_parents_with_function_creation;
        std::set<std::size_t> scheduled;
        std::uint64_t schedule_sequence = 1;
        std::size_t processed_events = 0;
        std::size_t dispatched_events = 0;
        std::size_t triggered_dispatches = 0;
        std::size_t coalesced_events = 0;
        // Retained for the persisted cache/telemetry schema; Ghidra scheduling no longer suppresses priority reentry.
        std::size_t priority_suppressed_dispatches = 0;
        std::size_t scheduled_analyzers = 0;
        std::size_t maximum_queue_depth = 0;
        bool event_limit_reached = false;
        // A yielded analyzer still owns mutations emitted before AutoAnalysisManager.startAnalysis() drains them.
        // Keep those output batches on its stack so nested callbacks do not erase the parent's completion summary.
        std::vector<AnalysisEvent>* active_yielded_output_events = nullptr;
        const auto append_output_events = [](std::vector<AnalysisEvent>& destination,
                                             std::span<const AnalysisEvent> source) {
            for (const AnalysisEvent& event : source) {
                const auto existing = std::find_if(destination.begin(), destination.end(), [&](const auto& queued) {
                    return queued.kind == event.kind && queued.removed == event.removed &&
                           queued.minimum_analyzer_priority == event.minimum_analyzer_priority;
                });
                if (existing == destination.end()) {
                    destination.push_back(event);
                    continue;
                }
                const std::size_t address_offset = existing->addresses.size();
                existing->addresses.insert(existing->addresses.end(), event.addresses.begin(), event.addresses.end());
                existing->trace_code_unit_addresses.insert(existing->trace_code_unit_addresses.end(),
                                                            event.trace_code_unit_addresses.begin(),
                                                            event.trace_code_unit_addresses.end());
                existing->trace_code_unit_lengths.insert(existing->trace_code_unit_lengths.end(),
                                                         event.trace_code_unit_lengths.begin(),
                                                         event.trace_code_unit_lengths.end());
                existing->trace_point_addresses.insert(existing->trace_point_addresses.end(),
                                                       event.trace_point_addresses.begin(),
                                                       event.trace_point_addresses.end());
                for (auto batch : event.address_batches) {
                    batch.first_address_index += address_offset;
                    existing->address_batches.push_back(batch);
                }
                for (const AddressRange& range : event.memory_ranges) {
                    if (std::ranges::find(existing->memory_ranges, range) == existing->memory_ranges.end()) {
                        existing->memory_ranges.push_back(range);
                    }
                }
                for (const AddressRange& range : event.external_memory_ranges) {
                    if (std::ranges::find(existing->external_memory_ranges, range) ==
                        existing->external_memory_ranges.end()) {
                        existing->external_memory_ranges.push_back(range);
                    }
                }
                existing->source_event_count += event.source_event_count;
                if (existing->last_sequence != 0U && event.last_sequence != 0U) {
                    existing->last_sequence = std::max(existing->last_sequence, event.last_sequence);
                } else {
                    existing->last_sequence = 0U;
                }
                existing->reanalyze_all_scope = existing->reanalyze_all_scope || event.reanalyze_all_scope;
            }
        };
        const auto merge_ranges = [](std::vector<AddressRange>& destination,
                                    std::span<const AddressRange> source) {
            const auto is_covered = [](const std::vector<AddressRange>& ranges, const AddressRange& candidate) {
                const auto containing = std::lower_bound(
                    ranges.begin(), ranges.end(), candidate.start,
                    [](const AddressRange& range, Address start) { return range.end < start; });
                return containing != ranges.end() && containing->start <= candidate.start &&
                       candidate.end <= containing->end;
            };
            if (std::ranges::all_of(source, [&](const AddressRange& range) {
                    return range.start > range.end || is_covered(destination, range);
                })) {
                return;
            }
            destination.insert(destination.end(), source.begin(), source.end());
            std::ranges::sort(destination, [](const AddressRange& left, const AddressRange& right) {
                return std::tie(left.start, left.end) < std::tie(right.start, right.end);
            });
            std::vector<AddressRange> merged;
            merged.reserve(destination.size());
            for (const AddressRange& range : destination) {
                if (range.start > range.end) {
                    continue;
                }
                if (merged.empty()) {
                    merged.push_back(range);
                    continue;
                }
                AddressRange& previous = merged.back();
                const bool touches = range.start <= previous.end ||
                                     (previous.end != std::numeric_limits<Address>::max() &&
                                      range.start == previous.end + 1U);
                if (touches) {
                    previous.end = std::max(previous.end, range.end);
                } else {
                    merged.push_back(range);
                }
            }
            destination = std::move(merged);
        };
        const auto merge_memory_ranges = [&](AnalysisEvent& destination, const AnalysisEvent& source) {
            merge_ranges(destination.memory_ranges, source.memory_ranges);
            merge_ranges(destination.external_memory_ranges, source.external_memory_ranges);
        };
        auto dispatch = [&](const std::vector<AnalysisEvent>& events) {
            for (const auto& event : events) {
                // Ghidra dispatches FUNCTION_REMOVED through FunctionAnalyzer.removed(), represented in this
                // scheduler as function_added with removed=true. Code deletion is not sent through
                // Analyzer.changed(); preserve the existing function_changed removal path as well.
                if (event.removed && event.kind != EventKind::function_added &&
                    event.kind != EventKind::function_changed) {
                    continue;
                }
                const std::size_t maximum_events = context_.options().maximum_events;
                const std::size_t remaining_events = dispatched_events < maximum_events
                                                         ? maximum_events - dispatched_events
                                                         : 0U;
                const std::size_t accepted_source_events = static_cast<std::size_t>(std::min<std::uint64_t>(
                    event.source_event_count, static_cast<std::uint64_t>(remaining_events)));
                if (accepted_source_events == 0U) {
                    result.errors.push_back("AutoAnalysisManager: maximum event count exceeded");
                    event_limit_reached = true;
                    return;
                }
                // A final partial batch exposes only mutations within the budget, matching unbatched dispatch order.
                AnalysisEvent accepted_event = event;
                if (accepted_source_events < event.source_event_count) {
                    accepted_event.addresses.resize(accepted_source_events);
                    if (!accepted_event.trace_code_unit_lengths.empty()) {
                        accepted_event.trace_code_unit_lengths.resize(
                            std::min(accepted_event.trace_code_unit_lengths.size(), accepted_source_events));
                    }
                    std::erase_if(accepted_event.address_batches, [&](AnalysisEventAddressBatch& batch) {
                        if (batch.first_address_index >= accepted_source_events) {
                            return true;
                        }
                        const std::size_t retained_count =
                            std::min(batch.address_count, accepted_source_events - batch.first_address_index);
                        if (retained_count != batch.address_count) {
                            batch.address_count = retained_count;
                            batch.last_sequence = 0U;
                        }
                        return batch.address_count == 0U;
                    });
                    accepted_event.source_event_count = accepted_source_events;
                    // A partial coalesced prefix cannot associate bulk ranges with only the accepted point events.
                    accepted_event.memory_ranges.clear();
                    accepted_event.external_memory_ranges.clear();
                    // The coalesced batch does not retain each source sequence, so a partial prefix cannot prove
                    // which mutation was last accepted for analyzer checkpoint suppression.
                    accepted_event.last_sequence = 0U;
                }
                dispatched_events += accepted_source_events;
                const bool limit_exceeded_after_batch = accepted_source_events < event.source_event_count;
                const auto event_kind_index = static_cast<std::size_t>(accepted_event.kind);
                if (event_kind_index >= analyzers_by_event_kind.size()) {
                    result.errors.push_back("AutoAnalysisManager: unknown analysis event kind");
                    event_limit_reached = true;
                    return;
                }
                for (const std::size_t index : analyzers_by_event_kind[event_kind_index]) {
                    const auto& descriptor = descriptors[index];
                    AnalysisEvent callback_event = accepted_event;
                    if (const auto alias = descriptor.callback_event_aliases.find(callback_event.kind);
                        alias != descriptor.callback_event_aliases.end()) {
                        callback_event.kind = alias->second;
                    }
                    if (jsonl_trace && callback_event.kind == EventKind::code_added) {
                        if (accepted_event.kind == EventKind::code_added) {
                            // Preserve all raw code-unit starts: scheduler addresses can be coalesced later, while
                            // the trace still needs the original per-instruction extents for Ghidra's AddressSet.
                            callback_event.trace_code_unit_addresses = callback_event.addresses;
                            callback_event.trace_code_unit_lengths = accepted_event.trace_code_unit_lengths;
                        } else if (accepted_event.kind == EventKind::flow_changed) {
                            callback_event.trace_point_addresses = callback_event.addresses;
                        }
                    }
                    // AutoAnalysisManager does not forward an external Function to functionDefined(). The native
                    // context records external locations in a separate address space, so remove those points from
                    // this descriptor's callback while preserving unrelated local functions in the same batch.
                    if (callback_event.kind == EventKind::function_added ||
                        callback_event.kind == EventKind::function_body_changed) {
                        const auto is_external_address = [&](Address address) {
                            return std::ranges::any_of(callback_event.external_memory_ranges,
                                                       [address](const AddressRange& range) {
                                                           return range.contains(address);
                                                       });
                        };
                        std::erase_if(callback_event.addresses, is_external_address);
                        callback_event.external_memory_ranges.clear();
                        if (callback_event.addresses.empty()) {
                            continue;
                        }
                        callback_event.source_event_count = std::min<std::uint64_t>(
                            callback_event.source_event_count,
                            static_cast<std::uint64_t>(callback_event.addresses.size()));
                    }
                    // Ghidra does not queue a disabled analyzer callback. The phase-cache mode is the sole
                    // exception: it may explicitly select disabled no-op callbacks so the saved phase boundary
                    // remains stable for profiles that intentionally include the complete callback set.
                    if (descriptor.one_time && one_time_completed[index]) {
                        continue;
                    }
                    const auto enabled = analyzer_enabled(context_.options(), descriptor.name);
                    if (enabled.has_value() && !*enabled &&
                        !(phase_cache_enabled && analyzer_cache_preferred[index])) {
                        continue;
                    }
                    // Every subscribed notification is eligible, even if a lower-priority analyzer emitted it.
                    // AnalysisScheduler resets its scheduled flag before the callback, so newly discovered work
                    // can requeue any earlier analyzer and must be drained before later phases continue.
                    triggered_dispatches += accepted_source_events;
                    auto& target = pending[index];
                    auto existing = std::find_if(target.begin(), target.end(), [&](const AnalysisEvent& queued) {
                        return queued.kind == callback_event.kind && queued.removed == callback_event.removed;
                    });
                    if (existing == target.end()) {
                        if (callback_event.kind != EventKind::code_added) {
                            auto& indexed_addresses = pending_address_index[index][{callback_event.kind,
                                                                                   callback_event.removed}];
                            // The unbatched scheduler discarded repeated addresses after the first source event.
                            if (callback_event.address_batches.empty()) {
                                std::size_t unique_address_count{};
                                for (const Address address : callback_event.addresses) {
                                    if (!indexed_addresses.insert(address).second) {
                                        continue;
                                    }
                                    callback_event.addresses[unique_address_count++] = address;
                                }
                                callback_event.addresses.resize(unique_address_count);
                            } else {
                                std::vector<Address> unique_addresses;
                                std::vector<AnalysisEventAddressBatch> unique_batches;
                                unique_addresses.reserve(callback_event.addresses.size());
                                unique_batches.reserve(callback_event.address_batches.size());
                                for (const auto& batch : callback_event.address_batches) {
                                    const std::size_t batch_end =
                                        std::min(callback_event.addresses.size(),
                                                 batch.first_address_index + batch.address_count);
                                    for (std::size_t address_index = batch.first_address_index;
                                         address_index < batch_end; ++address_index) {
                                        const Address address = callback_event.addresses[address_index];
                                        if (!indexed_addresses.insert(address).second) {
                                            continue;
                                        }
                                        const std::size_t unique_index = unique_addresses.size();
                                        unique_addresses.push_back(address);
                                        // Table callback slices normally contain one address; split defensively so a
                                        // deduplicated address still carries its exact source sequence.
                                        const auto offset = address_index - batch.first_address_index;
                                        const std::uint64_t source_sequence =
                                            batch.address_count == 1U || batch.last_sequence == batch.first_sequence
                                                ? batch.first_sequence
                                                : batch.first_sequence + offset;
                                        unique_batches.push_back(AnalysisEventAddressBatch{
                                            unique_index, 1U, source_sequence,
                                            batch.last_sequence == 0U ? 0U : source_sequence});
                                    }
                                }
                                callback_event.addresses = std::move(unique_addresses);
                                callback_event.address_batches = std::move(unique_batches);
                            }
                        }
                        target.push_back(callback_event);
                        coalesced_events += accepted_source_events - 1U;
                    } else {
                        coalesced_events += accepted_source_events;
                        if (callback_event.kind == EventKind::code_added) {
                            // Code-unit creation is unique by address; appending keeps the source's discovery order.
                            const std::size_t address_offset = existing->addresses.size();
                            existing->addresses.insert(existing->addresses.end(), callback_event.addresses.begin(),
                                                       callback_event.addresses.end());
                            existing->trace_code_unit_addresses.insert(existing->trace_code_unit_addresses.end(),
                                                                        callback_event.trace_code_unit_addresses.begin(),
                                                                        callback_event.trace_code_unit_addresses.end());
                            existing->trace_code_unit_lengths.insert(existing->trace_code_unit_lengths.end(),
                                                                      callback_event.trace_code_unit_lengths.begin(),
                                                                      callback_event.trace_code_unit_lengths.end());
                            existing->trace_point_addresses.insert(existing->trace_point_addresses.end(),
                                                                    callback_event.trace_point_addresses.begin(),
                                                                    callback_event.trace_point_addresses.end());
                            for (auto batch : callback_event.address_batches) {
                                batch.first_address_index += address_offset;
                                existing->address_batches.push_back(batch);
                            }
                        } else {
                            auto& indexed_addresses =
                                pending_address_index[index][{callback_event.kind, callback_event.removed}];
                            const bool has_full_reanalysis_scope = existing->reanalyze_all_scope;
                            if (callback_event.address_batches.empty()) {
                                for (const Address address : callback_event.addresses) {
                                    if (has_full_reanalysis_scope &&
                                        std::ranges::any_of(existing->memory_ranges,
                                                            [address](const AddressRange& range) {
                                                                return range.contains(address);
                                                            })) {
                                        continue;
                                    }
                                    if (!indexed_addresses.insert(address).second) {
                                        continue;
                                    }
                                    existing->addresses.push_back(address);
                                }
                            } else {
                                for (const auto& batch : callback_event.address_batches) {
                                    const std::size_t batch_end =
                                        std::min(callback_event.addresses.size(),
                                                 batch.first_address_index + batch.address_count);
                                    for (std::size_t address_index = batch.first_address_index;
                                         address_index < batch_end; ++address_index) {
                                        const Address address = callback_event.addresses[address_index];
                                        if (has_full_reanalysis_scope &&
                                            std::ranges::any_of(existing->memory_ranges,
                                                                [address](const AddressRange& range) {
                                                                    return range.contains(address);
                                                                })) {
                                            continue;
                                        }
                                        if (!indexed_addresses.insert(address).second) {
                                            continue;
                                        }
                                        const std::size_t address_offset = existing->addresses.size();
                                        existing->addresses.push_back(address);
                                        // Preserve the CTA callback boundary even when another event batch already
                                        // delivered the same table address to this scheduled analyzer.
                                        const auto offset = address_index - batch.first_address_index;
                                        const std::uint64_t source_sequence =
                                            batch.address_count == 1U || batch.last_sequence == batch.first_sequence
                                                ? batch.first_sequence
                                                : batch.first_sequence + offset;
                                        existing->address_batches.push_back(AnalysisEventAddressBatch{
                                            address_offset, 1U, source_sequence,
                                            batch.last_sequence == 0U ? 0U : source_sequence});
                                    }
                                }
                            }
                        }
                        merge_memory_ranges(*existing, callback_event);
                        if (callback_event.reanalyze_all_scope) {
                            existing->reanalyze_all_scope = true;
                            existing->source_event_count = 1U;
                            // A full initial AddressSet subsumes any points queued before the synthetic callback.
                            existing->addresses = callback_event.addresses;
                            existing->address_batches = callback_event.address_batches;
                            existing->memory_ranges = callback_event.memory_ranges;
                            existing->external_memory_ranges = callback_event.external_memory_ranges;
                            existing->trace_code_unit_addresses = callback_event.trace_code_unit_addresses;
                            existing->trace_code_unit_lengths = callback_event.trace_code_unit_lengths;
                            existing->trace_point_addresses = callback_event.trace_point_addresses;
                        } else if (!existing->reanalyze_all_scope) {
                            existing->source_event_count += callback_event.source_event_count;
                        }
                        existing->sequence = std::min(existing->sequence, callback_event.sequence);
                        // A merged scheduler batch is safely stale only when both complete source ranges have known
                        // endpoints. Keep zero as the conservative unknown marker after any partial/legacy input.
                        existing->last_sequence = existing->last_sequence == 0U || callback_event.last_sequence == 0U
                                                      ? 0U
                                                      : std::max(existing->last_sequence, callback_event.last_sequence);
                    }
                    if (scheduled.insert(index).second) {
                        PendingTask scheduled_task{index, descriptor.priority, descriptor.name, schedule_sequence++};
                        if (cache_phase_open && analyzer_cache_preferred[index]) {
                            cache_queue.push(std::move(scheduled_task));
                        } else {
                            queue.push(std::move(scheduled_task));
                        }
                        ++scheduled_analyzers;
                        maximum_queue_depth = std::max(
                            maximum_queue_depth, queue.size() + cache_queue.size() +
                                                    disassembly_command_queue.size() +
                                                    function_creation_command_queue.size());
                    }
                }
                if (limit_exceeded_after_batch) {
                    result.errors.push_back("AutoAnalysisManager: maximum event count exceeded");
                    event_limit_reached = true;
                    return;
                }
            }
        };
        /// Transfers analyzer-requested commands to the manager queue after the analyzer's mutation batch closes.
        auto collect_disassembly_commands = [&](std::uint64_t parent_invocation_id) {
            for (auto& request : context_.take_pending_disassembly_commands()) {
                disassembly_command_queue.push(PendingDisassemblyCommand{
                    request.priority, schedule_sequence++, parent_invocation_id, std::move(request.targets)});
            }
            for (auto& request : context_.take_pending_function_creations()) {
                if (jsonl_trace) {
                    trace_parents_with_function_creation.insert(parent_invocation_id);
                }
                const std::uint64_t command_id = schedule_sequence++;
                if (jsonl_trace) {
                    traced_function_creation_command_ids_by_parent.try_emplace(parent_invocation_id, command_id);
                }
                const auto before_command = artifact_counts(context_);
                const auto trace_counts_before = trace_artifact_counts(before_command);
                if (jsonl_trace) {
                    jsonl_trace->begin_deferred_function_creation(
                        command_id, parent_invocation_id, request.priority, request.producer,
                        request.repair_placeholders, request.entries, trace_counts_before);
                }
                function_creation_command_queue.push(PendingFunctionCreationCommand{
                    request.priority, command_id, std::move(request.entries), std::move(request.producer),
                    request.repair_placeholders, parent_invocation_id});
            }
            maximum_queue_depth = std::max(maximum_queue_depth,
                                           queue.size() + cache_queue.size() + disassembly_command_queue.size() +
                                               function_creation_command_queue.size());
        };
        const auto run_priority_reentry_task = [&](const PendingTask& task, bool cache_preferred_task) {
            scheduled.erase(task.index);
            auto events = std::move(pending[task.index]);
            pending.erase(task.index);
            pending_address_index.erase(task.index);
            const AnalyzerDescriptor& descriptor = descriptors[task.index];
            const auto progress_entry = std::ranges::find(analyzer_progress, task.name,
                                                          &AnalyzerProgressEntry::id);
            if (progress_entry != analyzer_progress.end()) {
                ++progress_entry->invocation_count;
                if (progress_entry->state != AnalyzerProgressState::disabled) {
                    progress_entry->state = AnalyzerProgressState::running;
                    progress_entry->detail.clear();
                    publish_progress(AnalysisProgressPhase::running, "running_analyzers",
                                     "Yielding to " + task.name, task.name);
                }
            }

            std::unordered_set<Address> input_addresses;
            for (const AnalysisEvent& event : events) {
                input_addresses.insert(event.addresses.begin(), event.addresses.end());
            }
            const ArtifactCounts artifacts_before = artifact_counts(context_);
            const auto trace_counts_before = trace_artifact_counts(artifacts_before);
            std::vector<EventKind> triggers(descriptor.triggers.begin(), descriptor.triggers.end());
            std::vector<std::string_view> callback_methods;
            if (std::ranges::any_of(events, [](const AnalysisEvent& event) { return !event.removed; })) {
                callback_methods.emplace_back("analyze");
            }
            if (std::ranges::any_of(events, [](const AnalysisEvent& event) { return event.removed; })) {
                callback_methods.emplace_back("removed");
            }

            std::uint64_t invocation_id{};
            std::vector<AnalysisEvent> yielded_output_events;
            std::vector<AnalysisEvent>* const previous_output_capture = active_yielded_output_events;
            active_yielded_output_events = &yielded_output_events;
            const std::string previous_analyzer_name = context_.active_analyzer_name_;
            const std::int32_t previous_analyzer_priority = context_.active_analyzer_priority_;
            const std::int32_t previous_priority_floor = context_.pending_event_priority_floor_;
            const auto mutations_before = context_.mutation_counts_;
            const auto callback_started = std::chrono::steady_clock::now();
            std::string outcome = "completed_no_changes";
            std::string error_message;
            context_.active_analyzer_name_ = task.name;
            context_.active_analyzer_priority_ = descriptor.priority;
            // A yielded callback becomes the active Ghidra task; its output priority is not inherited from its parent.
            context_.pending_event_priority_floor_ = descriptor.priority;
            if (jsonl_trace) {
                invocation_id = jsonl_trace->begin_invocation(task.name, descriptor.priority, triggers,
                                                              callback_methods, events, trace_counts_before,
                                                              cache_preferred_task, &context_);
            }
            try {
                std::vector<AnalysisEvent> added;
                std::vector<AnalysisEvent> removed;
                added.reserve(events.size());
                removed.reserve(events.size());
                for (const AnalysisEvent& event : events) {
                    (event.removed ? removed : added).push_back(event);
                }
                if (!added.empty()) {
                    registry_.analyzers()[task.index]->analyze(context_, added, cancellation_);
                }
                if (!removed.empty()) {
                    registry_.analyzers()[task.index]->removed(context_, removed, cancellation_);
                }
                collect_disassembly_commands(invocation_id);
                if (descriptor.one_time && !cancellation_.is_cancelled()) {
                    completed_one_time_analyzers_.insert(task.name);
                }
                result.executed_analyzers.push_back(task.name);
                const ArtifactCounts artifacts_after = artifact_counts(context_);
                const bool mutation_counts_changed = [&] {
                    if (context_.mutation_counts_.size() != mutations_before.size()) {
                        return true;
                    }
                    for (const auto& [family, counts] : context_.mutation_counts_) {
                        const auto previous = mutations_before.find(family);
                        if (previous == mutations_before.end() || counts.attempted != previous->second.attempted ||
                            counts.applied != previous->second.applied || counts.merged != previous->second.merged ||
                            counts.duplicate_noop != previous->second.duplicate_noop ||
                            counts.superseded_by_priority != previous->second.superseded_by_priority ||
                            counts.overlap_rejected != previous->second.overlap_rejected ||
                            counts.rejected != previous->second.rejected) {
                            return true;
                        }
                    }
                    return false;
                }();
                const bool changed = artifacts_after.instructions != artifacts_before.instructions ||
                                     artifacts_after.functions != artifacts_before.functions ||
                                     artifacts_after.references != artifacts_before.references ||
                                     artifacts_after.data != artifacts_before.data ||
                                     artifacts_after.symbols != artifacts_before.symbols ||
                                     artifacts_after.stack_facts != artifacts_before.stack_facts ||
                                     artifacts_after.constants != artifacts_before.constants ||
                                     artifacts_after.bookmarks != artifacts_before.bookmarks ||
                                     artifacts_after.address_tables != artifacts_before.address_tables ||
                                     artifacts_after.embedded_media != artifacts_before.embedded_media ||
                                     artifacts_after.pdb_symbols != artifacts_before.pdb_symbols ||
                                     artifacts_after.pdb_types != artifacts_before.pdb_types ||
                                     artifacts_after.archives != artifacts_before.archives ||
                                     artifacts_after.external_entries != artifacts_before.external_entries ||
                                     artifacts_after.strings != artifacts_before.strings ||
                                     artifacts_after.candidate_starts != artifacts_before.candidate_starts ||
                                     artifacts_after.named_functions != artifacts_before.named_functions ||
                                     artifacts_after.committed_signatures != artifacts_before.committed_signatures ||
                                     artifacts_after.no_return_functions != artifacts_before.no_return_functions ||
                                     artifacts_after.thunk_functions != artifacts_before.thunk_functions ||
                                     artifacts_after.functions_with_stack_frames !=
                                         artifacts_before.functions_with_stack_frames ||
                                     artifacts_after.flow_overrides != artifacts_before.flow_overrides ||
                                     artifacts_after.external_no_return_symbols !=
                                         artifacts_before.external_no_return_symbols ||
                                     mutation_counts_changed;
                outcome = cancellation_.is_cancelled() ? "cancelled"
                         : changed ? "completed_with_changes"
                                   : "completed_no_changes";
                if (progress_entry != analyzer_progress.end() &&
                    progress_entry->state != AnalyzerProgressState::disabled) {
                    progress_entry->state = AnalyzerProgressState::completed;
                    completed_analyzers.insert(task.name);
                    last_completed_analyzer = task.name;
                    record_progress_metrics(*progress_entry,
                                            std::chrono::steady_clock::now() - callback_started, events.size(),
                                            input_addresses.size(), context_.pending_events_, artifacts_before,
                                            artifacts_after);
                }
            } catch (const std::exception& error) {
                outcome = "failed";
                error_message = error.what();
                result.errors.push_back(task.name + ": " + error_message);
                if (progress_entry != analyzer_progress.end() &&
                    progress_entry->state != AnalyzerProgressState::disabled) {
                    progress_entry->state = AnalyzerProgressState::failed;
                    progress_entry->detail = "Analyzer failed; see the analysis error details.";
                }
            } catch (...) {
                outcome = "failed";
                error_message = "unknown exception";
                result.errors.push_back(task.name + ": unknown exception");
                if (progress_entry != analyzer_progress.end() &&
                    progress_entry->state != AnalyzerProgressState::disabled) {
                    progress_entry->state = AnalyzerProgressState::failed;
                    progress_entry->detail = "Analyzer failed; see the analysis error details.";
                }
            }

            append_output_events(yielded_output_events, context_.pending_events_);
            if (jsonl_trace && invocation_id != 0U) {
                const ArtifactCounts artifacts_after = artifact_counts(context_);
                const auto trace_counts_after = trace_artifact_counts(artifacts_after);
                const auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
                                         std::chrono::steady_clock::now() - callback_started)
                                         .count();
                jsonl_trace->finish_invocation(yielded_output_events, trace_counts_after,
                                               static_cast<std::uint64_t>(std::max<std::int64_t>(0, elapsed)),
                                               outcome, error_message);
            }
            context_.active_analyzer_name_ = previous_analyzer_name;
            context_.active_analyzer_priority_ = previous_analyzer_priority;
            context_.pending_event_priority_floor_ = previous_priority_floor;
            active_yielded_output_events = previous_output_capture;
            dispatch(context_.take_pending_events());
        };
        const auto yield_to_queued_analyzers = [&](std::int32_t active_priority) {
            const auto pending_events = context_.take_pending_events();
            if (active_yielded_output_events != nullptr) {
                append_output_events(*active_yielded_output_events, pending_events);
            }
            dispatch(pending_events);
            while (!cancellation_.is_cancelled() && !event_limit_reached) {
                const bool use_cache_queue = cache_phase_open && !cache_queue.empty();
                if (cache_phase_open && !use_cache_queue) {
                    // Keep the opt-in cache phase's one-way boundary owned by the normal scheduler loop.
                    break;
                }
                auto& ready_queue = use_cache_queue ? cache_queue : queue;
                if (ready_queue.empty() || ready_queue.top().priority >= active_priority) {
                    break;
                }
                // Deferred commands have their own ordered execution and trace records. Leave the yield intact when
                // one precedes the next callback; the outer scheduler will resume it after the active analyzer.
                if (!use_cache_queue && !disassembly_command_queue.empty() &&
                    (disassembly_command_queue.top().priority < ready_queue.top().priority ||
                     (disassembly_command_queue.top().priority == ready_queue.top().priority &&
                      disassembly_command_queue.top().sequence < ready_queue.top().sequence))) {
                    break;
                }
                if (!use_cache_queue && !function_creation_command_queue.empty() &&
                    (function_creation_command_queue.top().priority < ready_queue.top().priority ||
                     (function_creation_command_queue.top().priority == ready_queue.top().priority &&
                      function_creation_command_queue.top().sequence < ready_queue.top().sequence))) {
                    break;
                }
                const PendingTask task = ready_queue.top();
                ready_queue.pop();
                if (use_cache_queue) {
                    ++cache_phase_invocation_count;
                }
                run_priority_reentry_task(task, use_cache_queue);
            }
        };
        const auto task_from_checkpoint = [&](const AnalyzerPhaseCacheTask& saved_task) {
            const auto descriptor = std::ranges::find(descriptors, saved_task.name, &AnalyzerDescriptor::name);
            if (descriptor == descriptors.end() || descriptor->priority != saved_task.priority) {
                throw std::runtime_error("Analyzer phase cache task no longer matches the registered pipeline: " +
                                         saved_task.name);
            }
            const std::size_t index = static_cast<std::size_t>(descriptor - descriptors.begin());
            return PendingTask{index, saved_task.priority, saved_task.name, saved_task.sequence};
        };
        const auto restore_deferred_tasks = [&](const AnalyzerPhaseCacheSchedulerState& snapshot) {
            for (const auto& saved_task : snapshot.deferred_tasks) {
                const PendingTask task = task_from_checkpoint(saved_task);
                if (descriptors[task.index].one_time && one_time_completed[task.index]) {
                    continue;
                }
                if (!scheduled.insert(task.index).second) {
                    throw std::runtime_error("Analyzer phase cache contains duplicate deferred tasks for " + task.name);
                }
                pending[task.index] = saved_task.events;
                for (const auto& event : saved_task.events) {
                    if (event.kind == EventKind::code_added) {
                        continue;
                    }
                    auto& addresses = pending_address_index[task.index][{event.kind, event.removed}];
                    addresses.insert(event.addresses.begin(), event.addresses.end());
                }
                queue.push(task);
            }
            for (const auto& saved_command : snapshot.deferred_disassembly_commands) {
                disassembly_command_queue.push(PendingDisassemblyCommand{
                    saved_command.priority, saved_command.sequence, 0U, saved_command.targets});
            }
            for (const auto& saved_command : snapshot.deferred_function_creations) {
                const auto before_command = artifact_counts(context_);
                const auto trace_counts_before = trace_artifact_counts(before_command);
                if (jsonl_trace) {
                    jsonl_trace->begin_deferred_function_creation(
                        saved_command.sequence, 0U, saved_command.priority, saved_command.producer,
                        saved_command.repair_placeholders, saved_command.entries, trace_counts_before);
                }
                function_creation_command_queue.push(PendingFunctionCreationCommand{
                    saved_command.priority, saved_command.sequence, saved_command.entries, saved_command.producer,
                    saved_command.repair_placeholders, 0U});
            }
        };
        const auto cache_manifest_matches = [&]() {
            std::ifstream manifest(phase_cache_directory / "complete.manifest", std::ios::binary);
            std::string saved_key;
            std::getline(manifest, saved_key);
            return manifest.good() || manifest.eof() ? saved_key == phase_cache_key : false;
        };
        bool cache_hit{};
        if (phase_cache_enabled && std::filesystem::is_regular_file(phase_cache_directory / "complete.manifest") &&
            std::filesystem::is_regular_file(phase_cache_directory / "analysis-context.beve") &&
            std::filesystem::is_regular_file(phase_cache_directory / "scheduler-state.beve") &&
            cache_manifest_matches()) {
            telemetry::Span cache_restore_span{"analysis.analyzer_cache.restore", telemetry::current_operation_id(),
                                               telemetry::SpanKind::internal, "analyzer"};
            cache_restore_span.attribute("recode.analysis.phase_cache.key", phase_cache_key);
            publish_progress(AnalysisProgressPhase::running, "restoring_analyzer_cache",
                             "Restoring cached analyzer state and deferred callback queue");
            const auto restore_started = std::chrono::steady_clock::now();
            AnalyzerPhaseCacheSchedulerState snapshot =
                read_phase_cache_scheduler(phase_cache_directory / "scheduler-state.beve", phase_cache_key);
            context_.read_cache_checkpoint(phase_cache_directory / "analysis-context.beve");
            for (const auto& invocation : snapshot.invocations) {
                if (invocation.invocation_count == 0U) {
                    continue;
                }
                const auto descriptor = std::ranges::find(descriptors, invocation.name, &AnalyzerDescriptor::name);
                if (descriptor != descriptors.end() && descriptor->one_time) {
                    completed_one_time_analyzers_.insert(invocation.name);
                    one_time_completed[static_cast<std::size_t>(descriptor - descriptors.begin())] = true;
                }
            }
            restore_deferred_tasks(snapshot);
            schedule_sequence = snapshot.schedule_sequence;
            processed_events = snapshot.processed_events;
            dispatched_events = snapshot.dispatched_events;
            triggered_dispatches = snapshot.triggered_dispatches;
            coalesced_events = snapshot.coalesced_events;
            priority_suppressed_dispatches = snapshot.priority_suppressed_dispatches;
            scheduled_analyzers = snapshot.scheduled_analyzers;
            maximum_queue_depth = snapshot.maximum_queue_depth;
            result.cache_phase_milliseconds = snapshot.cache_phase_milliseconds;
            for (const auto& invocation : snapshot.invocations) {
                result.cacheable_invocations += invocation.invocation_count;
                const auto progress_entry = std::ranges::find(analyzer_progress, invocation.name,
                                                              &AnalyzerProgressEntry::id);
                if (progress_entry != analyzer_progress.end() &&
                    progress_entry->state != AnalyzerProgressState::disabled) {
                    progress_entry->state = AnalyzerProgressState::completed;
                    progress_entry->detail = "Restored from cache; " +
                                             std::to_string(invocation.invocation_count) +
                                             " prior callback(s) skipped.";
                    completed_analyzers.insert(invocation.name);
                    last_completed_analyzer = invocation.name;
                }
            }
            result.cache_enabled = true;
            result.cache_restored = true;
            result.cache_key = phase_cache_key;
            result.cache_directory = phase_cache_directory.string();
            result.cache_restore_milliseconds = static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() -
                                                                      restore_started)
                    .count());
            cache_restore_span.attribute("recode.analysis.phase_cache.restore_milliseconds",
                                         static_cast<std::int64_t>(result.cache_restore_milliseconds));
            cache_restore_span.attribute("recode.analysis.phase_cache.restored_task_count",
                                         static_cast<std::int64_t>(snapshot.deferred_tasks.size()));
            cache_restore_span.attribute("recode.analysis.phase_cache.skipped_invocation_count",
                                         static_cast<std::int64_t>(result.cacheable_invocations));
            cache_restore_span.result("cache_hit");
            cache_hit = true;
            cache_phase_open = false;
            publish_progress(AnalysisProgressPhase::running, "analyzer_cache_restored",
                             "Cached analyzer calls restored; deferred callbacks are continuing");
        }

        const auto store_cache_phase = [&]() {
            if (!phase_cache_enabled || !cache_phase_open || result.cancelled || event_limit_reached ||
                !result.errors.empty()) {
                return;
            }
            cache_phase_open = false;
            AnalyzerPhaseCacheSchedulerState snapshot;
            snapshot.cache_key = phase_cache_key;
            snapshot.schedule_sequence = schedule_sequence;
            snapshot.processed_events = processed_events;
            snapshot.dispatched_events = dispatched_events;
            snapshot.triggered_dispatches = triggered_dispatches;
            snapshot.coalesced_events = coalesced_events;
            snapshot.priority_suppressed_dispatches = priority_suppressed_dispatches;
            snapshot.scheduled_analyzers = scheduled_analyzers;
            snapshot.maximum_queue_depth = maximum_queue_depth;
            snapshot.cache_phase_milliseconds = static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() -
                                                                      cache_phase_started)
                    .count());
            result.cache_phase_milliseconds = snapshot.cache_phase_milliseconds;
            for (std::size_t index = 0; index < descriptors.size(); ++index) {
                if (!analyzer_cache_preferred[index]) {
                    continue;
                }
                const auto progress_entry = std::ranges::find(analyzer_progress, descriptors[index].name,
                                                              &AnalyzerProgressEntry::id);
                snapshot.invocations.push_back(AnalyzerPhaseCacheInvocation{
                    descriptors[index].name,
                    progress_entry == analyzer_progress.end() ? 0U : progress_entry->invocation_count,
                });
                if (progress_entry != analyzer_progress.end()) {
                    result.cacheable_invocations += progress_entry->invocation_count;
                }
            }
            if (result.cacheable_invocations == 0U) {
                // A zero-call checkpoint only serializes the imported executable and cannot save future work.
                telemetry::Span cache_boundary_span{"analysis.analyzer_cache.boundary",
                                                    telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                                    "analyzer"};
                cache_boundary_span.attribute("recode.analysis.phase_cache.cached_invocation_count",
                                              static_cast<std::int64_t>(0));
                cache_boundary_span.attribute("recode.analysis.phase_cache.boundary_reason",
                                              "selected_phase_quiesced_without_callback");
                cache_boundary_span.result("checkpoint_skipped");
                result.cache_phase_milliseconds = static_cast<std::uint64_t>(
                    std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() -
                                                                          cache_phase_started)
                        .count());
                publish_progress(AnalysisProgressPhase::running, "analyzer_cache_skipped",
                                 "No selected analyzer callback ran; continuing with the ordinary work queue");
                return;
            }
            auto deferred_queue = queue;
            while (!deferred_queue.empty()) {
                const PendingTask task = deferred_queue.top();
                deferred_queue.pop();
                const auto events = pending.find(task.index);
                if (events == pending.end()) {
                    throw std::runtime_error("Analyzer phase cache cannot serialize a scheduled task without events: " +
                                             task.name);
                }
                snapshot.deferred_tasks.push_back(
                    AnalyzerPhaseCacheTask{task.name, task.priority, task.sequence, events->second});
            }
            auto deferred_commands = disassembly_command_queue;
            while (!deferred_commands.empty()) {
                const PendingDisassemblyCommand command = deferred_commands.top();
                deferred_commands.pop();
                snapshot.deferred_disassembly_commands.push_back(AnalyzerPhaseCacheDisassembly{
                    command.priority, command.sequence, command.targets});
            }
            auto deferred_function_creations = function_creation_command_queue;
            while (!deferred_function_creations.empty()) {
                const PendingFunctionCreationCommand command = deferred_function_creations.top();
                deferred_function_creations.pop();
                snapshot.deferred_function_creations.push_back(AnalyzerPhaseCacheFunctionCreation{
                    command.priority, command.sequence, command.entries, command.producer,
                    command.repair_placeholders});
            }

            telemetry::Span cache_write_span{"analysis.analyzer_cache.store", telemetry::current_operation_id(),
                                             telemetry::SpanKind::internal, "analyzer"};
            cache_write_span.attribute("recode.analysis.phase_cache.key", phase_cache_key);
            cache_write_span.attribute("recode.analysis.phase_cache.deferred_task_count",
                                       static_cast<std::int64_t>(snapshot.deferred_tasks.size()));
            cache_write_span.attribute("recode.analysis.phase_cache.deferred_disassembly_command_count",
                                       static_cast<std::int64_t>(snapshot.deferred_disassembly_commands.size()));
            cache_write_span.attribute("recode.analysis.phase_cache.deferred_function_creation_count",
                                       static_cast<std::int64_t>(snapshot.deferred_function_creations.size()));
            publish_progress(AnalysisProgressPhase::running, "writing_analyzer_cache",
                             "Serializing the drained preferred phase before deferred analyzers start");
            const auto write_started = std::chrono::steady_clock::now();
            std::filesystem::create_directories(phase_cache_directory);
            const auto context_temporary_path = phase_cache_directory / "analysis-context.beve.tmp";
            const auto scheduler_temporary_path = phase_cache_directory / "scheduler-state.beve.tmp";
            const auto context_final_path = phase_cache_directory / "analysis-context.beve";
            const auto scheduler_final_path = phase_cache_directory / "scheduler-state.beve";
            const auto manifest_temporary_path = phase_cache_directory / "complete.manifest.tmp";
            const auto manifest_final_path = phase_cache_directory / "complete.manifest";
            std::error_code filesystem_error;
            std::filesystem::remove(manifest_final_path, filesystem_error);
            filesystem_error.clear();
            context_.write_cache_checkpoint(context_temporary_path);
            write_phase_cache_scheduler(snapshot, scheduler_temporary_path);
            std::filesystem::remove(context_final_path, filesystem_error);
            filesystem_error.clear();
            std::filesystem::rename(context_temporary_path, context_final_path);
            std::filesystem::remove(scheduler_final_path, filesystem_error);
            filesystem_error.clear();
            std::filesystem::rename(scheduler_temporary_path, scheduler_final_path);
            {
                std::ofstream manifest(manifest_temporary_path, std::ios::binary | std::ios::trunc);
                manifest << phase_cache_key << "\n" << snapshot.schema_version << "\n";
                if (!manifest) {
                    throw std::runtime_error("Unable to write analyzer phase-cache completion manifest.");
                }
            }
            std::filesystem::rename(manifest_temporary_path, manifest_final_path);
            result.cache_stored = true;
            result.cache_enabled = true;
            result.cache_key = phase_cache_key;
            result.cache_directory = phase_cache_directory.string();
            result.cache_write_milliseconds = static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - write_started)
                    .count());
            cache_write_span.attribute("recode.analysis.phase_cache.write_milliseconds",
                                       static_cast<std::int64_t>(result.cache_write_milliseconds));
            cache_write_span.attribute("recode.analysis.phase_cache.cached_invocation_count",
                                       static_cast<std::int64_t>(result.cacheable_invocations));
            cache_write_span.result("stored");
            publish_progress(AnalysisProgressPhase::running, "analyzer_cache_stored",
                             "Analyzer phase checkpoint stored; continuing with deferred callbacks");
        };

        struct YieldHandlerRestore final {
            AnalysisContext& context;
            AnalysisPriorityYieldHandler previous_handler;
            ~YieldHandlerRestore() {
                static_cast<void>(context.exchange_analysis_priority_yield_handler(std::move(previous_handler)));
            }
        };
        YieldHandlerRestore yield_handler_restore{
            context_, context_.exchange_analysis_priority_yield_handler(
                          [&](std::int32_t active_priority) { yield_to_queued_analyzers(active_priority); })};

        if (!cache_hit) {
            if (context_.options().seed_provider_functions) {
                // PE unwind functions already belong to the imported program before Ghidra starts byte analysis.
                // They remain in the initial context but must not generate fake functionAdded work items.
                context_.seed_provider_functions(!imported_memory_set);
            }
            if (imported_memory_set) {
                context_.emit_memory_added_set(seeds, memory_ranges, external_memory_ranges);
            } else {
                for (const Address seed : seeds) {
                    const auto memory_range = std::ranges::find(memory_ranges, seed, &AddressRange::start);
                    context_.emit(EventKind::memory_added, seed, false,
                                  memory_range == memory_ranges.end() ? std::nullopt
                                                                      : std::optional<AddressRange>{*memory_range});
                }
            }
            dispatch(context_.take_pending_events());
            // Ghidra's AutoAnalysisPlugin calls reAnalyzeAll(selection) after queuing the initial memory set. This
            // schedules full-set callbacks for selected analyzer families; lower-priority memory/code work remains
            // ahead of them in the same priority queue, and later point events merge into the full-set task.
            for (std::size_t index = 0U; imported_memory_set && index < descriptors.size(); ++index) {
                if (!descriptors[index].initial_reanalysis_event) {
                    continue;
                }
                AnalysisEvent initial_reanalysis;
                initial_reanalysis.kind = *descriptors[index].initial_reanalysis_event;
                initial_reanalysis.addresses.reserve(memory_ranges.size());
                for (const AddressRange& range : memory_ranges) {
                    initial_reanalysis.addresses.push_back(range.start);
                }
                initial_reanalysis.memory_ranges.assign(memory_ranges.begin(), memory_ranges.end());
                initial_reanalysis.source_event_count = 1U;
                initial_reanalysis.reanalyze_all_scope = true;
                std::vector<AnalysisEvent> initial_event;
                initial_event.push_back(std::move(initial_reanalysis));
                dispatch(initial_event);
            }
        }
        while (!queue.empty() || !cache_queue.empty() || !disassembly_command_queue.empty() ||
               !function_creation_command_queue.empty()) {
            if (++processed_events > context_.options().maximum_events) {
                result.errors.push_back("AutoAnalysisManager: maximum event count exceeded");
                event_limit_reached = true;
                break;
            }
            if (cancellation_.is_cancelled()) {
                result.cancelled = true;
                break;
            }
            // Cache mode deliberately overrides priorities between groups while preserving each group's internal
            // order. Once the checkpoint closes, newly generated events for selected analyzers enter the ordinary
            // queue and run again there, because those callbacks were not part of the saved context.
            const bool cache_preferred_task = cache_phase_open && !cache_queue.empty();
            auto& active_queue = cache_preferred_task ? cache_queue : queue;
            if (phase_cache_enabled && cache_phase_open && cache_queue.empty()) {
                --processed_events;
                store_cache_phase();
                continue;
            }
            // The two storage queues share insertion ordinals, matching one Java FIFO queue at equal priorities.
            const bool disassembly_command_ready =
                !cache_preferred_task && !disassembly_command_queue.empty() &&
                (queue.empty() || disassembly_command_queue.top().priority < queue.top().priority ||
                 (disassembly_command_queue.top().priority == queue.top().priority &&
                  disassembly_command_queue.top().sequence < queue.top().sequence));
            const bool function_creation_command_ready =
                !cache_preferred_task && !function_creation_command_queue.empty() &&
                (queue.empty() || function_creation_command_queue.top().priority < queue.top().priority ||
                 (function_creation_command_queue.top().priority == queue.top().priority &&
                  function_creation_command_queue.top().sequence < queue.top().sequence));
            const bool function_creation_command_precedes_disassembly =
                function_creation_command_ready &&
                (!disassembly_command_ready ||
                 function_creation_command_queue.top().priority < disassembly_command_queue.top().priority ||
                 (function_creation_command_queue.top().priority == disassembly_command_queue.top().priority &&
                  function_creation_command_queue.top().sequence < disassembly_command_queue.top().sequence));
            if (function_creation_command_precedes_disassembly) {
                const PendingFunctionCreationCommand command = function_creation_command_queue.top();
                function_creation_command_queue.pop();
                if (jsonl_trace) {
                    // From this point the function-creation observer itself owns nested mutations. Remove the mapping
                    // first so a yielded disassembly command does not install a second observer for the same command.
                    traced_function_creation_command_ids_by_parent.erase(command.parent_invocation_id);
                }
                // Deferred CreateFunctionCmd-equivalent work runs after its analyzer detail stream has closed; this
                // temporary observer keeps nested thunk-target decisions attached to the originating command.
                std::unique_ptr<AnalyzerJsonlTraceDeferredFunctionCreationScope> command_trace_scope;
                if (jsonl_trace) {
                    command_trace_scope = std::make_unique<AnalyzerJsonlTraceDeferredFunctionCreationScope>(
                        context_, *jsonl_trace, command.sequence, command.parent_invocation_id);
                }
                const auto command_started = std::chrono::steady_clock::now();
                telemetry::Span command_span{"analysis.deferred_function_creation",
                                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                             "analyzer"};
                command_span.attribute("recode.analysis.command.priority",
                                       static_cast<std::int64_t>(command.priority));
                command_span.attribute("recode.analysis.command.entry_count",
                                       static_cast<std::int64_t>(command.entries.size()));
                if (!command.entries.empty()) {
                    command_span.attribute("recode.analysis.command.first_entry",
                                           static_cast<std::int64_t>(command.entries.front()));
                }
                command_span.attribute("recode.analysis.command.producer", command.producer);
                command_span.attribute("recode.analysis.command.repair_placeholders", command.repair_placeholders);
                std::size_t targets_created{};
                std::size_t placeholders_repaired{};
                std::size_t targets_already_present{};
                std::size_t targets_rejected{};
                std::size_t targets_cancelled{};
                for (std::size_t entry_index = 0U; entry_index < command.entries.size(); ++entry_index) {
                    const Address entry = command.entries[entry_index];
                    if (cancellation_.is_cancelled()) {
                        result.cancelled = true;
                        for (std::size_t pending_index = entry_index; pending_index < command.entries.size();
                             ++pending_index) {
                            if (jsonl_trace) {
                                jsonl_trace->record_deferred_function_creation_target(
                                    command.sequence, command.parent_invocation_id, command.entries[pending_index],
                                    "cancelled");
                            }
                            ++targets_cancelled;
                        }
                        break;
                    }
                    const bool target_preexisted = context_.function_at(entry) != nullptr;
                    if (target_preexisted) {
                        if (command.repair_placeholders && context_.repair_function_placeholder(entry)) {
                            placeholders_repaired++;
                            if (jsonl_trace) {
                                jsonl_trace->record_deferred_function_creation_target(
                                    command.sequence, command.parent_invocation_id, entry, "repaired");
                            }
                        } else {
                            targets_already_present++;
                            if (jsonl_trace) {
                                jsonl_trace->record_deferred_function_creation_target(
                                    command.sequence, command.parent_invocation_id, entry, "already_present");
                            }
                        }
                    } else if (context_.create_function(entry, {}, command.producer)) {
                        targets_created++;
                        if (jsonl_trace) {
                            jsonl_trace->record_deferred_function_creation_target(
                                command.sequence, command.parent_invocation_id, entry, "created");
                        }
                    } else {
                        targets_rejected++;
                        if (jsonl_trace) {
                            jsonl_trace->record_deferred_function_creation_target(
                                command.sequence, command.parent_invocation_id, entry, "rejected");
                        }
                    }
                }
                const auto command_events = context_.take_pending_events();
                std::vector<AnalysisEvent> trace_command_events;
                if (jsonl_trace) {
                    if (auto disassembly_events = traced_disassembly_events_by_parent.find(command.parent_invocation_id);
                        disassembly_events != traced_disassembly_events_by_parent.end()) {
                        trace_command_events = std::move(disassembly_events->second);
                        traced_disassembly_events_by_parent.erase(disassembly_events);
                    }
                    trace_command_events.insert(trace_command_events.end(), command_events.begin(), command_events.end());
                    std::stable_sort(trace_command_events.begin(), trace_command_events.end(),
                                     [](const AnalysisEvent& left, const AnalysisEvent& right) {
                                         return left.sequence < right.sequence;
                                     });
                    trace_parents_with_function_creation.erase(command.parent_invocation_id);
                }
                const auto command_artifacts_after = artifact_counts(context_);
                const auto command_trace_counts_after = trace_artifact_counts(command_artifacts_after);
                const auto command_elapsed_microseconds = static_cast<std::uint64_t>(
                    std::max<std::int64_t>(0, std::chrono::duration_cast<std::chrono::microseconds>(
                                                  std::chrono::steady_clock::now() - command_started)
                                                  .count()));
                const std::string_view command_outcome =
                    targets_created != 0U || placeholders_repaired != 0U
                        ? "created_or_repaired"
                        : targets_rejected != 0U ? "partially_or_fully_rejected"
                                                 : targets_already_present != 0U ? "already_present"
                                                                                 : result.cancelled ? "cancelled" : "empty";
                if (jsonl_trace) {
                    jsonl_trace->finish_deferred_function_creation(
                        command.sequence, command.parent_invocation_id, trace_command_events,
                        command_trace_counts_after, command_elapsed_microseconds, command_outcome, targets_created,
                        placeholders_repaired, targets_already_present, targets_rejected, targets_cancelled);
                }
                command_span.attribute("recode.analysis.command.output_event_count",
                                       static_cast<std::int64_t>(command_events.size()));
                command_span.attribute("recode.analysis.command.targets_created",
                                       static_cast<std::int64_t>(targets_created));
                command_span.attribute("recode.analysis.command.placeholders_repaired",
                                       static_cast<std::int64_t>(placeholders_repaired));
                command_span.attribute("recode.analysis.command.targets_already_present",
                                       static_cast<std::int64_t>(targets_already_present));
                command_span.attribute("recode.analysis.command.targets_rejected",
                                       static_cast<std::int64_t>(targets_rejected));
                command_span.attribute("recode.analysis.command.elapsed_microseconds",
                                       static_cast<std::int64_t>(command_elapsed_microseconds));
                command_span.result(command_outcome);
                dispatch(command_events);
                continue;
            }
            if (disassembly_command_ready) {
                PendingDisassemblyCommand command = disassembly_command_queue.top();
                disassembly_command_queue.pop();
                std::unique_ptr<AnalyzerJsonlTraceDeferredFunctionCreationScope> disassembly_trace_scope;
                if (jsonl_trace) {
                    const auto function_command =
                        traced_function_creation_command_ids_by_parent.find(command.parent_invocation_id);
                    if (function_command != traced_function_creation_command_ids_by_parent.end()) {
                        disassembly_trace_scope = std::make_unique<AnalyzerJsonlTraceDeferredFunctionCreationScope>(
                            context_, *jsonl_trace, function_command->second, command.parent_invocation_id, false);
                    }
                }
                const auto command_started = std::chrono::steady_clock::now();
                const auto artifacts_before_command = artifact_counts(context_);
                telemetry::Span command_span{"analysis.deferred_disassembly_command",
                                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                             "analyzer"};
                command_span.attribute("recode.analysis.command.priority",
                                       static_cast<std::int64_t>(command.priority));
                command_span.attribute("recode.analysis.command.target_count",
                                       static_cast<std::int64_t>(command.targets.size()));
                std::size_t decoded_instruction_count{};
                std::size_t completed_target_count{};
                bool command_failed{};
                try {
                    for (const Address target : command.targets) {
                        if (cancellation_.is_cancelled()) {
                            result.cancelled = true;
                            break;
                        }
                        ++completed_target_count;
                        if (context_.instructions().contains(target)) {
                            continue;
                        }
                        const DisassemblyFlowProgressHandler report_command_progress =
                            [&](const DisassemblyFlowProgress& progress) {
                                context_.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                                    .analyzer = "Reference",
                                    .phase = "executing deferred operand disassembly",
                                    .completed = completed_target_count,
                                    .total = command.targets.size(),
                                    .instructions_examined = decoded_instruction_count + progress.instructions_decoded,
                                    .functions_examined = context_.functions().size(),
                                });
                            };
                        decoded_instruction_count += context_.disassemble_flow_at_priority(
                            target, command.priority, &cancellation_, report_command_progress);
                    }
                } catch (const std::exception& error) {
                    command_failed = true;
                    result.errors.push_back(std::string{"Reference deferred disassembly: "} + error.what());
                    command_span.fail("Deferred disassembly command failed");
                    command_span.exception("std.exception", "Deferred disassembly failure details are in the result");
                } catch (...) {
                    command_failed = true;
                    result.errors.push_back("Reference deferred disassembly: unknown exception");
                    command_span.fail("Deferred disassembly command failed with an unknown exception");
                    command_span.exception("unknown", "Unknown deferred disassembly failure");
                }
                const auto command_events = context_.take_pending_events();
                if (jsonl_trace && trace_parents_with_function_creation.contains(command.parent_invocation_id)) {
                    // Retain only the bounded event batches from the same parent callback; these are diagnostic
                    // projections and are released as soon as that callback's function command is traced.
                    auto& trace_events = traced_disassembly_events_by_parent[command.parent_invocation_id];
                    trace_events.insert(trace_events.end(), command_events.begin(), command_events.end());
                }
                const auto artifacts_after_command = artifact_counts(context_);
                if (const auto reference_progress_entry = std::ranges::find(
                        analyzer_progress, "Reference", &AnalyzerProgressEntry::id);
                    reference_progress_entry != analyzer_progress.end()) {
                    record_progress_metrics(*reference_progress_entry,
                                            std::chrono::steady_clock::now() - command_started, 0U, 0U,
                                            command_events, artifacts_before_command, artifacts_after_command);
                }
                command_span.attribute("recode.analysis.command.instructions_decoded",
                                       static_cast<std::int64_t>(decoded_instruction_count));
                command_span.attribute("recode.analysis.command.output_event_count",
                                       static_cast<std::int64_t>(command_events.size()));
                command_span.attribute("recode.analysis.command.cancelled", result.cancelled);
                if (!command_failed) {
                    command_span.result(result.cancelled ? "cancelled" : "completed");
                }
                dispatch(command_events);
                continue;
            }
            const PendingTask task = active_queue.top();
            active_queue.pop();
            if (cache_preferred_task) {
                ++cache_phase_invocation_count;
            }
            scheduled.erase(task.index);
            auto events = std::move(pending[task.index]);
            pending.erase(task.index);
            pending_address_index.erase(task.index);
            const auto progress_entry = std::ranges::find(analyzer_progress, task.name,
                                                          &AnalyzerProgressEntry::id);
            if (progress_entry != analyzer_progress.end()) {
                ++progress_entry->invocation_count;
                if (progress_entry->state != AnalyzerProgressState::disabled) {
                    progress_entry->state = AnalyzerProgressState::running;
                    progress_entry->detail.clear();
                    publish_progress(AnalysisProgressPhase::running, "running_analyzers",
                                     "Running " + task.name, task.name);
                }
            }
            telemetry::Span analyzer_span{"analysis.legacy_analyzer", telemetry::current_operation_id(),
                                          telemetry::SpanKind::internal, "analyzer"};
            const auto& descriptor = descriptors[task.index];
            for (AnalysisEvent& event : events) {
                event.minimum_analyzer_priority = std::max(event.minimum_analyzer_priority, descriptor.priority);
            }
            analyzer_span.attribute("recode.analysis.analyzer_id", task.name);
            if (const auto enabled = analyzer_enabled(context_.options(), task.name))
                analyzer_span.attribute("recode.analysis.enabled", *enabled);
            analyzer_span.attribute("recode.analysis.priority", static_cast<std::int64_t>(descriptor.priority));
            analyzer_span.attribute("recode.analysis.trigger_count", static_cast<std::int64_t>(descriptor.triggers.size()));
            std::string trigger_names;
            for (const auto trigger : descriptor.triggers) {
                if (!trigger_names.empty()) {
                    trigger_names.push_back(',');
                }
                trigger_names.append(event_kind_name(trigger));
            }
            analyzer_span.attribute("recode.analysis.trigger_kinds", trigger_names);
            analyzer_span.attribute("recode.analysis.input_event_count", static_cast<std::int64_t>(events.size()));
            // Only the unique cardinality is reported, so hashing avoids ordered-tree work for large code batches.
            std::unordered_set<Address> input_addresses;
            std::map<EventKind, std::int64_t> event_counts;
            for (const auto& event : events) {
                ++event_counts[event.kind];
                input_addresses.insert(event.addresses.begin(), event.addresses.end());
            }
            for (const auto& [kind, count] : event_counts) {
                const std::string key = "recode.analysis.input_event." + std::string{event_kind_name(kind)} + ".count";
                analyzer_span.attribute(key, count);
            }
            analyzer_span.attribute("recode.analysis.input_address_count", static_cast<std::int64_t>(input_addresses.size()));
            const auto artifacts_before = artifact_counts(context_);
            record_artifact_counts(analyzer_span, artifacts_before, "input");
            const auto mutations_before = context_.mutation_counts_;
            analyzer_span.attribute("recode.analysis.input.instruction_byte_count",
                                    static_cast<std::int64_t>(context_.instruction_byte_count()));
            analyzer_span.attribute("recode.analysis.input.memory_region_count",
                                    static_cast<std::int64_t>(context_.image().memory_regions().size()));
            analyzer_span.attribute("recode.analysis.input.import_descriptor_count",
                                    static_cast<std::int64_t>(context_.image().imports().size()));
            analyzer_span.attribute("recode.analysis.input.export_count",
                                    static_cast<std::int64_t>(context_.image().exported_symbols().size()));
            analyzer_span.attribute("recode.analysis.input.exception_function_count",
                                    static_cast<std::int64_t>(context_.image().exception_functions().size()));
            analyzer_span.attribute(
                "recode.analysis.input.chained_exception_function_count",
                static_cast<std::int64_t>(std::ranges::count_if(
                    context_.image().exception_functions(), [](const pe::RuntimeFunction& runtime) {
                        return runtime.chained_function.has_value();
                    })));
            analyzer_span.attribute("recode.analysis.machine", pe::machine_name(context_.image().coff_header().machine));
            analyzer_span.attribute("recode.analysis.scope", "program");
            const auto& options = context_.options();
            analyzer_span.attribute("recode.analysis.config.maximum_disassembly_instructions",
                                    static_cast<std::int64_t>(options.maximum_disassembly_instructions));
            record_event_budget(analyzer_span, "recode.analysis.config.maximum_events", options.maximum_events);
            analyzer_span.attribute("recode.analysis.config.non_return_threshold",
                                    static_cast<std::int64_t>(options.non_return_threshold));
            analyzer_span.attribute("recode.analysis.config.function_id_minimum_instructions",
                                    static_cast<std::int64_t>(options.function_id_minimum_instructions));
            analyzer_span.attribute("recode.analysis.config.function_id_maximum_matches",
                                    static_cast<std::int64_t>(options.function_id_maximum_matches));
            analyzer_span.attribute("recode.analysis.config.fid_database_path_count",
                                    static_cast<std::int64_t>(options.fid_database_paths.size()));
            analyzer_span.attribute("recode.analysis.config.data_archive_path_count",
                                    static_cast<std::int64_t>(options.data_archive_paths.size()));
            analyzer_span.attribute("recode.analysis.config.pdb_path_configured", !options.pdb_path.empty());
            analyzer_span.attribute("recode.analysis.config.pdb_function_rva_filter_count",
                                    static_cast<std::int64_t>(options.pdb_function_rvas.size()));
            analyzer_span.attribute("recode.analysis.config.pattern_root_configured", !options.pattern_root.empty());
            analyzer_span.attribute("recode.analysis.config.decompiler_timeout_ms",
                                    static_cast<std::int64_t>(options.decompiler_timeout.count()));
            analyzer_span.attribute("recode.analysis.config.address_table_alignment",
                                    static_cast<std::int64_t>(options.address_table_alignment));
            analyzer_span.attribute("recode.analysis.config.address_table_pointer_width_bytes",
                                    static_cast<std::int64_t>(context_.image().optional_header().pe32_plus ? 8 : 4));
            analyzer_span.attribute("recode.analysis.config.address_table_minimum_entries",
                                    static_cast<std::int64_t>(options.address_table_minimum_entries));
            analyzer_span.attribute("recode.analysis.config.address_table_maximum_distance",
                                    static_cast<std::int64_t>(options.address_table_maximum_distance));
            analyzer_span.attribute("recode.analysis.config.ascii_minimum_length",
                                    static_cast<std::int64_t>(options.ascii_minimum_length));
            analyzer_span.attribute("recode.analysis.config.ascii_alignment", static_cast<std::int64_t>(options.ascii_alignment));
            analyzer_span.attribute("recode.analysis.config.filler_auto_detect", options.filler_auto_detect);
            analyzer_span.attribute("recode.analysis.config.filler_minimum_length",
                                    static_cast<std::int64_t>(options.filler_minimum_length));
            analyzer_span.attribute("recode.analysis.config.demangler_apply_function_signatures",
                                    options.demangler_apply_function_signatures);
            analyzer_span.attribute("recode.analysis.config.demangler_apply_namespaces",
                                    options.demangler_apply_namespaces);
            analyzer_span.attribute("recode.analysis.config.demangler_error_on_remaining_chars",
                                    options.demangler_error_on_remaining_chars);
            // Proposal attribution must name the analyzer that observed the candidate before legacy carving.
            context_.active_analyzer_name_ = task.name;
            context_.active_analyzer_priority_ = descriptor.priority;
            std::vector<AnalysisEvent> yielded_output_events;
            std::vector<AnalysisEvent>* const previous_output_capture = active_yielded_output_events;
            active_yielded_output_events = &yielded_output_events;
            auto analyzer_callback_started = std::chrono::steady_clock::now();
            std::uint64_t jsonl_invocation_id{};
            bool jsonl_invocation_finished{};
            std::vector<AnalysisEvent> added;
            std::vector<AnalysisEvent> removed;
            const auto collect_output_events = [&] {
                std::vector<AnalysisEvent> output_events = yielded_output_events;
                append_output_events(output_events, context_.pending_events_);
                return output_events;
            };
            const auto finish_jsonl_invocation = [&](std::string_view outcome, std::string_view error = {}) {
                if (!jsonl_trace || jsonl_invocation_id == 0U || jsonl_invocation_finished) {
                    return;
                }
                const auto after_counts = artifact_counts(context_);
                const auto trace_counts = trace_artifact_counts(after_counts);
                const auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
                                         std::chrono::steady_clock::now() - analyzer_callback_started)
                                         .count();
                const auto output_events = collect_output_events();
                jsonl_trace->finish_invocation(output_events, trace_counts,
                                               static_cast<std::uint64_t>(std::max<std::int64_t>(0, elapsed)),
                                               outcome, error);
                jsonl_invocation_finished = true;
            };
            try {
                for (const auto& event : events) {
                    (event.removed ? removed : added).push_back(event);
                }
                analyzer_callback_started = std::chrono::steady_clock::now();
                if (jsonl_trace) {
                    const std::vector<EventKind> triggers(descriptor.triggers.begin(), descriptor.triggers.end());
                    std::vector<std::string_view> callback_methods;
                    if (!added.empty()) {
                        callback_methods.emplace_back("analyze");
                    }
                    if (!removed.empty()) {
                        callback_methods.emplace_back("removed");
                    }
                    const auto trace_counts = trace_artifact_counts(artifacts_before);
                    jsonl_invocation_id = jsonl_trace->begin_invocation(
                        task.name, descriptor.priority, triggers, callback_methods, events, trace_counts,
                        cache_preferred_task, &context_);
                }
                const std::int32_t previous_priority_floor = context_.pending_event_priority_floor_;
                context_.pending_event_priority_floor_ = descriptor.priority;
                try {
                    if (!added.empty()) {
                        registry_.analyzers()[task.index]->analyze(context_, added, cancellation_);
                    }
                    if (!removed.empty()) {
                        registry_.analyzers()[task.index]->removed(context_, removed, cancellation_);
                    }
                    collect_disassembly_commands(jsonl_invocation_id);
                } catch (...) {
                    context_.pending_event_priority_floor_ = previous_priority_floor;
                    throw;
                }
                context_.pending_event_priority_floor_ = previous_priority_floor;
                if (descriptor.one_time && !cancellation_.is_cancelled()) {
                    one_time_completed[task.index] = true;
                    completed_one_time_analyzers_.insert(task.name);
                }
                const auto analyzer_callback_elapsed = std::chrono::steady_clock::now() - analyzer_callback_started;
                const double analyzer_callback_duration_ms =
                    std::chrono::duration<double, std::milli>(analyzer_callback_elapsed).count();
                analyzer_span.attribute("recode.analysis.callback_duration_ms", analyzer_callback_duration_ms);
                result.executed_analyzers.push_back(task.name);
                if (progress_entry != analyzer_progress.end() &&
                    progress_entry->state != AnalyzerProgressState::disabled) {
                    progress_entry->state = AnalyzerProgressState::completed;
                    completed_analyzers.insert(task.name);
                    last_completed_analyzer = task.name;
                }
                analyzer_span.attribute("recode.analysis.added_event_count", static_cast<std::int64_t>(added.size()));
                analyzer_span.attribute("recode.analysis.removed_event_count",
                                        static_cast<std::int64_t>(removed.size()));
                const auto artifacts_after = artifact_counts(context_);
                const auto output_events = collect_output_events();
                if (progress_entry != analyzer_progress.end() &&
                    progress_entry->state != AnalyzerProgressState::disabled) {
                    record_progress_metrics(*progress_entry, analyzer_callback_elapsed, events.size(),
                                            input_addresses.size(), output_events, artifacts_before,
                                            artifacts_after);
                }
                record_artifact_counts(analyzer_span, artifacts_after, "output_delta", &artifacts_before);
                const bool mutation_changed =
                    record_mutation_deltas(analyzer_span, mutations_before, context_.mutation_counts_);
                std::map<EventKind, std::int64_t> output_event_counts;
                std::map<EventKind, std::int64_t> output_removed_event_counts;
                for (const auto& event : output_events) {
                    (event.removed ? output_removed_event_counts : output_event_counts)[event.kind] +=
                        static_cast<std::int64_t>(event.source_event_count);
                }
                for (const auto& [kind, count] : output_event_counts) {
                    const std::string key = "recode.analysis.output_event." + std::string{event_kind_name(kind)} + ".count";
                    analyzer_span.attribute(key, count);
                }
                for (const auto& [kind, count] : output_removed_event_counts) {
                    const std::string key = "recode.analysis.output_event_removed." + std::string{event_kind_name(kind)} + ".count";
                    analyzer_span.attribute(key, count);
                }
                const bool changed = artifacts_after.instructions != artifacts_before.instructions ||
                                     artifacts_after.functions != artifacts_before.functions ||
                                     artifacts_after.references != artifacts_before.references ||
                                     artifacts_after.data != artifacts_before.data ||
                                     artifacts_after.symbols != artifacts_before.symbols ||
                                     artifacts_after.stack_facts != artifacts_before.stack_facts ||
                                     artifacts_after.constants != artifacts_before.constants ||
                                     artifacts_after.bookmarks != artifacts_before.bookmarks ||
                                     artifacts_after.address_tables != artifacts_before.address_tables ||
                                     artifacts_after.embedded_media != artifacts_before.embedded_media ||
                                     artifacts_after.pdb_symbols != artifacts_before.pdb_symbols ||
                                     artifacts_after.pdb_types != artifacts_before.pdb_types ||
                                     artifacts_after.archives != artifacts_before.archives ||
                                     artifacts_after.external_entries != artifacts_before.external_entries ||
                                     artifacts_after.strings != artifacts_before.strings ||
                                     artifacts_after.candidate_starts != artifacts_before.candidate_starts ||
                                     artifacts_after.named_functions != artifacts_before.named_functions ||
                                     artifacts_after.committed_signatures != artifacts_before.committed_signatures ||
                                     artifacts_after.no_return_functions != artifacts_before.no_return_functions ||
                                     artifacts_after.thunk_functions != artifacts_before.thunk_functions ||
                                     artifacts_after.functions_with_stack_frames !=
                                         artifacts_before.functions_with_stack_frames ||
                                     artifacts_after.flow_overrides != artifacts_before.flow_overrides ||
                                     artifacts_after.external_no_return_symbols !=
                                         artifacts_before.external_no_return_symbols ||
                                     mutation_changed;
                analyzer_span.attribute("recode.analysis.state_changed", changed);
                analyzer_span.attribute("recode.analysis.cancelled", cancellation_.is_cancelled());
                analyzer_span.result(cancellation_.is_cancelled() ? "cancelled" : changed ? "ok_with_changes" : "no_state_changes");
                finish_jsonl_invocation(cancellation_.is_cancelled()
                                            ? "cancelled"
                                            : changed ? "completed_with_changes" : "completed_no_changes");
                // Disabled analyzers can still receive a no-op scheduler callback, but that must not look like work.
                if (progress_entry != analyzer_progress.end() &&
                    progress_entry->state == AnalyzerProgressState::completed) {
                    publish_progress(AnalysisProgressPhase::running, "running_analyzers",
                                     "Completed " + task.name);
                }
                if (changed) {
                    telemetry::log(telemetry::Severity::info, "analyzer", "Legacy analyzer completed with changes",
                                   std::array{telemetry::Field{"recode.analysis.analyzer_id", task.name},
                                              telemetry::Field{"recode.analysis.result", std::string{"ok_with_changes"}},
                                              telemetry::Field{"recode.analysis.callback_duration_ms",
                                                               analyzer_callback_duration_ms}});
                } else {
                    telemetry::log(telemetry::Severity::debug, "analyzer", "Legacy analyzer completed without state changes",
                                   std::array{telemetry::Field{"recode.analysis.analyzer_id", task.name},
                                              telemetry::Field{"recode.analysis.result", std::string{"no_state_changes"}},
                                              telemetry::Field{"recode.analysis.callback_duration_ms",
                                                               analyzer_callback_duration_ms}});
                }
            } catch (const std::exception& error) {
                const auto analyzer_callback_elapsed = std::chrono::steady_clock::now() - analyzer_callback_started;
                if (progress_entry != analyzer_progress.end() &&
                    progress_entry->state != AnalyzerProgressState::disabled) {
                    progress_entry->state = AnalyzerProgressState::failed;
                    progress_entry->detail = "Analyzer failed; see the analysis error details.";
                    const auto artifacts_after = artifact_counts(context_);
                    const auto output_events = collect_output_events();
                    record_progress_metrics(*progress_entry, analyzer_callback_elapsed, events.size(),
                                            input_addresses.size(), output_events, artifacts_before,
                                            artifacts_after);
                }
                analyzer_span.fail("Legacy analyzer threw an exception");
                analyzer_span.exception("std.exception", "Analyzer exception details are omitted from telemetry");
                finish_jsonl_invocation("failed", error.what());
                telemetry::log(telemetry::Severity::error, "analyzer", "Legacy analyzer failed",
                               std::array{telemetry::Field{"recode.analysis.analyzer_id", task.name},
                                          telemetry::Field{"recode.analysis.exception_category", std::string{"std.exception"}}});
                result.errors.push_back(task.name + ": " + error.what());
                publish_progress(AnalysisProgressPhase::running, "running_analyzers",
                                 "Failed " + task.name);
            } catch (...) {
                const auto analyzer_callback_elapsed = std::chrono::steady_clock::now() - analyzer_callback_started;
                if (progress_entry != analyzer_progress.end() &&
                    progress_entry->state != AnalyzerProgressState::disabled) {
                    progress_entry->state = AnalyzerProgressState::failed;
                    progress_entry->detail = "Analyzer failed; see the analysis error details.";
                    const auto artifacts_after = artifact_counts(context_);
                    const auto output_events = collect_output_events();
                    record_progress_metrics(*progress_entry, analyzer_callback_elapsed, events.size(),
                                            input_addresses.size(), output_events, artifacts_before,
                                            artifacts_after);
                }
                analyzer_span.fail("Legacy analyzer failed with an unknown exception");
                analyzer_span.exception("unknown", "Unknown exception details are omitted from telemetry");
                finish_jsonl_invocation("failed", "unknown exception");
                telemetry::log(telemetry::Severity::error, "analyzer", "Legacy analyzer failed with an unknown exception",
                               std::array{telemetry::Field{"recode.analysis.analyzer_id", task.name},
                                          telemetry::Field{"recode.analysis.exception_category", std::string{"unknown"}}});
                result.errors.push_back(task.name + ": unknown exception");
                publish_progress(AnalysisProgressPhase::running, "running_analyzers",
                                 "Failed " + task.name);
            }
            context_.active_analyzer_name_.clear();
            context_.active_analyzer_priority_ = 0;
            active_yielded_output_events = previous_output_capture;
            dispatch(context_.take_pending_events());
        }
        if (phase_cache_enabled && cache_phase_open && !result.cancelled && !event_limit_reached) {
            store_cache_phase();
        }
        if (result.cancelled) {
            // Mutations performed before cancellation are retained by the context, but
            // their follow-up work must not leak into a later independent run. The caller
            // can explicitly request re-analysis when it is ready to resume.
            pending.clear();
            pending_address_index.clear();
            scheduled.clear();
            while (!queue.empty()) {
                queue.pop();
            }
            while (!disassembly_command_queue.empty()) {
                disassembly_command_queue.pop();
            }
            while (!function_creation_command_queue.empty()) {
                function_creation_command_queue.pop();
            }
            context_.clear_pending_events();
        }
        for (auto& analyzer : analyzer_progress) {
            if (analyzer.state != AnalyzerProgressState::pending)
                continue;
            analyzer.state = AnalyzerProgressState::skipped;
            analyzer.detail = result.cancelled ? "Not started because analysis was cancelled."
                                               : "No matching events reached this analyzer.";
        }
        publish_progress(AnalysisProgressPhase::finalizing, "finalizing_analyzers",
                         "Finishing analyzer lifecycle callbacks");
        result.completed = !result.cancelled && result.errors.empty();
        for (const auto& analyzer : registry_.analyzers()) {
            const auto descriptor = analyzer->descriptor();
            const auto& analyzer_name = descriptor.name;
            const auto progress_entry = std::ranges::find(analyzer_progress, analyzer_name,
                                                          &AnalyzerProgressEntry::id);
            telemetry::Span finalization_span{"analysis.legacy_analyzer.finalization",
                                              telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                              "analyzer"};
            finalization_span.attribute("recode.analysis.analyzer_id", analyzer_name);
            const auto finalization_started = std::chrono::steady_clock::now();
            std::uint64_t jsonl_invocation_id{};
            bool jsonl_invocation_finished{};
            const auto finish_jsonl_finalization = [&](std::string_view outcome, std::string_view error = {}) {
                if (!jsonl_trace || jsonl_invocation_id == 0U || jsonl_invocation_finished) {
                    return;
                }
                const auto after_counts = artifact_counts(context_);
                const auto trace_counts = trace_artifact_counts(after_counts);
                const auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
                                         std::chrono::steady_clock::now() - finalization_started)
                                         .count();
                jsonl_trace->finish_invocation(context_.pending_events_, trace_counts,
                                               static_cast<std::uint64_t>(std::max<std::int64_t>(0, elapsed)),
                                               outcome, error);
                jsonl_invocation_finished = true;
            };
            try {
                if (jsonl_trace) {
                    const std::vector<EventKind> triggers(descriptor.triggers.begin(), descriptor.triggers.end());
                    constexpr std::array<std::string_view, 1> callback_methods{"analysis_ended"};
                    const auto before_counts = artifact_counts(context_);
                    const auto trace_counts = trace_artifact_counts(before_counts);
                    jsonl_invocation_id = jsonl_trace->begin_invocation(
                        analyzer_name, descriptor.priority, triggers, callback_methods, {}, trace_counts, false);
                }
                analyzer->analysis_ended(context_, result.cancelled, cancellation_);
                const auto finalization_elapsed = std::chrono::steady_clock::now() - finalization_started;
                if (cancellation_.is_cancelled()) {
                    result.cancelled = true;
                    result.completed = false;
                }
                if (progress_entry != analyzer_progress.end() &&
                    progress_entry->state != AnalyzerProgressState::disabled) {
                    add_progress_duration(*progress_entry, finalization_elapsed);
                }
                finalization_span.result(cancellation_.is_cancelled() ? "cancelled" : "ok");
                finish_jsonl_finalization(cancellation_.is_cancelled() ? "cancelled" : "completed");
            } catch (const std::exception& error) {
                const auto finalization_elapsed = std::chrono::steady_clock::now() - finalization_started;
                finalization_span.fail("Analyzer finalization callback failed");
                finalization_span.exception("std.exception", "Finalization exception details are omitted from telemetry");
                if (progress_entry != analyzer_progress.end()) {
                    // Preserve selection state before the failure changes the row to failed; disabled analyzers did
                    // not run the analyzer stage, so their lifecycle cleanup time is not attributed as analysis work.
                    const bool analyzer_stage_was_disabled =
                        progress_entry->state == AnalyzerProgressState::disabled;
                    progress_entry->state = AnalyzerProgressState::failed;
                    progress_entry->detail = "Analyzer finalization failed; see the analysis error details.";
                    if (!analyzer_stage_was_disabled)
                        add_progress_duration(*progress_entry, finalization_elapsed);
                }
                finish_jsonl_finalization("failed", error.what());
                result.errors.push_back(analyzer_name + ": analysis-ended: " + error.what());
                result.completed = false;
                telemetry::log(telemetry::Severity::error, "analyzer", "Analyzer end callback failed",
                               std::array{telemetry::Field{"recode.analysis.analyzer_id", analyzer_name},
                                          telemetry::Field{"recode.analysis.stage", std::string{"analysis_ended"}},
                                          telemetry::Field{"recode.analysis.exception_category",
                                                           std::string{"std.exception"}}});
            } catch (...) {
                const auto finalization_elapsed = std::chrono::steady_clock::now() - finalization_started;
                finalization_span.fail("Analyzer finalization callback failed");
                finalization_span.exception("unknown", "Finalization exception details are omitted from telemetry");
                if (progress_entry != analyzer_progress.end()) {
                    // Keep disabled-stage accounting consistent with the standard exception path above.
                    const bool analyzer_stage_was_disabled =
                        progress_entry->state == AnalyzerProgressState::disabled;
                    progress_entry->state = AnalyzerProgressState::failed;
                    progress_entry->detail = "Analyzer finalization failed; see the analysis error details.";
                    if (!analyzer_stage_was_disabled)
                        add_progress_duration(*progress_entry, finalization_elapsed);
                }
                finish_jsonl_finalization("failed", "unknown exception");
                result.errors.push_back(analyzer_name + ": analysis-ended: unknown exception");
                result.completed = false;
                telemetry::log(telemetry::Severity::error, "analyzer", "Analyzer end callback failed",
                               std::array{telemetry::Field{"recode.analysis.analyzer_id", analyzer_name},
                                          telemetry::Field{"recode.analysis.stage", std::string{"analysis_ended"}},
                                          telemetry::Field{"recode.analysis.exception_category",
                                                           std::string{"unknown"}}});
            }
        }
        collect_trace_result();
        publish_progress(AnalysisProgressPhase::finalizing, "analyzer_results_ready",
                         "Analyzer stages are complete; collecting their results");
        cancellation_.reset();
        analysis_span.attribute("recode.analysis.analyzer_count",
                                static_cast<std::int64_t>(result.executed_analyzers.size()));
        analysis_span.attribute("recode.analysis.error_count", static_cast<std::int64_t>(result.errors.size()));
        analysis_span.attribute("recode.analysis.dispatched_event_count", static_cast<std::int64_t>(dispatched_events));
        analysis_span.attribute("recode.analysis.triggered_dispatch_count", static_cast<std::int64_t>(triggered_dispatches));
        analysis_span.attribute("recode.analysis.priority_suppressed_dispatch_count",
                                static_cast<std::int64_t>(priority_suppressed_dispatches));
        analysis_span.attribute("recode.analysis.coalesced_event_count", static_cast<std::int64_t>(coalesced_events));
        analysis_span.attribute("recode.analysis.scheduled_analyzer_count", static_cast<std::int64_t>(scheduled_analyzers));
        analysis_span.attribute("recode.analysis.processed_task_count", static_cast<std::int64_t>(processed_events));
        analysis_span.attribute("recode.analysis.maximum_queue_depth", static_cast<std::int64_t>(maximum_queue_depth));
        analysis_span.attribute("recode.analysis.event_limit_reached", event_limit_reached);
        analysis_span.attribute("recode.analysis.cancelled", result.cancelled);
        if (event_limit_reached) {
            telemetry::log(telemetry::Severity::warning, "analyzer", "Legacy analysis stopped at the configured event limit",
                           std::array{telemetry::Field{"recode.analysis.maximum_events",
                                                       static_cast<std::int64_t>(context_.options().maximum_events)},
                                      telemetry::Field{"recode.analysis.dispatched_event_count",
                                                       static_cast<std::int64_t>(dispatched_events)}});
        }
        analysis_span.result(result.completed ? "ok" : result.cancelled ? "cancelled" : "error");
        return result;
    }

    /// Requeues existing program state for a bounded repeat-analysis pass.
    [[nodiscard]] AnalysisResult re_analyze_all(std::span<const Address> restrict_set = {}) {
        if (restrict_set.empty()) {
            for (const auto& region : context_.image().memory_regions()) {
                const Address end_offset = region.size == 0U ? 0U : static_cast<Address>(region.size - 1U);
                const bool valid_range = region.size != 0U &&
                                         region.start <= std::numeric_limits<Address>::max() - end_offset;
                context_.emit(EventKind::memory_added, region.start, false,
                              valid_range ? std::optional<AddressRange>{
                                                AddressRange{region.start, region.start + end_offset}}
                                          : std::nullopt);
            }
            for (const auto& [address, instruction] : context_.instructions()) {
                static_cast<void>(instruction);
                context_.emit(EventKind::code_added, address);
            }
            for (const auto& [address, data] : context_.data()) {
                static_cast<void>(data);
                context_.emit(EventKind::data_added, address);
            }
            for (const auto& [entry, function] : context_.functions()) {
                static_cast<void>(function);
                context_.emit(EventKind::function_added, entry);
            }
            for (const auto& reference : context_.references()) {
                context_.emit(EventKind::reference_added, reference.source);
            }
            for (const auto& fact : context_.constant_facts()) {
                context_.emit(EventKind::constant_added, fact.instruction);
            }
            for (const auto& symbol : context_.external_symbols()) {
                context_.emit(EventKind::external_added, symbol.iat_address);
            }
            for (const auto& address : context_.external_entries()) {
                context_.emit(EventKind::external_entry_added, address);
            }
            for (const auto& symbol : context_.symbols()) {
                context_.emit(EventKind::symbol_added, symbol.address);
            }
            for (const auto& archive : context_.data_archives()) {
                static_cast<void>(archive);
                context_.emit(EventKind::data_archive_added, 0);
            }
            for (const auto& table : context_.address_tables()) {
                context_.emit(EventKind::address_table_added, table.address);
            }
            for (const auto& media : context_.embedded_media()) {
                context_.emit(EventKind::embedded_media_added, media.address);
            }
            for (const auto& symbol : context_.pdb_symbols()) {
                context_.emit(EventKind::pdb_symbol_added, symbol.address);
            }
            for (const auto& type : context_.pdb_types()) {
                static_cast<void>(type);
                context_.emit(EventKind::pdb_type_added, 0);
            }
            return analyze(std::span<const Address>{});
        }
        std::unordered_set<Address> requeued_code_addresses;
        for (const Address address : restrict_set) {
            context_.emit(EventKind::memory_added, address);
            // Keep code-added addresses unique so dispatch can append this event family without a per-address search.
            if (context_.instructions().contains(address) && requeued_code_addresses.insert(address).second) {
                context_.emit(EventKind::code_added, address);
            }
            if (context_.data().contains(address)) {
                context_.emit(EventKind::data_added, address);
            }
            if (context_.function_containing(address)) {
                context_.emit(EventKind::function_added, context_.function_containing(address)->entry);
            }
            for (const auto& reference : context_.references()) {
                if (reference.source == address || reference.target == address) {
                    context_.emit(EventKind::reference_added, reference.source);
                }
            }
            for (const auto& symbol : context_.external_symbols()) {
                if (symbol.iat_address == address) {
                    context_.emit(EventKind::external_added, address);
                }
            }
            if (context_.external_entries().contains(address)) {
                context_.emit(EventKind::external_entry_added, address);
            }
            for (const auto& symbol : context_.symbols()) {
                if (symbol.address == address) {
                    context_.emit(EventKind::symbol_added, address);
                }
            }
            for (const auto& table : context_.address_tables()) {
                if (table.address == address) {
                    context_.emit(EventKind::address_table_added, address);
                }
            }
            for (const auto& media : context_.embedded_media()) {
                if (media.address == address) {
                    context_.emit(EventKind::embedded_media_added, address);
                }
            }
            for (const auto& symbol : context_.pdb_symbols()) {
                if (symbol.address == address) {
                    context_.emit(EventKind::pdb_symbol_added, address);
                }
            }
        }
        return analyze(std::span<const Address>{});
    }

    /// Returns the registry for inspection and extension.
    [[nodiscard]] const AnalyzerRegistry& registry() const noexcept {
        return registry_;
    }

private:
    AnalysisContext& context_;
    AnalyzerRegistry registry_;
    CancellationToken cancellation_;
    /// One-time callbacks are remembered across analysis-loop restarts for this manager/project lifetime.
    std::unordered_set<std::string> completed_one_time_analyzers_;
    /// Observer retained for one manager lifetime and invoked only at aggregate analyzer lifecycle boundaries.
    AnalysisProgressHandler progress_handler_;
};

} // namespace recode::analyzer
