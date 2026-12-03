// Module purpose: Promotes decoded executable instructions that lack a function owner, preferring addresses supported
// by indirect flow or code-pointer references and using deterministic residual owners only to close code coverage.
export module analyzer_undefined_function_coverage;

import analyzer_base;
import analyzer_context;
import analyzer_types;
import recode.observability.telemetry;
import std;

export namespace recode::analyzer {

namespace telemetry = recode::observability::telemetry;

/// Identifies the control-flow edge classes used by the two Ghidra undefined-function entry models.
enum class UndefinedFunctionEdgeKind : std::uint8_t {
    fallthrough,
    direct_jump,
    indirect_jump,
    direct_call,
    indirect_call,
};

/// One directed edge between simple-block starts in a bounded candidate graph.
struct UndefinedFunctionGraphEdge final {
    Address source{};
    Address target{};
    UndefinedFunctionEdgeKind kind{UndefinedFunctionEdgeKind::fallthrough};
    friend bool operator==(const UndefinedFunctionGraphEdge&, const UndefinedFunctionGraphEdge&) = default;
};

/// Bounded instruction/block graph used to mirror Ghidra's simple and isolated entry searches.
struct UndefinedFunctionGraph final {
    std::map<Address, std::vector<UndefinedFunctionGraphEdge>> incoming;
    std::map<Address, std::vector<UndefinedFunctionGraphEdge>> outgoing;

    /// Adds an edge to both indexed directions, ignoring exact duplicates.
    void add(UndefinedFunctionGraphEdge edge) {
        auto& sources = incoming[edge.target];
        if (std::ranges::find(sources, edge) == sources.end())
            sources.push_back(edge);
        auto& destinations = outgoing[edge.source];
        if (std::ranges::find(destinations, edge) == destinations.end())
            destinations.push_back(edge);
        incoming.try_emplace(edge.source);
        outgoing.try_emplace(edge.target);
    }

    /// Reports all graph vertices in deterministic address order.
    [[nodiscard]] std::vector<Address> vertices() const {
        std::vector<Address> result;
        result.reserve(incoming.size() + outgoing.size());
        for (const auto& [address, edges] : incoming) {
            static_cast<void>(edges);
            result.push_back(address);
        }
        for (const auto& [address, edges] : outgoing) {
            static_cast<void>(edges);
            result.push_back(address);
        }
        std::ranges::sort(result);
        result.erase(std::unique(result.begin(), result.end()), result.end());
        return result;
    }
};

/// Mirrors UndefinedFunction.getEntryBlock: reverse-search sources, excluding calls and indirect edges.
/// @param graph Bounded graph whose vertices are instruction or basic-block starts.
/// @param target Instruction address whose containing block is being resolved.
/// @return First reachable block with no ordinary sources, or empty for a cycle with no source block.
[[nodiscard]] inline std::optional<Address> find_function_using_simple_block_model(
    const UndefinedFunctionGraph& graph, Address target) {
    if (!graph.incoming.contains(target) && !graph.outgoing.contains(target))
        return std::nullopt;
    std::deque<Address> worklist{target};
    std::set<Address> visited{target};
    while (!worklist.empty()) {
        const Address current = worklist.front();
        worklist.pop_front();
        const auto incoming = graph.incoming.find(current);
        bool has_ordinary_source{};
        if (incoming != graph.incoming.end()) {
            for (const auto& edge : incoming->second) {
                if (edge.kind == UndefinedFunctionEdgeKind::direct_call ||
                    edge.kind == UndefinedFunctionEdgeKind::indirect_call ||
                    edge.kind == UndefinedFunctionEdgeKind::indirect_jump)
                    continue;
                has_ordinary_source = true;
                if (visited.insert(edge.source).second)
                    worklist.push_back(edge.source);
            }
        }
        if (!has_ordinary_source)
            return current;
    }
    return std::nullopt;
}

namespace undefined_function_detail {

[[nodiscard]] inline bool follows_model_m_edge(UndefinedFunctionEdgeKind kind) noexcept {
    return kind == UndefinedFunctionEdgeKind::fallthrough || kind == UndefinedFunctionEdgeKind::direct_jump ||
           kind == UndefinedFunctionEdgeKind::indirect_jump;
}

[[nodiscard]] inline std::set<Address> model_m_component(const UndefinedFunctionGraph& graph, Address target) {
    std::set<Address> visited{target};
    std::deque<Address> worklist{target};
    while (!worklist.empty()) {
        const Address current = worklist.front();
        worklist.pop_front();
        const auto visit = [&](const auto& index, bool incoming) {
            const auto found = index.find(current);
            if (found == index.end())
                return;
            for (const auto& edge : found->second) {
                if (!follows_model_m_edge(edge.kind))
                    continue;
                const Address adjacent = incoming ? edge.source : edge.target;
                if (visited.insert(adjacent).second)
                    worklist.push_back(adjacent);
            }
        };
        visit(graph.incoming, true);
        visit(graph.outgoing, false);
    }
    return visited;
}

[[nodiscard]] inline std::set<Address> isolated_body(const UndefinedFunctionGraph& graph, Address entry,
                                                      const std::set<Address>& entries) {
    std::set<Address> body{entry};
    std::deque<Address> worklist{entry};
    while (!worklist.empty()) {
        const Address current = worklist.front();
        worklist.pop_front();
        const auto found = graph.outgoing.find(current);
        if (found == graph.outgoing.end())
            continue;
        for (const auto& edge : found->second) {
            if (!follows_model_m_edge(edge.kind) || (edge.target != entry && entries.contains(edge.target)))
                continue;
            if (body.insert(edge.target).second)
                worklist.push_back(edge.target);
        }
    }
    return body;
}

[[nodiscard]] inline std::set<Address> isolated_entries(const UndefinedFunctionGraph& graph, Address target) {
    const auto component = model_m_component(graph, target);
    std::set<Address> entries;
    for (const Address address : component) {
        const auto sources = graph.incoming.find(address);
        const bool has_any_source = sources != graph.incoming.end() && !sources->second.empty();
        const bool has_call_source = sources != graph.incoming.end() &&
            std::ranges::any_of(sources->second, [](const UndefinedFunctionGraphEdge& edge) {
                return edge.kind == UndefinedFunctionEdgeKind::direct_call ||
                       edge.kind == UndefinedFunctionEdgeKind::indirect_call;
            });
        if (!has_any_source || has_call_source)
            entries.insert(address);
    }
    if (entries.empty() && !component.empty())
        entries.insert(*component.begin());
    return entries;
}

} // namespace undefined_function_detail

/// Mirrors IsolatedEntrySubModel: find Model-M entries, then choose an isolated body containing the target.
/// @param graph Bounded graph whose vertices are instruction or basic-block starts.
/// @param target Address whose isolated subroutine is being selected.
/// @return First deterministic entry whose isolated body contains target, or empty when none does.
[[nodiscard]] inline std::optional<Address> find_function_using_isolated_block_model(
    const UndefinedFunctionGraph& graph, Address target) {
    if (!graph.incoming.contains(target) && !graph.outgoing.contains(target))
        return std::nullopt;
    const auto entries = undefined_function_detail::isolated_entries(graph, target);
    for (const Address entry : entries) {
        const auto body = undefined_function_detail::isolated_body(graph, entry, entries);
        if (body.contains(target))
            return entry;
    }
    return std::nullopt;
}

/// Returns jump/fallthrough instructions reachable from one entry, optionally stopping at other M-model entries.
/// @param graph Bounded graph whose vertices are instruction or basic-block starts.
/// @param entry Function entry selected by one of the Ghidra models.
/// @param stop_entries Other entry points that terminate isolated-model traversal.
/// @return Exact reachable vertex set in deterministic address order.
[[nodiscard]] inline std::set<Address> collect_undefined_function_body(
    const UndefinedFunctionGraph& graph, Address entry, const std::set<Address>& stop_entries = {}) {
    if (!graph.incoming.contains(entry) && !graph.outgoing.contains(entry))
        return {};
    return undefined_function_detail::isolated_body(graph, entry, stop_entries);
}

/// Returns reference-presence flags for a bounded entry batch, merging the live snapshot and persisted project index.
/// @param context Analysis snapshot with its local reference index and pinned query for persisted references.
/// @param entries Final function entries returned by the simple or isolated block models.
/// @return One aligned flag per entry; malformed/query failures are propagated.
inline constexpr std::size_t undefined_function_entry_reference_batch_limit{32U};
inline constexpr std::size_t undefined_function_entry_reference_page_size{64U};

/// A computed transfer or pointer stored outside executable code can support an inferred function boundary.
[[nodiscard]] inline bool qualifies_as_undefined_function_entry_reference(
    ReferenceKind kind, Address source, const AnalysisContext& context) noexcept {
    switch (kind) {
    case ReferenceKind::computed_call:
    case ReferenceKind::computed_jump:
        return true;
    case ReferenceKind::data:
        // A code instruction can materialize the next PC as data (for example, call-next position discovery). That
        // address-taking relationship is not independent evidence that the fallthrough instruction starts a function.
        return !context.image().is_executable(source) && !context.instructions().contains(source);
    default:
        return false;
    }
}

/// Applies the same entry-evidence rule to durable project references.
[[nodiscard]] inline bool qualifies_as_undefined_function_entry_reference(
    recode::core::ReferenceKind kind, const recode::core::Address& source,
    const AnalysisContext& context) noexcept {
    switch (kind) {
    case recode::core::ReferenceKind::computed_call:
    case recode::core::ReferenceKind::conditional_computed_call:
    case recode::core::ReferenceKind::computed_jump:
    case recode::core::ReferenceKind::conditional_computed_jump:
        return true;
    case recode::core::ReferenceKind::data:
        return source.space.name() == "ram" && !context.image().is_executable(source.offset) &&
               !context.instructions().contains(source.offset);
    default:
        return false;
    }
}

[[nodiscard]] inline std::expected<std::vector<std::uint8_t>, std::string>
undefined_function_entry_reference_flags(const AnalysisContext& context, std::span<const Address> entries) {
    if (entries.size() > undefined_function_entry_reference_batch_limit)
        return std::unexpected(std::string{"Undefined-function entry-reference query exceeded its 32-entry batch bound"});

    std::vector<std::uint8_t> result(entries.size());
    std::vector<Address> persisted_targets;
    std::vector<std::size_t> persisted_result_indices;
    persisted_targets.reserve(entries.size());
    persisted_result_indices.reserve(entries.size());
    for (std::size_t index{}; index < entries.size(); ++index) {
        const Address entry = entries[index];
        if (const auto* incoming = context.reference_indices_to(entry); incoming != nullptr) {
            for (const std::size_t reference_index : *incoming) {
                if (reference_index >= context.references().size())
                    return std::unexpected(std::string{"Reference-target index points outside the local relation store"});
                const Reference& reference = context.references()[reference_index];
                if (qualifies_as_undefined_function_entry_reference(reference.kind, reference.source, context)) {
                    result[index] = 1U;
                    break;
                }
            }
        }
        if (result[index] == 0U) {
            persisted_targets.push_back(entry);
            persisted_result_indices.push_back(index);
        }
    }
    if (persisted_targets.empty())
        return result;

    const auto& source = context.project_model_read_source();
    const auto* query = source && source->query ? source->query.get() : nullptr;
    if (query == nullptr && (!source || !source->references_to_pages))
        return result;

    std::vector<recode::core::Address> project_targets;
    project_targets.reserve(persisted_targets.size());
    for (const Address target : persisted_targets)
        project_targets.emplace_back(recode::core::AddressSpaceId{"ram"}, target);

    std::size_t offset{};
    while (!project_targets.empty()) {
        const auto pages = query != nullptr
                               ? [&]() -> std::expected<std::vector<recode::core::ReferencePage>, std::string> {
                                     const auto read = query->references_to_pages(
                                         project_targets, offset, undefined_function_entry_reference_page_size);
                                     if (!read)
                                         return std::unexpected(read.error().message);
                                     return *read;
                                 }()
                               : source->references_to_pages(project_targets, offset,
                                                             undefined_function_entry_reference_page_size);
        if (!pages)
            return std::unexpected(pages.error());
        if (pages->size() != project_targets.size())
            return std::unexpected(std::string{"Project query returned misaligned undefined-function entry references"});

        std::vector<recode::core::Address> unresolved_targets;
        std::vector<std::size_t> unresolved_result_indices;
        unresolved_targets.reserve(project_targets.size());
        unresolved_result_indices.reserve(persisted_result_indices.size());
        for (std::size_t index{}; index < pages->size(); ++index) {
            const auto& page = (*pages)[index];
            const std::size_t page_end = offset + page.references.size();
            if (page.offset != offset || page.references.size() > undefined_function_entry_reference_page_size ||
                page_end < offset || (page.references.empty() && (!page.total_count_is_exact || page.total_count > offset)) ||
                (!page.references.empty() && page.total_count == 0U) ||
                (page.total_count_is_exact && page_end > page.total_count))
                return std::unexpected(std::string{"Project query returned an inconsistent undefined-function reference page"});

            bool qualifying_reference{};
            for (const auto& reference : page.references) {
                if (reference.target != project_targets[index])
                    return std::unexpected(std::string{"Project query returned a reference for the wrong undefined-function entry"});
                qualifying_reference = qualifying_reference ||
                                       qualifies_as_undefined_function_entry_reference(reference.kind,
                                                                                       reference.source, context);
            }
            if (qualifying_reference) {
                result[persisted_result_indices[index]] = 1U;
                continue;
            }

            const bool has_more = page_end < page.total_count ||
                                  (!page.total_count_is_exact &&
                                   page.references.size() == undefined_function_entry_reference_page_size);
            if (has_more) {
                unresolved_targets.push_back(project_targets[index]);
                unresolved_result_indices.push_back(persisted_result_indices[index]);
            }
        }
        if (unresolved_targets.empty())
            break;
        if (offset > std::numeric_limits<std::size_t>::max() - undefined_function_entry_reference_page_size)
            return std::unexpected(std::string{"Undefined-function entry-reference page offset overflowed"});
        offset += undefined_function_entry_reference_page_size;
        project_targets = std::move(unresolved_targets);
        persisted_result_indices = std::move(unresolved_result_indices);
    }
    return result;
}

/// Checks whether any current-run or persisted reference targets the exact entry chosen by a block model.
/// @param context Analysis snapshot with its local reference index and pinned query for persisted references.
/// @param entry Final function entry returned by the simple or isolated block model.
/// @return Whether an address-bearing reference other than fallthrough or scalar targets the entry; query failures
/// are propagated.
[[nodiscard]] inline std::expected<bool, std::string> has_reference_at_undefined_function_entry(
    const AnalysisContext& context, Address entry) {
    const std::array entries{entry};
    const auto flags = undefined_function_entry_reference_flags(context, entries);
    if (!flags)
        return std::unexpected(flags.error());
    return flags->front() != 0U;
}

/// Creates inferred function entries and low-confidence coverage owners for decoded executable code.
class UndefinedFunctionCoverageAnalyzer final : public Analyzer {
public:
    /// Returns the last scheduler priority so every other analyzer has finished creating stronger functions first.
    /// @return The final signed priority and callback families consumed by the legacy analyzer registry.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        constexpr auto final_priority = std::numeric_limits<std::int32_t>::max();
        AnalyzerDescriptor metadata{"Undefined Function Coverage", final_priority,
                                    {EventKind::code_added, EventKind::reference_added},
                                    {"Function Start Search After Code", "Function Start Search After Data"}};
        metadata.initial_reanalysis_event = EventKind::code_added;
        return metadata;
    }

