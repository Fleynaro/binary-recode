// Module purpose: Resolves configured no-return names, infers no-return behavior from call-site evidence, and repairs
// affected call flows. The module owns its detection rules while sharing symbols, call-fixup metadata, instructions,
// references, functions, and body mutations through AnalysisContext.

export module analyzer_non_returning_functions;

import analyzer;
import recode.runtime.telemetry;
import std;

/// Owns both no-return analysis phases provided by this feature module.
export namespace recode::analyzer {
class KnownNoReturnFunctionsAnalyzer final : public Analyzer {
public:
    /// Returns the early no-return priority and metadata event contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Marks known local and imported no-return symbols before flow discovery.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};

class NonReturningFunctionsAnalyzer final : public Analyzer {
public:
    /// Returns the FindNoReturnFunctionsAnalyzer-compatible contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Evaluates whether every reachable path is explained by a known no-return call.
    /// @param context Analysis state containing the function's instruction and reference records.
    /// @param function Candidate function whose `simple_blocks` define the reachable code-block graph.
    /// @return True when traversal reaches a known no-return destination and no reachable returning exit.
    [[nodiscard]] static bool target_only_calls_no_return(const AnalysisContext& context, const Function& function);

    /// Applies known-name and repeated post-call evidence rules.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::runtime::telemetry;
namespace {

/// Returns whether a reference carries a direct or computed call flow.
[[nodiscard]] bool is_call_reference(ReferenceKind kind) {
    return kind == ReferenceKind::unconditional_call || kind == ReferenceKind::conditional_call ||
           kind == ReferenceKind::computed_call || kind == ReferenceKind::external;
}

/// Returns whether an instruction is a concrete post-call no-return indicator.
[[nodiscard]] bool is_non_return_indicator(const InstructionRecord& record) {
    std::string text = record.instruction.mnemonic + " " + record.instruction.assembly;
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return text.find("int3") != std::string::npos || text.find("ud2") != std::string::npos ||
           text.find("debugbreak") != std::string::npos;
}

/// Reports Java's inconsistent read/write or call references into a post-call instruction address.
/// @param context Analysis state containing reference and current function ownership.
/// @param address Fall-through instruction address whose incoming references are being checked.
/// @param incoming_reference_indices Reference-vector indices grouped by their exact target address; the indices stay
/// valid for this pass because the evidence walk does not append or reorder references.
/// @param calling_function Entry of the function containing the original call, or absent for an unowned call.
/// @return True for any call reference, or a qualifying data reference from the same preceding function.
[[nodiscard]] bool has_inconsistent_references_to(const AnalysisContext& context, Address address,
                                                  const std::unordered_map<Address, std::vector<std::size_t>>&
                                                      incoming_reference_indices,
                                                  std::optional<Address> calling_function) {
    const auto incoming = incoming_reference_indices.find(address);
    if (incoming == incoming_reference_indices.end()) {
        return false;
    }
    for (const std::size_t reference_index : incoming->second) {
        const auto& reference = context.references()[reference_index];
        if (is_call_reference(reference.kind)) {
            return true;
        }
        if (reference.kind != ReferenceKind::data || reference.access == ReferenceAccess::unspecified) {
            continue;
        }
        if (!calling_function) {
            // Without an owning function, Ghidra treats any read/write reference to the following code as suspicious.
            return true;
        }
        if (reference.source >= address) {
            continue;
        }
        const auto* source_function = context.function_containing(reference.source);
        if (source_function != nullptr && source_function->entry == *calling_function) {
            return true;
        }
    }
    return false;
}

/// Loads the architecture-specific no-return database used by Ghidra's
/// NonReturningFunctionNames helper. Repository-relative fallbacks keep the
/// native port autonomous while installed callers can provide a file path.
[[nodiscard]] std::set<std::string> load_no_return_names(const AnalysisContext& context) {
    std::vector<std::filesystem::path> candidates;
    if (!context.options().no_return_names_file.empty()) {
        candidates.push_back(context.options().no_return_names_file);
    }
    constexpr std::string_view relative = "Ghidra/Features/Base/data/PEFunctionsThatDoNotReturn";
    candidates.emplace_back(relative);
    candidates.emplace_back(std::filesystem::path{".."} / relative);
    candidates.emplace_back(std::filesystem::path{".."} / ".." / relative);
    candidates.emplace_back(std::filesystem::path{".."} / ".." / ".." / relative);
    for (const auto& candidate : candidates) {
        std::ifstream input(candidate);
        if (!input) {
            continue;
        }
        std::set<std::string> names;
        for (std::string line; std::getline(input, line);) {
            if (const auto comment = line.find('#'); comment != std::string::npos) {
                line.erase(comment);
            }
            const auto first = line.find_first_not_of(" \t");
            if (first == std::string::npos) {
                continue;
            }
            line.erase(0, first);
            while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back())) != 0) {
                line.pop_back();
            }
            names.insert(line);
        }
        if (!names.empty()) {
            return names;
        }
    }
    return {"abort",
            "CxxThrowException",
            "CxxThrowException@8",
            "CxxFrameHandler3",
            "crtExitProcess",
            "ExitProcess",
            "ExitThread",
            "exit",
            "ExRaiseAccessViolation",
            "ExRaiseDatatypeMisalignment",
            "ExRaiseStatus",
            "FreeLibraryAndExitThread",
            "invalid_parameter_noinfo_noreturn",
            "invoke_watson",
            "KeBugCheck",
            "KeBugCheckEx",
            "longjmp",
            "quick_exit",
            "RpcRaiseException",
            "terminate",
            "___raise_securityfailure",
            "___report_rangecheckfailure",
            "?_Xregex_error@std@@YAXW4error_type@regex_constant@1@@Z",
            "?_Xbad_alloc@std@@YAXXZ",
            "?_Xlength_error@std@@YAXPBD@Z",
            "?_Xout_of_range@std@@YAXPBD@Z",
            "?_Xbad_function_call@std@@YAXXZ",
            "?terminate@@YAXXZ"};
}

/// Normalizes decorated import/export names and checks the supplied exact or
/// wildcard no-return set. Ghidra strips all leading underscores first.
[[nodiscard]] bool known_no_return_name(std::string_view name, const std::set<std::string>& names) {
    std::string normalized(name);
    if (const auto separator = normalized.rfind('!'); separator != std::string::npos) {
        normalized.erase(0, separator + 1);
    }
    for (const auto prefix : {std::string_view("__imp_"), std::string_view("_imp_")}) {
        if (normalized.starts_with(prefix)) {
            normalized.erase(0, prefix.size());
        }
    }
    while (normalized.starts_with('_')) {
        normalized.erase(normalized.begin());
    }
    return std::any_of(names.begin(), names.end(), [&](const std::string& candidate) {
        std::string comparable = candidate;
        while (comparable.starts_with('_')) {
            comparable.erase(comparable.begin());
        }
        return comparable.ends_with('*') ? normalized.starts_with(comparable.substr(0, comparable.size() - 1))
                                         : normalized == comparable;
    });
}

/// Repairs only call references that actually target one known no-return function.
void repair_callers(AnalysisContext& context, Address target) {
    for (const auto& reference : context.references()) {
        if (reference.target == target && is_call_reference(reference.kind)) {
            if (context.set_flow_override(reference.source, FlowOverride::call_return, target)) {
                // FindNoReturnFunctionsAnalyzer.fixCallingFunctionBody()
                // immediately invokes CreateFunctionCmd.fixupFunctionBody()
                // after setting CALL_RETURN.  Without this synchronous repair
                // the override would be stored but the caller would retain an
                // invalid post-call fall-through in its body and CFG.
                if (const auto caller = context.function_containing(reference.source)) {
                    static_cast<void>(context.rebuild_function_body(caller->entry));
                }
            }
        }
    }
}

/// Applies the early runtime-name no-return database before call-driven discovery.
void mark_known_functions(AnalysisContext& context, std::span<const AnalysisEvent> events,
                          CancellationToken& cancellation) {
    const auto names = load_no_return_names(context);
    // The native event model currently carries seed addresses rather than the
    // affected symbol ranges delivered by Ghidra's AddressSetView. Scan the
    // complete provider symbol set so a known symbol inside a section is not
    // skipped merely because it is not itself a region-start seed.
    static_cast<void>(events);
    for (const auto& symbol : context.image().exported_symbols()) {
        if (cancellation.is_cancelled() || symbol.forwarded || !symbol.name ||
            !known_no_return_name(*symbol.name, names))
            continue;
        if (!context.functions().contains(symbol.address_va)) {
            static_cast<void>(context.create_function(symbol.address_va, *symbol.name));
        }
        static_cast<void>(context.set_function_no_return(symbol.address_va, true));
        if (context.options().create_analysis_bookmarks)
            static_cast<void>(context.add_bookmark(
                Bookmark{symbol.address_va, "Non-Returning Function", "Known no-return function"}));
        repair_callers(context, symbol.address_va);
    }
    // COFF symbols are the PE equivalent of non-exported primary symbols in
    // Ghidra's symbol table and must participate in known-name analysis too.
    for (const auto& symbol : context.image().coff_symbols()) {
        const auto address = context.image().rva_to_va(static_cast<pe::Rva>(symbol.value));
        if (!address || symbol.section_number <= 0 || cancellation.is_cancelled() ||
            !known_no_return_name(symbol.name, names)) {
            continue;
        }
        if (!context.functions().contains(*address)) {
            static_cast<void>(context.create_function(*address, symbol.name));
        }
        static_cast<void>(context.set_function_no_return(*address, true));
        repair_callers(context, *address);
    }
    for (const auto& symbol : context.external_symbols()) {
        if (cancellation.is_cancelled())
            return;
        if (!known_no_return_name(symbol.name, names))
            continue;
        static_cast<void>(context.set_external_no_return(symbol.iat_address, true));
        if (context.options().create_analysis_bookmarks)
            static_cast<void>(context.add_bookmark(
                Bookmark{symbol.iat_address, "Non-Returning Function", "Known external no-return function"}));
        repair_callers(context, symbol.iat_address);
    }
}

} // namespace

