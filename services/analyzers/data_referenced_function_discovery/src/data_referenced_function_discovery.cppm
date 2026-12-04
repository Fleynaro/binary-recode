// Module purpose: Promotes code pointers from non-executable memory into low-confidence function entries using the
// shared analyzer-context function-creation path for instruction validation, CFG construction, and body ownership.
export module analyzer_data_referenced_function_discovery;

import analyzer;
import recode.observability.telemetry;
import std;

export namespace recode::analyzer {

/// Discovers unowned executable code referenced by pointers stored outside executable segments.
class DataReferencedFunctionDiscoveryAnalyzer final : public Analyzer {
public:
    /// Runs after reference, data-reference, and function-start analyzers, before residual coverage reconciliation.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        AnalyzerDescriptor metadata{"Data Referenced Function Discovery", 899,
                                    {EventKind::memory_added, EventKind::code_added, EventKind::reference_added}, {}};
        metadata.initial_reanalysis_event = EventKind::reference_added;
        return metadata;
    }

    /// Finds data references into unowned executable memory and delegates body creation to AnalysisContext.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override {
        namespace telemetry = recode::observability::telemetry;
        telemetry::Span span{"analyzer.data_referenced_function_discovery", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analyzer"};
        span.attribute("recode.analyzer.event_count", static_cast<std::int64_t>(events.size()));
        span.attribute("recode.analyzer.enabled", context.options().data_referenced_function_discovery);
        if (!context.options().data_referenced_function_discovery) {
            span.result("disabled");
            return;
        }

        // Keep only a fixed-size candidate window resident while the project reference table is streamed. A large
        // binary may have hundreds of thousands of references; this analyzer must not retain a second whole-project
        // target set in RAM just to deduplicate them.
        constexpr std::size_t candidate_batch_limit{512U};
        std::vector<Address> candidate_batch;
        candidate_batch.reserve(candidate_batch_limit);
        std::unordered_set<Address> candidate_batch_members;
        candidate_batch_members.reserve(candidate_batch_limit);
        std::uint64_t local_references_examined{};
        std::uint64_t project_references_examined{};
        std::uint64_t non_executable_sources{};
        std::uint64_t executable_targets{};
        std::uint64_t candidate_target_sightings{};
        std::uint64_t candidate_batches_flushed{};
        std::uint64_t owned_targets{};
        std::uint64_t functions_created{};
        std::uint64_t creation_rejections{};

        const auto flush_candidate_batch = [&]() {
            if (candidate_batch.empty() || cancellation.is_cancelled())
                return;

            ++candidate_batches_flushed;
            const std::span<const Address> batch{candidate_batch};
            const auto owners = context.project_function_owner_flags(batch);
            if (!owners || owners->size() != batch.size()) {
                const std::string error = owners ? "project owner query returned a misaligned batch" : owners.error();
                span.fail("Could not validate candidate function ownership: " + error);
                throw std::runtime_error("Data-referenced function ownership query failed: " + error);
            }
            for (std::size_t index{}; index < batch.size(); ++index) {
                const Address entry = batch[index];
                if ((*owners)[index] != 0U || context.function_containing(entry) != nullptr) {
                    ++owned_targets;
                    continue;
                }
                // create_function owns all decoding, CFG/body construction, overlap policy, and mutation events.
                // The final flag and stable provenance keep this candidate distinguishable from ordinary functions.
                if (context.create_function(entry, {}, "Data Referenced Function Discovery", 0U, 0U, {},
                                            SymbolSource::default_source,
                                            "undefined_function_data_referenced", true))
                    ++functions_created;
                else
                    ++creation_rejections;
            }
            candidate_batch.clear();
            candidate_batch_members.clear();
        };

        const auto add_candidate = [&](Address source, Address target) {
            if (source == target || !context.image().is_mapped(source) || context.image().is_executable(source) ||
                !context.image().is_executable(target))
                return;
            ++non_executable_sources;
            ++executable_targets;
            if (context.function_containing(target) != nullptr) {
                ++owned_targets;
                return;
            }
            ++candidate_target_sightings;
            if (candidate_batch_members.insert(target).second) {
                candidate_batch.push_back(target);
                if (candidate_batch.size() == candidate_batch_limit)
                    flush_candidate_batch();
            }
        };

        // The current context contains references produced earlier in this run. Keep these as an overlay over the
        // pinned project query. Creation may append references, so scan only the original prefix by index and copy
        // each row before a full candidate batch can trigger mutations.
        const std::size_t initial_local_reference_count = context.references().size();
        for (std::size_t index{}; index < initial_local_reference_count; ++index) {
            if (cancellation.is_cancelled()) {
                span.result("cancelled");
                return;
            }
            const Reference reference = context.references()[index];
            ++local_references_examined;
            if (reference.kind == ReferenceKind::data)
                add_candidate(reference.source, reference.target);
        }
        flush_candidate_batch();

        const auto& project_source = context.project_model_read_source();
        const bool can_scan_project_references = context.project_query() != nullptr ||
                                                 (project_source && project_source->visit_memory_reference_batches);
        if (can_scan_project_references) {
            const auto scanned = context.visit_project_memory_reference_batches(
                [&](std::span<const recode::core::Reference> references) -> std::expected<void, std::string> {
                    for (const auto& reference : references) {
                        if (cancellation.is_cancelled())
                            return {};
                        ++project_references_examined;
                        if (reference.kind != recode::core::ReferenceKind::data || !reference.target ||
                            reference.source.space.name() != "ram" || reference.target->space.name() != "ram")
                            continue;
                        add_candidate(reference.source.offset, reference.target->offset);
                    }
                    return {};
                });
            if (!scanned) {
                span.fail("Could not enumerate persisted memory references: " + scanned.error());
                throw std::runtime_error("Data-referenced function discovery query failed: " + scanned.error());
            }
        }

        flush_candidate_batch();
        if (cancellation.is_cancelled()) {
            span.result("cancelled");
            return;
        }

        span.attribute("recode.analyzer.local_references_examined", static_cast<std::int64_t>(local_references_examined));
        span.attribute("recode.analyzer.project_references_examined",
                       static_cast<std::int64_t>(project_references_examined));
        span.attribute("recode.analyzer.non_executable_source_candidates",
                       static_cast<std::int64_t>(non_executable_sources));
        span.attribute("recode.analyzer.executable_target_candidates", static_cast<std::int64_t>(executable_targets));
        span.attribute("recode.analyzer.candidate_target_sightings",
                       static_cast<std::int64_t>(candidate_target_sightings));
        span.attribute("recode.analyzer.candidate_batches_flushed",
                       static_cast<std::int64_t>(candidate_batches_flushed));
        span.attribute("recode.analyzer.candidate_batch_limit", static_cast<std::int64_t>(candidate_batch_limit));
        span.attribute("recode.analyzer.owned_target_count", static_cast<std::int64_t>(owned_targets));
        span.attribute("recode.analyzer.functions_created", static_cast<std::int64_t>(functions_created));
        span.attribute("recode.analyzer.creation_rejections", static_cast<std::int64_t>(creation_rejections));
        span.attribute("recode.analyzer.project_reference_scan", can_scan_project_references);
        span.result(functions_created == 0U ? "no_new_functions" : "functions_created");
    }
};

} // namespace recode::analyzer