    /// Defers all creation until finalization, after the scheduler has exhausted stronger function discovery.
    /// @param context Mutable legacy analysis view retained for finalization; no entities are created in callbacks.
    /// @param events Coalesced scheduler events that trigger this last-priority analyzer.
    /// @param cancellation Cooperative scheduler token; cancellation leaves persisted functions untouched.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override {
        telemetry::Span span{"analyzer.undefined_function_coverage", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analyzer"};
        span.attribute("recode.analysis.priority", static_cast<std::int64_t>(std::numeric_limits<std::int32_t>::max()));
        span.attribute("recode.analysis.input_event_count", static_cast<std::int64_t>(events.size()));
        span.attribute("recode.analysis.undefined_function.require_entry_reference",
                       context.options().undefined_function_require_entry_reference);
        if (!context.options().undefined_function_coverage) {
            span.result("disabled");
            return;
        }
        span.result(cancellation.is_cancelled() ? "cancelled_before_finalization" : "deferred_to_finalization");
    }

    /// Reconciles executable-code ownership after every analyzer callback has drained.
    /// @param context Mutable analysis view whose final decoded state follows the configured entry-reference policy.
    /// @param cancelled True when manager cancellation prevents the final reconciliation from completing.
    void analysis_ended(AnalysisContext& context, bool cancelled) override {
        CancellationToken cancellation;
        if (cancelled)
            cancellation.cancel();
        analysis_ended(context, cancelled, cancellation);
    }

    /// Reconciles persisted and local Listing coverage while observing cancellation during bounded scans.
    /// @param context Mutable analysis view whose final decoded state follows the configured entry-reference policy.
    /// @param cancelled True when manager cancellation prevents final reconciliation from completing.
    /// @param cancellation Shared manager token that may change while a project Listing page is processed.
    void analysis_ended(AnalysisContext& context, bool cancelled, CancellationToken& cancellation) override {
        if (cancelled || cancellation.is_cancelled() || !context.options().undefined_function_coverage)
            return;
        telemetry::Span project_span{"analyzer.undefined_function_coverage.project_listing_scan",
                                     telemetry::current_operation_id(), telemetry::SpanKind::internal, "analyzer"};
        CoverageCounts project_counts;
        std::uint64_t project_inferred{};
        std::uint64_t project_fallback{};
        std::uint64_t project_failures{};
        std::uint64_t project_entry_reference_rejections{};
        std::vector<std::string> project_failure_samples;
        if (const auto& source = context.project_model_read_source(); source) {
            project_counts = materialize_project_listing(context, *source, project_inferred, project_fallback,
                                                         project_failures, project_failure_samples,
                                                         project_entry_reference_rejections, cancellation);
            project_span.attribute("recode.analysis.project_listing_scan.executable_instruction_count",
                                   static_cast<std::int64_t>(project_counts.executable_instructions));
            project_span.attribute("recode.analysis.project_listing_scan.uncovered_instruction_count",
                                   static_cast<std::int64_t>(project_counts.uncovered_after));
            project_span.attribute("recode.analysis.project_listing_scan.inferred_function_count",
                                   static_cast<std::int64_t>(project_inferred));
            project_span.attribute("recode.analysis.project_listing_scan.coverage_fallback_count",
                                   static_cast<std::int64_t>(project_fallback));
            project_span.attribute("recode.analysis.project_listing_scan.function_creation_failure_count",
                                   static_cast<std::int64_t>(project_failures));
            project_span.attribute("recode.analysis.project_listing_scan.entry_reference_rejection_count",
                                   static_cast<std::int64_t>(project_entry_reference_rejections));
            if (cancellation.is_cancelled()) {
                project_span.result("cancelled");
                return;
            }
            if (project_failures != 0U ||
                (project_counts.uncovered_after != 0U && !context.options().undefined_function_require_entry_reference)) {
                std::string failure_message =
                    "Persisted Listing coverage could not assign every executable instruction to a function; "
                    "executable=" + std::to_string(project_counts.executable_instructions) +
                    ", uncovered=" + std::to_string(project_counts.uncovered_after) +
                    ", function_creation_failures=" + std::to_string(project_failures);
                std::string failure_samples;
                for (const std::string& sample : project_failure_samples) {
                    if (!failure_samples.empty())
                        failure_samples += "; ";
                    failure_samples += sample;
                }
                if (!failure_samples.empty()) {
                    project_span.attribute("recode.analysis.project_listing_scan.failure_samples", failure_samples);
                    failure_message += ", samples=[" + failure_samples + "]";
                }
                project_span.fail(failure_message);
                throw std::runtime_error(std::move(failure_message));
            }
            project_span.result(project_counts.uncovered_after == 0U ? "covered"
                                                                    : "left_uncovered_without_entry_reference");
        } else {
            project_span.result("no_project_listing_source");
        }
        if (cancellation.is_cancelled())
            return;
        telemetry::Span local_span{"analyzer.undefined_function_coverage.local_listing_scan",
                                    telemetry::current_operation_id(), telemetry::SpanKind::internal, "analyzer"};
        std::uint64_t inferred{};
        std::uint64_t fallback{};
        std::uint64_t failed_creations{};
        std::uint64_t entry_reference_rejections{};
        const auto final = materialize_uncovered(context, cancellation, inferred, fallback, failed_creations,
                                                 entry_reference_rejections);
        local_span.attribute("recode.analysis.local_listing_scan.executable_instruction_count",
                             static_cast<std::int64_t>(final.executable_instructions));
        local_span.attribute("recode.analysis.local_listing_scan.uncovered_instruction_count",
                             static_cast<std::int64_t>(final.uncovered_after));
        local_span.attribute("recode.analysis.local_listing_scan.inferred_function_count",
                             static_cast<std::int64_t>(inferred));
        local_span.attribute("recode.analysis.local_listing_scan.coverage_fallback_count",
                             static_cast<std::int64_t>(fallback));
        local_span.attribute("recode.analysis.local_listing_scan.function_creation_failure_count",
                             static_cast<std::int64_t>(failed_creations));
        local_span.attribute("recode.analysis.local_listing_scan.entry_reference_rejection_count",
                             static_cast<std::int64_t>(entry_reference_rejections));
        if (cancellation.is_cancelled()) {
            local_span.result("cancelled");
            return;
        }
        if (failed_creations != 0U ||
            (final.uncovered_after != 0U && !context.options().undefined_function_require_entry_reference)) {
            local_span.fail("Final coverage reconciliation found executable instructions without owners");
            throw std::runtime_error("Final coverage reconciliation found executable instructions without owners");
        }
        local_span.result(final.uncovered_after == 0U ? "covered" : "left_uncovered_without_entry_reference");
    }

private:
    /// Bounded result of resolving one reference candidate before the batch reference check and persistence step.
    struct InferredFunctionPlan final {
        Address target{};
        Address entry{};
        std::vector<AddressRange> ranges;
        std::vector<Address> body_instructions;
        std::string provenance;
    };

    static constexpr std::size_t inferred_function_reference_batch_size{
        undefined_function_entry_reference_batch_limit};

    /// Holds bounded counters for one scan without retaining a project-sized instruction or ownership copy.
    struct CoverageCounts final {
        /// Number of executable decoded instructions examined by the last coverage pass.
        std::uint64_t executable_instructions{};
        /// Number of executable decoded instructions still lacking an owner after both creation passes.
        std::uint64_t uncovered_after{};
    };