/// Returns the early known no-return analyzer contract.
AnalyzerDescriptor KnownNoReturnFunctionsAnalyzer::descriptor() const {
    return {"Non-Returning Functions - Known", 97, {EventKind::memory_added, EventKind::external_added}, {}};
}

/// Marks known names before disassembly/function discovery scheduling.
void KnownNoReturnFunctionsAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                             CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/NoReturnFunctionAnalyzer.java
    // Relevant methods: canAnalyze(), added(), loadFunctionNamesIfNeeded(), and known function application.
    telemetry::Span span{"analyzer.non_returning.known", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    const bool enabled = context.options().non_returning_functions && context.options().known_non_returning_functions;
    const auto known_before = static_cast<std::size_t>(std::count_if(
        context.functions().begin(), context.functions().end(), [](const auto& item) { return item.second.no_return; }));
    const auto external_before = static_cast<std::size_t>(std::count_if(
        context.external_symbols().begin(), context.external_symbols().end(),
        [](const auto& symbol) { return symbol.no_return; }));
    span.attribute("recode.analyzer.enabled", enabled);
    span.attribute("recode.analyzer.configured_catalog_path", !context.options().no_return_names_file.empty());
    span.attribute("recode.analyzer.export_count", static_cast<std::int64_t>(context.image().exported_symbols().size()));
    span.attribute("recode.analyzer.coff_symbol_count", static_cast<std::int64_t>(context.image().coff_symbols().size()));
    span.attribute("recode.analyzer.external_symbol_count", static_cast<std::int64_t>(context.external_symbols().size()));
    span.attribute("recode.analyzer.event_count", static_cast<std::int64_t>(events.size()));
    if (enabled) {
        mark_known_functions(context, events, cancellation);
    }
    const auto known_after = static_cast<std::size_t>(std::count_if(
        context.functions().begin(), context.functions().end(), [](const auto& item) { return item.second.no_return; }));
    const auto external_after = static_cast<std::size_t>(std::count_if(
        context.external_symbols().begin(), context.external_symbols().end(),
        [](const auto& symbol) { return symbol.no_return; }));
    span.attribute("recode.analyzer.known_function_count_before", static_cast<std::int64_t>(known_before));
    span.attribute("recode.analyzer.known_function_count_after", static_cast<std::int64_t>(known_after));
    span.attribute("recode.analyzer.external_no_return_count_before", static_cast<std::int64_t>(external_before));
    span.attribute("recode.analyzer.external_no_return_count_after", static_cast<std::int64_t>(external_after));
    span.attribute("recode.analyzer.cancelled", cancellation.is_cancelled());
    const auto outcome = !enabled ? "disabled" : cancellation.is_cancelled() ? "cancelled"
                                   : known_after != known_before || external_after != external_before ? "matched"
                                                                                                   : "no_match";
    span.result(outcome);
    telemetry::log(cancellation.is_cancelled() ? telemetry::Severity::warning
                                               : known_after != known_before || external_after != external_before
                                                     ? telemetry::Severity::info
                                                     : telemetry::Severity::debug,
                   "analyzer", "Known non-returning function analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.function_count_after",
                                               static_cast<std::int64_t>(known_after)},
                              telemetry::Field{"recode.analyzer.external_no_return_count_after",
                                               static_cast<std::int64_t>(external_after)}});
}

