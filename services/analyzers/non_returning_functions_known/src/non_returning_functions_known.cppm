// Module purpose: Applies Ghidra's configured known no-return name catalog to symbol events before later flow analysis.
// This analyzer owns catalog matching, symbol eligibility, and immediate caller repair for authoritative no-return facts.
export module analyzer_non_returning_functions_known;

import analyzer;
import analyzer_non_returning_support;
import recode.observability.telemetry;
import std;

export namespace recode::analyzer {
/// Applies catalog-backed no-return facts early so call-flow analyzers see authoritative symbols before disassembly.
class KnownNoReturnFunctionsAnalyzer final : public Analyzer {
public:
    /// Returns the early no-return priority and metadata event contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Marks known local and imported no-return symbols before flow discovery.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
using namespace recode::analyzer::non_returning_support;
namespace {
/// Applies the early runtime-name no-return database before call-driven discovery.
void mark_known_functions(AnalysisContext& context, std::span<const AnalysisEvent> events,
                          CancellationToken& cancellation) {
    const auto names = load_no_return_names(context);
    std::optional<ReferenceIndicesByTarget> reference_indices_by_target;
    const auto repair_target_callers = [&](Address target) {
        // Function-ID names can arrive in many small batches. Delay the full reference index until a name actually
        // changes a no-return fact so routine late symbol events remain constant-time when no catalog entry matches.
        if (!reference_indices_by_target) {
            reference_indices_by_target.emplace(
                index_references_by_target(context, cancellation, "Non-Returning Functions - Known"));
        }
        static_cast<void>(repair_callers(context, target, *reference_indices_by_target, cancellation, false));
    };
    // Preserve one mutation path for exported, COFF, and Function-ID names so duplicate facts never repeat repairs.
    const auto mark_function = [&](Address address, std::string_view name, bool create_if_missing) {
        if (cancellation.is_cancelled() || !known_no_return_name(name, names)) {
            return;
        }
        if (context.function_at(address) == nullptr) {
            if (!create_if_missing || !context.create_function(address, std::string{name})) {
                return;
            }
        }
        if (context.set_function_no_return(address, true)) {
            if (context.options().create_analysis_bookmarks) {
                static_cast<void>(context.add_bookmark(
                    Bookmark{address, "Non-Returning Function", "Known no-return function"}));
            }
            repair_target_callers(address);
        }
    };

    const bool has_memory_added = std::ranges::any_of(events, [](const AnalysisEvent& event) {
        return event.kind == EventKind::memory_added;
    });
    const bool has_external_added = std::ranges::any_of(events, [](const AnalysisEvent& event) {
        return event.kind == EventKind::external_added;
    });
    if (has_memory_added) {
        // Ghidra's byte analyzer receives memory ranges, not individual addresses. Scan complete PE providers when a
        // range is first added because known exports and COFF labels may sit inside the range rather than at its seed.
        for (const auto& symbol : context.image().exported_symbols()) {
            if (symbol.forwarded || !symbol.name) {
                continue;
            }
            if (!context.functions().contains(symbol.address_va) && known_no_return_name(*symbol.name, names)) {
                static_cast<void>(context.create_function(symbol.address_va, *symbol.name));
            }
            mark_function(symbol.address_va, *symbol.name, false);
        }
        // COFF symbols are the PE equivalent of non-exported primary symbols in Ghidra's symbol table.
        for (const auto& symbol : context.image().coff_symbols()) {
            const auto address = context.image().rva_to_va(static_cast<pe::Rva>(symbol.value));
            if (address && symbol.section_number > 0) {
                mark_function(*address, symbol.name, true);
            }
        }
        // Initial-memory callers may already have imported or synthesized local functions before this manager starts.
        // Inspect that existing set once here; later name changes use the dedicated address-bearing event below.
        for (const auto& [entry, function] : context.functions()) {
            mark_function(entry, function.name, false);
        }
    }

    if (has_external_added) {
        for (const auto& symbol : context.external_symbols()) {
            if (cancellation.is_cancelled()) {
                return;
            }
            if (!known_no_return_name(symbol.name, names)) {
                continue;
            }
            if (context.set_external_no_return(symbol.iat_address, true)) {
                if (context.options().create_analysis_bookmarks) {
                    static_cast<void>(context.add_bookmark(
                        Bookmark{symbol.iat_address, "Non-Returning Function", "Known external no-return function"}));
                }
                repair_target_callers(symbol.iat_address);
            }
        }
    }

    // Function ID can assign a catalogued name after the initial memory event. Recheck only changed/new entries;
    // scanning all 100K+ functions on each naming batch would turn this compatibility path into a quadratic pass.
    for (const auto& event : events) {
        if (event.kind != EventKind::function_name_changed) {
            continue;
        }
        for (const Address address : event.addresses) {
            const Function* const function = context.function_at(address);
            if (function != nullptr) {
                mark_function(function->entry, function->name, false);
            }
        }
    }
}

} // namespace

/// Returns the early known no-return analyzer contract.
AnalyzerDescriptor KnownNoReturnFunctionsAnalyzer::descriptor() const {
    return {"Non-Returning Functions - Known", 97,
            {EventKind::memory_added, EventKind::external_added, EventKind::function_name_changed},
            {}};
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


} // namespace recode::analyzer