    /// Compact pinned-snapshot facts needed to reconcile residual coverage after graph-based owners are created.
    struct UncoveredProjectInstruction final {
        Address address{};
        std::uint32_t length{};
        bool has_fallthrough{};
        bool falls_through_to_next_address{};
    };
    static_assert(sizeof(UncoveredProjectInstruction) <= 16U);

    /// Checks whether the completed run produced qualifying local reference evidence for a candidate entry.
    /// @param context Mutable analysis view whose local reference index may contain references absent from the pinned DB.
    /// @param target Candidate entry whose incoming current-run references are inspected.
    /// @return True for an indirect flow or address-valued data reference to the candidate.
    [[nodiscard]] static bool has_local_inferred_reference(const AnalysisContext& context, Address target) {
        const auto* incoming = context.reference_indices_to(target);
        if (incoming == nullptr)
            return false;
        for (const std::size_t index : *incoming) {
            if (index >= context.references().size())
                throw std::runtime_error("Reference-target index points outside the local relation store");
            const Reference& reference = context.references()[index];
            if (qualifies_as_undefined_function_entry_reference(reference.kind, reference.source, context))
                return true;
        }
        return false;
    }

    /// Finds inferred entries from a bounded Listing pass, stages compact unowned instruction facts, creates their
    /// CFG bodies after the query releases its scan lock, then replays only those facts to cover residual code.
    /// @param context Mutable PE compatibility context receiving new function records, without project-wide hydration.
    /// @param source Bounded listing, owner, and incoming-reference callbacks pinned to one analysis snapshot.
    /// @param inferred Number of reference-supported persisted instruction entries created.
    /// @param fallback Number of deterministic contiguous residual bodies created.
    /// @param failed_creations Number of persisted instructions left uncovered after creation attempts.
    /// @param failure_samples At most eight exact rejected range starts and reason codes.
    /// @return Exact persisted executable instruction and remaining uncovered counts.
    [[nodiscard]] static CoverageCounts materialize_project_listing(AnalysisContext& context,
                                                                     const ProjectModelReadSource& source,
                                                                     std::uint64_t& inferred,
                                                                     std::uint64_t& fallback,
                                                                     std::uint64_t& failed_creations,
                                                                     std::vector<std::string>& failure_samples,
                                                                     std::uint64_t& entry_reference_rejections,
                                                                     CancellationToken& cancellation) {
        const auto has_listing_reader = source.visit_instruction_batches || source.instruction_page ||
                                        context.project_query() != nullptr;
        const auto has_owner_reader = source.has_function_owner || context.project_query() != nullptr;
        const auto has_reference_reader = source.has_inferred_reference || context.project_query() != nullptr;
        if (!has_listing_reader || !has_owner_reader || !has_reference_reader)
            throw std::runtime_error("Project coverage source is missing its pinned bounded project query");
        constexpr std::size_t page_limit{512U};
        constexpr Address maximum_fallback_body_bytes{64U * 1024U};
        const auto is_executable = [&](Address address) {
            const auto after = std::ranges::upper_bound(source.executable_ranges, address, {},
                                                        &AddressRange::start);
            return after != source.executable_ranges.begin() && std::prev(after)->contains(address);
        };
        const auto checked_instruction_end = [](const ProjectCoverageInstruction& instruction)
            -> std::optional<Address> {
            if (instruction.length == 0U ||
                static_cast<Address>(instruction.length - 1U) >
                    std::numeric_limits<Address>::max() - instruction.address)
                return std::nullopt;
            return instruction.address + static_cast<Address>(instruction.length - 1U);
        };
        const auto fail_query = [](std::string_view operation, const std::string& detail) -> void {
            throw std::runtime_error(std::string{"Persisted coverage "} + std::string{operation} +
                                     " query failed: " + detail);
        };

        // Collect compact targets and residual instruction facts in one ordered Listing pass. Build CFGs afterwards,
        // when the staging index covers the whole scan and can answer graph reads without reopening Listing scopes.
        // The residual staging is capped at 10 million rows (the
        // large-binary instruction planning baseline) in 65,536-row blocks: reserved capacity is at most 153 MiB.
        // Larger projects use the bounded second-pass fallback instead.
        constexpr std::size_t uncovered_stage_block_rows{65'536U};
        constexpr std::size_t maximum_staged_uncovered_instructions{10'000'000U};
        std::vector<Address> candidates;
        candidates.reserve(std::min<std::size_t>(context.references().size(), 500'000U));
        std::vector<std::vector<UncoveredProjectInstruction>> uncovered_blocks;
        std::size_t staged_uncovered_count{};
        bool uncovered_stage_overflow{};
        std::uint64_t scanned_executable_instruction_count{};
        const auto stage_uncovered_instruction = [&](const ProjectCoverageInstruction& instruction) {
            if (staged_uncovered_count >= maximum_staged_uncovered_instructions) {
                uncovered_stage_overflow = true;
                return;
            }
            if (uncovered_blocks.empty() || uncovered_blocks.back().size() == uncovered_stage_block_rows) {
                uncovered_blocks.emplace_back();
                uncovered_blocks.back().reserve(uncovered_stage_block_rows);
            }
            bool falls_through_to_next_address{};
            if (static_cast<Address>(instruction.length) <=
                std::numeric_limits<Address>::max() - instruction.address) {
                const Address next = instruction.address + static_cast<Address>(instruction.length);
                falls_through_to_next_address = instruction.fallthrough && *instruction.fallthrough == next;
            }
            uncovered_blocks.back().push_back(UncoveredProjectInstruction{
                instruction.address, instruction.length, instruction.fallthrough.has_value(),
                falls_through_to_next_address});
            ++staged_uncovered_count;
        };
        std::optional<Address> candidate_last_seen;
        const auto collect_candidates = [&](std::span<const ProjectCoverageInstruction> instructions)
            -> std::expected<void, std::string> {
            if (cancellation.is_cancelled())
                return {};
            if (instructions.size() > page_limit)
                return std::unexpected(std::string{"Persisted coverage instruction stream exceeded its 512-row batch bound"});
            std::vector<const ProjectCoverageInstruction*> executable;
            executable.reserve(instructions.size());
            for (const ProjectCoverageInstruction& instruction : instructions) {
                if (cancellation.is_cancelled())
                    return {};
                if ((candidate_last_seen && instruction.address <= *candidate_last_seen) || instruction.length == 0U ||
                    !checked_instruction_end(instruction))
                    return std::unexpected(std::string{"Persisted coverage instruction rows are invalid or unordered"});
                candidate_last_seen = instruction.address;
                if (is_executable(instruction.address))
                    executable.push_back(std::addressof(instruction));
            }
            std::vector<Address> addresses;
            addresses.reserve(executable.size());
            for (const ProjectCoverageInstruction* instruction : executable)
                addresses.push_back(instruction->address);
            if (addresses.empty())
                return {};
            const auto owners = context.project_function_owner_flags(addresses);
            if (!owners)
                return std::unexpected(std::string{"Persisted coverage function-owner query failed: " + owners.error()});
            if (owners->size() != addresses.size())
                return std::unexpected(std::string{"Persisted coverage owner query returned a misaligned result batch"});

            std::vector<Address> uncovered;
            uncovered.reserve(addresses.size());
            for (std::size_t index{}; index < addresses.size(); ++index) {
                if (cancellation.is_cancelled())
                    return {};
                ++scanned_executable_instruction_count;
                if ((*owners)[index] != 0U || context.function_containing(addresses[index]) != nullptr)
                    continue;
                stage_uncovered_instruction(*executable[index]);
                uncovered.push_back(addresses[index]);
            }
            if (uncovered.empty())
                return {};
            const auto reference_flags = context.project_inferred_reference_flags(uncovered);
            if (!reference_flags)
                return std::unexpected(std::string{"Persisted coverage incoming-reference query failed: " + reference_flags.error()});
            if (reference_flags->size() != uncovered.size())
                return std::unexpected(std::string{"Persisted coverage reference query returned a misaligned result batch"});
            for (std::size_t index{}; index < uncovered.size(); ++index) {
                if (cancellation.is_cancelled())
                    return {};
                if ((*reference_flags)[index] != 0U || has_local_inferred_reference(context, uncovered[index]))
                    candidates.push_back(uncovered[index]);
            }
            return {};
        };
        const auto scan_listing = [&](const auto& visitor) {
            return context.visit_project_instruction_batches_with_local_overlay(visitor, &cancellation);
        };
        const auto candidate_scan = scan_listing([&](std::span<const ProjectCoverageInstruction> instructions)
                                                     -> std::expected<void, std::string> {
            return collect_candidates(instructions);
        });
        if (!candidate_scan) {
            if (cancellation.is_cancelled())
                return {};
            fail_query("candidate-discovery", candidate_scan.error());
        }
        if (cancellation.is_cancelled())
            return {};
        std::ranges::sort(candidates);
        candidates.erase(std::unique(candidates.begin(), candidates.end()), candidates.end());
        telemetry::Span candidate_span{"analyzer.undefined_function_coverage.candidate_graphs",
                                       telemetry::current_operation_id(), telemetry::SpanKind::internal, "analyzer"};
        candidate_span.attribute("recode.analysis.undefined_function.candidate_count",
                                 static_cast<std::int64_t>(candidates.size()));
        candidate_span.attribute("recode.analysis.undefined_function.uncovered_staged_count",
                                 static_cast<std::int64_t>(staged_uncovered_count));
        candidate_span.attribute("recode.analysis.undefined_function.uncovered_stage_overflow",
                                 uncovered_stage_overflow);
        candidate_span.attribute("recode.analysis.undefined_function.uncovered_stage_payload_bytes",
                                 static_cast<std::int64_t>(staged_uncovered_count *
                                                           sizeof(UncoveredProjectInstruction)));
        candidate_span.attribute("recode.analysis.undefined_function.require_entry_reference",
                                 context.options().undefined_function_require_entry_reference);
        const bool staged_graph_reads_available = context.project_query() != nullptr;
        CandidateGraphReadStats graph_read_stats;
        std::vector<std::uint8_t> resolved_candidates(candidates.size(), 0U);
        std::uint64_t graph_build_count{};
        std::uint64_t candidate_reuse_count{};
        std::uint64_t truncated_component_count{};
        std::size_t maximum_graph_instruction_count{};
        std::size_t maximum_graph_edge_count{};
        const auto candidate_started = std::chrono::steady_clock::now();
        auto next_progress_log = candidate_started + std::chrono::seconds{5};
        const auto graph_edge_count = [](const UndefinedFunctionGraph& graph) {
            std::size_t count{};
            for (const auto& [address, edges] : graph.outgoing) {
                static_cast<void>(address);
                count += edges.size();
            }
            return count;
        };
        const auto mark_component_candidates = [&](std::span<const Address> addresses) {
            for (const Address address : addresses) {
                const auto found = std::ranges::lower_bound(candidates, address);
                if (found != candidates.end() && *found == address)
                    resolved_candidates[static_cast<std::size_t>(found - candidates.begin())] = 1U;
            }
        };
        for (std::size_t candidate_index{}; candidate_index < candidates.size(); ++candidate_index) {
            if (cancellation.is_cancelled()) {
                candidate_span.result("cancelled");
                return {};
            }
            if (resolved_candidates[candidate_index] != 0U)
                continue;
            const Address target = candidates[candidate_index];
            if (context.function_containing(target) != nullptr) {
                resolved_candidates[candidate_index] = 1U;
                continue;
            }

            auto built = build_candidate_graph(context, target, cancellation,
                                               staged_graph_reads_available ? &uncovered_blocks : nullptr,
                                               staged_graph_reads_available && !uncovered_stage_overflow,
                                               &graph_read_stats);
            if (!built) {
                if (cancellation.is_cancelled()) {
                    candidate_span.result("cancelled");
                    return {};
                }
                fail_query("candidate-graph", built.error());
            }
            ++graph_build_count;
            const std::size_t component_graph_edges = graph_edge_count(built->graph);
            maximum_graph_instruction_count = std::max(maximum_graph_instruction_count, built->instructions.size());
            maximum_graph_edge_count = std::max(maximum_graph_edge_count, component_graph_edges);
            const std::set<Address> component = undefined_function_detail::model_m_component(built->graph, target);
            if (built->truncated) {
                ++truncated_component_count;
                mark_component_candidates(built->reached_component);
                resolved_candidates[candidate_index] = 1U;
                continue;
            }

            std::vector<Address> target_batch;
            target_batch.reserve(inferred_function_reference_batch_size);
            const auto commit_target_batch = [&]() -> std::expected<void, std::string> {
                if (target_batch.empty())
                    return {};
                const auto created = create_inferred_function_batch(
                    context, target_batch, *built, "inferred", cancellation, inferred,
                    entry_reference_rejections);
                target_batch.clear();
                if (!created)
                    return std::unexpected(created.error());
                return {};
            };
            for (const Address component_address : component) {
                const auto found = std::ranges::lower_bound(candidates, component_address);
                if (found == candidates.end() || *found != component_address)
                    continue;
                const std::size_t component_candidate_index =
                    static_cast<std::size_t>(found - candidates.begin());
                if (resolved_candidates[component_candidate_index] != 0U &&
                    component_candidate_index != candidate_index)
                    continue;
                resolved_candidates[component_candidate_index] = 1U;
                if (context.function_containing(component_address) != nullptr)
                    continue;
                if (component_candidate_index != candidate_index)
                    ++candidate_reuse_count;
                target_batch.push_back(component_address);
                if (target_batch.size() == inferred_function_reference_batch_size) {
                    if (const auto created = commit_target_batch(); !created)
                        fail_query("entry-reference", created.error());
                }
            }
            if (const auto created = commit_target_batch(); !created)
                fail_query("entry-reference", created.error());

            const auto now = std::chrono::steady_clock::now();
            if (now >= next_progress_log) {
                const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now - candidate_started).count();
                telemetry::log(telemetry::Severity::info, "analyzer",
                               "Undefined-function candidate graph progress",
                               std::array{telemetry::Field{"recode.analysis.undefined_function.candidate_index",
                                                           static_cast<std::int64_t>(candidate_index + 1U)},
                                          telemetry::Field{"recode.analysis.undefined_function.candidate_count",
                                                           static_cast<std::int64_t>(candidates.size())},
                                          telemetry::Field{"recode.analysis.undefined_function.graph_build_count",
                                                           static_cast<std::int64_t>(graph_build_count)},
                                          telemetry::Field{"recode.analysis.undefined_function.candidate_reuse_count",
                                                           static_cast<std::int64_t>(candidate_reuse_count)},
                                          telemetry::Field{"recode.analysis.undefined_function.truncated_component_count",
                                                           static_cast<std::int64_t>(truncated_component_count)},
                                          telemetry::Field{"recode.analysis.undefined_function.elapsed_ms",
                                                           static_cast<std::int64_t>(elapsed_ms)}});
                next_progress_log = now + std::chrono::seconds{5};
            }
        }
        candidate_span.attribute("recode.analysis.undefined_function.graph_build_count",
                                 static_cast<std::int64_t>(graph_build_count));
        candidate_span.attribute("recode.analysis.undefined_function.candidate_reuse_count",
                                 static_cast<std::int64_t>(candidate_reuse_count));
        candidate_span.attribute("recode.analysis.undefined_function.truncated_component_count",
                                 static_cast<std::int64_t>(truncated_component_count));
        candidate_span.attribute("recode.analysis.undefined_function.maximum_graph_instruction_count",
                                 static_cast<std::int64_t>(maximum_graph_instruction_count));
        candidate_span.attribute("recode.analysis.undefined_function.maximum_graph_edge_count",
                                 static_cast<std::int64_t>(maximum_graph_edge_count));
        candidate_span.attribute("recode.analysis.undefined_function.staged_instruction_hit_count",
                                 static_cast<std::int64_t>(graph_read_stats.staged_instruction_hit_count));
        candidate_span.attribute("recode.analysis.undefined_function.staged_instruction_miss_count",
                                 static_cast<std::int64_t>(graph_read_stats.staged_instruction_miss_count));
        candidate_span.attribute("recode.analysis.undefined_function.staged_fallthrough_predecessor_hit_count",
                                 static_cast<std::int64_t>(
                                     graph_read_stats.staged_fallthrough_predecessor_hit_count));
        candidate_span.attribute("recode.analysis.undefined_function.shared_undefined_owner_instruction_count",
                                 static_cast<std::int64_t>(
                                     graph_read_stats.shared_undefined_owner_instruction_count));
        candidate_span.attribute("recode.analysis.undefined_function.listing_instruction_fallback_address_count",
                                 static_cast<std::int64_t>(
                                     graph_read_stats.listing_instruction_fallback_address_count));
        candidate_span.attribute("recode.analysis.undefined_function.listing_instruction_fallback_batch_count",
                                 static_cast<std::int64_t>(
                                     graph_read_stats.listing_instruction_fallback_batch_count));
        candidate_span.attribute("recode.analysis.undefined_function.listing_fallthrough_fallback_target_count",
                                 static_cast<std::int64_t>(
                                     graph_read_stats.listing_fallthrough_fallback_target_count));
        candidate_span.attribute("recode.analysis.undefined_function.graph_phase_duration_ms",
                                 static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                                              std::chrono::steady_clock::now() - candidate_started)
                                                              .count()));
        candidate_span.attribute("recode.analysis.undefined_function.created_count", static_cast<std::int64_t>(inferred));
        candidate_span.result("completed");

        CoverageCounts counts;
        counts.executable_instructions = scanned_executable_instruction_count;
        std::optional<Address> last_seen;
        Address pending_start{};
        Address pending_end{};
        bool pending_has_fallthrough{};
        bool pending_falls_through_to_next_address{};
        std::uint64_t pending_instruction_count{};
        const auto flush_pending = [&] {
            if (pending_instruction_count == 0U || cancellation.is_cancelled())
                return;
            const bool has_entry_reference = std::ranges::binary_search(candidates, pending_start);
            if (context.options().undefined_function_require_entry_reference && !has_entry_reference) {
                ++entry_reference_rejections;
                counts.uncovered_after += pending_instruction_count;
                context.report_function_candidate_decision(pending_start, "Undefined Function Coverage", "rejected",
                                                           "coverage_fallback_entry_has_no_qualifying_reference");
                if (pending_start == 0x14000B6DFU) {
                    telemetry::Span provenance_span{"analyzer.undefined_function_coverage.diagnosed_fallback",
                                                    telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                                    "analyzer"};
                    provenance_span.attribute("recode.analysis.function_entry", std::string{"0x14000B6DF"});
                    provenance_span.attribute("recode.analysis.function_provenance", "coverage-fallback");
                    provenance_span.attribute("recode.analysis.function_instruction_count",
                                              static_cast<std::int64_t>(pending_instruction_count));
                    provenance_span.attribute("recode.analysis.function_entry_reference_present", false);
                    provenance_span.attribute("recode.analysis.undefined_function.require_entry_reference", true);
                    provenance_span.result("rejected_missing_entry_reference");
                }
                pending_instruction_count = 0U;
                pending_has_fallthrough = false;
                pending_falls_through_to_next_address = false;
                return;
            }
            std::string rejection_reason;
            if (context.create_project_coverage_function(pending_start, pending_end, "coverage-fallback",
                                                         &rejection_reason, true)) {
                ++fallback;
            } else {
                failed_creations += pending_instruction_count;
                counts.uncovered_after += pending_instruction_count;
                if (failure_samples.size() < 8U) {
                    failure_samples.push_back("start=" + std::to_string(pending_start) +
                                              ",end=" + std::to_string(pending_end) +
                                              ",reason=" + rejection_reason);
                }
            }
            pending_instruction_count = 0U;
            pending_has_fallthrough = false;
            pending_falls_through_to_next_address = false;
        };
        const auto process_coverage_batch = [&](std::span<const ProjectCoverageInstruction> instructions)
            -> std::expected<void, std::string> {
            if (cancellation.is_cancelled())
                return {};
            if (instructions.size() > page_limit)
                return std::unexpected(std::string{"Persisted coverage instruction stream exceeded its 512-row batch bound"});
            if (instructions.empty())
                return {};
            std::vector<const ProjectCoverageInstruction*> executable;
            executable.reserve(instructions.size());
            for (const ProjectCoverageInstruction& instruction : instructions) {
                if (cancellation.is_cancelled())
                    return {};
                if ((last_seen && instruction.address <= *last_seen) || instruction.length == 0U ||
                    !checked_instruction_end(instruction))
                    return std::unexpected(std::string{"Persisted coverage instruction rows are invalid or unordered"});
                last_seen = instruction.address;
                if (is_executable(instruction.address))
                    executable.push_back(std::addressof(instruction));
            }

            std::vector<Address> addresses;
            addresses.reserve(executable.size());
            for (const ProjectCoverageInstruction* instruction : executable)
                addresses.push_back(instruction->address);
            std::vector<std::uint8_t> persisted_owners(addresses.size(), 0U);
            if (!addresses.empty()) {
                const auto owners = context.project_function_owner_flags(addresses);
                if (!owners)
                    fail_query("function-owner", owners.error());
                if (owners->size() != addresses.size())
                    throw std::runtime_error("Persisted coverage owner query returned a misaligned result batch");
                persisted_owners = *owners;
            }

            for (std::size_t index{}; index < executable.size(); ++index) {
                if (cancellation.is_cancelled())
                    return {};
                const ProjectCoverageInstruction& instruction = *executable[index];
                const Address instruction_end = *checked_instruction_end(instruction);
                ++counts.executable_instructions;
                if (persisted_owners[index] != 0U || context.function_containing(instruction.address) != nullptr) {
                    flush_pending();
                    continue;
                }

                const bool adjacent = pending_instruction_count != 0U &&
                                      pending_end != std::numeric_limits<Address>::max() &&
                                      instruction.address == pending_end + 1U;
                const bool follows_control_flow = pending_falls_through_to_next_address && adjacent;
                const bool exceeds_body_limit = pending_instruction_count != 0U &&
                                                (instruction_end < pending_start ||
                                                 instruction_end - pending_start >= maximum_fallback_body_bytes);
                if (pending_instruction_count != 0U &&
                    (!adjacent || !follows_control_flow || exceeds_body_limit))
                    flush_pending();
                if (pending_instruction_count == 0U) {
                    pending_start = instruction.address;
                    pending_end = instruction_end;
                    pending_instruction_count = 1U;
                } else {
                    pending_end = instruction_end;
                    ++pending_instruction_count;
                }
                pending_has_fallthrough = instruction.fallthrough.has_value();
                pending_falls_through_to_next_address = false;
                if (instruction.fallthrough &&
                    static_cast<Address>(instruction.length) <=
                        std::numeric_limits<Address>::max() - instruction.address) {
                    pending_falls_through_to_next_address =
                        *instruction.fallthrough == instruction.address + static_cast<Address>(instruction.length);
                }
                // A terminal instruction closes this residual component even when the next Listing row is adjacent.
                // Keeping this one-row boundary state also prevents a component from being split just because a
                // 512-instruction query page ended in the middle of a straight-line block.
                if (!pending_has_fallthrough)
                    flush_pending();
            }
            return {};
        };

        if (uncovered_stage_overflow) {
            // The compact RAM stage is deliberately bounded at the planning-scale instruction count. For larger
            // projects, release its blocks before using the existing bounded second Listing pass.
            std::vector<std::vector<UncoveredProjectInstruction>>{}.swap(uncovered_blocks);
            counts.executable_instructions = 0U;
            last_seen.reset();
            const auto streamed = scan_listing(process_coverage_batch);
            if (!streamed)
                if (!cancellation.is_cancelled()) {
                    fail_query("merged-instruction-stream", streamed.error());
                }
            if (cancellation.is_cancelled())
                return counts;
            flush_pending();
        } else {
            for (const auto& block : uncovered_blocks) {
                for (const UncoveredProjectInstruction& instruction : block) {
                    if (cancellation.is_cancelled())
                        return counts;
                    if (instruction.length == 0U ||
                        static_cast<Address>(instruction.length - 1U) >
                            std::numeric_limits<Address>::max() - instruction.address)
                        throw std::runtime_error("Staged project coverage instruction row is invalid");
                    const Address instruction_end =
                        instruction.address + static_cast<Address>(instruction.length - 1U);
                    if (context.function_containing(instruction.address) != nullptr) {
                        flush_pending();
                        continue;
                    }
                    const bool adjacent = pending_instruction_count != 0U &&
                                          pending_end != std::numeric_limits<Address>::max() &&
                                          instruction.address == pending_end + 1U;
                    const bool follows_control_flow =
                        pending_falls_through_to_next_address && adjacent;
                    const bool exceeds_body_limit = pending_instruction_count != 0U &&
                                                    (instruction_end < pending_start ||
                                                     instruction_end - pending_start >= maximum_fallback_body_bytes);
                    if (pending_instruction_count != 0U &&
                        (!adjacent || !follows_control_flow || exceeds_body_limit))
                        flush_pending();
                    if (pending_instruction_count == 0U) {
                        pending_start = instruction.address;
                        pending_end = instruction_end;
                        pending_instruction_count = 1U;
                    } else {
                        pending_end = instruction_end;
                        ++pending_instruction_count;
                    }
                    pending_has_fallthrough = instruction.has_fallthrough;
                    pending_falls_through_to_next_address = instruction.falls_through_to_next_address;
                    if (!pending_has_fallthrough)
                        flush_pending();
                }
            }
            flush_pending();
        }
        return counts;
    }