/// Returns the FindNoReturnFunctionsAnalyzer priority and code-event contract.
AnalyzerDescriptor NonReturningFunctionsAnalyzer::descriptor() const {
    return {"Non-Returning Functions - Discovered",
            302,
            {EventKind::code_added, EventKind::external_added, EventKind::external_changed, EventKind::reference_added,
             EventKind::function_added, EventKind::flow_changed},
            {}};
}

/// Applies Ghidra's reachable SimpleBlockModel traversal to the candidate's outgoing call and jump edges.
bool NonReturningFunctionsAnalyzer::target_only_calls_no_return(const AnalysisContext& context,
                                                                const Function& function) {
    if (function.simple_blocks.empty()) {
        return false;
    }

    std::map<Address, const BasicBlock*> block_by_instruction;
    for (const auto& block : function.simple_blocks) {
        for (const Address address : block.instructions) {
            block_by_instruction.emplace(address, &block);
        }
    }
    if (!block_by_instruction.contains(function.entry)) {
        return false;
    }

    std::deque<Address> pending{function.entry};
    std::set<Address> visited_blocks;
    bool hit_no_return = false;
    while (!pending.empty()) {
        const Address block_address = pending.front();
        pending.pop_front();
        const auto block_it = block_by_instruction.find(block_address);
        if (block_it == block_by_instruction.end() || !visited_blocks.insert(block_it->second->start).second) {
            continue;
        }
        const BasicBlock& block = *block_it->second;
        if (block.instructions.empty()) {
            return false;
        }
        const Address last = block.instructions.back();
        const auto instruction = context.instructions().find(last);
        if (instruction == context.instructions().end()) {
            return false;
        }
        if (instruction->second.instruction.flow.kind == sleigh_runtime::FlowKind::return_op) {
            return false;
        }

        bool has_no_return_destination = false;
        std::set<Address> nontraversable_targets;
        for (const std::size_t reference_index : instruction->second.reference_indices) {
            if (reference_index >= context.references().size()) {
                continue;
            }
            const auto& reference = context.references()[reference_index];
            const bool call = is_call_reference(reference.kind);
            const bool jump = reference.kind == ReferenceKind::conditional_jump ||
                              reference.kind == ReferenceKind::unconditional_jump ||
                              reference.kind == ReferenceKind::computed_jump;
            if (!call && !jump) {
                continue;
            }

            const auto* target_function = context.function_at(reference.target);
            const bool has_fallthrough_fixup =
                target_function && target_function->call_fixup_name && target_function->call_fixup_fallthrough;
            const bool target_function_does_not_return =
                target_function && target_function->no_return && !has_fallthrough_fixup;
            const bool target_external_does_not_return =
                std::any_of(context.external_symbols().begin(), context.external_symbols().end(),
                            [&](const ExternalSymbol& symbol) {
                                return symbol.iat_address == reference.target && symbol.no_return;
                            });
            if (target_function_does_not_return || target_external_does_not_return) {
                hit_no_return = true;
                has_no_return_destination = true;
                nontraversable_targets.insert(reference.target);
                continue;
            }

            // SimpleBlockModel stops at call targets and indirect flows while retaining ordinary direct jumps.
            if (call || reference.kind == ReferenceKind::computed_jump) {
                nontraversable_targets.insert(reference.target);
                continue;
            }
            if (instruction->second.instruction.flow.terminal && target_function != nullptr &&
                target_function->entry != function.entry) {
                return false;
            }
            if (block_by_instruction.contains(reference.target)) {
                pending.push_back(reference.target);
            }
        }

        bool has_reachable_successor = false;
        for (const Address successor : block.successors) {
            if (nontraversable_targets.contains(successor) || !block_by_instruction.contains(successor)) {
                continue;
            }
            pending.push_back(successor);
            has_reachable_successor = true;
        }
        if (!has_no_return_destination && !has_reachable_successor) {
            // A returning call, unresolved jump, or ordinary block end leaves a path without no-return evidence.
            return false;
        }
    }
    return hit_no_return;
}

