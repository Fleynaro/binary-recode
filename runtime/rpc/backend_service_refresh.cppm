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
    query_state_.project_query = live_query;

    // Keep only a fixed-size function working set. Listing rows, instructions, and symbols are fetched from their
    // SQLite/chunk indexes by the request that needs them; opening a project never hydrates those catalogs.
    // A small bounded cache covers the common integration and medium-project cases without scaling with project size.
    constexpr std::size_t function_cache_page_size{512U};
    using EnumerationKind = core::contracts::ProjectModelEnumerationKind;
    const auto function_page = query->project_model_enumeration_page(
        core::contracts::ProjectModelEnumeration{EnumerationKind::functions}, 0U, function_cache_page_size);
    if (!function_page)
        throw std::runtime_error("Unable to load the bounded function working set: " + function_page.error().message);
    if (const auto valid = core::contracts::validate_project_model_enumeration_page(
            *function_page, EnumerationKind::functions, 0U, function_cache_page_size);
        !valid)
        throw std::runtime_error("Function working-set page is invalid: " + valid.error().message);
    auto* functions = std::get_if<std::vector<core::FunctionSnapshot>>(&function_page->rows);
    if (functions == nullptr)
        throw std::runtime_error("Function working-set query returned the wrong row family");
    query_state_.project_function_count = function_page->total_count;
    query_state_.functions = std::move(*functions);
    for (auto& function : query_state_.functions)
        apply_function_source_overlays(function);

    // PE section metadata is explicitly bounded by the PE section-count field and supports non-Listing services.
    // The Listing itself reads section headers and image extents through its bounded SQLite callbacks.
    query_state_.memory_regions = query->memory_regions();
    std::erase_if(query_state_.memory_regions,
                  [](const core::MemoryRegion& region) { return region.provenance != "pe_loader"; });
    std::ranges::sort(query_state_.memory_regions,
                      [](const auto& left, const auto& right) { return left.range.start < right.range.start; });

    source_state_.repository.clear_artifacts();
    source_state_.recovered_function_signatures.clear();
    source_state_.materialized_function_ids.clear();
    source_state_.repository.clear_generated_global_symbols();
    query_state_.image_id = "image." + project_state_.descriptor.id;
    listing_state_.listing_version = query->current_revision().value;
    span.attribute("recode.project.function_count", static_cast<std::int64_t>(query_state_.project_function_count));
    span.attribute("recode.project.function_working_set_count",
                   static_cast<std::int64_t>(query_state_.functions.size()));
    span.attribute("recode.project.function_working_set_limit",
                   static_cast<std::int64_t>(function_cache_page_size));
    span.attribute("recode.project.instruction_snapshot_loaded_count", std::int64_t{0});
    span.attribute("recode.project.symbol_snapshot_loaded_count", std::int64_t{0});
    span.attribute("recode.project.memory_region_count", static_cast<std::int64_t>(query_state_.memory_regions.size()));
    span.attribute("recode.listing.row_snapshot_loaded_count", std::int64_t{0});
    span.attribute("recode.listing.unknown_span_snapshot_loaded_count", std::int64_t{0});
    span.result("bounded_query_ready");
}

} // namespace recode::runtime::rpc