    /// Checks persisted function owners for a bounded address batch when reconciling locally decoded instructions.
    /// @param context Context carrying the optional project-query owner callback.
    /// @param addresses At most 512 RAM addresses whose project ownership is being tested.
    /// @return One aligned byte flag per address, or all zeroes when the context has no persisted query source.
    [[nodiscard]] static std::vector<std::uint8_t> persisted_owner_flags(const AnalysisContext& context,
                                                                         std::span<const Address> addresses) {
        std::vector<std::uint8_t> result(addresses.size(), 0U);
        if (addresses.empty())
            return result;
        const auto owners = context.project_function_owner_flags(addresses);
        if (!owners)
            throw std::runtime_error("Persisted function-owner query failed: " + owners.error());
        if (owners->size() != addresses.size())
            throw std::runtime_error("Persisted function-owner query returned a misaligned address batch");
        return *owners;
    }

    /// Checks persisted non-undefined owners for the same bounded candidate graph page.
    [[nodiscard]] static std::vector<std::uint8_t> persisted_non_undefined_owner_flags(
        const AnalysisContext& context, std::span<const Address> addresses) {
        std::vector<std::uint8_t> result(addresses.size(), 0U);
        if (addresses.empty())
            return result;
        const auto owners = context.project_function_non_undefined_owner_flags(addresses);
        if (!owners)
            throw std::runtime_error("Persisted non-undefined owner query failed: " + owners.error());
        if (owners->size() != addresses.size())
            throw std::runtime_error("Persisted non-undefined owner query returned a misaligned address batch");
        return *owners;
    }