/// Applies known-name and repeated INT3/UD2 evidence to call targets, then propagates target-only no-return behavior.
/// @param context Accumulated analysis state containing functions, references, decoded instructions, and options.
/// @param events Newly delivered events; global evidence is recomputed because no-return chains can cross batches.
/// @param cancellation Token checked while scanning shared analysis state; cancellation stops further mutations.
/// @return No value; discovered no-return facts and call-flow repairs are written into `context`.
void NonReturningFunctionsAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                            CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/FindNoReturnFunctionsAnalyzer.java
    // Relevant methods: added(), detectNoReturn(), targetOnlyCallsNoReturn(), setNoFallThru(), and
    // fixCallingFunctionBody(). The evidence threshold and call-flow override are retained.
    telemetry::Span span{"analyzer.non_returning.discovered", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    const bool enabled = context.options().non_returning_functions && context.options().discovered_non_returning_functions;
    const auto no_return_before = static_cast<std::size_t>(std::count_if(
        context.functions().begin(), context.functions().end(), [](const auto& item) { return item.second.no_return; }));
    span.attribute("recode.analyzer.enabled", enabled);
    span.attribute("recode.analyzer.known_catalog_enabled", context.options().known_non_returning_functions);
    span.attribute("recode.analyzer.event_count", static_cast<std::int64_t>(events.size()));
    span.attribute("recode.analyzer.function_count", static_cast<std::int64_t>(context.functions().size()));
    span.attribute("recode.analyzer.reference_count", static_cast<std::int64_t>(context.references().size()));
    span.attribute("recode.analyzer.non_return_threshold",
                   static_cast<std::int64_t>(context.options().non_return_threshold));
    std::size_t call_references{};
    std::size_t calls_with_fallthrough{};
    std::size_t call_fixup_exclusions{};
    std::size_t fallthrough_addresses_visited{};
    std::size_t fallthrough_stopped_at_function_or_data{};
    std::size_t fallthrough_stopped_at_missing_instruction{};
    std::size_t deferred_executable_fallthroughs{};
    std::size_t inconsistent_reference_indicators{};
    std::size_t instruction_indicators{};
    std::size_t flow_or_overflow_stops{};
    std::size_t evidence_targets{};
    std::size_t below_threshold_targets{};
    std::size_t threshold_met_targets{};
    std::size_t fixed_point_passes{};
    std::size_t fixed_point_markings{};
    std::size_t caller_repair_targets{};
    bool cancelled = false;
    if (!enabled) {
        span.result("disabled");
        return;
    }
    // The evidence pass below intentionally uses accumulated context rather than only this triggering batch.
    static_cast<void>(events);
    if (context.options().known_non_returning_functions) {
        const auto names = load_no_return_names(context);
        span.attribute("recode.analyzer.loaded_catalog_name_count", static_cast<std::int64_t>(names.size()));
        for (const auto& symbol : context.image().exported_symbols()) {
            if (symbol.forwarded || !symbol.name || !known_no_return_name(*symbol.name, names)) {
                continue;
            }
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            if (!context.functions().contains(symbol.address_va)) {
                static_cast<void>(context.create_function(symbol.address_va, *symbol.name));
            }
            if (context.set_function_no_return(symbol.address_va, true) &&
                context.options().create_analysis_bookmarks) {
                static_cast<void>(context.add_bookmark(
                    Bookmark{symbol.address_va, "Non-Returning Function", "Non-Returning Function Identified"}));
            }
            repair_callers(context, symbol.address_va);
            ++caller_repair_targets;
        }
        for (const auto& symbol : context.external_symbols()) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            if (!known_no_return_name(symbol.name, names))
                continue;
            if (context.set_external_no_return(symbol.iat_address, true) &&
                context.options().create_analysis_bookmarks) {
                static_cast<void>(context.add_bookmark(
                    Bookmark{symbol.iat_address, "Non-Returning Function", "External no-return function"}));
            }
            repair_callers(context, symbol.iat_address);
            ++caller_repair_targets;
        }
    }
    std::map<Address, std::set<Address>> evidence;
    {
        // The original helper linearly searched every reference for every fall-through instruction. Build one
        // invocation-local index after call repair so each probe examines only edges that actually target its address.
        std::unordered_map<Address, std::vector<std::size_t>> incoming_reference_indices;
        incoming_reference_indices.reserve(context.references().size());
        for (std::size_t reference_index = 0; reference_index < context.references().size(); ++reference_index) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            incoming_reference_indices[context.references()[reference_index].target].push_back(reference_index);
        }
        for (const auto& reference : context.references()) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            if (!is_call_reference(reference.kind)) {
                continue;
            }
            ++call_references;
            if (!reference.fallthrough)
                continue;
            ++calls_with_fallthrough;
            // Ghidra skips heuristic no-return evidence when the target's resolved call-fixup explicitly falls through.
            const auto* target_function = context.function_at(reference.target);
            if (target_function && target_function->call_fixup_name && target_function->call_fixup_fallthrough) {
                ++call_fixup_exclusions;
                continue;
            }
            const auto caller = context.function_containing(reference.source);
            bool indicator = false;
            bool boundary = false;
            Address cursor = *reference.fallthrough;
            const std::optional<Address> caller_entry = caller ? std::optional<Address>{caller->entry} : std::nullopt;
            std::set<Address> visited_fallthrough_addresses;
            while (visited_fallthrough_addresses.insert(cursor).second) {
                ++fallthrough_addresses_visited;
                const auto following = context.function_containing(cursor);
                if (following && (!caller || following->entry != caller->entry)) {
                    boundary = true;
                    ++fallthrough_stopped_at_function_or_data;
                    break;
                }
                if (context.data().contains(cursor)) {
                    boundary = true;
                    ++fallthrough_stopped_at_function_or_data;
                    break;
                }
                const auto instruction = context.instructions().find(cursor);
                if (instruction == context.instructions().end()) {
                    ++fallthrough_stopped_at_missing_instruction;
                    if (context.image().is_executable(cursor)) {
                        // Code in executable memory may be queued for a later analysis event; do not turn that
                        // temporary decode gap into permanent no-return evidence for every caller of this target.
                        ++deferred_executable_fallthroughs;
                    } else {
                        boundary = true;
                        ++fallthrough_stopped_at_function_or_data;
                    }
                    break;
                }
                if (has_inconsistent_references_to(context, cursor, incoming_reference_indices, caller_entry)) {
                    indicator = true;
                    ++inconsistent_reference_indicators;
                    break;
                }
                if (is_non_return_indicator(instruction->second)) {
                    indicator = true;
                    ++instruction_indicators;
                    break;
                }
                // Ghidra follows the listing's fall-through chain until a real boundary; checked addition also prevents
                // malformed provider addresses from wrapping into an unrelated earlier code range.
                if (!instruction->second.instruction.flow.has_fallthrough ||
                    instruction->second.instruction.length > std::numeric_limits<Address>::max() - cursor) {
                    ++flow_or_overflow_stops;
                    break;
                }
                cursor += instruction->second.instruction.length;
            }
            if (indicator || boundary) {
                evidence[reference.target].insert(reference.source);
            }
        }
    }
    evidence_targets = evidence.size();
    for (const auto& [target, callers] : evidence) {
        if (callers.size() < context.options().non_return_threshold) {
            ++below_threshold_targets;
            continue;
        }
        ++threshold_met_targets;
        if (!context.functions().contains(target)) {
            static_cast<void>(context.create_function(target));
        }
        if (context.set_function_no_return(target, true) && context.options().create_analysis_bookmarks) {
            static_cast<void>(
                context.add_bookmark(Bookmark{target, "Non-Returning Function", "Non-Returning Function Found"}));
        }
        repair_callers(context, target);
        ++caller_repair_targets;
    }
    // A function with no return and only calls to already-known no-return
    // targets is itself non-returning (FindNoReturnFunctionsAnalyzer's
    // targetOnlyCallsNoReturn() rule).
    const std::size_t maximum_pass_count = context.functions().size();
    for (std::size_t pass = 0; pass < maximum_pass_count && !cancelled; ++pass) {
        ++fixed_point_passes;
        bool discovered_new_no_return_function = false;
        for (const auto& [entry, function] : context.functions()) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            // A fall-through call-fixup is explicit returning-flow evidence and must not be replaced by propagation.
            if (function.call_fixup_name && function.call_fixup_fallthrough) {
                continue;
            }
            if (target_only_calls_no_return(context, function)) {
                const bool newly_marked = context.set_function_no_return(entry, true);
                fixed_point_markings += newly_marked ? 1U : 0U;
                discovered_new_no_return_function = newly_marked || discovered_new_no_return_function;
                // Repair existing targets once per invocation and newly inferred targets as soon as they appear.
                if (pass == 0U || newly_marked) {
                    repair_callers(context, entry);
                    ++caller_repair_targets;
                }
            }
        }
        // No-return is monotonic during this analysis. A pass without a new flag is the fixed point, so another
        // function-count-wide scan would repeat expensive CFG reconstruction without changing the result.
        if (!discovered_new_no_return_function) {
            break;
        }
    }
    const auto no_return_after = static_cast<std::size_t>(std::count_if(
        context.functions().begin(), context.functions().end(), [](const auto& item) { return item.second.no_return; }));
    span.attribute("recode.analyzer.call_reference_count", static_cast<std::int64_t>(call_references));
    span.attribute("recode.analyzer.calls_with_fallthrough", static_cast<std::int64_t>(calls_with_fallthrough));
    span.attribute("recode.analyzer.call_fixup_exclusions", static_cast<std::int64_t>(call_fixup_exclusions));
    span.attribute("recode.analyzer.fallthrough_addresses_visited",
                   static_cast<std::int64_t>(fallthrough_addresses_visited));
    span.attribute("recode.analyzer.stopped_at_function_or_data",
                   static_cast<std::int64_t>(fallthrough_stopped_at_function_or_data));
    span.attribute("recode.analyzer.stopped_at_missing_instruction",
                   static_cast<std::int64_t>(fallthrough_stopped_at_missing_instruction));
    span.attribute("recode.analyzer.deferred_executable_fallthrough_count",
                   static_cast<std::int64_t>(deferred_executable_fallthroughs));
    span.attribute("recode.analyzer.inconsistent_reference_indicators",
                   static_cast<std::int64_t>(inconsistent_reference_indicators));
    span.attribute("recode.analyzer.instruction_indicators", static_cast<std::int64_t>(instruction_indicators));
    span.attribute("recode.analyzer.flow_or_overflow_stops", static_cast<std::int64_t>(flow_or_overflow_stops));
    span.attribute("recode.analyzer.evidence_targets", static_cast<std::int64_t>(evidence_targets));
    span.attribute("recode.analyzer.below_threshold_targets", static_cast<std::int64_t>(below_threshold_targets));
    span.attribute("recode.analyzer.threshold_met_targets", static_cast<std::int64_t>(threshold_met_targets));
    span.attribute("recode.analyzer.fixed_point_passes", static_cast<std::int64_t>(fixed_point_passes));
    span.attribute("recode.analyzer.fixed_point_markings", static_cast<std::int64_t>(fixed_point_markings));
    span.attribute("recode.analyzer.caller_repair_targets", static_cast<std::int64_t>(caller_repair_targets));
    span.attribute("recode.analyzer.no_return_functions_before", static_cast<std::int64_t>(no_return_before));
    span.attribute("recode.analyzer.no_return_functions_after", static_cast<std::int64_t>(no_return_after));
    span.attribute("recode.analyzer.cancelled", cancelled || cancellation.is_cancelled());
    const auto outcome = cancelled || cancellation.is_cancelled() ? "cancelled"
                         : no_return_after != no_return_before ? "no_return_inferred"
                                                              : "no_evidence";
    span.result(outcome);
    telemetry::log(cancelled || cancellation.is_cancelled() ? telemetry::Severity::warning
                    : no_return_after != no_return_before ? telemetry::Severity::info
                                                          : telemetry::Severity::debug,
                   "analyzer", "Discovered non-returning function analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.call_reference_count",
                                               static_cast<std::int64_t>(call_references)},
                              telemetry::Field{"recode.analyzer.threshold_met_targets",
                                               static_cast<std::int64_t>(threshold_met_targets)},
                              telemetry::Field{"recode.analyzer.fixed_point_passes",
                                               static_cast<std::int64_t>(fixed_point_passes)}});
}

} // namespace recode::analyzer
