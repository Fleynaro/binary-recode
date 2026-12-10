// Module purpose: Loads one exact Global DFG graph selected by a sealed, active generation and returns a scoped body lease.
export module recode.runtime.program_analysis.graph_repository;

import std;
import recode.core;
import recode.core.contracts.global_dfg;
import recode.observability.telemetry;
import recode.runtime.program_analysis.analysis_catalog;
import recode.runtime.program_analysis.object_body_store;

export namespace recode::runtime::program_analysis {

namespace core = recode::core;
namespace contracts = recode::core::contracts;
namespace telemetry = recode::observability::telemetry;

/// Parses the canonical stable function identity used in the generation membership primary key.
[[nodiscard]] inline std::optional<core::FunctionKey> parse_stable_function_key(std::string_view key);

/// Resolves a selected graph from the active immutable DFG generation and pins only that graph body for the caller.
/// The project revision and graph revision are both checked so a UI cannot silently mix a stale catalog row with a
/// newer project function body. The existing Global DFG service remains the only graph builder and traversal engine.
/// @param catalog Indexed durable DFG generation catalog.
/// @param body_store Checked ObjectStore-backed canonical Low P-code body repository.
/// @param service Existing Global DFG service that owns graph caches and interprocedural indexes.
/// @param generation_id Generation identity supplied by the caller's graph-view request.
/// @param function_key Canonical stable function key stored in generation membership.
/// @param current_project_revision Current source projection revision observed by the owning ProjectSession.
/// @return A move-only graph lease whose lifetime bounds this request's graph-body pin.
/// @errors Returns conflict when the selected generation or project revision is stale, resource_unavailable for an
///         external/unavailable body, or the underlying checked-store/build/lease diagnostic.
[[nodiscard]] inline core::Result<contracts::GlobalDfgLocalGraphLease> lease_active_dfg_function(
    const ProgramAnalysisCatalog& catalog, const contracts::IGlobalDfgFunctionBodyStore& body_store,
    contracts::IGlobalDataFlowService& service, std::string_view generation_id,
    std::string_view function_key, std::uint64_t current_project_revision) {
    telemetry::Span span{"program_analysis.graph_repository.lease_function", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "program_analysis"};
    span.attribute("recode.program_analysis.dfg_generation.id", std::string{generation_id});
    span.attribute("recode.program_analysis.function.key_bytes", static_cast<std::int64_t>(function_key.size()));
    const auto active = catalog.active_dfg_generation();
    if (!active) {
        span.fail(active.error(), "read_active_generation");
        return std::unexpected(active.error());
    }
    if (!active->has_value() || active->value().generation_id != generation_id ||
        active->value().source_revision != current_project_revision) {
        auto error = core::Error::make(core::DiagnosticCode::conflict,
                                       "Selected Global DFG generation is not the current published project generation");
        span.fail(error, "validate_generation_pin");
        return std::unexpected(std::move(error));
    }
    const auto membership = catalog.dfg_generation_function(generation_id, function_key);
    if (!membership) {
        span.fail(membership.error(), "read_generation_membership");
        return std::unexpected(membership.error());
    }
    if (membership->availability != DfgFunctionAvailability::built) {
        auto error = core::Error::make(
            core::DiagnosticCode::resource_unavailable,
            "Selected function has no body-backed graph in this DFG generation",
            membership->frontier_reason.empty() ? "Select a function whose generation membership is marked built."
                                                : membership->frontier_reason);
        span.attribute("recode.program_analysis.function.availability",
                       membership->availability == DfgFunctionAvailability::external ? "external" : "unavailable");
        span.fail(error, "function_body_not_built");
        return std::unexpected(std::move(error));
    }

    const auto parsed_key = parse_stable_function_key(function_key);
    if (!parsed_key) {
        auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                       "DFG generation contains a malformed canonical function key");
        span.fail(error, "parse_function_key");
        return std::unexpected(std::move(error));
    }
    auto graph = service.get_local_graph(*parsed_key, membership->graph_revision);
    if (!graph) {
        const GlobalDfgFunctionBodyCatalogEntry body{
            membership->function_key,
            {membership->body_locator, membership->graph_revision, membership->source_body_revision}};
        const auto restored = restore_global_dfg_function_body(body_store, service, body);
        if (!restored) {
            span.fail(restored.error(), "restore_selected_function_body");
            return std::unexpected(restored.error());
        }
        if ((*restored)->graph_version != membership->graph_revision || (*restored)->function != *parsed_key) {
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Restored local graph does not match the selected generation membership");
            span.fail(error, "validate_restored_graph_revision");
            return std::unexpected(std::move(error));
        }
        graph = *restored;
        span.attribute("recode.program_analysis.graph_repository.cold_restore", true);
    } else {
        span.attribute("recode.program_analysis.graph_repository.cold_restore", false);
    }
    if (!*graph || (*graph)->function != *parsed_key || (*graph)->graph_version != membership->graph_revision) {
        auto error = core::Error::make(core::DiagnosticCode::conflict,
                                       "Resident local graph does not match the selected generation membership");
        span.fail(error, "validate_resident_graph_revision");
        return std::unexpected(std::move(error));
    }
    auto lease = service.lease_local_graph(*parsed_key, membership->graph_revision);
    if (!lease) {
        span.fail(lease.error(), "acquire_graph_lease");
        return std::unexpected(lease.error());
    }
    span.attribute("recode.program_analysis.graph_repository.graph_revision",
                   static_cast<std::int64_t>(membership->graph_revision));
    span.attribute("recode.program_analysis.graph_repository.operation_count",
                   static_cast<std::int64_t>((*lease)->operations.size()));
    span.attribute("recode.program_analysis.graph_repository.value_count",
                   static_cast<std::int64_t>((*lease)->values.size()));
    span.result("leased");
    return std::move(*lease);
}

/// Parses the canonical `<entity>@<space>:<decimal-offset>` identity used as a stable catalog key.
/// @param key Durable function identity from an immutable generation membership row.
/// @return Typed function key when every delimiter and numeric byte is valid.
[[nodiscard]] inline std::optional<core::FunctionKey> parse_stable_function_key(std::string_view key) {
    const auto at = key.rfind('@');
    const auto colon = key.rfind(':');
    if (at == std::string_view::npos || colon == std::string_view::npos || at == 0U || colon <= at + 1U ||
        colon + 1U >= key.size())
        return std::nullopt;
    std::uint64_t offset{};
    const auto first = key.data() + colon + 1U;
    const auto last = key.data() + key.size();
    const auto [parsed_end, error] = std::from_chars(first, last, offset);
    if (error != std::errc{} || parsed_end != last)
        return std::nullopt;
    return core::FunctionKey{core::EntityId{std::string{key.substr(0U, at)}},
                             core::Address{core::AddressSpaceId{std::string{key.substr(at + 1U, colon - at - 1U)}},
                                            offset}};
}

} // namespace recode::runtime::program_analysis