    struct GraphInstruction final {
        Address address{};
        Address end{};
        bool has_fallthrough{};
    };

    struct CandidateGraph final {
        UndefinedFunctionGraph graph;
        std::map<Address, GraphInstruction> instructions;
        /// Addresses already discovered in an oversized component; avoids rebuilding that same truncated graph.
        std::vector<Address> reached_component;
        bool truncated{};
    };

    /// Counts compact-index hits and the overflow-only Listing fallback used while resolving candidate graphs.
    struct CandidateGraphReadStats final {
        std::uint64_t staged_instruction_hit_count{};
        std::uint64_t staged_instruction_miss_count{};
        std::uint64_t staged_fallthrough_predecessor_hit_count{};
        std::uint64_t shared_undefined_owner_instruction_count{};
        std::uint64_t listing_instruction_fallback_address_count{};
        std::uint64_t listing_instruction_fallback_batch_count{};
        std::uint64_t listing_fallthrough_fallback_target_count{};
    };

    /// Finds one staged uncovered instruction in the address-ordered, 65,536-row blocks collected by the prior scan.
    [[nodiscard]] static const UncoveredProjectInstruction* staged_uncovered_instruction_at(
        const std::vector<std::vector<UncoveredProjectInstruction>>& blocks, Address address) {
        const auto block = std::lower_bound(
            blocks.begin(), blocks.end(), address,
            [](const std::vector<UncoveredProjectInstruction>& rows, Address candidate) {
                return rows.empty() || rows.back().address < candidate;
            });
        if (block == blocks.end() || block->empty() || address < block->front().address)
            return nullptr;
        const auto instruction = std::lower_bound(
            block->begin(), block->end(), address,
            [](const UncoveredProjectInstruction& row, Address candidate) { return row.address < candidate; });
        return instruction != block->end() && instruction->address == address ? std::addressof(*instruction) : nullptr;
    }

    /// Visits staged uncovered instructions in an inclusive interval without copying the staged working set.
    template <class Visitor>
    static void for_each_staged_uncovered_instruction_in_range(
        const std::vector<std::vector<UncoveredProjectInstruction>>& blocks, Address start, Address end,
        Visitor&& visitor) {
        if (start > end)
            return;
        auto block = std::lower_bound(
            blocks.begin(), blocks.end(), start,
            [](const std::vector<UncoveredProjectInstruction>& rows, Address candidate) {
                return rows.empty() || rows.back().address < candidate;
            });
        for (; block != blocks.end() && !block->empty() && block->front().address <= end; ++block) {
            auto instruction = std::lower_bound(
                block->begin(), block->end(), start,
                [](const UncoveredProjectInstruction& row, Address candidate) { return row.address < candidate; });
            for (; instruction != block->end() && instruction->address <= end; ++instruction)
                visitor(*instruction);
        }
    }

    /// Converts the compact staged summary into the graph fields needed by candidate traversal.
    [[nodiscard]] static std::optional<GraphInstruction>
    graph_instruction_from_staged(const UncoveredProjectInstruction& instruction) noexcept {
        if (instruction.length == 0U || static_cast<Address>(instruction.length - 1U) >
                                             std::numeric_limits<Address>::max() - instruction.address)
            return std::nullopt;
        return GraphInstruction{instruction.address,
                                instruction.address + static_cast<Address>(instruction.length - 1U),
                                instruction.has_fallthrough};
    }

    /// Selects already-owned undefined instructions that need an indexed Listing read outside uncovered staging.
    [[nodiscard]] static std::vector<Address> shared_undefined_owner_addresses(
        std::span<const Address> addresses, const std::map<Address, bool>& owners,
        const std::map<Address, bool>& non_undefined_owners) {
        std::vector<Address> result;
        result.reserve(addresses.size());
        for (const Address address : addresses) {
            const auto owner = owners.find(address);
            const auto concrete_owner = non_undefined_owners.find(address);
            if (owner != owners.end() && owner->second &&
                (concrete_owner == non_undefined_owners.end() || !concrete_owner->second))
                result.push_back(address);
        }
        std::ranges::sort(result);
        result.erase(std::unique(result.begin(), result.end()), result.end());
        return result;
    }

    struct EdgeCandidate final {
        UndefinedFunctionGraphEdge edge;
    };

    static constexpr std::size_t maximum_candidate_graph_instructions = 65'536U;
    static constexpr std::size_t maximum_candidate_graph_edges = 262'144U;
    static constexpr Address maximum_x86_instruction_length = 15U;

    [[nodiscard]] static std::optional<UndefinedFunctionEdgeKind> graph_edge_kind(ReferenceKind kind) noexcept {
        switch (kind) {
            case ReferenceKind::fallthrough:
                return UndefinedFunctionEdgeKind::fallthrough;
            case ReferenceKind::conditional_jump:
            case ReferenceKind::unconditional_jump:
                return UndefinedFunctionEdgeKind::direct_jump;
            case ReferenceKind::computed_jump:
                return UndefinedFunctionEdgeKind::indirect_jump;
            case ReferenceKind::conditional_call:
            case ReferenceKind::unconditional_call:
                return UndefinedFunctionEdgeKind::direct_call;
            case ReferenceKind::computed_call:
                return UndefinedFunctionEdgeKind::indirect_call;
            case ReferenceKind::data:
            case ReferenceKind::scalar:
            case ReferenceKind::stack:
            case ReferenceKind::external:
            case ReferenceKind::parameter:
            case ReferenceKind::indirection:
                return std::nullopt;
        }
        return std::nullopt;
    }

    [[nodiscard]] static std::optional<UndefinedFunctionEdgeKind>
    graph_edge_kind(recode::core::ReferenceKind kind) noexcept {
        using Kind = recode::core::ReferenceKind;
        switch (kind) {
            case Kind::fallthrough:
                return UndefinedFunctionEdgeKind::fallthrough;
            case Kind::conditional_jump:
            case Kind::unconditional_jump:
            case Kind::jump_override_unconditional:
            case Kind::callother_override_jump:
                return UndefinedFunctionEdgeKind::direct_jump;
            case Kind::computed_jump:
            case Kind::conditional_computed_jump:
                return UndefinedFunctionEdgeKind::indirect_jump;
            case Kind::conditional_call:
            case Kind::unconditional_call:
            case Kind::call_override_unconditional:
            case Kind::callother_override_call:
                return UndefinedFunctionEdgeKind::direct_call;
            case Kind::computed_call:
            case Kind::conditional_computed_call:
                return UndefinedFunctionEdgeKind::indirect_call;
            case Kind::data:
            case Kind::scalar:
            case Kind::stack:
            case Kind::external:
            case Kind::read:
            case Kind::write:
            case Kind::read_write:
            case Kind::read_indirect:
            case Kind::write_indirect:
            case Kind::read_write_indirect:
            case Kind::parameter:
            case Kind::indirection:
            case Kind::thunk:
            case Kind::external_reference:
            case Kind::data_indirect:
                return std::nullopt;
        }
        return std::nullopt;
    }

    [[nodiscard]] static std::optional<Address> ram_address(const recode::core::Address& address) noexcept {
        if (address.space.name() != "ram")
            return std::nullopt;
        return address.offset;
    }

