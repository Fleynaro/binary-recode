module recode.runtime.rpc.backend_service;

import std;

namespace recode::runtime::rpc {

void BackendService::refresh_model() {
    telemetry::Span span{"rpc.backend.refresh_model", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "project"};
    query_state_.project_query.reset();
    function_snapshot_cache_.clear();
    query_state_.instructions.clear();
    query_state_.function_instruction_indices.clear();
    query_state_.instruction_pcode_cache.clear();
    query_state_.instruction_pcode_cache_order.clear();
    query_state_.functions.clear();
    query_state_.symbols.clear();
    query_state_.addressable_symbol_count = 0U;
    query_state_.listing_rows.clear();
    query_state_.listing_unknown_spans.clear();
    query_state_.project_function_count = 0U;
    if (!project_state_.facade) {
        span.result("no_project");
        return;
    }

    // Keep only a fixed-size function working set. Listing rows, instructions, and symbols are fetched from their
    // SQLite/chunk indexes by the request that needs them; opening a project never hydrates those catalogs.
    // A small bounded cache covers the common integration and medium-project cases without scaling with project size.
    using EnumerationKind = core::contracts::ProjectModelEnumerationKind;
    constexpr auto revision_retry_delay{std::chrono::milliseconds{5}};
    constexpr auto revision_retry_limit{std::chrono::milliseconds{1000}};
    const auto revision_retry_deadline = std::chrono::steady_clock::now() + revision_retry_limit;
    std::size_t revision_retry_count{};
    while (true) {
        const auto live_query = project_state_.facade->query();
        if (!live_query) {
            span.result("query_unavailable");
            return;
        }
        const auto query = live_query->pinned_snapshot();
        if (!query) {
            span.result("snapshot_unavailable");
            return;
        }
        const auto function_page = query->project_model_enumeration_page(
            core::contracts::ProjectModelEnumeration{EnumerationKind::functions}, 0U, function_working_set_page_size_);
        if (!function_page) {
            // SQLite persists a committed event before its matching in-memory model revision is published. A pinned
            // working-set read can therefore observe the short handoff window; recapture the facade snapshot and
            // retry only this documented revision mismatch, with a bounded delay and without widening the query.
            const bool revision_mismatch = function_page.error().message.find("different revisions") !=
                                           std::string::npos;
            if (revision_mismatch && std::chrono::steady_clock::now() < revision_retry_deadline) {
                ++revision_retry_count;
                std::this_thread::sleep_for(revision_retry_delay);
                continue;
            }
            throw std::runtime_error("Unable to load the bounded function working set: " + function_page.error().message);
        }
        if (const auto valid = core::contracts::validate_project_model_enumeration_page(
                *function_page, EnumerationKind::functions, 0U, function_working_set_page_size_);
            !valid)
            throw std::runtime_error("Function working-set page is invalid: " + valid.error().message);
        auto* functions = std::get_if<std::vector<core::FunctionSnapshot>>(&function_page->rows);
        if (functions == nullptr)
            throw std::runtime_error("Function working-set query returned the wrong row family");
        query_state_.project_query = live_query;
        query_state_.project_function_count = function_page->total_count;
        query_state_.functions = std::move(*functions);
        break;
    }
    span.attribute("recode.project.revision_mismatch_retry_count", static_cast<std::int64_t>(revision_retry_count));
    for (auto& function : query_state_.functions)
        apply_function_source_overlays(function);

    // Mapped-memory rows are resolved through the SQLite address index on demand; opening a project must not hydrate
    // the complete region collection into the RPC working set.
    query_state_.memory_regions.clear();

    source_state_.repository.clear_artifacts();
    source_state_.recovered_function_signatures.clear();
    source_state_.materialized_function_ids.clear();
    source_state_.repository.clear_generated_global_symbols();
    query_state_.image_id = "image." + project_state_.descriptor.id;
    listing_state_.listing_version = query_state_.project_query->current_revision().value;
    span.attribute("recode.project.function_count", static_cast<std::int64_t>(query_state_.project_function_count));
    span.attribute("recode.project.function_working_set_count",
                   static_cast<std::int64_t>(query_state_.functions.size()));
    span.attribute("recode.project.function_working_set_limit",
                   static_cast<std::int64_t>(function_working_set_page_size_));
    span.attribute("recode.project.instruction_snapshot_loaded_count", std::int64_t{0});
    span.attribute("recode.project.symbol_snapshot_loaded_count", std::int64_t{0});
    span.attribute("recode.listing.row_snapshot_loaded_count", std::int64_t{0});
    span.attribute("recode.listing.unknown_span_snapshot_loaded_count", std::int64_t{0});
    span.result("bounded_query_ready");
}

} // namespace recode::runtime::rpc