    /// Reads exact instruction starts in a set-oriented query, preferring current-run decoded overlays.
    [[nodiscard]] static std::map<Address, GraphInstruction>
    graph_instructions_at(
        const AnalysisContext& context, std::span<const Address> addresses,
        const std::vector<std::vector<UncoveredProjectInstruction>>* staged_uncovered = nullptr,
        bool staged_index_complete = false, CandidateGraphReadStats* read_stats = nullptr,
        std::span<const Address> persisted_fallback_addresses = {}) {
        std::map<Address, GraphInstruction> result;
        std::set<Address> requested(addresses.begin(), addresses.end());
        std::set<Address> missing = requested;
        for (const Address address : requested) {
            const auto local = context.instructions().find(address);
            if (local == context.instructions().end())
                continue;
            const auto length = local->second.instruction.length;
            if (length == 0U || static_cast<Address>(length - 1U) >
                                    std::numeric_limits<Address>::max() - address)
                continue;
            result.emplace(address, GraphInstruction{address, address + static_cast<Address>(length - 1U),
                                                     local->second.instruction.flow.has_fallthrough});
            missing.erase(address);
        }
        std::vector<Address> listing_fallback;
        listing_fallback.reserve(missing.size());
        if (staged_uncovered != nullptr) {
            for (const Address address : missing) {
                const auto* staged = staged_uncovered_instruction_at(*staged_uncovered, address);
                if (staged == nullptr) {
                    if (read_stats != nullptr)
                        ++read_stats->staged_instruction_miss_count;
                    if (!staged_index_complete ||
                        std::ranges::binary_search(persisted_fallback_addresses, address))
                        listing_fallback.push_back(address);
                    continue;
                }
                const auto instruction = graph_instruction_from_staged(*staged);
                if (!instruction)
                    continue;
                if (read_stats != nullptr)
                    ++read_stats->staged_instruction_hit_count;
                result.emplace(address, *instruction);
            }
        } else {
            listing_fallback.assign(missing.begin(), missing.end());
        }
        const auto* query = context.project_query();
        if (query == nullptr || listing_fallback.empty())
            return result;
        recode::core::AddressRangeSet ranges;
        for (const Address address : listing_fallback) {
            const recode::core::Address exact{recode::core::AddressSpaceId{"ram"}, address};
            ranges.add(recode::core::AddressRange{exact, exact});
        }
        if (read_stats != nullptr) {
            read_stats->listing_instruction_fallback_address_count += listing_fallback.size();
            ++read_stats->listing_instruction_fallback_batch_count;
        }
        for (const auto& instruction : query->instructions_in(ranges)) {
            const auto address = ram_address(instruction.key.address);
            if (!address || !std::ranges::binary_search(listing_fallback, *address) || instruction.length == 0U ||
                static_cast<Address>(instruction.length - 1U) >
                    std::numeric_limits<Address>::max() - *address)
                continue;
            result.emplace(*address, GraphInstruction{*address,
                                                     *address + static_cast<Address>(instruction.length - 1U),
                                                     instruction.flow.has_fallthrough});
        }
        return result;
    }

    /// Finds sequential fallthrough predecessors using a bounded 15-byte x86 look-behind for each target.
    [[nodiscard]] static std::map<Address, std::vector<GraphInstruction>>
    graph_fallthrough_predecessors(
        const AnalysisContext& context, std::span<const Address> targets,
        const std::vector<std::vector<UncoveredProjectInstruction>>* staged_uncovered = nullptr,
        bool staged_index_complete = false, CandidateGraphReadStats* read_stats = nullptr,
        std::span<const Address> persisted_fallback_targets = {}) {
        std::map<Address, std::vector<GraphInstruction>> result;
        std::set<Address> requested(targets.begin(), targets.end());
        recode::core::AddressRangeSet ranges;
        for (const Address target : requested) {
            const Address start = target > maximum_x86_instruction_length ? target - maximum_x86_instruction_length : 0U;
            auto local = context.instructions().lower_bound(target);
            while (local != context.instructions().begin()) {
                --local;
                if (target - local->first > maximum_x86_instruction_length)
                    break;
                const auto length = local->second.instruction.length;
                if (length != 0U && local->second.instruction.flow.has_fallthrough &&
                    static_cast<Address>(length) <= std::numeric_limits<Address>::max() - local->first &&
                    local->first + static_cast<Address>(length) == target) {
                    result[target].push_back(GraphInstruction{local->first, target - 1U, true});
                }
            }
            if (staged_uncovered != nullptr && start < target) {
                bool found_staged_predecessor{};
                for_each_staged_uncovered_instruction_in_range(
                    *staged_uncovered, start, target - 1U,
                    [&](const UncoveredProjectInstruction& staged) {
                        if (!staged.has_fallthrough || static_cast<Address>(staged.length) >
                                                           std::numeric_limits<Address>::max() - staged.address ||
                            staged.address + static_cast<Address>(staged.length) != target)
                            return;
                        auto& predecessors = result[target];
                        if (std::ranges::none_of(predecessors, [&](const GraphInstruction& existing) {
                                return existing.address == staged.address;
                            })) {
                            const auto predecessor = graph_instruction_from_staged(staged);
                            if (predecessor)
                                predecessors.push_back(*predecessor);
                        }
                        found_staged_predecessor = true;
                    });
                if (found_staged_predecessor && read_stats != nullptr)
                    ++read_stats->staged_fallthrough_predecessor_hit_count;
            }
            const bool needs_persisted_fallback =
                std::ranges::binary_search(persisted_fallback_targets, target);
            if ((staged_index_complete && !needs_persisted_fallback) || start >= target)
                continue;
            const recode::core::Address first{recode::core::AddressSpaceId{"ram"}, start};
            const recode::core::Address last{recode::core::AddressSpaceId{"ram"}, target - 1U};
            ranges.add(recode::core::AddressRange{first, last});
        }
        const auto* query = context.project_query();
        if (query == nullptr || ranges.empty())
            return result;
        if (read_stats != nullptr)
            read_stats->listing_fallthrough_fallback_target_count += requested.size();
        for (const auto& instruction : query->instructions_in(ranges)) {
            const auto source = ram_address(instruction.key.address);
            if (!source || instruction.length == 0U || !instruction.flow.has_fallthrough ||
                static_cast<Address>(instruction.length) > std::numeric_limits<Address>::max() - *source)
                continue;
            const Address next = *source + static_cast<Address>(instruction.length);
            if (!requested.contains(next))
                continue;
            auto& predecessors = result[next];
            if (std::ranges::none_of(predecessors, [source](const GraphInstruction& existing) {
                    return existing.address == *source;
                }))
                predecessors.push_back(GraphInstruction{*source, next - 1U, true});
        }
        return result;
    }

    /// Reads incoming or outgoing project control-flow pages and merges current-run local reference overlays.
    [[nodiscard]] static std::expected<std::vector<UndefinedFunctionGraphEdge>, std::string>
    graph_flow_edges(const AnalysisContext& context, std::span<const Address> addresses, bool incoming) {
        constexpr std::size_t maximum_address_batch{512U};
        constexpr std::size_t reference_page_size{64U};
        if (addresses.size() > maximum_address_batch)
            return std::unexpected(std::string{"Undefined-function graph edge batch exceeds 512 addresses"});
        std::vector<UndefinedFunctionGraphEdge> result;
        const auto source = context.project_model_read_source();
        const auto* query = context.project_query();
        if (query != nullptr || (source && (incoming ? source->references_to_pages : source->references_from_pages))) {
            std::vector<recode::core::Address> project_addresses;
            project_addresses.reserve(addresses.size());
            for (const Address address : addresses)
                project_addresses.emplace_back(recode::core::AddressSpaceId{"ram"}, address);
            for (std::size_t offset{};; offset += reference_page_size) {
                std::expected<std::vector<recode::core::ReferencePage>, std::string> pages =
                    std::unexpected(std::string{"Missing project reference reader"});
                if (query != nullptr) {
                    const auto queried = incoming
                        ? query->control_flow_references_to_pages(project_addresses, offset, reference_page_size)
                        : query->control_flow_references_from_pages(project_addresses, offset, reference_page_size);
                    if (!queried)
                        return std::unexpected(queried.error().message);
                    pages = *queried;
                } else if (incoming) {
                    pages = source->references_to_pages(project_addresses, offset, reference_page_size);
                } else {
                    pages = source->references_from_pages(project_addresses, offset, reference_page_size);
                }
                if (!pages)
                    return std::unexpected(pages.error());
                bool any_more{};
                for (std::size_t index{}; index < pages->size(); ++index) {
                    const auto& page = (*pages)[index];
                    for (const auto& reference : page.references) {
                        const auto kind = graph_edge_kind(reference.kind);
                        const auto target = reference.target ? ram_address(*reference.target) : std::nullopt;
                        const auto ref_source = ram_address(reference.source);
                        if (!kind || !target || !ref_source)
                            continue;
                        result.push_back(UndefinedFunctionGraphEdge{*ref_source, *target, *kind});
                    }
                    any_more = any_more ||
                        (page.total_count_is_exact ? offset + page.references.size() < page.total_count
                                                   : page.references.size() == reference_page_size);
                }
                if (!any_more)
                    break;
                if (pages->empty())
                    return std::unexpected(std::string{"Project reference pagination did not make progress"});
            }
        }

        for (const Address address : addresses) {
            const auto* indices = incoming ? context.reference_indices_to(address)
                                           : context.reference_indices_from(address);
            if (indices == nullptr)
                continue;
            for (const std::size_t index : *indices) {
                if (index >= context.references().size())
                    return std::unexpected(std::string{"Local reference index points outside the relation store"});
                const auto& reference = context.references()[index];
                const auto kind = graph_edge_kind(reference.kind);
                if (!kind)
                    continue;
                result.push_back(UndefinedFunctionGraphEdge{reference.source, reference.target, *kind});
            }
        }
        return result;
    }

    [[nodiscard]] static bool graph_address_is_executable(const AnalysisContext& context, Address address) {
        if (context.image().is_executable(address))
            return true;
        const auto& source = context.project_model_read_source();
        return source && std::ranges::any_of(source->executable_ranges,
                                             [address](const AddressRange& range) { return range.contains(address); });
    }

    [[nodiscard]] static std::expected<void, std::string> cache_graph_owners(
        const AnalysisContext& context, std::span<const Address> addresses, std::map<Address, bool>& owners,
        std::map<Address, bool>& non_undefined_owners) {
        std::vector<Address> missing;
        missing.reserve(addresses.size());
        for (const Address address : addresses)
            if (!owners.contains(address))
                missing.push_back(address);
        std::ranges::sort(missing);
        missing.erase(std::unique(missing.begin(), missing.end()), missing.end());
        for (std::size_t base{}; base < missing.size(); base += 512U) {
            const std::size_t count = std::min<std::size_t>(512U, missing.size() - base);
            const auto batch = std::span<const Address>{missing.data() + base, count};
            const auto persisted = persisted_owner_flags(context, batch);
            const auto persisted_concrete = persisted_non_undefined_owner_flags(context, batch);
            for (std::size_t index{}; index < count; ++index) {
                owners.emplace(batch[index], persisted[index] != 0U || context.function_containing(batch[index]) != nullptr);
                non_undefined_owners.emplace(
                    batch[index], persisted_concrete[index] != 0U ||
                                      context.function_body_has_non_undefined_owner(batch[index]));
            }
        }
        return {};
    }

    /// Builds one bounded weak CFG component around a candidate using indexed references and exact Listing rows.
    [[nodiscard]] static std::expected<CandidateGraph, std::string>
    build_candidate_graph(
        const AnalysisContext& context, Address target, CancellationToken& cancellation,
        const std::vector<std::vector<UncoveredProjectInstruction>>* staged_uncovered = nullptr,
        bool staged_index_complete = false, CandidateGraphReadStats* read_stats = nullptr) {
        CandidateGraph candidate;
        std::map<Address, bool> owners;
        std::map<Address, bool> non_undefined_owners;
        std::set<Address> scheduled{target};
        std::set<Address> expanded;
        std::vector<Address> frontier{target};
        std::size_t edge_count{};
        const auto graph_started = std::chrono::steady_clock::now();
        auto next_graph_log = graph_started + std::chrono::seconds{5};
        while (!frontier.empty()) {
            if (cancellation.is_cancelled())
                return std::unexpected(std::string{"Undefined-function graph search was cancelled"});
            const auto now = std::chrono::steady_clock::now();
            if (now >= next_graph_log) {
                telemetry::log(telemetry::Severity::info, "analyzer",
                               "Undefined-function graph traversal progress",
                               std::array{telemetry::Field{"recode.analysis.undefined_function.graph_target",
                                                           static_cast<std::int64_t>(target)},
                                          telemetry::Field{"recode.analysis.undefined_function.graph_expanded_count",
                                                           static_cast<std::int64_t>(expanded.size())},
                                          telemetry::Field{"recode.analysis.undefined_function.graph_scheduled_count",
                                                           static_cast<std::int64_t>(scheduled.size())},
                                          telemetry::Field{"recode.analysis.undefined_function.graph_frontier_count",
                                                           static_cast<std::int64_t>(frontier.size())},
                                          telemetry::Field{"recode.analysis.undefined_function.graph_instruction_count",
                                                           static_cast<std::int64_t>(candidate.instructions.size())},
                                          telemetry::Field{"recode.analysis.undefined_function.graph_edge_count",
                                                           static_cast<std::int64_t>(edge_count)},
                                          telemetry::Field{"recode.analysis.undefined_function.graph_elapsed_ms",
                                                           static_cast<std::int64_t>(std::chrono::duration_cast<
                                                                                         std::chrono::milliseconds>(
                                                                                         now - graph_started)
                                                                                         .count())}});
                next_graph_log = now + std::chrono::seconds{5};
            }
            const std::size_t batch_count = std::min<std::size_t>(512U, frontier.size());
            std::vector<Address> active{frontier.begin(), frontier.begin() + static_cast<std::ptrdiff_t>(batch_count)};
            frontier.erase(frontier.begin(), frontier.begin() + static_cast<std::ptrdiff_t>(batch_count));
            for (const Address address : active)
                expanded.insert(address);
            if (expanded.size() > maximum_candidate_graph_instructions) {
                candidate.truncated = true;
                candidate.reached_component.assign(scheduled.begin(), scheduled.end());
                return candidate;
            }
            if (const auto cached = cache_graph_owners(context, active, owners, non_undefined_owners); !cached)
                return std::unexpected(cached.error());
            std::erase_if(active, [&](Address address) { return non_undefined_owners[address] ||
                                                               !graph_address_is_executable(context, address); });
            const auto active_shared_owned = shared_undefined_owner_addresses(active, owners, non_undefined_owners);
            const auto active_instructions =
                graph_instructions_at(context, active, staged_uncovered, staged_index_complete, read_stats,
                                      active_shared_owned);
            std::vector<Address> valid_active;
            valid_active.reserve(active_instructions.size());
            for (const auto& [address, instruction] : active_instructions) {
                static_cast<void>(instruction);
                valid_active.push_back(address);
                candidate.graph.incoming.try_emplace(address);
                candidate.graph.outgoing.try_emplace(address);
                candidate.instructions.insert_or_assign(address, instruction);
            }
            if (valid_active.empty())
                continue;
            if (read_stats != nullptr) {
                read_stats->shared_undefined_owner_instruction_count += static_cast<std::uint64_t>(
                    std::ranges::count_if(valid_active, [&](Address address) { return owners[address]; }));
            }

            const auto incoming = graph_flow_edges(context, valid_active, true);
            const auto outgoing = graph_flow_edges(context, valid_active, false);
            if (!incoming || !outgoing)
                return std::unexpected(!incoming ? incoming.error() : outgoing.error());
            const auto predecessors = graph_fallthrough_predecessors(
                context, valid_active, staged_uncovered, staged_index_complete, read_stats, active_shared_owned);
            std::vector<EdgeCandidate> edges;
            edges.reserve(incoming->size() + outgoing->size() + valid_active.size() * 2U);
            for (const auto& edge : *incoming) {
                if (std::ranges::binary_search(valid_active, edge.target))
                    edges.push_back({edge});
            }
            for (const auto& edge : *outgoing) {
                if (std::ranges::binary_search(valid_active, edge.source) &&
                    edge.kind != UndefinedFunctionEdgeKind::direct_call &&
                    edge.kind != UndefinedFunctionEdgeKind::indirect_call)
                    edges.push_back({edge});
            }
            for (const auto& [address, instruction] : active_instructions) {
                if (instruction.has_fallthrough && instruction.end != std::numeric_limits<Address>::max())
                    edges.push_back({UndefinedFunctionGraphEdge{address, instruction.end + 1U,
                                                                UndefinedFunctionEdgeKind::fallthrough}});
                const auto found = predecessors.find(address);
                if (found != predecessors.end())
                    for (const auto& predecessor : found->second)
                        edges.push_back({UndefinedFunctionGraphEdge{predecessor.address, address,
                                                                    UndefinedFunctionEdgeKind::fallthrough}});
            }

            std::vector<Address> endpoints;
            endpoints.reserve(edges.size() * 2U);
            for (const auto& candidate_edge : edges) {
                const auto& edge = candidate_edge.edge;
                endpoints.push_back(edge.source);
                endpoints.push_back(edge.target);
            }
            if (const auto cached = cache_graph_owners(context, endpoints, owners, non_undefined_owners); !cached)
                return std::unexpected(cached.error());
            const auto endpoint_shared_owned =
                shared_undefined_owner_addresses(endpoints, owners, non_undefined_owners);
            const auto endpoint_instructions =
                graph_instructions_at(context, endpoints, staged_uncovered, staged_index_complete, read_stats,
                                      endpoint_shared_owned);
            for (const auto& [address, instruction] : endpoint_instructions)
                candidate.instructions.insert_or_assign(address, instruction);
            for (const auto& candidate_edge : edges) {
                const auto& edge = candidate_edge.edge;
                const bool call = edge.kind == UndefinedFunctionEdgeKind::direct_call ||
                                  edge.kind == UndefinedFunctionEdgeKind::indirect_call;
                if (call) {
                    // Calls mark Model-M entries but are never traversed as part of either candidate body.
                    if (std::ranges::binary_search(valid_active, edge.target) && !owners[edge.target])
                        candidate.graph.add(edge);
                    continue;
                }
                if (non_undefined_owners[edge.source] || non_undefined_owners[edge.target] ||
                    !graph_address_is_executable(context, edge.source) ||
                    !graph_address_is_executable(context, edge.target) ||
                    !endpoint_instructions.contains(edge.source) || !endpoint_instructions.contains(edge.target))
                    continue;
                candidate.graph.add(edge);
                for (const Address adjacent : {edge.source, edge.target}) {
                    if (scheduled.insert(adjacent).second)
                        frontier.push_back(adjacent);
                }
                if (++edge_count > maximum_candidate_graph_edges) {
                    candidate.truncated = true;
                    candidate.reached_component.assign(scheduled.begin(), scheduled.end());
                    return candidate;
                }
            }
            if (candidate.instructions.size() > maximum_candidate_graph_instructions) {
                candidate.truncated = true;
                candidate.reached_component.assign(scheduled.begin(), scheduled.end());
                return candidate;
            }
            if (scheduled.size() > maximum_candidate_graph_instructions) {
                candidate.truncated = true;
                candidate.reached_component.assign(scheduled.begin(), scheduled.end());
                return candidate;
            }
        }
        return candidate;
    }

    /// Resolves a candidate with Ghidra's two entry models without yet checking references or mutating the snapshot.
    [[nodiscard]] static std::expected<std::optional<InferredFunctionPlan>, std::string> resolve_inferred_function(
        const AnalysisContext& context, Address target, const CandidateGraph& built, std::string provenance) {
        if (built.truncated)
            return std::optional<InferredFunctionPlan>{};
        auto entry = find_function_using_simple_block_model(built.graph, target);
        bool isolated{};
        if (!entry) {
            entry = find_function_using_isolated_block_model(built.graph, target);
            isolated = entry.has_value();
        }
        if (!entry || context.function_containing(*entry) != nullptr)
            return std::optional<InferredFunctionPlan>{};
        std::set<Address> entries;
        if (isolated)
            entries = undefined_function_detail::isolated_entries(built.graph, target);
        const auto body = collect_undefined_function_body(built.graph, *entry, entries);
        std::vector<AddressRange> ranges;
        std::vector<Address> body_instructions;
        for (const Address address : body) {
            const auto instruction = built.instructions.find(address);
            if (instruction == built.instructions.end())
                continue;
            body_instructions.push_back(address);
            if (ranges.empty() || ranges.back().end == std::numeric_limits<Address>::max() ||
                address > ranges.back().end + 1U) {
                ranges.push_back(AddressRange{address, instruction->second.end});
            } else {
                ranges.back().end = std::max(ranges.back().end, instruction->second.end);
            }
        }
        if (body_instructions.empty() || !std::ranges::binary_search(body_instructions, *entry) ||
            !std::ranges::binary_search(body_instructions, target))
            return std::optional<InferredFunctionPlan>{};
        return std::optional<InferredFunctionPlan>{InferredFunctionPlan{
            target, *entry, std::move(ranges), std::move(body_instructions), std::move(provenance)}};
    }

    /// Validates entry evidence and commits a bounded batch of already resolved plans.
    [[nodiscard]] static std::expected<void, std::string> commit_inferred_function_plans(
        AnalysisContext& context, std::vector<InferredFunctionPlan> plans, CancellationToken& cancellation,
        std::uint64_t& inferred, std::uint64_t& entry_reference_rejections) {
        constexpr std::size_t no_reference_query{std::numeric_limits<std::size_t>::max()};
        std::vector<std::size_t> reference_query_indices(plans.size(), no_reference_query);
        std::vector<Address> entries_to_check;
        entries_to_check.reserve(plans.size());
        if (context.options().undefined_function_require_entry_reference) {
            for (std::size_t index{}; index < plans.size(); ++index) {
                const InferredFunctionPlan& plan = plans[index];
                // Candidate discovery can seed a target from a reference that is not evidence for this exact entry
                // (for example, sequential flow). Recheck every model-selected entry, even when it equals the seed.
                reference_query_indices[index] = entries_to_check.size();
                entries_to_check.push_back(plan.entry);
            }
        }
        std::vector<std::uint8_t> entry_reference_flags;
        if (!entries_to_check.empty()) {
            const auto flags = undefined_function_entry_reference_flags(context, entries_to_check);
            if (!flags)
                return std::unexpected(flags.error());
            entry_reference_flags = std::move(*flags);
        }

        for (std::size_t index{}; index < plans.size(); ++index) {
            if (cancellation.is_cancelled())
                return {};
            InferredFunctionPlan& plan = plans[index];
            // Earlier plans in this batch may already have claimed this target or an overlapping body.
            if (context.function_containing(plan.target) != nullptr)
                continue;
            const std::size_t reference_index = reference_query_indices[index];
            if (reference_index != no_reference_query && entry_reference_flags[reference_index] == 0U) {
                ++entry_reference_rejections;
                context.report_function_candidate_decision(plan.entry, "Undefined Function Coverage", "rejected",
                                                           "selected_entry_has_no_qualifying_reference");
                continue;
            }
            context.report_function_candidate_decision(
                plan.entry, "Undefined Function Coverage", "accepted",
                reference_index == no_reference_query ? "entry_reference_filter_disabled"
                                                     : "selected_entry_has_qualifying_reference");
            if (context.create_project_coverage_function(plan.entry, std::move(plan.ranges),
                                                         std::move(plan.body_instructions),
                                                         std::move(plan.provenance), nullptr, true, true))
                ++inferred;
        }
        return {};
    }

    /// Resolves and commits a bounded candidate batch that shares one fully built control-flow component.
    [[nodiscard]] static std::expected<void, std::string> create_inferred_function_batch(
        AnalysisContext& context, std::span<const Address> targets, const CandidateGraph& built,
        std::string_view provenance, CancellationToken& cancellation, std::uint64_t& inferred,
        std::uint64_t& entry_reference_rejections) {
        if (targets.size() > inferred_function_reference_batch_size)
            return std::unexpected(std::string{"Undefined-function candidate batch exceeded its 32-entry bound"});
        std::vector<InferredFunctionPlan> plans;
        plans.reserve(targets.size());
        for (const Address target : targets) {
            if (cancellation.is_cancelled())
                return {};
            if (context.function_containing(target) != nullptr)
                continue;
            auto plan = resolve_inferred_function(context, target, built, std::string{provenance});
            if (!plan)
                return std::unexpected(plan.error());
            if (*plan)
                plans.push_back(std::move(**plan));
        }
        return commit_inferred_function_plans(context, std::move(plans), cancellation, inferred,
                                              entry_reference_rejections);
    }

    /// Resolves local-only candidates with individually bounded graphs and one batched entry-evidence lookup.
    [[nodiscard]] static std::expected<void, std::string> create_inferred_function_batch(
        AnalysisContext& context, std::span<const Address> targets, std::string_view provenance,
        CancellationToken& cancellation, std::uint64_t& inferred, std::uint64_t& entry_reference_rejections) {
        if (targets.size() > inferred_function_reference_batch_size)
            return std::unexpected(std::string{"Undefined-function candidate batch exceeded its 32-entry bound"});
        std::vector<InferredFunctionPlan> plans;
        plans.reserve(targets.size());
        for (const Address target : targets) {
            if (cancellation.is_cancelled())
                return {};
            if (context.function_containing(target) != nullptr)
                continue;
            auto built = build_candidate_graph(context, target, cancellation);
            if (!built) {
                if (cancellation.is_cancelled())
                    return {};
                return std::unexpected(built.error());
            }
            if (built->truncated)
                continue;
            auto plan = resolve_inferred_function(context, target, *built, std::string{provenance});
            if (!plan)
                return std::unexpected(plan.error());
            if (*plan)
                plans.push_back(std::move(**plan));
        }
        return commit_inferred_function_plans(context, std::move(plans), cancellation, inferred,
                                              entry_reference_rejections);
    }

    /// Creates reference-backed CFG bodies first, then contiguous fallthrough bodies for residual decoded code.
    /// @param context Mutable analysis state used to test ownership and create undefined-function snapshots.
    /// @param cancellation Scheduler token checked during both linear scans and candidate creation.
    /// @param inferred Number of candidates created from indirect-flow or code-pointer evidence.
    /// @param fallback Number of residual coverage owners created without semantic entry evidence.
    /// @param failed_creations Number of owners that could not be created for an uncovered instruction.
    /// @return Executable instruction and final uncovered counts from a linear address-ordered reconciliation.
    [[nodiscard]] static CoverageCounts materialize_uncovered(AnalysisContext& context,
                                                               CancellationToken& cancellation,
                                                               std::uint64_t& inferred,
                                                               std::uint64_t& fallback,
                                                               std::uint64_t& failed_creations,
                                                               std::uint64_t& entry_reference_rejections) {
        std::vector<Address> candidates;
        // At the planning baseline this holds at most one compact address for each relevant reference (500,000 rows,
        // roughly 4 MiB), rather than copying instruction records or building an instruction-to-owner hash table.
        candidates.reserve(std::min<std::size_t>(context.references().size(), 500'000U));
        for (const Reference& reference : context.references()) {
            if (cancellation.is_cancelled())
                return {};
            const bool indirect_target = reference.kind == ReferenceKind::computed_call ||
                                         reference.kind == ReferenceKind::computed_jump;
            const bool code_pointer = reference.kind == ReferenceKind::data &&
                                      !context.image().is_executable(reference.source);
            if ((!indirect_target && !code_pointer) ||
                !context.image().is_executable(reference.target) ||
                !context.instructions().contains(reference.target) ||
                context.function_containing(reference.target) != nullptr)
                continue;
            candidates.push_back(reference.target);
        }
        std::ranges::sort(candidates);
        candidates.erase(std::unique(candidates.begin(), candidates.end()), candidates.end());
        for (std::size_t base{}; base < candidates.size(); base += 512U) {
            if (cancellation.is_cancelled())
                return {};
            const std::size_t count = std::min<std::size_t>(512U, candidates.size() - base);
            const std::span<const Address> batch{candidates.data() + base, count};
            const auto persisted_owners = persisted_owner_flags(context, batch);
            std::vector<Address> available_candidates;
            available_candidates.reserve(count);
            for (std::size_t index{}; index < count; ++index) {
                if (cancellation.is_cancelled())
                    return {};
                const Address candidate = batch[index];
                if (persisted_owners[index] != 0U || context.function_containing(candidate) != nullptr)
                    continue;
                available_candidates.push_back(candidate);
            }
            for (std::size_t candidate_base{}; candidate_base < available_candidates.size();
                 candidate_base += inferred_function_reference_batch_size) {
                const std::size_t candidate_count = std::min(inferred_function_reference_batch_size,
                                                             available_candidates.size() - candidate_base);
                const auto created = create_inferred_function_batch(
                    context, std::span<const Address>{available_candidates.data() + candidate_base, candidate_count},
                    "inferred", cancellation, inferred, entry_reference_rejections);
                if (!created)
                    throw std::runtime_error("Undefined-function entry-reference query failed: " + created.error());
            }
        }

        std::vector<Address> instruction_addresses;
        instruction_addresses.reserve(512U);
        auto instruction = context.instructions().begin();
        constexpr Address maximum_fallback_body_bytes{64U * 1024U};
        Address pending_start{};
        Address pending_end{};
        std::optional<Address> pending_fallthrough;
        std::vector<Address> pending_instruction_starts;
        const auto flush_pending = [&] {
            if (pending_instruction_starts.empty() || cancellation.is_cancelled())
                return;
            const bool has_entry_reference = std::ranges::binary_search(candidates, pending_start);
            if (context.options().undefined_function_require_entry_reference && !has_entry_reference) {
                ++entry_reference_rejections;
                if (pending_start == 0x14000B6DFU) {
                    telemetry::Span provenance_span{"analyzer.undefined_function_coverage.diagnosed_fallback",
                                                    telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                                    "analyzer"};
                    provenance_span.attribute("recode.analysis.function_entry", std::string{"0x14000B6DF"});
                    provenance_span.attribute("recode.analysis.function_provenance", "coverage-fallback");
                    provenance_span.attribute("recode.analysis.function_instruction_count",
                                              static_cast<std::int64_t>(pending_instruction_starts.size()));
                    provenance_span.attribute("recode.analysis.function_entry_reference_present", false);
                    provenance_span.attribute("recode.analysis.undefined_function.require_entry_reference", true);
                    provenance_span.result("rejected_missing_entry_reference");
                }
                pending_instruction_starts.clear();
                pending_fallthrough.reset();
                return;
            }
            if (pending_start == 0x14000B6DFU) {
                telemetry::Span provenance_span{"analyzer.undefined_function_coverage.diagnosed_fallback",
                                                telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                                "analyzer"};
                provenance_span.attribute("recode.analysis.function_entry", std::string{"0x14000B6DF"});
                provenance_span.attribute("recode.analysis.function_provenance", "coverage-fallback");
                provenance_span.attribute("recode.analysis.function_instruction_count",
                                          static_cast<std::int64_t>(pending_instruction_starts.size()));
                provenance_span.attribute("recode.analysis.function_body_end",
                                          static_cast<std::int64_t>(pending_end));
                provenance_span.attribute("recode.analysis.function_entry_reference_present", has_entry_reference);
                provenance_span.attribute("recode.analysis.undefined_function.require_entry_reference",
                                          context.options().undefined_function_require_entry_reference);
                provenance_span.attribute("recode.analysis.function_undefined", true);
                provenance_span.result("creation_attempted");
            }
            if (context.create_project_coverage_function(
                    pending_start, std::vector<AddressRange>{{pending_start, pending_end}},
                    pending_instruction_starts, "coverage-fallback", nullptr, true)) {
                ++fallback;
            } else {
                ++failed_creations;
            }
            pending_instruction_starts.clear();
            pending_fallthrough.reset();
        };
        while (instruction != context.instructions().end()) {
            if (cancellation.is_cancelled())
                return {};
            instruction_addresses.clear();
            for (; instruction != context.instructions().end() && instruction_addresses.size() < 512U; ++instruction)
                instruction_addresses.push_back(instruction->first);
            const auto persisted_owners = persisted_owner_flags(context, instruction_addresses);
            for (std::size_t index{}; index < instruction_addresses.size(); ++index) {
                if (cancellation.is_cancelled())
                    return {};
                const Address address = instruction_addresses[index];
                const auto record = context.instructions().find(address);
                if (persisted_owners[index] != 0U || !context.image().is_executable(address) ||
                    context.function_containing(address) != nullptr || record == context.instructions().end()) {
                    flush_pending();
                    continue;
                }
                const auto length = record->second.instruction.length;
                if (length == 0U || static_cast<Address>(length - 1U) >
                                        std::numeric_limits<Address>::max() - address) {
                    flush_pending();
                    ++failed_creations;
                    continue;
                }
                const Address instruction_end = address + static_cast<Address>(length - 1U);
                const bool adjacent = !pending_instruction_starts.empty() &&
                                      pending_end != std::numeric_limits<Address>::max() &&
                                      address == pending_end + 1U && pending_fallthrough == address;
                const bool exceeds_limit = !pending_instruction_starts.empty() &&
                    (instruction_end < pending_start || instruction_end - pending_start >= maximum_fallback_body_bytes);
                if (!pending_instruction_starts.empty() && (!adjacent || exceeds_limit))
                    flush_pending();
                if (pending_instruction_starts.empty())
                    pending_start = address;
                pending_end = instruction_end;
                pending_instruction_starts.push_back(address);
                const bool has_fallthrough = record->second.instruction.flow.has_fallthrough &&
                    instruction_end != std::numeric_limits<Address>::max();
                pending_fallthrough = has_fallthrough ? std::optional<Address>{instruction_end + 1U} : std::nullopt;
                if (!pending_fallthrough)
                    flush_pending();
            }
        }
        flush_pending();

        CoverageCounts counts;
        instruction = context.instructions().begin();
        while (instruction != context.instructions().end()) {
            if (cancellation.is_cancelled())
                return {};
            instruction_addresses.clear();
            for (; instruction != context.instructions().end() && instruction_addresses.size() < 512U; ++instruction)
                instruction_addresses.push_back(instruction->first);
            const auto persisted_owners = persisted_owner_flags(context, instruction_addresses);
            for (std::size_t index{}; index < instruction_addresses.size(); ++index) {
                if (cancellation.is_cancelled())
                    return {};
                const Address address = instruction_addresses[index];
                if (!context.image().is_executable(address))
                    continue;
                ++counts.executable_instructions;
                if (persisted_owners[index] == 0U && context.function_containing(address) == nullptr)
                    ++counts.uncovered_after;
            }
        }
        return counts;
    }
};

} // namespace recode::analyzer
