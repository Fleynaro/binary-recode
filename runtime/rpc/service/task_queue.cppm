// Module purpose: This module exposes bounded durable task-queue status and task-history reads over the project sidecar.
// Dependency-index entities and coverage are owned by the separate decompilation-index RPC service.
export module recode.runtime.rpc.service.task_queue;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.program_analysis.analysis_catalog;
import recode.runtime.task_queue.sqlite_store;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.program_analysis.graph_page_codec;
import recode.observability.telemetry;
import std;

export namespace recode::runtime::rpc::service {

namespace core = recode::core;
namespace api = recode::runtime::api;
namespace task_queue = recode::runtime::task_queue;
namespace program_analysis = recode::runtime::program_analysis;
namespace telemetry = recode::observability::telemetry;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;
using recode::runtime::rpc::RpcError;

/// Creates a project-local opaque owner token for one persistent value-flow continuation lease.
[[nodiscard]] inline std::string new_analysis_cursor_pin_owner(std::string_view generation_id) {
    static std::atomic<std::uint64_t> sequence{1U};
    const auto tick = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto nonce = std::string{generation_id} + ":" + std::to_string(tick) + ":" +
                       std::to_string(sequence.fetch_add(1U, std::memory_order_relaxed));
    return "rpc-" + core::sha256_digest_hex(nonce);
}

/// Owns the RPC projection for durable task-lane status and bounded task history.
class TaskQueueRpcService final {
public:
    /// Binds one active project facade for the lifetime of the current serialized RPC request.
    /// @param facade Project facade that owns durable task state, or null when no project is open.
    explicit TaskQueueRpcService(std::shared_ptr<api::ProjectFacade> facade) : facade_(std::move(facade)) {}

    /// Returns aggregate queue state without materializing task rows.
    /// @param params JSON-RPC parameter object; reserved for forward-compatible optional filters.
    /// @return Counts for each durable queue state.
    /// @throws RpcError when no project is open or durable state cannot be read.
    [[nodiscard]] JsonValue status(const JsonValue& params) const {
        static_cast<void>(params);
        const auto facade = require_facade();
        telemetry::Span span{"rpc.task_queue.status", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto counts = facade->runtime_task_counts();
        if (!counts)
            throw RpcError{-32000, counts.error().message};
        const auto configuration = facade->runtime_task_configuration();
        if (!configuration)
            throw RpcError{-32000, configuration.error().message};
        const auto backfill = facade->runtime_dependency_backfill_progress();
        if (!backfill)
            throw RpcError{-32000, backfill.error().message};
        const auto work = facade->runtime_decompilation_work_summary();
        if (!work)
            throw RpcError{-32000, work.error().message};
        const auto all_task = facade->runtime_decompile_all_task();
        if (!all_task)
            throw RpcError{-32000, all_task.error().message};
        const auto live_query = facade->query();
        const auto project_revision = live_query ? live_query->current_revision().value : 0U;
        JsonValue backfill_status = object({{"registryInitialized", false},
                                            {"enumerationComplete", false},
                                            {"projectRevision", std::int64_t{0}},
                                            {"totalFunctions", std::int64_t{0}},
                                            {"cursorFunctionId", ""},
                                            {"leaseActive", false}});
        if (backfill->has_value()) {
            const auto& progress = backfill->value();
            auto cursor_function_id = progress.cursor_function_identity;
            if (cursor_function_id.size() > 256U)
                cursor_function_id.resize(256U);
            backfill_status = object({{"registryInitialized", progress.registry_initialized},
                                      {"enumerationComplete", progress.enumeration_complete},
                                      {"projectRevision", bounded_count(progress.project_revision)},
                                      {"totalFunctions", bounded_count(progress.total_functions)},
                                      {"cursorFunctionId", std::move(cursor_function_id)},
                                      {"leaseActive", progress.lease_active}});
        }
        const bool work_ready = backfill->has_value() && backfill->value().enumeration_complete &&
                                backfill->value().project_revision == project_revision &&
                                work->indexed_revision == project_revision &&
                                work->eligible_functions == backfill->value().total_functions;
        JsonValue project_task = nullptr;
        if (all_task->has_value()) {
            const auto& task = all_task->value();
            project_task = object({{"taskId", task.task_id},
                                    {"status", task.status},
                                    {"paused", task.paused || task.pause_requested},
                                    {"progressCompleted", bounded_count(task.progress_completed)},
                                    {"progressTotal", bounded_count(task.progress_total)},
                                    {"activeRunId", task.active_run_id},
                                    {"currentRunId", task.current_run_id}});
        }
        span.attribute("recode.task_queue.pending_count", static_cast<std::int64_t>(counts->pending));
        span.attribute("recode.task_queue.running_count", static_cast<std::int64_t>(counts->running));
        span.attribute("recode.task_queue.concurrency_limit",
                       static_cast<std::int64_t>(configuration->concurrency_limit));
        span.attribute("recode.backfill.enumeration_complete",
                       backfill_status.at("enumerationComplete").boolean());
        span.attribute("recode.backfill.total_functions",
                       backfill_status.at("totalFunctions").integer());
        span.result("ok");
        return object({{"queue", "decompilation"},
                       {"enabled", configuration->enabled},
                       {"concurrencyLimit", static_cast<std::int64_t>(configuration->concurrency_limit)},
                       {"activeWorkers", bounded_count(counts->active_workers)},
                       {"queueRevision", bounded_count(counts->revision)},
                       {"backfill", std::move(backfill_status)},
                       {"decompilationWork", object({{"ready", work_ready},
                                                      {"eligibleFunctions", bounded_count(work->eligible_functions)},
                                                      {"pendingFunctions", bounded_count(work->pending_functions)},
                                                      {"indexedRevision", bounded_count(work->indexed_revision)},
                                                      {"projectRevision", bounded_count(project_revision)}})},
                       {"projectDecompilationTask", std::move(project_task)},
                       {"counts", object({{"pending", bounded_count(counts->pending)},
                                          {"running", bounded_count(counts->running)},
                                          {"retryWait", bounded_count(counts->retry_wait)},
                                          {"completed", bounded_count(counts->completed)},
                                          {"failed", bounded_count(counts->failed)},
                                          {"cancelled", bounded_count(counts->cancelled)},
                                           {"superseded", bounded_count(counts->superseded)},
                                           {"paused", bounded_count(counts->paused)}})}});
    }

    /// Starts or reuses the permanent manual project-wide internal-function decompilation task.
    [[nodiscard]] JsonValue start_decompile_all(const JsonValue& params) const {
        static_cast<void>(params);
        const auto facade = require_facade();
        telemetry::Span span{"rpc.task_queue.start_decompile_all", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto result = facade->start_decompile_all_functions();
        if (!result) {
            span.fail(result.error(), "start_project_decompilation");
            throw RpcError{-32000, result.error().message};
        }
        span.attribute("recode.task.id", result->task_id);
        span.attribute("recode.task_queue.coalesced", result->coalesced);
        span.attribute("recode.task_queue.new_run", result->new_run);
        span.result("started");
        return object({{"queue", "decompilation"}, {"taskId", result->task_id},
                       {"coalesced", result->coalesced}, {"newRun", result->new_run}});
    }

    /// Admits DFG generation, optionally followed by a durable PSM snapshot build.
    /// @param params Optional product array; requesting PSM automatically includes its required Global DFG input.
    /// @return Stable durable task identity and the effective product set.
    /// @throws RpcError for unsupported products, a missing project, or queue/catalog errors.
    [[nodiscard]] JsonValue program_analysis_build(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_analysis.build", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        bool requested_dfg = true;
        bool requested_psm{};
        if (const auto* products = params.find("products"); products != nullptr) {
            if (!products->is_array() || products->array().empty() || products->array().size() > 2U)
                throw RpcError{-32602, "products must be a nonempty array of supported program-analysis products"};
            requested_dfg = false;
            for (const auto& product : products->array()) {
                if (!product.is_string())
                    throw RpcError{-32602, "Each program-analysis product must be a string"};
                if (product.string() == "global_dfg") {
                    if (requested_dfg)
                        throw RpcError{-32602, "products cannot contain duplicate entries"};
                    requested_dfg = true;
                } else if (product.string() == "program_semantic_model") {
                    if (requested_psm)
                        throw RpcError{-32602, "products cannot contain duplicate entries"};
                    requested_psm = true;
                } else {
                    throw RpcError{-32602, "products supports global_dfg and program_semantic_model"};
                }
            }
        }
        // PSM is defined only over a sealed Global DFG generation; treat it as an explicit product dependency.
        requested_dfg = requested_dfg || requested_psm;

        const auto facade = require_facade();
        const auto result = requested_psm ? facade->start_program_semantic_model_build()
                                          : facade->start_program_semantics_dfg_build();
        if (!result) {
            span.fail(result.error(), requested_psm ? "admit_psm_build" : "admit_global_dfg_build");
            throw RpcError{-32000, result.error().message};
        }
        span.attribute("recode.task.id", result->task_id);
        span.attribute("recode.task_queue.coalesced", result->coalesced);
        span.attribute("recode.task_queue.new_run", result->new_run);
        const auto product_count = static_cast<std::int64_t>(requested_dfg) + static_cast<std::int64_t>(requested_psm);
        span.attribute("recode.program_analysis.requested_product_count", product_count);
        span.result("admitted");
        JsonValue::Array effective_products;
        if (requested_dfg)
            effective_products.emplace_back("global_dfg");
        if (requested_psm)
            effective_products.emplace_back("program_semantic_model");
        return object({{"taskId", result->task_id}, {"coalesced", result->coalesced},
                       {"newRun", result->new_run}, {"products", std::move(effective_products)}});
    }

    /// Reads active DFG/PSM summaries and the durable attempt as independent bounded status facets.
    /// @param params Reserved for an optional future retained-generation selector.
    /// @return O(1) task and active-generation metadata; no function inventory or model is loaded.
    /// @throws RpcError when the project analysis catalog or queue cannot be read.
    [[nodiscard]] JsonValue program_analysis_status(const JsonValue& params) const {
        static_cast<void>(params);
        const auto facade = require_facade();
        telemetry::Span span{"rpc.program_analysis.status", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto current_revision = facade->state().revision.value;
        const auto active = facade->active_global_dfg_generation();
        if (!active) {
            span.fail(active.error(), "read_active_dfg_generation");
            throw RpcError{-32000, active.error().message};
        }
        auto task = facade->runtime_program_semantics_task(true);
        if (!task) {
            span.fail(task.error(), "read_psm_program_analysis_task");
            throw RpcError{-32000, task.error().message};
        }
        if (!task->has_value()) {
            task = facade->runtime_program_semantics_task(false);
            if (!task) {
                span.fail(task.error(), "read_dfg_program_analysis_task");
                throw RpcError{-32000, task.error().message};
            }
        }

        JsonValue attempt = object({{"state", "not_requested"}, {"taskId", nullptr}, {"phase", nullptr},
                                    {"paused", false}, {"progressCompleted", std::int64_t{0}},
                                    {"progressTotal", std::int64_t{0}}, {"lastError", ""}});
        if (task->has_value()) {
            const auto& record = task->value();
            std::string phase{"unknown"};
            try {
                const auto payload = JsonValue::parse(record.payload_json);
                if (const auto* stage = payload.find("stage"); stage != nullptr && stage->is_string())
                    phase = stage->string();
            } catch (...) {
                phase = "invalid_checkpoint";
            }
            attempt = object({{"state", record.status}, {"taskId", record.task_id}, {"phase", phase},
                              {"paused", record.paused || record.pause_requested},
                              {"progressCompleted", bounded_count(record.progress_completed)},
                              {"progressTotal", bounded_count(record.progress_total)},
                              {"activeRunId", record.active_run_id}, {"currentRunId", record.current_run_id},
                              {"lastError", bounded_error(record.last_error)}});
        }

        JsonValue dfg = nullptr;
        std::string freshness{"not_built"};
        if (active->has_value()) {
            const auto& generation = active->value();
            freshness = generation.source_revision == current_revision ? "current" : "stale";
            dfg = object({{"generationId", generation.generation_id},
                          {"sourceRevision", bounded_count(generation.source_revision)},
                          {"publicationRevision", bounded_count(generation.publication_revision)},
                          {"partial", generation.partial},
                          {"coverage", object({{"functionsSeen", bounded_count(generation.coverage.functions_seen)},
                                               {"graphsBuilt", bounded_count(generation.coverage.graphs_built)},
                                               {"externalFunctions", bounded_count(generation.coverage.external_functions)},
                                               {"unavailableFunctions", bounded_count(generation.coverage.unavailable_functions)}})}});
            span.attribute("recode.program_analysis.dfg_generation.id", generation.generation_id);
            span.attribute("recode.program_analysis.dfg_generation.source_revision",
                           static_cast<std::int64_t>(generation.source_revision));
        }
        const auto psm_generation = facade->active_program_semantic_model_generation();
        if (!psm_generation) {
            span.fail(psm_generation.error(), "read_active_psm_generation");
            throw RpcError{-32000, psm_generation.error().message};
        }
        JsonValue psm = nullptr;
        std::string psm_freshness{"not_built"};
        if (psm_generation->has_value()) {
            const auto& active_psm = psm_generation->value();
            const auto& generation = active_psm.generation;
            psm_freshness = active_psm.fresh && generation.source_revision == current_revision ? "current" : "stale";
            psm = object({{"generationId", generation.generation_id}, {"modelId", generation.model_id},
                          {"dfgGenerationId", generation.dfg_generation_id},
                          {"sourceRevision", bounded_count(generation.source_revision)},
                          {"publicationRevision", bounded_count(active_psm.publication_revision)},
                          {"snapshotLocator", generation.snapshot_locator},
                          {"encodedBytes", bounded_count(generation.encoded_byte_count)},
                          {"functionCount", bounded_count(generation.function_count)},
                          {"occurrenceCount", bounded_count(generation.occurrence_count)},
                          {"complete", generation.complete}, {"freshness", psm_freshness}});
            span.attribute("recode.program_analysis.psm_generation.id", generation.generation_id);
            span.attribute("recode.program_analysis.psm_freshness", psm_freshness);
        }
        const auto active_bundle = facade->active_program_analysis_bundle();
        if (!active_bundle) {
            span.fail(active_bundle.error(), "read_active_program_analysis_bundle");
            throw RpcError{-32000, active_bundle.error().message};
        }
        JsonValue bundle = nullptr;
        if (active_bundle->has_value()) {
            const auto& manifest = active_bundle->value();
            bundle = object({{"bundleId", manifest.bundle_id}, {"globalDfgGenerationId", manifest.dfg_generation_id},
                             {"programSemanticModelGenerationId",
                              manifest.psm_generation_id ? JsonValue{*manifest.psm_generation_id}
                                                         : JsonValue{nullptr}},
                             {"sourceRevision", bounded_count(manifest.source_revision)},
                             {"publicationRevision", bounded_count(manifest.publication_revision)}});
            span.attribute("recode.program_analysis.bundle.id", manifest.bundle_id);
        }
        span.attribute("recode.program_analysis.current_revision", static_cast<std::int64_t>(current_revision));
        span.attribute("recode.program_analysis.dfg_freshness", freshness);
        span.result("read");
        return object({{"currentProjectRevision", bounded_count(current_revision)}, {"attempt", std::move(attempt)},
                       {"published", object({{"globalDfg", std::move(dfg)},
                                             {"programSemanticModel", std::move(psm)},
                                             {"bundle", std::move(bundle)},
                                             {"freshness", freshness}, {"psmFreshness", psm_freshness}})}});
    }

    /// Reads one bounded keyset page of function coverage for a sealed Global DFG generation.
    /// @param params Requires generationId and accepts afterFunctionKey and pageSize (1..128).
    /// @return Function identities, graph/body revisions, and explicit unavailable-body frontiers.
    [[nodiscard]] JsonValue program_analysis_dfg_functions(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_analysis.dfg_functions", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto* generation_id = params.find("generationId");
        if (generation_id == nullptr || !generation_id->is_string() || generation_id->string().empty() ||
            generation_id->string().size() > 256U)
            throw RpcError{-32602, "generationId must be a nonempty string of at most 256 bytes"};
        std::optional<std::string> after_function_key;
        if (const auto* after = params.find("afterFunctionKey"); after != nullptr && !after->is_null()) {
            if (!after->is_string() || after->string().empty() || after->string().size() > 16U * 1024U)
                throw RpcError{-32602, "afterFunctionKey must be null or a bounded nonempty string"};
            after_function_key = after->string();
        }
        std::uint32_t page_size{64U};
        if (const auto* requested_size = params.find("pageSize"); requested_size != nullptr) {
            if (!requested_size->is_integer() || requested_size->integer() < 1 || requested_size->integer() > 128)
                throw RpcError{-32602, "pageSize must be an integer from 1 through 128"};
            page_size = static_cast<std::uint32_t>(requested_size->integer());
        }
        const auto facade = require_facade();
        AnalysisBundleReaderLease reader_pin{facade, params, generation_id->string(), false};
        const auto page = facade->global_dfg_generation_function_page(
            generation_id->string(), after_function_key ? std::optional<std::string_view>{*after_function_key}
                                                        : std::nullopt,
            page_size);
        if (!page) {
            span.fail(page.error(), "read_generation_membership_page");
            throw RpcError{-32000, page.error().message};
        }
        JsonValue::Array functions;
        functions.reserve(page->functions.size());
        for (const auto& function : page->functions) {
            const auto availability = function.availability == program_analysis::DfgFunctionAvailability::built
                                          ? "built"
                                      : function.availability == program_analysis::DfgFunctionAvailability::external
                                          ? "external"
                                          : "unavailable";
            functions.emplace_back(object({{"functionKey", function.function_key},
                                           {"availability", availability},
                                           {"graphRevision", bounded_count(function.graph_revision)},
                                           {"sourceBodyRevision", bounded_count(function.source_body_revision)},
                                           {"frontierReason", function.frontier_reason}}));
        }
        span.attribute("recode.program_analysis.dfg_generation.id", generation_id->string());
        span.attribute("recode.program_analysis.dfg_generation.page_size", static_cast<std::int64_t>(page_size));
        span.attribute("recode.program_analysis.dfg_generation.rows",
                       static_cast<std::int64_t>(page->functions.size()));
        span.attribute("recode.program_analysis.dfg_generation.has_more", page->has_more);
        auto response = object({{"generationId", generation_id->string()}, {"functions", std::move(functions)},
                                {"nextFunctionKey", page->next_function_key ? JsonValue{*page->next_function_key}
                                                                            : JsonValue{nullptr}},
                                {"hasMore", page->has_more},
                                {"readerPin", reader_pin.response_token(page->has_more)}});
        reader_pin.complete_page(page->has_more);
        span.result("read");
        return response;
    }

    /// Reads one generation-pinned page of object groups associated with a function in the PSM index.
    /// @param params Requires psmGenerationId and functionKey; accepts afterGroupId and limit.
    /// @return Compact group summaries without loading the whole semantic snapshot.
    [[nodiscard]] JsonValue program_semantics_function_groups(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_semantics.function_groups", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto* generation_id = params.find("psmGenerationId");
        const auto* function_key = params.find("functionKey");
        if (generation_id == nullptr || !generation_id->is_string() || generation_id->string().empty() ||
            generation_id->string().size() > 256U || function_key == nullptr || !function_key->is_string() ||
            function_key->string().empty() || function_key->string().size() > 16U * 1024U)
            throw RpcError{-32602, "psmGenerationId and functionKey must be nonempty bounded strings"};
        std::optional<std::uint32_t> after_group_id;
        if (const auto* cursor = params.find("afterGroupId"); cursor != nullptr && !cursor->is_null()) {
            if (!cursor->is_integer() || cursor->integer() < 0 ||
                static_cast<std::uint64_t>(cursor->integer()) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "afterGroupId must be null or an unsigned 32-bit integer"};
            after_group_id = static_cast<std::uint32_t>(cursor->integer());
        }
        std::uint32_t limit{64U};
        if (const auto* requested = params.find("limit"); requested != nullptr) {
            if (!requested->is_integer() || requested->integer() < 1 || requested->integer() > 128)
                throw RpcError{-32602, "limit must be an integer from 1 through 128"};
            limit = static_cast<std::uint32_t>(requested->integer());
        }
        const auto facade = require_facade();
        AnalysisBundleReaderLease reader_pin{facade, params, generation_id->string(), true};
        const auto page = facade->program_semantic_model_function_groups(
            generation_id->string(), function_key->string(), after_group_id, limit);
        if (!page) {
            span.fail(page.error(), "read_psm_function_group_page");
            throw RpcError{-32000, page.error().message};
        }
        JsonValue::Array groups;
        groups.reserve(page->groups.size());
        for (const auto& group : page->groups)
            groups.emplace_back(object({
                {"groupId", static_cast<std::int64_t>(group.group_id)},
                {"functionRootCount", static_cast<std::int64_t>(group.function_root_count)},
                {"rootCount", static_cast<std::int64_t>(group.root_count)},
                {"fieldCount", static_cast<std::int64_t>(group.field_count)},
                {"relatedGroupCount", static_cast<std::int64_t>(group.related_group_count)},
                {"incomplete", group.incomplete}, {"stackActivationAmbiguous", group.stack_activation_ambiguous},
                {"observedLayoutShape", group.observed_layout_shape
                     ? JsonValue{static_cast<std::int64_t>(*group.observed_layout_shape)} : JsonValue{nullptr}},
                {"abstractRegion", group.abstract_region
                     ? JsonValue{static_cast<std::int64_t>(*group.abstract_region)} : JsonValue{nullptr}}}));
        auto response = object({{"psmGenerationId", generation_id->string()}, {"functionKey", function_key->string()},
                                {"groups", std::move(groups)},
                                {"nextGroupId", page->next_group_id
                                     ? JsonValue{static_cast<std::int64_t>(*page->next_group_id)} : JsonValue{nullptr}},
                                {"hasMore", page->has_more},
                                {"readerPin", reader_pin.response_token(page->has_more)}});
        const auto bytes = response.stringify().size();
        span.attribute("recode.program_analysis.psm_generation.id", generation_id->string());
        span.attribute("recode.program_analysis.psm.function_group_page.rows",
                       static_cast<std::int64_t>(page->groups.size()));
        span.attribute("recode.program_analysis.psm.function_group_page.has_more", page->has_more);
        span.attribute("recode.program_analysis.psm.function_group_page.response_bytes",
                       static_cast<std::int64_t>(bytes));
        if (bytes > 1024U * 1024U)
            throw RpcError{-32000, "PSM group page exceeds the 1 MiB response limit; reduce limit"};
        reader_pin.complete_page(page->has_more);
        span.result("read");
        return response;
    }

    /// Resolves a selected local DFG value to all indexed PSM object views without hydrating the snapshot.
    [[nodiscard]] JsonValue program_semantics_node_views(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_semantics.node_views", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto* generation_id = params.find("psmGenerationId");
        const auto* function_key = params.find("functionKey");
        const auto* node_kind = params.find("nodeKind");
        const auto* local_id_value = params.find("localId");
        const auto valid_kind = [&](std::string_view value) {
            return value == "value" || value == "operation" || value == "global_memory" ||
                   value == "implicit_entry_port";
        };
        if (generation_id == nullptr || !generation_id->is_string() || generation_id->string().empty() ||
            generation_id->string().size() > 256U || function_key == nullptr || !function_key->is_string() ||
            function_key->string().empty() || function_key->string().size() > 16U * 1024U ||
            node_kind == nullptr || !node_kind->is_string() || !valid_kind(node_kind->string()))
            throw RpcError{-32602, "psmGenerationId, functionKey, and a supported nodeKind are required"};
        const auto local_id = full_width_local_id(local_id_value, "localId");
        std::optional<std::uint32_t> after_group_id;
        if (const auto* cursor = params.find("afterGroupId"); cursor != nullptr && !cursor->is_null()) {
            if (!cursor->is_integer() || cursor->integer() < 0 ||
                static_cast<std::uint64_t>(cursor->integer()) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "afterGroupId must be null or an unsigned 32-bit integer"};
            after_group_id = static_cast<std::uint32_t>(cursor->integer());
        }
        std::uint32_t limit{64U};
        if (const auto* requested = params.find("limit"); requested != nullptr) {
            if (!requested->is_integer() || requested->integer() < 1 || requested->integer() > 128)
                throw RpcError{-32602, "limit must be an integer from 1 through 128"};
            limit = static_cast<std::uint32_t>(requested->integer());
        }
        const auto facade = require_facade();
        AnalysisBundleReaderLease reader_pin{facade, params, generation_id->string(), true};
        const auto page = facade->program_semantic_model_node_views(
            generation_id->string(), function_key->string(), node_kind->string(), local_id, after_group_id, limit);
        if (!page) {
            span.fail(page.error(), "read_psm_node_view_page");
            throw RpcError{-32000, page.error().message};
        }
        JsonValue::Array groups;
        groups.reserve(page->groups.size());
        for (const auto& group : page->groups)
            groups.emplace_back(object({
                {"groupId", static_cast<std::int64_t>(group.group_id)},
                {"functionRootCount", static_cast<std::int64_t>(group.function_root_count)},
                {"rootCount", static_cast<std::int64_t>(group.root_count)},
                {"fieldCount", static_cast<std::int64_t>(group.field_count)},
                {"relatedGroupCount", static_cast<std::int64_t>(group.related_group_count)},
                {"incomplete", group.incomplete}, {"stackActivationAmbiguous", group.stack_activation_ambiguous},
                {"observedLayoutShape", group.observed_layout_shape
                    ? JsonValue{static_cast<std::int64_t>(*group.observed_layout_shape)} : JsonValue{nullptr}},
                {"abstractRegion", group.abstract_region
                    ? JsonValue{static_cast<std::int64_t>(*group.abstract_region)} : JsonValue{nullptr}}}));
        auto response = object({
            {"psmGenerationId", generation_id->string()}, {"functionKey", function_key->string()},
            {"nodeKind", node_kind->string()}, {"localId", full_width_local_id_json(local_id)},
            {"groups", std::move(groups)},
            {"nextGroupId", page->next_group_id
                ? JsonValue{static_cast<std::int64_t>(*page->next_group_id)} : JsonValue{nullptr}},
            {"hasMore", page->has_more},
            {"readerPin", reader_pin.response_token(page->has_more)}});
        const auto bytes = response.stringify().size();
        span.attribute("recode.program_analysis.psm.generation.id", generation_id->string());
        span.attribute("recode.program_analysis.psm.function_key", function_key->string());
        span.attribute("recode.program_analysis.psm.node_kind", node_kind->string());
        span.attribute("recode.program_analysis.psm.local_id", std::to_string(local_id));
        span.attribute("recode.program_analysis.psm.node_view_page.rows",
                       static_cast<std::int64_t>(page->groups.size()));
        span.attribute("recode.program_analysis.psm.node_view_page.has_more", page->has_more);
        span.attribute("recode.program_analysis.psm.node_view_page.response_bytes",
                       static_cast<std::int64_t>(bytes));
        if (bytes > 1024U * 1024U)
            throw RpcError{-32000, "PSM node-view page exceeds the 1 MiB response limit; reduce limit"};
        reader_pin.complete_page(page->has_more);
        span.result("read");
        return response;
    }

    /// Reads one generation-pinned page of machine field observations for one PSM object group.
    /// @param params Requires psmGenerationId and groupId; accepts afterFieldIndex and limit.
    /// @return Field ranges, bit mappings, array terms, guards, evidence, and stable DFG provenance anchors.
    [[nodiscard]] JsonValue program_semantics_group_fields(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_semantics.group_fields", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto* generation_id = params.find("psmGenerationId");
        const auto* group_value = params.find("groupId");
        if (generation_id == nullptr || !generation_id->is_string() || generation_id->string().empty() ||
            generation_id->string().size() > 256U || group_value == nullptr || !group_value->is_integer() ||
            group_value->integer() < 0 ||
            static_cast<std::uint64_t>(group_value->integer()) > std::numeric_limits<std::uint32_t>::max())
            throw RpcError{-32602, "psmGenerationId and an unsigned 32-bit groupId are required"};
        const auto group_id = static_cast<std::uint32_t>(group_value->integer());
        std::optional<std::uint32_t> after_field_index;
        if (const auto* cursor = params.find("afterFieldIndex"); cursor != nullptr && !cursor->is_null()) {
            if (!cursor->is_integer() || cursor->integer() < 0 ||
                static_cast<std::uint64_t>(cursor->integer()) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "afterFieldIndex must be null or an unsigned 32-bit integer"};
            after_field_index = static_cast<std::uint32_t>(cursor->integer());
        }
        std::uint32_t limit{64U};
        if (const auto* requested = params.find("limit"); requested != nullptr) {
            if (!requested->is_integer() || requested->integer() < 1 || requested->integer() > 128)
                throw RpcError{-32602, "limit must be an integer from 1 through 128"};
            limit = static_cast<std::uint32_t>(requested->integer());
        }
        const auto facade = require_facade();
        AnalysisBundleReaderLease reader_pin{facade, params, generation_id->string(), true};
        const auto page = facade->program_semantic_model_group_fields(
            generation_id->string(), group_id, after_field_index, limit);
        if (!page) {
            span.fail(page.error(), "read_psm_field_evidence_page");
            throw RpcError{-32000, page.error().message};
        }
        const auto evidence_name = [](std::uint8_t strength) -> const char* {
            switch (strength) {
            case 0: return "must";
            case 1: return "may";
            case 2: return "hypothesis";
            default: return "unknown";
            }
        };
        const auto semantic_node_kind_name = [](std::uint8_t kind) -> const char* {
            switch (kind) {
            case 0U: return "value";
            case 1U: return "operation";
            case 2U: return "global_memory";
            case 3U: return "implicit_entry_port";
            default: return "unknown";
            }
        };
        JsonValue::Array fields;
        fields.reserve(page->fields.size());
        for (const auto& field : page->fields) {
            JsonValue bit_mappings;
            JsonValue address_terms;
            try {
                bit_mappings = JsonValue::parse(field.bit_mappings_json);
                address_terms = JsonValue::parse(field.address_terms_json);
            } catch (const std::exception& exception) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                    std::string{"PSM field-index JSON payload is corrupt: "} + exception.what());
                span.fail(error, "decode_field_index_payload");
                throw RpcError{-32000, error.message};
            }
            if (!bit_mappings.is_array() || !address_terms.is_array())
                throw RpcError{-32000, "PSM field-index JSON payload has an invalid shape"};
            fields.emplace_back(object({
                {"fieldIndex", static_cast<std::int64_t>(field.field_index)}, {"byteOffset", field.byte_offset},
                {"accessWidthBytes", static_cast<std::int64_t>(field.access_width_bytes)},
                {"logicalBits", field.logical_begin_bit && field.logical_end_bit
                     ? object({{"beginBit", static_cast<std::int64_t>(*field.logical_begin_bit)},
                               {"endBit", static_cast<std::int64_t>(*field.logical_end_bit)}})
                     : JsonValue{nullptr}},
                {"bitMappings", std::move(bit_mappings)},
                {"arrayStrideBytes", field.array_stride_bytes ? JsonValue{*field.array_stride_bytes} : JsonValue{nullptr}},
                {"addressTerms", std::move(address_terms)}, {"operationAnchor", field.operation_anchor},
                {"contentAnchor", field.content_anchor},
                {"operationReference", object({{"functionKey", field.operation_function_key},
                    {"nodeKind", "operation"}, {"localId", full_width_local_id_json(field.operation_local_id)},
                    {"stableAnchor", field.operation_anchor}})},
                {"contentReference", field.content_node_kind
                    ? object({{"functionKey", field.content_function_key},
                              {"nodeKind", semantic_node_kind_name(*field.content_node_kind)},
                              {"localId", full_width_local_id_json(field.content_local_id)},
                              {"stableAnchor", field.content_anchor}})
                    : JsonValue{nullptr}},
                {"guard", field.guard},
                {"evidenceStrength", evidence_name(field.evidence_strength)},
                {"contextId", static_cast<std::int64_t>(field.context_id)}, {"isWrite", field.is_write}}));
        }
        auto response = object({{"psmGenerationId", generation_id->string()}, {"groupId", static_cast<std::int64_t>(group_id)},
                                {"fields", std::move(fields)},
                                {"nextFieldIndex", page->next_field_index
                                     ? JsonValue{static_cast<std::int64_t>(*page->next_field_index)} : JsonValue{nullptr}},
                                {"hasMore", page->has_more},
                                {"readerPin", reader_pin.response_token(page->has_more)}});
        const auto bytes = response.stringify().size();
        span.attribute("recode.program_analysis.psm_generation.id", generation_id->string());
        span.attribute("recode.program_analysis.psm.group_id", static_cast<std::int64_t>(group_id));
        span.attribute("recode.program_analysis.psm.field_page.rows",
                       static_cast<std::int64_t>(page->fields.size()));
        span.attribute("recode.program_analysis.psm.field_page.has_more", page->has_more);
        span.attribute("recode.program_analysis.psm.field_page.response_bytes", static_cast<std::int64_t>(bytes));
        if (bytes > 1024U * 1024U)
            throw RpcError{-32000, "PSM field page exceeds the 1 MiB response limit; reduce limit"};
        reader_pin.complete_page(page->has_more);
        span.result("read");
        return response;
    }

    /// Locates persisted field observations by stable Low P-code operation or value provenance.
    /// @param params Requires psmGenerationId, anchorKind, and stableAnchor; cursor is a bounded composite key.
    /// @return Field ranges and contextual evidence without requiring callers to know the owning group IDs.
    [[nodiscard]] JsonValue program_semantics_field_evidence(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_semantics.field_evidence", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto* generation_id = params.find("psmGenerationId");
        const auto* kind_value = params.find("anchorKind");
        const auto* anchor_value = params.find("stableAnchor");
        if (generation_id == nullptr || !generation_id->is_string() || generation_id->string().empty() ||
            generation_id->string().size() > 256U || kind_value == nullptr || !kind_value->is_string() ||
            anchor_value == nullptr || !anchor_value->is_string() || anchor_value->string().empty() ||
            anchor_value->string().size() > 4096U)
            throw RpcError{-32602, "psmGenerationId, anchorKind, and a bounded stableAnchor are required"};
        program_analysis::PsmFieldAnchorKind anchor_kind;
        if (kind_value->string() == "operation")
            anchor_kind = program_analysis::PsmFieldAnchorKind::operation;
        else if (kind_value->string() == "content")
            anchor_kind = program_analysis::PsmFieldAnchorKind::content;
        else
            throw RpcError{-32602, "anchorKind must be 'operation' or 'content'"};

        std::optional<program_analysis::PsmFieldAnchorCursor> after_cursor;
        if (const auto* cursor = params.find("cursor"); cursor != nullptr && !cursor->is_null()) {
            if (!cursor->is_object())
                throw RpcError{-32602, "cursor must be null or an object with groupId and fieldIndex"};
            const auto* group = cursor->find("groupId");
            const auto* field = cursor->find("fieldIndex");
            if (group == nullptr || !group->is_integer() || group->integer() < 0 ||
                static_cast<std::uint64_t>(group->integer()) > std::numeric_limits<std::uint32_t>::max() ||
                field == nullptr || !field->is_integer() || field->integer() < 0 ||
                static_cast<std::uint64_t>(field->integer()) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "cursor requires unsigned 32-bit groupId and fieldIndex"};
            after_cursor = program_analysis::PsmFieldAnchorCursor{
                static_cast<std::uint32_t>(group->integer()), static_cast<std::uint32_t>(field->integer())};
        }
        std::uint32_t limit{64U};
        if (const auto* requested = params.find("limit"); requested != nullptr) {
            if (!requested->is_integer() || requested->integer() < 1 || requested->integer() > 128)
                throw RpcError{-32602, "limit must be an integer from 1 through 128"};
            limit = static_cast<std::uint32_t>(requested->integer());
        }
        const auto facade = require_facade();
        AnalysisBundleReaderLease reader_pin{facade, params, generation_id->string(), true};
        const auto page = facade->program_semantic_model_field_evidence(
            generation_id->string(), anchor_kind, anchor_value->string(), after_cursor, limit);
        if (!page) {
            span.fail(page.error(), "read_psm_field_evidence_by_anchor");
            throw RpcError{-32000, page.error().message};
        }
        const auto evidence_name = [](std::uint8_t strength) -> const char* {
            switch (strength) {
            case 0: return "must";
            case 1: return "may";
            case 2: return "hypothesis";
            default: return "unknown";
            }
        };
        const auto semantic_node_kind_name = [](std::uint8_t kind) -> const char* {
            switch (kind) {
            case 0U: return "value";
            case 1U: return "operation";
            case 2U: return "global_memory";
            case 3U: return "implicit_entry_port";
            default: return "unknown";
            }
        };
        JsonValue::Array fields;
        fields.reserve(page->fields.size());
        for (const auto& field : page->fields) {
            JsonValue bit_mappings;
            JsonValue address_terms;
            try {
                bit_mappings = JsonValue::parse(field.bit_mappings_json);
                address_terms = JsonValue::parse(field.address_terms_json);
            } catch (const std::exception& exception) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                    std::string{"PSM field-index JSON payload is corrupt: "} + exception.what());
                span.fail(error, "decode_field_evidence_payload");
                throw RpcError{-32000, error.message};
            }
            if (!bit_mappings.is_array() || !address_terms.is_array())
                throw RpcError{-32000, "PSM field-index JSON payload has an invalid shape"};
            fields.emplace_back(object({
                {"groupId", static_cast<std::int64_t>(field.group_id)},
                {"fieldIndex", static_cast<std::int64_t>(field.field_index)}, {"byteOffset", field.byte_offset},
                {"accessWidthBytes", static_cast<std::int64_t>(field.access_width_bytes)},
                {"logicalBits", field.logical_begin_bit && field.logical_end_bit
                     ? object({{"beginBit", static_cast<std::int64_t>(*field.logical_begin_bit)},
                               {"endBit", static_cast<std::int64_t>(*field.logical_end_bit)}})
                     : JsonValue{nullptr}},
                {"bitMappings", std::move(bit_mappings)},
                {"arrayStrideBytes", field.array_stride_bytes ? JsonValue{*field.array_stride_bytes} : JsonValue{nullptr}},
                {"addressTerms", std::move(address_terms)}, {"operationAnchor", field.operation_anchor},
                {"contentAnchor", field.content_anchor},
                {"operationReference", object({{"functionKey", field.operation_function_key},
                    {"nodeKind", "operation"}, {"localId", full_width_local_id_json(field.operation_local_id)},
                    {"stableAnchor", field.operation_anchor}})},
                {"contentReference", field.content_node_kind
                    ? object({{"functionKey", field.content_function_key},
                              {"nodeKind", semantic_node_kind_name(*field.content_node_kind)},
                              {"localId", full_width_local_id_json(field.content_local_id)},
                              {"stableAnchor", field.content_anchor}})
                    : JsonValue{nullptr}},
                {"guard", field.guard},
                {"evidenceStrength", evidence_name(field.evidence_strength)},
                {"contextId", static_cast<std::int64_t>(field.context_id)}, {"isWrite", field.is_write}}));
        }
        JsonValue next_cursor = page->next_cursor
            ? object({{"groupId", static_cast<std::int64_t>(page->next_cursor->group_id)},
                      {"fieldIndex", static_cast<std::int64_t>(page->next_cursor->field_index)}})
            : JsonValue{nullptr};
        auto response = object({{"psmGenerationId", generation_id->string()},
                                {"anchorKind", kind_value->string()}, {"stableAnchor", anchor_value->string()},
                                {"fields", std::move(fields)}, {"nextCursor", std::move(next_cursor)},
                                {"hasMore", page->has_more},
                                {"readerPin", reader_pin.response_token(page->has_more)}});
        const auto bytes = response.stringify().size();
        span.attribute("recode.program_analysis.psm.generation.id", generation_id->string());
        span.attribute("recode.program_analysis.psm.field_anchor.kind", kind_value->string());
        span.attribute("recode.program_analysis.psm.field_anchor.bytes",
                       static_cast<std::int64_t>(anchor_value->string().size()));
        span.attribute("recode.program_analysis.psm.field_anchor.rows",
                       static_cast<std::int64_t>(page->fields.size()));
        span.attribute("recode.program_analysis.psm.field_anchor.has_more", page->has_more);
        span.attribute("recode.program_analysis.psm.field_anchor.response_bytes", static_cast<std::int64_t>(bytes));
        if (bytes > 1024U * 1024U)
            throw RpcError{-32000, "PSM field-evidence page exceeds the 1 MiB response limit; reduce limit"};
        reader_pin.complete_page(page->has_more);
        span.result("read");
        return response;
    }

    /// Reads a generation-pinned page of the selected object's outgoing related-object-group identities.
    [[nodiscard]] JsonValue program_semantics_group_relations(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_semantics.group_relations", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto* generation_id = params.find("psmGenerationId");
        const auto* group_value = params.find("groupId");
        if (generation_id == nullptr || !generation_id->is_string() || generation_id->string().empty() ||
            generation_id->string().size() > 256U || group_value == nullptr || !group_value->is_integer() ||
            group_value->integer() < 0 ||
            static_cast<std::uint64_t>(group_value->integer()) > std::numeric_limits<std::uint32_t>::max())
            throw RpcError{-32602, "psmGenerationId and an unsigned 32-bit groupId are required"};
        const auto group_id = static_cast<std::uint32_t>(group_value->integer());
        std::optional<std::uint32_t> after_related_group_id;
        if (const auto* cursor = params.find("afterRelatedGroupId"); cursor != nullptr && !cursor->is_null()) {
            if (!cursor->is_integer() || cursor->integer() < 0 ||
                static_cast<std::uint64_t>(cursor->integer()) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "afterRelatedGroupId must be null or an unsigned 32-bit integer"};
            after_related_group_id = static_cast<std::uint32_t>(cursor->integer());
        }
        std::uint32_t limit{64U};
        if (const auto* requested = params.find("limit"); requested != nullptr) {
            if (!requested->is_integer() || requested->integer() < 1 || requested->integer() > 128)
                throw RpcError{-32602, "limit must be an integer from 1 through 128"};
            limit = static_cast<std::uint32_t>(requested->integer());
        }
        const auto facade = require_facade();
        AnalysisBundleReaderLease reader_pin{facade, params, generation_id->string(), true};
        const auto page = facade->program_semantic_model_group_relations(
            generation_id->string(), group_id, after_related_group_id, limit);
        if (!page) {
            span.fail(page.error(), "read_psm_group_relation_page");
            throw RpcError{-32000, page.error().message};
        }
        JsonValue::Array related_group_ids;
        related_group_ids.reserve(page->relations.size());
        for (const auto& relation : page->relations)
            related_group_ids.emplace_back(static_cast<std::int64_t>(relation.related_group_id));
        auto response = object({{"psmGenerationId", generation_id->string()},
                                {"groupId", static_cast<std::int64_t>(group_id)},
                                {"relatedGroupIds", std::move(related_group_ids)},
                                {"nextRelatedGroupId", page->next_related_group_id
                                     ? JsonValue{static_cast<std::int64_t>(*page->next_related_group_id)}
                                     : JsonValue{nullptr}},
                                {"hasMore", page->has_more},
                                {"readerPin", reader_pin.response_token(page->has_more)}});
        const auto bytes = response.stringify().size();
        span.attribute("recode.program_analysis.psm_generation.id", generation_id->string());
        span.attribute("recode.program_analysis.psm.group_id", static_cast<std::int64_t>(group_id));
        span.attribute("recode.program_analysis.psm.relation_page.rows",
                       static_cast<std::int64_t>(page->relations.size()));
        span.attribute("recode.program_analysis.psm.relation_page.has_more", page->has_more);
        span.attribute("recode.program_analysis.psm.relation_page.response_bytes", static_cast<std::int64_t>(bytes));
        if (bytes > 1024U * 1024U)
            throw RpcError{-32000, "PSM group-relation page exceeds the 1 MiB response limit; reduce limit"};
        reader_pin.complete_page(page->has_more);
        span.result("read");
        return response;
    }

    /// Reads proof-carrying semantic relations adjacent to one function-local PSM node.
    [[nodiscard]] JsonValue program_semantics_relations(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_semantics.relations", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto* generation_id = params.find("psmGenerationId");
        const auto* function_key = params.find("functionKey");
        const auto* node_kind = params.find("nodeKind");
        const auto* local_id_value = params.find("localId");
        const auto* direction_value = params.find("direction");
        if (generation_id == nullptr || !generation_id->is_string() || generation_id->string().empty() ||
            generation_id->string().size() > 256U || function_key == nullptr || !function_key->is_string() ||
            function_key->string().empty() || function_key->string().size() > 16U * 1024U ||
            node_kind == nullptr || !node_kind->is_string() ||
            direction_value == nullptr || !direction_value->is_string() ||
            (direction_value->string() != "incoming" && direction_value->string() != "outgoing"))
            throw RpcError{-32602,
                "psmGenerationId, functionKey, nodeKind, localId, and incoming/outgoing direction are required"};
        const auto local_id = full_width_local_id(local_id_value, "localId");
        std::optional<std::uint8_t> relation_kind;
        if (const auto* requested_kind = params.find("relationKind"); requested_kind != nullptr) {
            if (!requested_kind->is_string())
                throw RpcError{-32602, "relationKind must be a supported relation name"};
            static constexpr std::array<std::string_view, 18U> relation_names{
                "exact_bits", "computed_dependency", "same_object", "may_alias", "subobject", "points_to",
                "same_type", "compatible_type", "semantic_tag", "call_argument", "call_return",
                "phi_alternative", "memory_value", "address_expression", "semantic_quantity",
                "external_callback_capture", "external_callback_event", "type_assignability"};
            const auto found = std::ranges::find(relation_names, requested_kind->string());
            if (found == relation_names.end())
                throw RpcError{-32602, "relationKind must be a supported relation name"};
            relation_kind = static_cast<std::uint8_t>(std::distance(relation_names.begin(), found));
        }
        std::optional<program_analysis::PsmSemanticRelationCursor> after_cursor;
        if (const auto* cursor = params.find("afterCursor"); cursor != nullptr && !cursor->is_null()) {
            const auto* cursor_kind = cursor->find("relationKind");
            const auto* cursor_index = cursor->find("relationIndex");
            if (!cursor->is_object() || cursor_kind == nullptr || !cursor_kind->is_integer() ||
                cursor_kind->integer() < 0 || cursor_kind->integer() > 255 || cursor_index == nullptr ||
                !cursor_index->is_integer() || cursor_index->integer() < 0 ||
                static_cast<std::uint64_t>(cursor_index->integer()) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "afterCursor must contain an unsigned relationKind and relationIndex"};
            after_cursor = program_analysis::PsmSemanticRelationCursor{
                static_cast<std::uint8_t>(cursor_kind->integer()),
                static_cast<std::uint32_t>(cursor_index->integer())};
        }
        std::uint32_t limit{8U};
        if (const auto* requested_limit = params.find("limit"); requested_limit != nullptr) {
            if (!requested_limit->is_integer() || requested_limit->integer() < 1 ||
                requested_limit->integer() > program_analysis::maximum_psm_semantic_relation_page_size)
                throw RpcError{-32602, "limit must be an integer from 1 through 16"};
            limit = static_cast<std::uint32_t>(requested_limit->integer());
        }
        const auto facade = require_facade();
        AnalysisBundleReaderLease reader_pin{facade, params, generation_id->string(), true};
        const auto page = facade->program_semantic_model_relations(
            generation_id->string(), function_key->string(), node_kind->string(), local_id,
            direction_value->string(), relation_kind, after_cursor, limit);
        if (!page) {
            span.fail(page.error(), "read_psm_semantic_relation_page");
            throw RpcError{-32000, page.error().message};
        }
        JsonValue::Array relations;
        relations.reserve(page->relations.size());
        for (const auto& row : page->relations) {
            auto payload = JsonValue::parse(row.payload_json);
            if (!payload.is_object()) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                    "PSM semantic-relation index contains invalid JSON payload");
                span.fail(error, "decode_psm_semantic_relation_payload");
                throw RpcError{-32000, error.message};
            }
            relations.push_back(std::move(payload));
        }
        JsonValue next_cursor = nullptr;
        if (page->next_cursor)
            next_cursor = object({{"relationKind", static_cast<std::int64_t>(page->next_cursor->relation_kind)},
                                  {"relationIndex", static_cast<std::int64_t>(page->next_cursor->relation_index)}});
        auto response = object({{"psmGenerationId", generation_id->string()},
                                {"functionKey", function_key->string()}, {"nodeKind", node_kind->string()},
                                {"localId", full_width_local_id_json(local_id)},
                                {"direction", direction_value->string()}, {"relations", std::move(relations)},
                                {"nextCursor", std::move(next_cursor)}, {"hasMore", page->has_more},
                                {"readerPin", reader_pin.response_token(page->has_more)}});
        const auto bytes = response.stringify().size();
        span.attribute("recode.program_analysis.psm.generation.id", generation_id->string());
        span.attribute("recode.program_analysis.psm.relations.direction", direction_value->string());
        span.attribute("recode.program_analysis.psm.relations.rows",
                       static_cast<std::int64_t>(page->relations.size()));
        span.attribute("recode.program_analysis.psm.relations.response_bytes", static_cast<std::int64_t>(bytes));
        span.attribute("recode.program_analysis.psm.relations.has_more", page->has_more);
        if (bytes > 1024U * 1024U)
            throw RpcError{-32000, "PSM semantic-relation page exceeds the 1 MiB response limit; reduce limit"};
        reader_pin.complete_page(page->has_more);
        span.result("read");
        return response;
    }

    /// Reads bounded proof-DAG items for one indexed semantic relation.
    [[nodiscard]] JsonValue program_semantics_proofs(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_semantics.proofs", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto* generation_id = params.find("psmGenerationId");
        const auto* relation_value = params.find("relationIndex");
        if (generation_id == nullptr || !generation_id->is_string() || generation_id->string().empty() ||
            generation_id->string().size() > 256U || relation_value == nullptr || !relation_value->is_integer() ||
            relation_value->integer() < 0 ||
            static_cast<std::uint64_t>(relation_value->integer()) > std::numeric_limits<std::uint32_t>::max())
            throw RpcError{-32602, "psmGenerationId and an unsigned 32-bit relationIndex are required"};
        std::optional<program_analysis::PsmSemanticProofCursor> after_cursor;
        if (const auto* cursor = params.find("afterProofIndex"); cursor != nullptr && !cursor->is_null()) {
            if (!cursor->is_integer() || cursor->integer() < 0 ||
                static_cast<std::uint64_t>(cursor->integer()) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "afterProofIndex must be null or an unsigned 32-bit integer"};
            after_cursor = program_analysis::PsmSemanticProofCursor{
                static_cast<std::uint32_t>(cursor->integer())};
        }
        std::uint32_t limit{8U};
        if (const auto* requested_limit = params.find("limit"); requested_limit != nullptr) {
            if (!requested_limit->is_integer() || requested_limit->integer() < 1 ||
                requested_limit->integer() > program_analysis::maximum_psm_semantic_proof_page_size)
                throw RpcError{-32602, "limit must be an integer from 1 through 16"};
            limit = static_cast<std::uint32_t>(requested_limit->integer());
        }
        const auto relation_index = static_cast<std::uint32_t>(relation_value->integer());
        const auto facade = require_facade();
        AnalysisBundleReaderLease reader_pin{facade, params, generation_id->string(), true};
        const auto page = facade->program_semantic_model_proofs(
            generation_id->string(), relation_index, after_cursor, limit);
        if (!page) {
            span.fail(page.error(), "read_psm_semantic_proof_page");
            throw RpcError{-32000, page.error().message};
        }
        JsonValue::Array proofs;
        proofs.reserve(page->proofs.size());
        for (const auto& row : page->proofs) {
            auto payload = JsonValue::parse(row.payload_json);
            if (!payload.is_object()) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                    "PSM semantic-proof index contains invalid JSON payload");
                span.fail(error, "decode_psm_semantic_proof_payload");
                throw RpcError{-32000, error.message};
            }
            proofs.push_back(object({{"proofIndex", static_cast<std::int64_t>(row.proof_index)},
                                     {"item", std::move(payload)}}));
        }
        JsonValue next_cursor = nullptr;
        if (page->next_cursor)
            next_cursor = static_cast<std::int64_t>(page->next_cursor->proof_index);
        auto response = object({{"psmGenerationId", generation_id->string()},
                                {"relationIndex", static_cast<std::int64_t>(relation_index)},
                                {"proofs", std::move(proofs)}, {"nextCursor", std::move(next_cursor)},
                                {"hasMore", page->has_more},
                                {"readerPin", reader_pin.response_token(page->has_more)}});
        const auto bytes = response.stringify().size();
        span.attribute("recode.program_analysis.psm.generation.id", generation_id->string());
        span.attribute("recode.program_analysis.psm.relation.index", static_cast<std::int64_t>(relation_index));
        span.attribute("recode.program_analysis.psm.proofs.rows", static_cast<std::int64_t>(page->proofs.size()));
        span.attribute("recode.program_analysis.psm.proofs.response_bytes", static_cast<std::int64_t>(bytes));
        span.attribute("recode.program_analysis.psm.proofs.has_more", page->has_more);
        if (bytes > 1024U * 1024U)
            throw RpcError{-32000, "PSM semantic-proof page exceeds the 1 MiB response limit; reduce limit"};
        reader_pin.complete_page(page->has_more);
        span.result("read");
        return response;
    }

    /// Reads one relation claim and a bounded, parent-linked page of its proof DAG.
    [[nodiscard]] JsonValue program_semantics_explain(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_semantics.explain", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto* generation_id = params.find("psmGenerationId");
        const auto* relation_value = params.find("relationIndex");
        if (generation_id == nullptr || !generation_id->is_string() || generation_id->string().empty() ||
            generation_id->string().size() > 256U || relation_value == nullptr || !relation_value->is_integer() ||
            relation_value->integer() < 0 ||
            static_cast<std::uint64_t>(relation_value->integer()) > std::numeric_limits<std::uint32_t>::max())
            throw RpcError{-32602, "psmGenerationId and an unsigned 32-bit relationIndex are required"};
        std::optional<program_analysis::PsmSemanticProofCursor> after_cursor;
        if (const auto* cursor = params.find("afterProofIndex"); cursor != nullptr && !cursor->is_null()) {
            if (!cursor->is_integer() || cursor->integer() < 0 ||
                static_cast<std::uint64_t>(cursor->integer()) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "afterProofIndex must be null or an unsigned 32-bit integer"};
            after_cursor = program_analysis::PsmSemanticProofCursor{
                static_cast<std::uint32_t>(cursor->integer())};
        }
        std::uint32_t limit{8U};
        if (const auto* requested_limit = params.find("limit"); requested_limit != nullptr) {
            if (!requested_limit->is_integer() || requested_limit->integer() < 1 ||
                requested_limit->integer() > program_analysis::maximum_psm_semantic_proof_page_size)
                throw RpcError{-32602, "limit must be an integer from 1 through 16"};
            limit = static_cast<std::uint32_t>(requested_limit->integer());
        }
        const auto relation_index = static_cast<std::uint32_t>(relation_value->integer());
        const auto facade = require_facade();
        AnalysisBundleReaderLease reader_pin{facade, params, generation_id->string(), true};
        const auto page = facade->program_semantic_model_proofs(
            generation_id->string(), relation_index, after_cursor, limit);
        if (!page) {
            span.fail(page.error(), "read_psm_semantic_explanation_page");
            throw RpcError{-32000, page.error().message};
        }

        JsonValue relation = nullptr;
        if (page->relation) {
            auto payload = JsonValue::parse(page->relation->payload_json);
            if (!payload.is_object()) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                    "PSM semantic-relation index contains invalid JSON payload");
                span.fail(error, "decode_psm_explanation_relation");
                throw RpcError{-32000, error.message};
            }
            relation = object({{"relationIndex", static_cast<std::int64_t>(page->relation->relation_index)},
                               {"sourceFunctionKey", page->relation->source_function_key},
                               {"sourceNodeKind", page->relation->source_node_kind},
                               {"sourceLocalId", full_width_local_id_json(page->relation->source_local_id)},
                               {"destinationFunctionKey", page->relation->destination_function_key},
                               {"destinationNodeKind", page->relation->destination_node_kind},
                               {"destinationLocalId", full_width_local_id_json(
                                   page->relation->destination_local_id)},
                               {"relationKind", static_cast<std::int64_t>(page->relation->relation_kind)},
                               {"claim", std::move(payload)}});
        }

        JsonValue::Array proof_items;
        proof_items.reserve(page->proofs.size());
        for (const auto& row : page->proofs) {
            auto payload = JsonValue::parse(row.payload_json);
            if (!payload.is_object()) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                    "PSM semantic-proof index contains invalid JSON payload");
                span.fail(error, "decode_psm_explanation_proof");
                throw RpcError{-32000, error.message};
            }
            const auto* kind = payload.find("kind");
            if (kind == nullptr || !kind->is_string() ||
                (kind->string() != "support_occurrence" && kind->string() != "bundle" &&
                 kind->string() != "bundle_provenance" && kind->string() != "bundle_premise")) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                    "PSM semantic-proof index contains an unsupported proof item kind");
                span.fail(error, "validate_psm_explanation_kind");
                throw RpcError{-32000, error.message};
            }
            JsonValue parent = object({{"kind", "relation"},
                                       {"relationIndex", static_cast<std::int64_t>(relation_index)}});
            if (kind != nullptr && kind->is_string() &&
                (kind->string() == "bundle_provenance" || kind->string() == "bundle_premise")) {
                const auto* bundle_index = payload.find("bundleIndex");
                if (bundle_index == nullptr || !bundle_index->is_integer() || bundle_index->integer() < 0) {
                    const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                        "PSM proof bundle child is missing its stable bundle index");
                    span.fail(error, "validate_psm_explanation_parent");
                    throw RpcError{-32000, error.message};
                }
                parent = object({{"kind", "bundle"}, {"bundleIndex", bundle_index->integer()}});
            }
            proof_items.push_back(object({{"proofIndex", static_cast<std::int64_t>(row.proof_index)},
                                          {"parent", std::move(parent)}, {"item", std::move(payload)}}));
        }
        JsonValue next_cursor = nullptr;
        if (page->next_cursor)
            next_cursor = static_cast<std::int64_t>(page->next_cursor->proof_index);
        auto response = object({{"psmGenerationId", generation_id->string()},
                                {"relationIndex", static_cast<std::int64_t>(relation_index)},
                                {"relation", std::move(relation)}, {"proofItems", std::move(proof_items)},
                                {"nextCursor", std::move(next_cursor)}, {"hasMore", page->has_more},
                                {"readerPin", reader_pin.response_token(page->has_more)}});
        const auto bytes = response.stringify().size();
        span.attribute("recode.program_analysis.psm.generation.id", generation_id->string());
        span.attribute("recode.program_analysis.psm.relation.index", static_cast<std::int64_t>(relation_index));
        span.attribute("recode.program_analysis.psm.explanation.proof_items",
                       static_cast<std::int64_t>(page->proofs.size()));
        span.attribute("recode.program_analysis.psm.explanation.response_bytes", static_cast<std::int64_t>(bytes));
        span.attribute("recode.program_analysis.psm.explanation.has_more", page->has_more);
        span.attribute("recode.program_analysis.psm.explanation.relation_found", page->relation.has_value());
        if (bytes > 1024U * 1024U)
            throw RpcError{-32000, "PSM explanation page exceeds the 1 MiB response limit; reduce limit"};
        reader_pin.complete_page(page->has_more);
        span.result(page->relation ? "read" : "relation_not_found");
        return response;
    }

    /// Reads a generation-pinned group header and a bounded page of contributing function identities.
    [[nodiscard]] JsonValue program_semantics_group(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_semantics.group", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto* generation_id = params.find("psmGenerationId");
        const auto* group_value = params.find("groupId");
        if (generation_id == nullptr || !generation_id->is_string() || generation_id->string().empty() ||
            generation_id->string().size() > 256U || group_value == nullptr || !group_value->is_integer() ||
            group_value->integer() < 0 ||
            static_cast<std::uint64_t>(group_value->integer()) > std::numeric_limits<std::uint32_t>::max())
            throw RpcError{-32602, "psmGenerationId and an unsigned 32-bit groupId are required"};
        std::optional<std::string_view> after_function_key;
        if (const auto* cursor = params.find("afterFunctionKey"); cursor != nullptr && !cursor->is_null()) {
            if (!cursor->is_string() || cursor->string().empty() || cursor->string().size() > 16U * 1024U)
                throw RpcError{-32602, "afterFunctionKey must be null or a bounded nonempty string"};
            after_function_key = cursor->string();
        }
        std::uint32_t limit{32U};
        if (const auto* requested = params.find("limit"); requested != nullptr) {
            if (!requested->is_integer() || requested->integer() < 1 || requested->integer() > 32)
                throw RpcError{-32602, "limit must be an integer from 1 through 32"};
            limit = static_cast<std::uint32_t>(requested->integer());
        }
        const auto group_id = static_cast<std::uint32_t>(group_value->integer());
        const auto facade = require_facade();
        AnalysisBundleReaderLease reader_pin{facade, params, generation_id->string(), true};
        const auto page = facade->program_semantic_model_group_summary(
            generation_id->string(), group_id, after_function_key, limit);
        if (!page) {
            span.fail(page.error(), "read_psm_group_summary_page");
            throw RpcError{-32000, page.error().message};
        }
        const auto& summary = page->summary;
        JsonValue::Array contributors;
        for (const auto& contributor : page->contributors)
            contributors.emplace_back(object({{"functionKey", contributor.function_key},
                {"functionRootCount", static_cast<std::int64_t>(contributor.function_root_count)}}));
        const auto optional_id = [](const std::optional<std::uint32_t>& value) -> JsonValue {
            return value ? JsonValue{static_cast<std::int64_t>(*value)} : JsonValue{nullptr};
        };
        auto response = object({{"psmGenerationId", generation_id->string()},
            {"group", object({{"groupId", static_cast<std::int64_t>(summary.group_id)},
                {"rootCount", static_cast<std::int64_t>(summary.root_count)},
                {"fieldCount", static_cast<std::int64_t>(summary.field_count)},
                {"relatedGroupCount", static_cast<std::int64_t>(summary.related_group_count)},
                {"incomplete", summary.incomplete}, {"stackActivationAmbiguous", summary.stack_activation_ambiguous},
                {"observedLayoutShape", optional_id(summary.observed_layout_shape)},
                {"abstractRegion", optional_id(summary.abstract_region)}})},
            {"contributors", std::move(contributors)},
            {"nextFunctionKey", page->next_function_key ? JsonValue{*page->next_function_key} : JsonValue{nullptr}},
            {"hasMore", page->has_more},
            {"readerPin", reader_pin.response_token(page->has_more)}});
        const auto bytes = response.stringify().size();
        span.attribute("recode.program_analysis.psm_generation.id", generation_id->string());
        span.attribute("recode.program_analysis.psm.group_id", static_cast<std::int64_t>(group_id));
        span.attribute("recode.program_analysis.psm.group_summary.contributors",
                       static_cast<std::int64_t>(page->contributors.size()));
        span.attribute("recode.program_analysis.psm.group_summary.has_more", page->has_more);
        span.attribute("recode.program_analysis.psm.group_summary.response_bytes", static_cast<std::int64_t>(bytes));
        if (bytes > 1024U * 1024U)
            throw RpcError{-32000, "PSM group summary exceeds the 1 MiB response limit; reduce limit"};
        reader_pin.complete_page(page->has_more);
        span.result("read");
        return response;
    }

    /// Reads one typed caller/guard context by its deduplicated context ID, without loading the model snapshot.
    [[nodiscard]] JsonValue program_semantics_context(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_semantics.context", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto* generation_id = params.find("psmGenerationId");
        const auto* context_value = params.find("contextId");
        if (generation_id == nullptr || !generation_id->is_string() || generation_id->string().empty() ||
            generation_id->string().size() > 256U || context_value == nullptr || !context_value->is_integer() ||
            context_value->integer() < 0 ||
            static_cast<std::uint64_t>(context_value->integer()) > std::numeric_limits<std::uint32_t>::max())
            throw RpcError{-32602, "psmGenerationId and an unsigned 32-bit contextId are required"};
        const auto context_id = static_cast<std::uint32_t>(context_value->integer());
        const auto facade = require_facade();
        AnalysisBundleReaderLease reader_pin{facade, params, generation_id->string(), true};
        const auto payload = facade->program_semantic_model_context(generation_id->string(), context_id);
        if (!payload) {
            span.fail(payload.error(), "read_psm_context_index_entry");
            throw RpcError{-32000, payload.error().message};
        }
        JsonValue context = nullptr;
        if (payload->has_value()) {
            try {
                context = JsonValue::parse(**payload);
            } catch (const std::exception& exception) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                    std::string{"PSM context-index JSON payload is corrupt: "} + exception.what());
                span.fail(error, "decode_context_index_payload");
                throw RpcError{-32000, error.message};
            }
            if (!context.is_object())
                throw RpcError{-32000, "PSM context-index JSON payload is not an object"};
        }
        auto response = object({{"psmGenerationId", generation_id->string()},
                                {"contextId", static_cast<std::int64_t>(context_id)},
                                {"found", payload->has_value()}, {"context", std::move(context)}});
        const auto bytes = response.stringify().size();
        span.attribute("recode.program_analysis.psm.generation.id", generation_id->string());
        span.attribute("recode.program_analysis.psm.context_id", static_cast<std::int64_t>(context_id));
        span.attribute("recode.program_analysis.psm.context_found", payload->has_value());
        span.attribute("recode.program_analysis.psm.context_response_bytes", static_cast<std::int64_t>(bytes));
        if (bytes > 1024U * 1024U)
            throw RpcError{-32000, "PSM context exceeds the 1 MiB response limit"};
        reader_pin.complete_page(false);
        span.result(payload->has_value() ? "read" : "not_found");
        return response;
    }

    /// Reads a bounded page of unresolved PSM dependencies using a generation-scoped SQLite index.
    [[nodiscard]] JsonValue program_semantics_frontiers(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_semantics.frontiers", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto* generation_id = params.find("psmGenerationId");
        if (generation_id == nullptr || !generation_id->is_string() || generation_id->string().empty() ||
            generation_id->string().size() > 256U)
            throw RpcError{-32602, "psmGenerationId must be a nonempty bounded string"};
        std::optional<std::string_view> function_key;
        if (const auto* value = params.find("functionKey"); value != nullptr && !value->is_null()) {
            if (!value->is_string() || value->string().empty() || value->string().size() > 16U * 1024U)
                throw RpcError{-32602, "functionKey must be null or a bounded nonempty string"};
            function_key = value->string();
        }
        std::optional<std::uint32_t> group_id;
        if (const auto* value = params.find("groupId"); value != nullptr && !value->is_null()) {
            if (!value->is_integer() || value->integer() < 0 ||
                static_cast<std::uint64_t>(value->integer()) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "groupId must be null or an unsigned 32-bit integer"};
            group_id = static_cast<std::uint32_t>(value->integer());
        }
        std::optional<std::string_view> reason;
        if (const auto* value = params.find("reason"); value != nullptr && !value->is_null()) {
            if (!value->is_string() || value->string().empty() || value->string().size() > 1024U)
                throw RpcError{-32602, "reason must be null or a bounded nonempty string"};
            reason = value->string();
        }
        if (static_cast<unsigned>(function_key.has_value()) + static_cast<unsigned>(group_id.has_value()) +
                static_cast<unsigned>(reason.has_value()) > 1U)
            throw RpcError{-32602, "choose at most one frontier selector: functionKey, groupId, or reason"};
        std::optional<std::uint32_t> after_frontier_index;
        if (const auto* cursor = params.find("afterFrontierIndex"); cursor != nullptr && !cursor->is_null()) {
            if (!cursor->is_integer() || cursor->integer() < 0 ||
                static_cast<std::uint64_t>(cursor->integer()) > std::numeric_limits<std::uint32_t>::max())
                throw RpcError{-32602, "afterFrontierIndex must be null or an unsigned 32-bit integer"};
            after_frontier_index = static_cast<std::uint32_t>(cursor->integer());
        }
        std::uint32_t limit{64U};
        if (const auto* requested = params.find("limit"); requested != nullptr) {
            if (!requested->is_integer() || requested->integer() < 1 || requested->integer() > 128)
                throw RpcError{-32602, "limit must be an integer from 1 through 128"};
            limit = static_cast<std::uint32_t>(requested->integer());
        }
        const auto facade = require_facade();
        AnalysisBundleReaderLease reader_pin{facade, params, generation_id->string(), true};
        const auto page = facade->program_semantic_model_frontiers(
            generation_id->string(), function_key, group_id, reason, after_frontier_index, limit);
        if (!page) {
            span.fail(page.error(), "read_psm_frontier_index_page");
            throw RpcError{-32000, page.error().message};
        }
        JsonValue::Array frontiers;
        frontiers.reserve(page->frontiers.size());
        for (const auto& row : page->frontiers) {
            JsonValue payload;
            try {
                payload = JsonValue::parse(row.payload_json);
            } catch (const std::exception& exception) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                    std::string{"PSM frontier-index JSON payload is corrupt: "} + exception.what());
                span.fail(error, "decode_frontier_index_payload");
                throw RpcError{-32000, error.message};
            }
            if (!payload.is_object())
                throw RpcError{-32000, "PSM frontier-index JSON payload is not an object"};
            frontiers.push_back(std::move(payload));
        }
        auto response = object({{"psmGenerationId", generation_id->string()}, {"frontiers", std::move(frontiers)},
            {"nextFrontierIndex", page->next_frontier_index
                ? JsonValue{static_cast<std::int64_t>(*page->next_frontier_index)} : JsonValue{nullptr}},
            {"hasMore", page->has_more}, {"readerPin", reader_pin.response_token(page->has_more)}});
        const auto bytes = response.stringify().size();
        span.attribute("recode.program_analysis.psm.generation.id", generation_id->string());
        span.attribute("recode.program_analysis.psm.frontier_page.rows",
                       static_cast<std::int64_t>(page->frontiers.size()));
        span.attribute("recode.program_analysis.psm.frontier_page.has_more", page->has_more);
        span.attribute("recode.program_analysis.psm.frontier_page.response_bytes", static_cast<std::int64_t>(bytes));
        if (bytes > 1024U * 1024U)
            throw RpcError{-32000, "PSM frontier page exceeds the 1 MiB response limit; reduce limit"};
        reader_pin.complete_page(page->has_more);
        span.result("read");
        return response;
    }

    /// Reads one bounded indexed CALLIND resolution page for a function in a pinned semantic generation.
    [[nodiscard]] JsonValue program_semantics_dispatch(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_semantics.dispatch", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto* generation_id = params.find("psmGenerationId");
        const auto* function_key = params.find("functionKey");
        if (generation_id == nullptr || !generation_id->is_string() || generation_id->string().empty() ||
            generation_id->string().size() > 256U || function_key == nullptr || !function_key->is_string() ||
            function_key->string().empty() || function_key->string().size() > 16U * 1024U)
            throw RpcError{-32602, "psmGenerationId and functionKey must be nonempty bounded strings"};
        std::optional<std::string_view> callsite_anchor;
        if (const auto* value = params.find("callsiteAnchor"); value != nullptr && !value->is_null()) {
            if (!value->is_string() || value->string().empty() || value->string().size() > 4096U)
                throw RpcError{-32602, "callsiteAnchor must be null or a bounded nonempty stable anchor"};
            callsite_anchor = value->string();
        }
        std::optional<std::string_view> after_callsite_anchor;
        if (const auto* value = params.find("afterCallsiteAnchor"); value != nullptr && !value->is_null()) {
            if (!value->is_string() || value->string().empty() || value->string().size() > 4096U)
                throw RpcError{-32602, "afterCallsiteAnchor must be null or a bounded nonempty stable anchor"};
            after_callsite_anchor = value->string();
        }
        if (callsite_anchor && after_callsite_anchor)
            throw RpcError{-32602, "choose either exact callsiteAnchor or afterCallsiteAnchor"};
        std::uint32_t limit{32U};
        if (const auto* requested = params.find("limit"); requested != nullptr) {
            if (!requested->is_integer() || requested->integer() < 1 || requested->integer() > 128)
                throw RpcError{-32602, "limit must be an integer from 1 through 128"};
            limit = static_cast<std::uint32_t>(requested->integer());
        }
        const auto facade = require_facade();
        AnalysisBundleReaderLease reader_pin{facade, params, generation_id->string(), true};
        const auto page = facade->program_semantic_model_dispatch(
            generation_id->string(), function_key->string(), callsite_anchor, after_callsite_anchor, limit);
        if (!page) {
            span.fail(page.error(), "read_psm_dispatch_index_page");
            throw RpcError{-32000, page.error().message};
        }
        JsonValue::Array dispatches;
        dispatches.reserve(page->dispatches.size());
        for (const auto& dispatch : page->dispatches) {
            JsonValue payload;
            try {
                payload = JsonValue::parse(dispatch.payload_json);
            } catch (const std::exception& exception) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                    std::string{"PSM dispatch-index JSON payload is corrupt: "} + exception.what());
                span.fail(error, "decode_dispatch_index_payload");
                throw RpcError{-32000, error.message};
            }
            if (!payload.is_object() || !payload.find("callsite") || !payload.find("candidateEntries") ||
                !payload.find("candidateFunctions") || !payload.find("imageReads") || !payload.find("valueFlow"))
                throw RpcError{-32000, "PSM dispatch-index payload is missing required proof fields"};
            dispatches.push_back(object({{"functionKey", dispatch.function_key},
                {"callsiteAnchor", dispatch.callsite_anchor}, {"fact", std::move(payload)}}));
        }
        auto response = object({{"psmGenerationId", generation_id->string()},
            {"functionKey", function_key->string()}, {"dispatches", std::move(dispatches)},
            {"nextCallsiteAnchor", page->next_callsite_anchor
                ? JsonValue{*page->next_callsite_anchor} : JsonValue{nullptr}},
            {"hasMore", page->has_more}, {"readerPin", reader_pin.response_token(page->has_more)}});
        const auto bytes = response.stringify().size();
        span.attribute("recode.program_analysis.psm.generation.id", generation_id->string());
        span.attribute("recode.program_analysis.psm.function_key", function_key->string());
        span.attribute("recode.program_analysis.psm.dispatch_page.rows",
                       static_cast<std::int64_t>(page->dispatches.size()));
        span.attribute("recode.program_analysis.psm.dispatch_page.has_more", page->has_more);
        span.attribute("recode.program_analysis.psm.dispatch_page.response_bytes", static_cast<std::int64_t>(bytes));
        if (bytes > 1024U * 1024U)
            throw RpcError{-32000, "PSM dispatch page exceeds the 1 MiB response limit; reduce limit"};
        reader_pin.complete_page(page->has_more);
        span.result("read");
        return response;
    }

    /// Reads persisted PSM tag assignments without conflating them with separately scoped client overlays.
    [[nodiscard]] JsonValue program_semantics_tags(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_semantics.tags", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto* generation_id = params.find("psmGenerationId");
        if (generation_id == nullptr || !generation_id->is_string() || generation_id->string().empty() ||
            generation_id->string().size() > 256U)
            throw RpcError{-32602, "psmGenerationId must be a nonempty bounded string"};
        std::optional<std::string_view> tag;
        if (const auto* value = params.find("tag"); value != nullptr && !value->is_null()) {
            if (!value->is_string() || value->string().empty() || value->string().size() > 4096U)
                throw RpcError{-32602, "tag must be null or a bounded nonempty string"};
            tag = value->string();
        }
        std::optional<std::uint64_t> after_assignment_index;
        if (const auto* value = params.find("afterAssignmentIndex"); value != nullptr && !value->is_null())
            after_assignment_index = full_width_local_id(value, "afterAssignmentIndex");
        std::uint32_t limit{64U};
        if (const auto* requested = params.find("limit"); requested != nullptr) {
            if (!requested->is_integer() || requested->integer() < 1 || requested->integer() > 128)
                throw RpcError{-32602, "limit must be an integer from 1 through 128"};
            limit = static_cast<std::uint32_t>(requested->integer());
        }
        const auto facade = require_facade();
        AnalysisBundleReaderLease reader_pin{facade, params, generation_id->string(), true};
        const auto page = facade->program_semantic_model_tags(
            generation_id->string(), tag, after_assignment_index, limit);
        if (!page) {
            span.fail(page.error(), "read_psm_tag_assignment_page");
            throw RpcError{-32000, page.error().message};
        }
        constexpr std::array<std::string_view, 4U> strength_names{"must", "may", "hypothesis", "unknown"};
        JsonValue::Array assignments;
        assignments.reserve(page->assignments.size());
        for (const auto& assignment : page->assignments) {
            if (assignment.strength >= strength_names.size())
                throw RpcError{-32000, "PSM tag assignment contains an unknown evidence-strength code"};
            assignments.emplace_back(object({
                {"assignmentIndex", full_width_local_id_json(assignment.assignment_index)},
                {"tag", assignment.tag},
                {"semanticDomain", static_cast<std::int64_t>(assignment.semantic_domain)},
                {"contextId", static_cast<std::int64_t>(assignment.context_id)},
                {"strength", std::string{strength_names[assignment.strength]}}}));
        }
        auto response = object({
            {"psmGenerationId", generation_id->string()}, {"assignments", std::move(assignments)},
            {"nextAssignmentIndex", page->next_assignment_index
                ? full_width_local_id_json(*page->next_assignment_index) : JsonValue{nullptr}},
            {"hasMore", page->has_more},
            {"readerPin", reader_pin.response_token(page->has_more)},
            {"source", "psm_generation"},
            {"overlayId", nullptr}});
        const auto bytes = response.stringify().size();
        span.attribute("recode.program_analysis.psm.generation.id", generation_id->string());
        span.attribute("recode.program_analysis.psm.tag_assignment_page.rows",
                       static_cast<std::int64_t>(page->assignments.size()));
        span.attribute("recode.program_analysis.psm.tag_assignment_page.has_more", page->has_more);
        span.attribute("recode.program_analysis.psm.tag_assignment_page.response_bytes",
                       static_cast<std::int64_t>(bytes));
        if (tag)
            span.attribute("recode.program_analysis.psm.tag_assignment_page.filtered", true);
        if (bytes > 1024U * 1024U)
            throw RpcError{-32000, "PSM tag-assignment page exceeds the 1 MiB response limit; reduce limit"};
        reader_pin.complete_page(page->has_more);
        span.result("read");
        return response;
    }

    /// Resolves one project function identity to its exact membership row in a sealed active DFG generation.
    /// @param params Requires generationId and project functionId.
    /// @return Function display metadata and the exact stable graph key, without scanning membership pages.
    [[nodiscard]] JsonValue program_analysis_dfg_function_for_id(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_analysis.dfg_function_for_id", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto* generation_id = params.find("generationId");
        const auto* function_id = params.find("functionId");
        if (generation_id == nullptr || !generation_id->is_string() || generation_id->string().empty() ||
            generation_id->string().size() > 256U || function_id == nullptr || !function_id->is_string() ||
            function_id->string().empty() || function_id->string().size() > 16U * 1024U)
            throw RpcError{-32602, "generationId and functionId must be nonempty bounded strings"};
        const auto facade = require_facade();
        const auto active = facade->active_global_dfg_generation();
        if (!active) {
            span.fail(active.error(), "read_active_generation");
            throw RpcError{-32000, active.error().message};
        }
        const auto current_revision = facade->state().revision.value;
        if (!active->has_value() || active->value().generation_id != generation_id->string() ||
            active->value().source_revision != current_revision) {
            const auto error = core::Error::make(core::DiagnosticCode::conflict,
                                                 "Selected Global DFG generation is not active and fresh");
            span.fail(error, "validate_generation_pin");
            throw RpcError{-32000, error.message};
        }
        AnalysisBundleReaderLease reader_pin{facade, params, generation_id->string(), false};
        const auto project_query = facade->query();
        if (!project_query) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Project function identity query is unavailable");
            span.fail(error, "resolve_project_query");
            throw RpcError{-32000, error.message};
        }
        const auto function = project_query->function_by_identity(function_id->string());
        if (!function) {
            span.fail(function.error(), "read_function_identity");
            throw RpcError{-32000, function.error().message};
        }
        if (!function->has_value())
            throw RpcError{-32000, "Selected function identity does not exist in the current project"};
        const auto& selected = function->value();
        const auto key = selected.key.entity.value() + "@" + selected.key.entry.space.name() + ":" +
                         std::to_string(selected.key.entry.offset);
        const auto member = facade->global_dfg_generation_function(generation_id->string(), key);
        if (!member) {
            span.fail(member.error(), "read_exact_generation_membership");
            throw RpcError{-32000, member.error().message};
        }
        const auto availability = member->availability == program_analysis::DfgFunctionAvailability::built
                                      ? "built"
                                  : member->availability == program_analysis::DfgFunctionAvailability::external
                                      ? "external"
                                      : "unavailable";
        span.attribute("recode.program_analysis.dfg_generation.id", generation_id->string());
        span.attribute("recode.program_analysis.function.key_bytes", static_cast<std::int64_t>(key.size()));
        span.attribute("recode.program_analysis.function.availability", availability);
        reader_pin.complete_page(false);
        span.result("resolved");
        return object({{"generationId", generation_id->string()}, {"functionId", function_id->string()},
                       {"functionKey", key}, {"name", selected.name},
                       {"entryAddress", core::format_address(selected.key.entry)}, {"availability", availability},
                       {"graphRevision", bounded_count(member->graph_revision)},
                       {"sourceBodyRevision", bounded_count(member->source_body_revision)},
                       {"frontierReason", member->frontier_reason}});
    }

    /// Resolves one exact local graph from the active generation and returns its bounded renderer summary.
    /// @param params Requires generationId and canonical functionKey from a membership page.
    /// @return Counts and CFG completeness for opening the selected function-local graph view.
    [[nodiscard]] JsonValue program_analysis_dfg_function_summary(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_analysis.dfg_function_summary", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto* generation_id = params.find("generationId");
        const auto* function_key = params.find("functionKey");
        if (generation_id == nullptr || !generation_id->is_string() || generation_id->string().empty() ||
            generation_id->string().size() > 256U || function_key == nullptr || !function_key->is_string() ||
            function_key->string().empty() || function_key->string().size() > 16U * 1024U)
            throw RpcError{-32602, "generationId and functionKey must be nonempty bounded strings"};
        const auto facade = require_facade();
        AnalysisBundleReaderLease reader_pin{facade, params, generation_id->string(), false};
        auto graph = facade->lease_global_dfg_generation_function(generation_id->string(), function_key->string());
        if (!graph) {
            span.fail(graph.error(), "lease_selected_generation_graph");
            throw RpcError{-32000, graph.error().message};
        }
        span.attribute("recode.program_analysis.dfg_generation.id", generation_id->string());
        span.attribute("recode.program_analysis.graph_revision", static_cast<std::int64_t>((*graph)->graph_version));
        span.attribute("recode.program_analysis.operation_count", static_cast<std::int64_t>((*graph)->operations.size()));
        span.attribute("recode.program_analysis.value_count", static_cast<std::int64_t>((*graph)->values.size()));
        auto response = object({{"generationId", generation_id->string()}, {"functionKey", function_key->string()},
                       {"graphRevision", bounded_count((*graph)->graph_version)},
                       {"schemaVersion", static_cast<std::int64_t>((*graph)->schema_version)},
                       {"counts", object({{"blocks", bounded_count((*graph)->blocks.size())},
                                           {"cfgEdges", bounded_count((*graph)->cfg_edges.size())},
                                           {"operations", bounded_count((*graph)->operations.size())},
                                           {"values", bounded_count((*graph)->values.size())},
                                           {"memoryAccesses", bounded_count((*graph)->memory_accesses.size())},
                                           {"callBoundaries", bounded_count((*graph)->call_boundaries.size())}})},
                       {"cfgIncomplete", (*graph)->cfg_incomplete},
                       {"hasUnmodeledControlFlow", (*graph)->has_unmodeled_control_flow}});
        reader_pin.complete_page(false);
        span.result("read");
        return response;
    }

    /// Reads one bounded section page from a selected immutable local graph.
    /// @param params Requires generationId, functionKey, and section; accepts offset and pageSize (1..128).
    /// @return A deterministic page of blocks, CFG edges, operations, values, memory accesses, or call boundaries.
    /// The generation membership pins the graph revision, so offsets remain stable for the complete view session.
    [[nodiscard]] JsonValue program_analysis_dfg_function_page(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_analysis.dfg_function_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto* generation_id = params.find("generationId");
        const auto* function_key = params.find("functionKey");
        const auto* section_value = params.find("section");
        if (generation_id == nullptr || !generation_id->is_string() || generation_id->string().empty() ||
            generation_id->string().size() > 256U || function_key == nullptr || !function_key->is_string() ||
            function_key->string().empty() || function_key->string().size() > 16U * 1024U ||
            section_value == nullptr || !section_value->is_string())
            throw RpcError{-32602, "generationId, functionKey, and section must be nonempty bounded strings"};

        std::uint64_t offset{};
        if (const auto* requested_offset = params.find("offset"); requested_offset != nullptr) {
            if (!requested_offset->is_integer() || requested_offset->integer() < 0)
                throw RpcError{-32602, "offset must be a nonnegative integer"};
            offset = static_cast<std::uint64_t>(requested_offset->integer());
        }
        std::uint32_t page_size{64U};
        if (const auto* requested_size = params.find("pageSize"); requested_size != nullptr) {
            if (!requested_size->is_integer() || requested_size->integer() < 1 || requested_size->integer() > 128)
                throw RpcError{-32602, "pageSize must be an integer from 1 through 128"};
            page_size = static_cast<std::uint32_t>(requested_size->integer());
        }

        const auto section = recode::runtime::program_analysis::parse_dfg_graph_section(section_value->string());
        if (!section)
            throw RpcError{-32602, "section must be blocks, cfgEdges, operations, values, memoryAccesses, or callBoundaries"};
        const auto facade = require_facade();
        AnalysisBundleReaderLease reader_pin{facade, params, generation_id->string(), false};
        const auto page = facade->global_dfg_generation_function_section_page(
            generation_id->string(), function_key->string(), *section, offset, page_size);
        if (!page) {
            span.fail(page.error(), "read_persisted_graph_section_page");
            const auto rpc_code = page.error().code == core::DiagnosticCode::invalid_argument ? -32602 : -32000;
            throw RpcError{rpc_code, page.error().message};
        }
        JsonValue::Array rows;
        rows.reserve(page->rows_json.size());
        for (const auto& row_json : page->rows_json) {
            try {
                auto row = JsonValue::parse(row_json);
                if (!row.is_object())
                    throw RpcError{-32000, "Persisted Global DFG page contains a non-object row"};
                rows.emplace_back(std::move(row));
            } catch (const RpcError&) {
                throw;
            } catch (const std::exception&) {
                auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                               "Persisted Global DFG page contains invalid JSON");
                span.fail(error, "parse_persisted_graph_page_row");
                throw RpcError{-32000, error.message};
            }
        }
        const auto next = offset + static_cast<std::uint64_t>(rows.size());
        const auto has_more = page->has_more;
        span.attribute("recode.program_analysis.dfg_generation.id", generation_id->string());
        span.attribute("recode.program_analysis.graph_revision", static_cast<std::int64_t>(page->graph_revision));
        span.attribute("recode.program_analysis.graph_section", section_value->string());
        span.attribute("recode.program_analysis.graph_page.offset", static_cast<std::int64_t>(offset));
        span.attribute("recode.program_analysis.graph_page.rows", static_cast<std::int64_t>(rows.size()));
        span.attribute("recode.program_analysis.graph_page.total_rows", static_cast<std::int64_t>(page->total_rows));
        span.attribute("recode.program_analysis.graph_page.has_more", has_more);
        auto response = object({{"generationId", generation_id->string()}, {"functionKey", function_key->string()},
                                {"graphRevision", bounded_count(page->graph_revision)},
                                {"section", section_value->string()}, {"offset", bounded_count(offset)},
                                {"total", bounded_count(page->total_rows)},
                                {"rows", std::move(rows)},
                                {"nextOffset", has_more ? JsonValue{bounded_count(next)} : JsonValue{nullptr}},
                                {"hasMore", has_more},
                                {"readerPin", reader_pin.response_token(has_more)}});
        const auto response_bytes = response.stringify().size();
        span.attribute("recode.program_analysis.graph_page.response_bytes",
                       static_cast<std::int64_t>(response_bytes));
        if (response_bytes > 1024U * 1024U)
            throw RpcError{-32000, "Selected graph page exceeds the 1 MiB response limit; reduce pageSize"};
        reader_pin.complete_page(has_more);
        span.result("read");
        return response;
    }

    /// Runs one cursor page of transparent range-aware value-flow over the selected active DFG generation.
    /// @param params Requires generationId/functionKey and either a valueId origin or the returned opaque cursor.
    /// @return Canonical values, source-to-destination transitions, bit maps, guards, provenance, and frontiers.
    [[nodiscard]] JsonValue program_analysis_dfg_value_flow_page(const JsonValue& params) const {
        using namespace recode::core::contracts;
        telemetry::Span span{"rpc.program_analysis.dfg_value_flow_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        const auto* generation_id = params.find("generationId");
        const auto* function_key = params.find("functionKey");
        if (generation_id == nullptr || !generation_id->is_string() || generation_id->string().empty() ||
            generation_id->string().size() > 256U || function_key == nullptr || !function_key->is_string() ||
            function_key->string().empty() || function_key->string().size() > 16U * 1024U)
            throw RpcError{-32602, "generationId and functionKey must be nonempty bounded strings"};
        const auto facade = require_facade();
        const auto parse_uint64 = [](const JsonValue& value, std::string_view field) -> std::uint64_t {
            if (!value.is_string() || value.string().empty() || value.string().size() > 20U)
                throw RpcError{-32602, std::string{field} + " must be an unsigned decimal string"};
            std::uint64_t parsed{};
            const auto [end, error] = std::from_chars(value.string().data(),
                                                      value.string().data() + value.string().size(), parsed);
            if (error != std::errc{} || end != value.string().data() + value.string().size())
                throw RpcError{-32602, std::string{field} + " must be an unsigned decimal string"};
            return parsed;
        };
        const auto parse_unsigned_json = [&](const JsonValue& value, std::string_view field) -> std::uint64_t {
            if (value.is_integer()) {
                if (value.integer() < 0)
                    throw RpcError{-32000, std::string{field} + " contains a negative persisted value"};
                return static_cast<std::uint64_t>(value.integer());
            }
            return parse_uint64(value, field);
        };
        bool forward{true};
        const auto* direction = params.find("direction");
        if (direction != nullptr) {
            if (!direction->is_string() || (direction->string() != "forward" && direction->string() != "backward"))
                throw RpcError{-32602, "direction must be forward or backward"};
            forward = direction->string() == "forward";
        }
        std::uint32_t limit{128U};
        if (const auto* requested = params.find("limit"); requested != nullptr) {
            if (!requested->is_integer() || requested->integer() < 1 || requested->integer() > 256)
                throw RpcError{-32602, "limit must be an integer from 1 through 256"};
            limit = static_cast<std::uint32_t>(requested->integer());
        }
        std::uint32_t work_items{128U};
        if (const auto* requested = params.find("workItems"); requested != nullptr) {
            if (!requested->is_integer() || requested->integer() < 1 || requested->integer() > 512)
                throw RpcError{-32602, "workItems must be an integer from 1 through 512"};
            work_items = static_cast<std::uint32_t>(requested->integer());
        }

        const auto* wire_cursor = params.find("cursor");
        const bool starting_traversal = wire_cursor == nullptr || wire_cursor->is_null();
        struct BundlePinGuard final {
            std::shared_ptr<api::ProjectFacade> facade;
            std::optional<program_analysis::ProgramAnalysisBundleReadPin> pin;
            bool retain_for_cursor{};
            ~BundlePinGuard() noexcept {
                if (!pin || retain_for_cursor || !facade)
                    return;
                try {
                    const auto released = facade->release_program_analysis_bundle_pin(pin->pin_id, pin->owner_id);
                    if (!released)
                        telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                                  "release_value_flow_bundle_pin", released.error());
                } catch (...) {
                    telemetry::log(telemetry::Severity::warning, "program_analysis",
                                   "Failed to release a value-flow bundle pin during request cleanup");
                }
            }
        } bundle_pin_guard{facade};
        if (starting_traversal) {
            const auto owner = new_analysis_cursor_pin_owner(generation_id->string());
            const auto pin = facade->pin_active_program_analysis_bundle(owner);
            if (!pin) {
                span.fail(pin.error(), "pin_active_analysis_bundle");
                throw RpcError{-32000, pin.error().message};
            }
            bundle_pin_guard.pin = *pin;
            if (pin->bundle.dfg_generation_id != generation_id->string()) {
                const auto error = core::Error::make(core::DiagnosticCode::conflict,
                                                     "Value-flow root generation is not the active pinned bundle");
                span.fail(error, "validate_pinned_analysis_generation");
                throw RpcError{-32000, error.message};
            }
        } else {
            if (!wire_cursor->is_object() || wire_cursor->find("bundlePinId") == nullptr ||
                wire_cursor->find("bundlePinOwner") == nullptr ||
                !wire_cursor->at("bundlePinOwner").is_string() ||
                wire_cursor->at("bundlePinOwner").string().empty() ||
                wire_cursor->at("bundlePinOwner").string().size() > 256U ||
                wire_cursor->find("bundleId") == nullptr || !wire_cursor->at("bundleId").is_string() ||
                wire_cursor->at("bundleId").string().empty() || wire_cursor->at("bundleId").string().size() > 256U)
                throw RpcError{-32602, "cursor is missing a bounded analysis bundle pin"};
            const auto pin_id = parse_uint64(wire_cursor->at("bundlePinId"), "cursor.bundlePinId");
            const auto& owner = wire_cursor->at("bundlePinOwner").string();
            const auto pin = facade->renew_program_analysis_bundle_pin(pin_id, owner);
            if (!pin) {
                span.fail(pin.error(), "renew_analysis_bundle_pin");
                throw RpcError{-32000, pin.error().message};
            }
            // Transfer the renewed lease into the request guard before validating client-echoed identity fields.
            // A malformed cursor must not keep a refreshed persistent pin alive after this request fails.
            bundle_pin_guard.pin = *pin;
            if (pin->bundle.bundle_id != wire_cursor->at("bundleId").string() ||
                pin->bundle.dfg_generation_id != generation_id->string())
                throw RpcError{-32602, "cursor bundle pin does not match its selected DFG generation"};
        }

        auto root_graph = facade->lease_global_dfg_generation_function(generation_id->string(), function_key->string());
        if (!root_graph) {
            span.fail(root_graph.error(), "lease_value_flow_root");
            throw RpcError{-32000, root_graph.error().message};
        }

        GlobalDfgValueFlowPageRequest request;
        request.limit = limit;
        request.work_items = work_items;
        request.forward = forward;
        if (wire_cursor != nullptr && !wire_cursor->is_null()) {
            if (!wire_cursor->is_object() || wire_cursor->find("generationId") == nullptr ||
                !wire_cursor->at("generationId").is_string() ||
                wire_cursor->at("generationId").string() != generation_id->string() ||
                wire_cursor->find("functionKey") == nullptr || !wire_cursor->at("functionKey").is_string() ||
                wire_cursor->at("functionKey").string() != function_key->string())
                throw RpcError{-32602, "cursor must be an object pinned to this generation and root function"};
            for (const auto field : {"serviceInstance", "sessionIdentity", "targetSnapshotVersion", "forward",
                                     "nextNodeIndex", "nextTransitionIndex", "nextFrontierIndex", "pageSequence"})
                if (wire_cursor->find(field) == nullptr)
                    throw RpcError{-32602, std::string{"cursor is missing field: "} + field};
            GlobalDfgValueFlowCursor cursor;
            cursor.service_instance = parse_uint64(wire_cursor->at("serviceInstance"), "cursor.serviceInstance");
            cursor.session_identity = parse_uint64(wire_cursor->at("sessionIdentity"), "cursor.sessionIdentity");
            cursor.target_snapshot_version =
                parse_uint64(wire_cursor->at("targetSnapshotVersion"), "cursor.targetSnapshotVersion");
            if (!wire_cursor->at("forward").is_boolean())
                throw RpcError{-32602, "cursor.forward must be a boolean"};
            cursor.forward = wire_cursor->at("forward").boolean();
            if (direction == nullptr)
                forward = cursor.forward;
            else if (cursor.forward != forward)
                throw RpcError{-32602, "direction must match cursor.forward"};
            cursor.next_node_index = parse_uint64(wire_cursor->at("nextNodeIndex"), "cursor.nextNodeIndex");
            cursor.next_transition_index =
                parse_uint64(wire_cursor->at("nextTransitionIndex"), "cursor.nextTransitionIndex");
            cursor.next_frontier_index =
                parse_uint64(wire_cursor->at("nextFrontierIndex"), "cursor.nextFrontierIndex");
            cursor.page_sequence = parse_uint64(wire_cursor->at("pageSequence"), "cursor.pageSequence");
            request.cursor = cursor;
        } else {
            const auto* value_id = params.find("valueId");
            if (value_id == nullptr || !value_id->is_integer() || value_id->integer() <= 0)
                throw RpcError{-32602, "valueId must be a positive integer when starting value-flow traversal"};
            const auto id = static_cast<GlobalDfgId>(value_id->integer());
            if (!(*root_graph)->value_index.contains(id))
                throw RpcError{-32602, "valueId does not exist in the selected root graph revision"};
            GlobalDfgValueFlowOrigin origin;
            origin.function = (*root_graph)->function;
            origin.value = id;
            origin.graph_version = (*root_graph)->graph_version;
            if (const auto* ranges = params.find("ranges"); ranges != nullptr) {
                if (!ranges->is_array() || ranges->array().size() > 32U)
                    throw RpcError{-32602, "ranges must be an array containing at most 32 bit intervals"};
                for (const auto& item : ranges->array()) {
                    if (!item.is_object() || item.find("beginBit") == nullptr || item.find("endBit") == nullptr ||
                        !item.at("beginBit").is_integer() || !item.at("endBit").is_integer() ||
                        item.at("beginBit").integer() < 0 || item.at("endBit").integer() <= item.at("beginBit").integer() ||
                        item.at("endBit").integer() > std::numeric_limits<std::uint32_t>::max())
                        throw RpcError{-32602, "each bit range needs integer beginBit/endBit with 0 <= beginBit < endBit"};
                    origin.ranges.push_back({static_cast<std::uint32_t>(item.at("beginBit").integer()),
                                             static_cast<std::uint32_t>(item.at("endBit").integer())});
                }
            }
            request.origin = std::move(origin);
            request.policy.query.expected_graph_version = (*root_graph)->graph_version;
        }

        // A newly opened project restores the selected body on demand, so the process-local Global DFG call index
        // may not yet contain its callees. Warm the bounded reachable body set and assemble a query-local PSM
        // CALLIND overlay. The overlay is pinned to the selected PSM generation and never mutates global target rows.
        bool call_target_prewarm_truncated{};
        if (starting_traversal) {
            telemetry::Span prewarm_span{"rpc.program_analysis.dfg_call_target_prewarm",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal, "rpc"};
            struct PendingCallTarget final {
                std::string function_key;
                std::size_t depth{};
            };
            constexpr std::size_t maximum_graphs{128U};
            constexpr std::size_t maximum_call_depth{8U};
            constexpr std::size_t maximum_entry_lookups{256U};
            constexpr std::size_t maximum_call_boundaries{4096U};
            constexpr std::size_t maximum_dispatch_candidates_per_call{256U};
            std::vector<PendingCallTarget> pending;
            std::set<std::string> discovered{function_key->string()};
            std::size_t restored_graphs{};
            std::size_t inspected_boundaries{};
            std::size_t entry_lookups{};
            std::size_t dispatch_operation_lookups{};
            std::size_t dispatch_facts{};
            std::optional<std::string> psm_generation_id;
            if (bundle_pin_guard.pin && bundle_pin_guard.pin->bundle.psm_generation_id)
                psm_generation_id = bundle_pin_guard.pin->bundle.psm_generation_id;
            auto query_target_overlay = psm_generation_id
                ? std::make_shared<GlobalDfgQueryAnalysisTargetOverlay>()
                : std::shared_ptr<GlobalDfgQueryAnalysisTargetOverlay>{};
            if (query_target_overlay) {
                query_target_overlay->session_identity = "program-analysis:" + generation_id->string() + ":" +
                                                        *psm_generation_id;
                query_target_overlay->epoch = 1U;
            }
            bool truncated{};
            const auto enqueue_direct_callees = [&](const GlobalDfgLocalGraph& graph, std::size_t depth) {
                if (depth >= maximum_call_depth) {
                    truncated = truncated || !graph.call_boundaries.empty();
                    return;
                }
                const auto code_space = graph.function.entry.space.name();
                std::set<std::pair<std::string, std::uint64_t>> target_entries;
                for (const auto& boundary : graph.call_boundaries) {
                    if (inspected_boundaries >= maximum_call_boundaries) {
                        truncated = true;
                        break;
                    }
                    ++inspected_boundaries;
                    if (boundary.direct_target)
                        target_entries.emplace(code_space, *boundary.direct_target);
                    if (!query_target_overlay || boundary.kind != GlobalDfgCallKind::indirect)
                        continue;
                    if (dispatch_operation_lookups >= maximum_entry_lookups) {
                        truncated = true;
                        continue;
                    }
                    ++dispatch_operation_lookups;
                    const auto dispatch = facade->program_semantic_model_dispatch_for_operation(
                        *psm_generation_id,
                        graph.function.entity.value() + "@" + graph.function.entry.space.name() + ":" +
                            std::to_string(graph.function.entry.offset),
                        boundary.operation);
                    if (!dispatch)
                        throw RpcError{-32000, dispatch.error().message};
                    if (!dispatch->has_value())
                        continue;
                    JsonValue payload;
                    try {
                        payload = JsonValue::parse(dispatch->value().payload_json);
                    } catch (const std::exception& exception) {
                        throw RpcError{-32000, std::string{"Persisted PSM dispatch payload is corrupt: "} +
                                                  exception.what()};
                    }
                    if (!payload.is_object() || !payload.find("callsite") ||
                        !payload.at("callsite").is_object() || !payload.at("callsite").find("localId") ||
                        !payload.at("callsite").find("stableAnchor") ||
                        !payload.find("candidateEntries") || !payload.at("candidateEntries").is_array() ||
                        !payload.find("candidateFunctions") || !payload.at("candidateFunctions").is_array() ||
                        !payload.find("residualUnknown") || !payload.at("residualUnknown").is_boolean())
                        throw RpcError{-32000, "Persisted PSM dispatch payload is missing required target fields"};
                    const auto& callsite = payload.at("callsite");
                    if (parse_unsigned_json(callsite.at("localId"), "dispatch.callsite.localId") !=
                            dispatch->value().operation_local_id ||
                        dispatch->value().operation_local_id != boundary.operation ||
                        !callsite.at("stableAnchor").is_string() ||
                        callsite.at("stableAnchor").string() != dispatch->value().callsite_anchor)
                        throw RpcError{-32000, "Persisted PSM dispatch identity does not match the selected DFG call"};

                    const auto exact_boundary = std::ranges::find(graph.call_boundaries, boundary.operation,
                                                                  &GlobalDfgCallBoundary::operation);
                    if (exact_boundary == graph.call_boundaries.end() || exact_boundary->id != boundary.id ||
                        exact_boundary->kind != GlobalDfgCallKind::indirect)
                        throw RpcError{-32000, "PSM dispatch operation did not resolve to its exact CALLIND boundary"};

                    std::set<core::Address> candidate_addresses;
                    bool candidate_list_truncated{};
                    const auto add_entry = [&](const JsonValue& entry) {
                        if (!entry.is_object() || !entry.find("space") || !entry.at("space").is_string() ||
                            entry.at("space").string().empty() || !entry.find("offset"))
                            throw RpcError{-32000, "Persisted PSM dispatch contains a malformed candidate entry"};
                        if (candidate_addresses.size() >= maximum_dispatch_candidates_per_call) {
                            candidate_list_truncated = true;
                            return;
                        }
                        const auto offset = parse_unsigned_json(entry.at("offset"), "dispatch.candidate.offset");
                        candidate_addresses.emplace(core::Address{
                            core::AddressSpaceId{entry.at("space").string()}, offset});
                    };
                    for (const auto& candidate : payload.at("candidateFunctions").array()) {
                        if (!candidate.is_object() || !candidate.find("entry"))
                            throw RpcError{-32000, "Persisted PSM dispatch contains a malformed candidate function"};
                        add_entry(candidate.at("entry"));
                    }
                    for (const auto& candidate : payload.at("candidateEntries").array())
                        add_entry(candidate);

                    GlobalDfgAnalysisCallTargetFact target_fact;
                    target_fact.call_site = boundary.id;
                    target_fact.candidate_entries.assign(candidate_addresses.begin(), candidate_addresses.end());
                    target_fact.residual_unknown = payload.at("residualUnknown").boolean() || candidate_list_truncated;
                    const auto [fact_iterator, inserted] = query_target_overlay->facts_by_call_site.emplace(
                        boundary.id, std::move(target_fact));
                    if (!inserted)
                        throw RpcError{-32000, "Duplicate PSM dispatch rows resolve to one Global DFG callsite"};
                    ++dispatch_facts;
                    for (const auto& address : fact_iterator->second.candidate_entries)
                        target_entries.emplace(address.space.name(), address.offset);
                    truncated = truncated || candidate_list_truncated;
                }
                for (const auto& [address_space, entry] : target_entries) {
                    if (entry_lookups >= maximum_entry_lookups) {
                        truncated = true;
                        break;
                    }
                    ++entry_lookups;
                    const auto members = facade->global_dfg_generation_functions_at_entry(
                        generation_id->string(), address_space, entry, 16U);
                    if (!members)
                        throw RpcError{-32000, members.error().message};
                    for (const auto& member : *members) {
                        if (member.availability != recode::runtime::program_analysis::DfgFunctionAvailability::built ||
                            !discovered.insert(member.function_key).second)
                            continue;
                        if (pending.size() >= maximum_graphs + 1U) {
                            truncated = true;
                            continue;
                        }
                        pending.push_back(PendingCallTarget{member.function_key, depth + 1U});
                    }
                    if (members->size() == 16U)
                        truncated = true;
                }
            };
            enqueue_direct_callees(**root_graph, 0U);
            for (std::size_t position{}; position < pending.size(); ++position) {
                if (restored_graphs >= maximum_graphs) {
                    truncated = true;
                    break;
                }
                const auto current = pending[position];
                const auto callee = facade->lease_global_dfg_generation_function(
                    generation_id->string(), current.function_key);
                if (!callee) {
                    prewarm_span.fail(callee.error(), "restore_reachable_call_target");
                    throw RpcError{-32000, callee.error().message};
                }
                ++restored_graphs;
                enqueue_direct_callees(**callee, current.depth);
            }
            truncated = truncated || pending.size() > maximum_graphs;
            if (query_target_overlay && !query_target_overlay->facts_by_call_site.empty()) {
                const auto target_revision = facade->global_dfg_target_snapshot_version();
                if (!target_revision) {
                    prewarm_span.fail(target_revision.error(), "pin_query_target_overlay_revision");
                    throw RpcError{-32000, target_revision.error().message};
                }
                query_target_overlay->source_target_snapshot_version = *target_revision;
                rebuild_global_dfg_query_target_reverse_index(*query_target_overlay);
                request.policy.query.analysis_target_overlay = std::move(query_target_overlay);
            }
            prewarm_span.attribute("recode.program_analysis.call_target_prewarm.graphs",
                                   static_cast<std::int64_t>(restored_graphs));
            prewarm_span.attribute("recode.program_analysis.call_target_prewarm.pending",
                                   static_cast<std::int64_t>(pending.size() - std::min(pending.size(), restored_graphs)));
            prewarm_span.attribute("recode.program_analysis.call_target_prewarm.call_boundaries",
                                   static_cast<std::int64_t>(inspected_boundaries));
            prewarm_span.attribute("recode.program_analysis.call_target_prewarm.entry_lookups",
                                   static_cast<std::int64_t>(entry_lookups));
            prewarm_span.attribute("recode.program_analysis.call_target_prewarm.psm_dispatch_lookups",
                                   static_cast<std::int64_t>(dispatch_operation_lookups));
            prewarm_span.attribute("recode.program_analysis.call_target_prewarm.psm_dispatch_facts",
                                   static_cast<std::int64_t>(dispatch_facts));
            prewarm_span.attribute("recode.program_analysis.call_target_prewarm.psm_overlay_present",
                                   request.policy.query.analysis_target_overlay != nullptr);
            prewarm_span.attribute("recode.program_analysis.call_target_prewarm.truncated", truncated);
            if (truncated)
                recode::observability::telemetry::log(
                    recode::observability::telemetry::Severity::warning, "program_analysis",
                    "Interprocedural graph prewarm reached its bounded graph, depth, or target coverage",
                    std::array{recode::observability::telemetry::Field{
                        "recode.program_analysis.call_target_prewarm.maximum_graphs",
                        static_cast<std::int64_t>(maximum_graphs)},
                               recode::observability::telemetry::Field{
                                   "recode.program_analysis.call_target_prewarm.maximum_call_depth",
                                   static_cast<std::int64_t>(maximum_call_depth)},
                               recode::observability::telemetry::Field{
                                   "recode.program_analysis.call_target_prewarm.maximum_entry_lookups",
                                   static_cast<std::int64_t>(maximum_entry_lookups)}});
            prewarm_span.result(truncated ? "bounded_partial" : "complete");
            call_target_prewarm_truncated = truncated;
        }
        if (call_target_prewarm_truncated)
            request.query_preparation_incomplete_reason = "call_target_expansion_limit";
        auto page = facade->global_dfg_value_flow_page(request);
        if (!page) {
            span.fail(page.error(), "run_transparent_value_flow_page");
            throw RpcError{-32000, page.error().message};
        }

        const auto function_key_json = [](const core::FunctionKey& function) {
            return function.entity.value() + "@" + function.entry.space.name() + ":" +
                   std::to_string(function.entry.offset);
        };
        const auto node_json = [&](const GlobalDfgNodeRef& node) {
            JsonValue global_memory = nullptr;
            if (node.global_memory_location)
                global_memory = object({{"space", node.global_memory_location->memory_space},
                                        {"startAddress", bounded_count(node.global_memory_location->start_address)},
                                        {"sizeBytes", bounded_count(node.global_memory_location->size_bytes)}});
            const auto key = node.function.entity.value().empty() ? JsonValue{nullptr}
                                                                  : JsonValue{function_key_json(node.function)};
            return object({{"functionKey", key}, {"graphRevision", bounded_count(node.graph_version)},
                           {"id", bounded_count(node.id)}, {"isOperation", node.is_operation},
                           {"globalMemory", std::move(global_memory)}});
        };
        const auto ranges_json = [](const std::vector<GlobalDfgBitRange>& ranges) {
            JsonValue::Array result;
            result.reserve(ranges.size());
            for (const auto& range : ranges)
                result.emplace_back(object({{"beginBit", static_cast<std::int64_t>(range.begin_bit)},
                                            {"endBit", static_cast<std::int64_t>(range.end_bit)}}));
            return JsonValue{std::move(result)};
        };
        const auto call_chain_json = [](const std::vector<GlobalDfgCallSiteId>& call_chain) {
            JsonValue::Array result;
            result.reserve(call_chain.size());
            for (const auto& call_site : call_chain)
                result.emplace_back(call_site);
            return JsonValue{std::move(result)};
        };
        const auto proof_name = [](GlobalDfgProofState certainty) -> std::string_view {
            switch (certainty) {
            case GlobalDfgProofState::proven_no: return "proven_no";
            case GlobalDfgProofState::may: return "may";
            case GlobalDfgProofState::must: return "must";
            default: return "unknown";
            }
        };
        const auto semantics_name = [](GlobalDfgValueFlowSemantics semantics) -> std::string_view {
            switch (semantics) {
            case GlobalDfgValueFlowSemantics::exact_identity: return "exact_identity";
            case GlobalDfgValueFlowSemantics::extraction_or_composition: return "extraction_or_composition";
            case GlobalDfgValueFlowSemantics::inversion: return "inversion";
            case GlobalDfgValueFlowSemantics::sign_replication: return "sign_replication";
            case GlobalDfgValueFlowSemantics::constant_fill: return "constant_fill";
            case GlobalDfgValueFlowSemantics::computed_dependency: return "computed_dependency";
            default: return "unresolved_dependency";
            }
        };
        const auto precision_name = [](GlobalDfgValueFlowPrecision precision) -> std::string_view {
            switch (precision) {
            case GlobalDfgValueFlowPrecision::exact_mapping: return "exact_mapping";
            case GlobalDfgValueFlowPrecision::conservative_support: return "conservative_support";
            default: return "unresolved";
            }
        };
        const auto role_name = [](GlobalDfgValueFlowRole role) -> std::string_view {
            switch (role) {
            case GlobalDfgValueFlowRole::payload: return "payload";
            case GlobalDfgValueFlowRole::address: return "address";
            case GlobalDfgValueFlowRole::selector: return "selector";
            case GlobalDfgValueFlowRole::control: return "control";
            default: return "unknown";
            }
        };
        JsonValue::Array nodes;
        nodes.reserve(page->nodes.size());
        for (const auto& node : page->nodes)
            nodes.emplace_back(node_json(node));
        JsonValue::Array transitions;
        transitions.reserve(page->transitions.size());
        for (const auto& transition : page->transitions) {
            JsonValue::Array witnesses;
            witnesses.reserve(transition.witnesses.size());
            for (const auto& witness : transition.witnesses)
                witnesses.emplace_back(node_json(witness));
            transitions.emplace_back(object({{"source", transition.source ? node_json(*transition.source) : JsonValue{nullptr}},
                                             {"destination", node_json(transition.destination)},
                                             {"sourceRanges", ranges_json(transition.source_ranges)},
                                             {"destinationRanges", ranges_json(transition.destination_ranges)},
                                             {"semantics", std::string{semantics_name(transition.semantics)}},
                                             {"precision", std::string{precision_name(transition.precision)}},
                                             {"constantBitValue", transition.constant_bit_value
                                                  ? JsonValue{*transition.constant_bit_value} : JsonValue{nullptr}},
                                             {"role", std::string{role_name(transition.role)}},
                                             {"operation", std::string{core::pcode_opcode_name(transition.operation)}},
                                             {"inputOrdinal", transition.input_ordinal
                                                  ? JsonValue{static_cast<std::int64_t>(*transition.input_ordinal)} : JsonValue{nullptr}},
                                             {"guard", transition.guard},
                                             {"certainty", std::string{proof_name(transition.certainty)}},
                                             {"callChain", call_chain_json(transition.call_chain)},
                                             {"witnesses", std::move(witnesses)}, {"detail", transition.detail}}));
        }
        JsonValue::Array frontiers;
        frontiers.reserve(page->frontiers.size());
        for (const auto& frontier : page->frontiers)
            frontiers.emplace_back(object({{"node", frontier.node ? node_json(*frontier.node) : JsonValue{nullptr}},
                                           {"ranges", ranges_json(frontier.ranges)}, {"reason", frontier.reason},
                                           {"guard", frontier.guard}, {"callChain", call_chain_json(frontier.call_chain)},
                                           {"certainty", std::string{proof_name(frontier.certainty)}},
                                           {"callContextId", static_cast<std::int64_t>(frontier.call_context_id)},
                                           {"callChainTruncated", frontier.call_chain_truncated}}));

        JsonValue next_cursor = nullptr;
        if (page->next_cursor) {
            const auto& cursor = *page->next_cursor;
            if (!bundle_pin_guard.pin)
                throw RpcError{-32000, "Value-flow continuation is missing its analysis bundle pin"};
            next_cursor = object({{"generationId", generation_id->string()}, {"functionKey", function_key->string()},
                                  {"serviceInstance", std::to_string(cursor.service_instance)},
                                  {"sessionIdentity", std::to_string(cursor.session_identity)},
                                  {"targetSnapshotVersion", std::to_string(cursor.target_snapshot_version)},
                                  {"bundlePinId", std::to_string(bundle_pin_guard.pin->pin_id)},
                                  {"bundlePinOwner", bundle_pin_guard.pin->owner_id},
                                  {"bundleId", bundle_pin_guard.pin->bundle.bundle_id},
                                  {"forward", cursor.forward}, {"nextNodeIndex", std::to_string(cursor.next_node_index)},
                                  {"nextTransitionIndex", std::to_string(cursor.next_transition_index)},
                                  {"nextFrontierIndex", std::to_string(cursor.next_frontier_index)},
                                  {"pageSequence", std::to_string(cursor.page_sequence)}});
        }
        span.attribute("recode.program_analysis.dfg_generation.id", generation_id->string());
        span.attribute("recode.program_analysis.value_flow.direction", forward ? "forward" : "backward");
        span.attribute("recode.program_analysis.value_flow.nodes", static_cast<std::int64_t>(nodes.size()));
        span.attribute("recode.program_analysis.value_flow.transitions", static_cast<std::int64_t>(transitions.size()));
        span.attribute("recode.program_analysis.value_flow.frontiers", static_cast<std::int64_t>(frontiers.size()));
        span.attribute("recode.program_analysis.value_flow.visited_states", static_cast<std::int64_t>(page->visited_states));
        span.attribute("recode.program_analysis.value_flow.has_more", page->has_more);
        span.attribute("recode.program_analysis.value_flow.incomplete", page->incomplete);
        span.attribute("recode.program_analysis.value_flow.target_snapshot_version",
                       static_cast<std::int64_t>(page->target_snapshot_version));
        if (bundle_pin_guard.pin) {
            span.attribute("recode.program_analysis.reader_pin.bundle_id", bundle_pin_guard.pin->bundle.bundle_id);
            span.attribute("recode.program_analysis.reader_pin.id",
                           static_cast<std::int64_t>(bundle_pin_guard.pin->pin_id));
        }
        auto response = object({{"generationId", generation_id->string()}, {"functionKey", function_key->string()},
                                {"direction", forward ? "forward" : "backward"}, {"nodes", std::move(nodes)},
                                {"transitions", std::move(transitions)}, {"frontiers", std::move(frontiers)},
                                {"frontiersTruncated", page->frontiers_truncated}, {"hasMore", page->has_more},
                                {"nextCursor", std::move(next_cursor)},
                                {"totalNodeCount", bounded_count(page->total_node_count)},
                                {"totalTransitionCount", bounded_count(page->total_transition_count)},
                                {"totalFrontierCount", bounded_count(page->total_frontier_count)},
                                {"incomplete", page->incomplete}, {"incompleteReason", page->incomplete_reason},
                                {"continuationUnavailableReason", page->continuation_unavailable_reason},
                                {"visitedStates", bounded_count(page->visited_states)},
                                {"workItemsProcessed", bounded_count(page->work_items_processed)},
                                {"targetSnapshotVersion", bounded_count(page->target_snapshot_version)}});
        const auto response_bytes = response.stringify().size();
        span.attribute("recode.program_analysis.value_flow.response_bytes",
                       static_cast<std::int64_t>(response_bytes));
        if (response_bytes > 1024U * 1024U) {
            if (page->next_cursor)
                static_cast<void>(facade->release_global_dfg_value_flow_cursor(*page->next_cursor));
            throw RpcError{-32000, "Value-flow page exceeds the 1 MiB response limit; reduce limit/workItems"};
        }
        bundle_pin_guard.retain_for_cursor = page->next_cursor.has_value();
        span.result(page->incomplete ? "partial" : "page");
        return response;
    }

    /// Explicitly drops one abandoned process-local value-flow worklist through the service that owns it.
    /// The operation is idempotent: a completed or LRU-expired cursor is reported as already released.
    [[nodiscard]] JsonValue program_analysis_dfg_value_flow_release_cursor(const JsonValue& params) const {
        telemetry::Span span{"rpc.program_analysis.dfg_value_flow_release_cursor",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "rpc"};
        const auto* wire_cursor = params.find("cursor");
        if (wire_cursor == nullptr || !wire_cursor->is_object())
            throw RpcError{-32602, "cursor must be the cursor object returned by valueFlowPage"};
        for (const auto field : {"generationId", "functionKey", "serviceInstance", "sessionIdentity",
                                 "targetSnapshotVersion", "nextNodeIndex", "nextTransitionIndex",
                                 "nextFrontierIndex", "pageSequence", "bundlePinId", "bundlePinOwner",
                                 "bundleId"}) {
            if (wire_cursor->find(field) == nullptr)
                throw RpcError{-32602, std::string{"cursor is missing field: "} + field};
        }
        const auto& generation_id = wire_cursor->at("generationId");
        const auto& function_key = wire_cursor->at("functionKey");
        if (!generation_id.is_string() || generation_id.string().empty() || generation_id.string().size() > 256U ||
            !function_key.is_string() || function_key.string().empty() || function_key.string().size() > 16U * 1024U ||
            !wire_cursor->at("bundlePinOwner").is_string() || wire_cursor->at("bundlePinOwner").string().empty() ||
            wire_cursor->at("bundlePinOwner").string().size() > 256U ||
            !wire_cursor->at("bundleId").is_string() || wire_cursor->at("bundleId").string().empty() ||
            wire_cursor->at("bundleId").string().size() > 256U)
            throw RpcError{-32602, "cursor generationId and functionKey must be bounded nonempty strings"};
        const auto parse_cursor_u64 = [&](std::string_view field) -> std::uint64_t {
            const auto& value = wire_cursor->at(field);
            if (!value.is_string() || value.string().empty() || value.string().size() > 20U)
                throw RpcError{-32602, std::string{"cursor."} + std::string{field} +
                                           " must be an unsigned decimal string"};
            std::uint64_t parsed{};
            const auto [end, error] = std::from_chars(value.string().data(),
                                                      value.string().data() + value.string().size(), parsed);
            if (error != std::errc{} || end != value.string().data() + value.string().size())
                throw RpcError{-32602, std::string{"cursor."} + std::string{field} +
                                           " must be an unsigned decimal string"};
            return parsed;
        };
        const auto* forward = wire_cursor->find("forward");
        if (forward == nullptr || !forward->is_boolean())
            throw RpcError{-32602, "cursor.forward must be a boolean"};
        core::contracts::GlobalDfgValueFlowCursor cursor{
            parse_cursor_u64("serviceInstance"), parse_cursor_u64("sessionIdentity"),
            parse_cursor_u64("targetSnapshotVersion"), forward->boolean(), parse_cursor_u64("nextNodeIndex"),
            parse_cursor_u64("nextTransitionIndex"), parse_cursor_u64("nextFrontierIndex"),
            parse_cursor_u64("pageSequence")};
        const auto bundle_pin_id = parse_cursor_u64("bundlePinId");
        const auto facade = require_facade();
        const auto pin_valid = facade->validate_program_analysis_bundle_pin(
            bundle_pin_id, wire_cursor->at("bundlePinOwner").string(), wire_cursor->at("bundleId").string());
        if (!pin_valid) {
            span.fail(pin_valid.error(), "validate_analysis_bundle_pin");
            throw RpcError{-32000, pin_valid.error().message};
        }
        const auto released = facade->release_global_dfg_value_flow_cursor(cursor);
        if (!released) {
            span.fail(released.error(), "release_value_flow_cursor");
            throw RpcError{-32000, released.error().message};
        }
        const auto pin_released = facade->release_program_analysis_bundle_pin(
            bundle_pin_id, wire_cursor->at("bundlePinOwner").string());
        if (!pin_released) {
            span.fail(pin_released.error(), "release_analysis_bundle_pin");
            throw RpcError{-32000, pin_released.error().message};
        }
        span.result("released_or_expired");
        return object({{"generationId", generation_id.string()}, {"functionKey", function_key.string()},
                       {"releasedOrAlreadyExpired", true}});
    }

    /// Applies pause, resume, stop, or restart to one stable task identity.
    [[nodiscard]] JsonValue control(const JsonValue& params) const {
        const auto facade = require_facade();
        const auto task_id = optional_nonnegative_integer(params, "taskId", 0);
        if (task_id == 0)
            throw RpcError{-32602, "taskId must be a positive integer"};
        const auto action_text = optional_string(params, "action");
        task_queue::TaskControlAction action;
        if (action_text == "pause") action = task_queue::TaskControlAction::pause;
        else if (action_text == "resume") action = task_queue::TaskControlAction::resume;
        else if (action_text == "stop") action = task_queue::TaskControlAction::stop;
        else if (action_text == "restart") action = task_queue::TaskControlAction::restart;
        else throw RpcError{-32602, "action must be pause, resume, stop, or restart"};
        const auto updated = facade->control_runtime_task(task_id, action);
        if (!updated)
            throw RpcError{-32000, updated.error().message};
        return object({{"taskId", updated->task_id},
                       {"status", updated->status},
                       {"paused", updated->paused || updated->pause_requested},
                       {"progressCompleted", bounded_count(updated->progress_completed)},
                       {"progressTotal", bounded_count(updated->progress_total)},
                       {"activeRunId", updated->active_run_id},
                       {"currentRunId", updated->current_run_id}});
    }

    /// Returns a bounded history of executions belonging to one permanent task.
    [[nodiscard]] JsonValue runs(const JsonValue& params) const {
        const auto facade = require_facade();
        const auto task_id = optional_nonnegative_integer(params, "taskId", 0);
        if (task_id == 0)
            throw RpcError{-32602, "taskId must be a positive integer"};
        const auto limit = bounded_limit(params, 20U);
        if (limit > 50U)
            throw RpcError{-32602, "limit must be an integer from 1 through 50"};
        const auto records = facade->runtime_task_runs(task_id, limit);
        if (!records)
            throw RpcError{-32000, records.error().message};
        JsonValue::Array result;
        result.reserve(records->size());
        for (const auto& run : *records) {
            JsonValue::Object row{{"runId", run.run_id},
                                  {"taskId", run.task_id},
                                  {"status", run.status},
                                  {"attemptCount", static_cast<std::int64_t>(run.attempt_count)},
                                  {"inputFingerprint", run.input_fingerprint},
                                  {"requestedRevision", bounded_count(run.requested_revision)},
                                  {"createdAtMs", run.created_at_ms},
                                  {"startedAtMs", run.started_at_ms},
                                  {"completedAtMs", run.completed_at_ms},
                                  {"resultKey", run.result_key}};
            if (!run.operation_id.empty())
                row.emplace("operationId", run.operation_id);
            if (!run.last_error.empty())
                row.emplace("lastError", bounded_error(run.last_error));
            result.emplace_back(std::move(row));
        }
        return object({{"taskId", task_id}, {"runs", std::move(result)}});
    }

    /// Admits a bounded, explicitly selected batch of local functions to the durable decompilation queue.
    /// @param params Object with a unique `functionIds` string array containing at most 500 identities and an
    /// optional `forceNativeDecompilation` Boolean for controlled regeneration/profile requests. Set
    /// `republishGeneratedSource` to run the impact coordinator and restore the selected functions' physical files.
    /// @return Counts for local functions accepted, imported functions skipped, and unknown identities ignored.
    /// @throws RpcError for malformed input, unavailable project queries, or durable queue failures.
    [[nodiscard]] JsonValue enqueue_functions(const JsonValue& params) const {
        const auto facade = require_facade();
        const auto* requested = params.find("functionIds");
        if (requested == nullptr || !requested->is_array() || requested->array().empty() ||
            requested->array().size() > core::contracts::maximum_function_identity_metadata_batch_size)
            throw RpcError{-32602, "functionIds must be a non-empty array of at most 500 function identities"};
        bool force_native_decompilation{};
        if (const auto* force = params.find("forceNativeDecompilation"); force != nullptr) {
            if (!force->is_boolean())
                throw RpcError{-32602, "forceNativeDecompilation must be a Boolean when provided"};
            force_native_decompilation = force->boolean();
        }
        bool republish_generated_source{};
        if (const auto* republish = params.find("republishGeneratedSource"); republish != nullptr) {
            if (!republish->is_boolean())
                throw RpcError{-32602, "republishGeneratedSource must be a Boolean when provided"};
            republish_generated_source = republish->boolean();
        }
        if (force_native_decompilation && republish_generated_source)
            throw RpcError{-32602, "republishGeneratedSource cannot be combined with forceNativeDecompilation"};

        std::vector<std::string> identities;
        identities.reserve(requested->array().size());
        std::unordered_set<std::string> seen;
        seen.reserve(requested->array().size());
        for (const auto& value : requested->array()) {
            if (!value.is_string() || value.string().empty() || value.string().size() > 4096U)
                throw RpcError{-32602, "functionIds must contain non-empty strings of at most 4096 bytes"};
            if (seen.insert(value.string()).second)
                identities.push_back(value.string());
        }

        telemetry::Span span{"rpc.task_queue.enqueue_functions", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        span.attribute("recode.task_queue.requested_function_count", static_cast<std::int64_t>(identities.size()));
        span.attribute("recode.task_queue.force_native_decompilation", force_native_decompilation);
        span.attribute("recode.task_queue.republish_generated_source", republish_generated_source);
        const auto live_query = facade->query();
        const auto function_query = live_query ? live_query->pinned_snapshot() : nullptr;
        if (!function_query)
            throw RpcError{-32000, "Unable to query selected functions for durable queue admission"};
        const auto metadata = function_query->function_metadata_by_identity(identities);
        if (!metadata)
            throw RpcError{-32000, metadata.error().message};

        std::vector<std::string> local_functions;
        local_functions.reserve(metadata->size());
        std::size_t external_count{};
        for (const auto& function : *metadata) {
            if (function.external) {
                ++external_count;
                continue;
            }
            local_functions.push_back(function.identity.value());
        }
        if (const auto queued = facade->enqueue_decompilation_refresh(
                {}, local_functions, force_native_decompilation, 0, {}, republish_generated_source);
            !queued) {
            span.fail(queued.error(), "enqueue_selected_functions");
            throw RpcError{-32000, queued.error().message};
        }
        const auto unknown_count = identities.size() - metadata->size();
        span.attribute("recode.task_queue.accepted_function_count", static_cast<std::int64_t>(local_functions.size()));
        span.attribute("recode.task_queue.skipped_external_function_count", static_cast<std::int64_t>(external_count));
        span.attribute("recode.task_queue.unknown_function_count", static_cast<std::int64_t>(unknown_count));
        span.result("queued");
        return object({{"queue", "decompilation"},
                       {"acceptedCount", static_cast<std::int64_t>(local_functions.size())},
                       {"skippedExternalCount", static_cast<std::int64_t>(external_count)},
                       {"unknownFunctionCount", static_cast<std::int64_t>(unknown_count)}});
    }

    /// Returns a bounded keyset page of queue metadata for the queue view.
    /// @param params JSON-RPC object with optional afterTaskId, limit, status, taskKind, functionIdPrefix, and query fields.
    /// @return Task state rows and a next cursor when a full page was returned.
    /// @throws RpcError for invalid pagination, missing project state, or storage failures.
    [[nodiscard]] JsonValue list(const JsonValue& params) const {
        const auto facade = require_facade();
        const auto cursor = optional_nonnegative_integer(params, "afterTaskId", 0);
        const auto limit = bounded_limit(params, 100U);
        const auto state_text = optional_string(params, "status");
        const auto kind_text = optional_string(params, "taskKind");
        const auto function_text = optional_string(params, "functionIdPrefix");
        const auto search_text = optional_string(params, "query");
        if (state_text.size() > 32U || kind_text.size() > 128U || function_text.size() > 256U ||
            search_text.size() > 256U)
            throw RpcError{-32602, "Task state, kind, function prefix, and search filters exceed their size limits"};
        if (!state_text.empty() && state_text != "all" &&
            !std::ranges::contains(std::array<std::string_view, 7>{"pending", "running", "retry_wait", "completed",
                                                                   "failed", "cancelled", "superseded"},
                                   state_text))
            throw RpcError{-32602, "status must be a supported task state"};
        const std::optional<std::string_view> state_filter = state_text.empty() || state_text == "all"
                                                                 ? std::nullopt
                                                                 : std::optional<std::string_view>{state_text};
        const std::optional<std::string_view> function_filter = function_text.empty()
                                                                    ? std::nullopt
                                                                    : std::optional<std::string_view>{function_text};
        const std::optional<std::string_view> search_filter = search_text.empty()
                                                                  ? std::nullopt
                                                                  : std::optional<std::string_view>{search_text};
        const std::optional<std::string_view> kind_filter = kind_text.empty()
                                                                ? std::nullopt
                                                                : std::optional<std::string_view>{kind_text};
        telemetry::Span span{"rpc.task_queue.list", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "rpc"};
        span.attribute("recode.task_queue.search_enabled", search_filter.has_value());
        span.attribute("recode.task_queue.kind_filter_enabled", kind_filter.has_value());
        const auto selected_records = facade->runtime_task_page(cursor, limit, state_filter, function_filter,
                                                                 search_filter, kind_filter);
        if (!selected_records)
            throw RpcError{-32000, selected_records.error().message};
        auto records = std::move(*selected_records);
        std::vector<std::string> function_identities;
        function_identities.reserve(records.size());
        std::unordered_set<std::string> unique_function_identities;
        unique_function_identities.reserve(records.size());
        for (const auto& task : records)
            if (!task.function_identity.empty() && unique_function_identities.insert(task.function_identity).second)
                function_identities.push_back(task.function_identity);

        std::unordered_map<std::string, core::contracts::FunctionIdentityMetadata> functions_by_identity;
        std::string function_metadata_status{"not_requested"};
        if (!function_identities.empty()) {
            function_metadata_status = "unavailable";
            const auto live_query = facade->query();
            const auto function_query = live_query ? live_query->pinned_snapshot() : nullptr;
            if (function_query) {
                constexpr auto metadata_batch_size = core::contracts::maximum_function_identity_metadata_batch_size;
                functions_by_identity.reserve(function_identities.size());
                for (std::size_t offset{}; offset < function_identities.size(); offset += metadata_batch_size) {
                    const auto count = std::min(metadata_batch_size, function_identities.size() - offset);
                    const auto batch = std::span<const std::string>{function_identities}.subspan(offset, count);
                    const auto metadata = function_query->function_metadata_by_identity(batch);
                    if (!metadata) {
                        functions_by_identity.clear();
                        function_metadata_status = "failed";
                        break;
                    }
                    for (const auto& function : *metadata)
                        functions_by_identity.emplace(function.identity.value(), function);
                }
                if (function_metadata_status != "failed")
                    function_metadata_status = "loaded";
            }
        }
        span.attribute("recode.task_queue.function_identity_count",
                       static_cast<std::int64_t>(function_identities.size()));
        span.attribute("recode.task_queue.function_metadata_count",
                       static_cast<std::int64_t>(functions_by_identity.size()));
        span.attribute("recode.task_queue.function_metadata_status", function_metadata_status);
        const auto serialize_tasks = [&](const auto& task_records) {
            JsonValue::Array result;
            result.reserve(task_records.size());
            for (const auto& task : task_records) {
                JsonValue::Object row{{"taskId", task.task_id},
                                      {"queue", task.queue_name},
                                      {"kind", task.task_kind},
                                      {"taskName", task.task_name.empty() ? task.task_kind : task.task_name},
                                      {"functionId", task.function_identity},
                                      {"status", task.status},
                                      {"attemptCount", static_cast<std::int64_t>(task.attempt_count)},
                                      {"requestedRevision", bounded_count(task.requested_revision)},
                                      {"createdAtMs", task.created_at_ms},
                                      {"updatedAtMs", task.updated_at_ms},
                                      {"startedAtMs", task.started_at_ms},
                                      {"completedAtMs", task.completed_at_ms},
                                      {"lastRunStatus", task.last_run_status},
                                      {"lastRunStartedAtMs", task.last_run_started_at_ms},
                                      {"lastRunCompletedAtMs", task.last_run_completed_at_ms},
                                      {"leaseExpiresAtMs", task.lease_expires_at_ms},
                                      {"stage", task.status == "retry_wait" ? "retry_backoff" : task.status},
                                      {"workerLane", task.status == "running" ? task.queue_name + "-dispatcher" : ""},
                                      {"resultKey", task.result_key},
                                      {"persistent", task.persistent},
                                      {"paused", task.paused || task.pause_requested},
                                      {"progressCompleted", bounded_count(task.progress_completed)},
                                      {"progressTotal", bounded_count(task.progress_total)}};
                if (task.parent_task_id)
                    row.emplace("parentTaskId", *task.parent_task_id);
                if (!task.operation_id.empty())
                    row.emplace("operationId", task.operation_id);
                if (!task.input_fingerprint.empty())
                    row.emplace("inputFingerprint", task.input_fingerprint);
                if (!task.function_identity.empty()) {
                    const auto function = functions_by_identity.find(task.function_identity);
                    if (function != functions_by_identity.end()) {
                        const auto simple_name = function->second.name.empty()
                                                     ? core::make_function_identifier(function->second.entry.offset)
                                                     : function->second.name;
                        const auto display_name = function->second.namespace_name.empty()
                                                      ? simple_name
                                                      : function->second.namespace_name + "::" + simple_name;
                        row.emplace("functionName", display_name);
                        const auto entry_address = core::format_address(function->second.entry);
                        row.emplace("entryAddress", entry_address);
                        if (task.task_name.empty() && task.task_kind == "decompile_function")
                            row["taskName"] = "Decompile function " + display_name + " (" + entry_address + ")";
                    }
                }
                if (!task.last_error.empty())
                    row.emplace("lastError", bounded_error(task.last_error));
                result.emplace_back(std::move(row));
            }
            return result;
        };
        auto tasks = serialize_tasks(records);
        std::optional<std::int64_t> next_cursor;
        if (records.size() == limit && !records.empty())
            next_cursor = records.back().task_id;
        span.attribute("recode.task_queue.page_size", static_cast<std::int64_t>(records.size()));
        span.result(records.empty() ? "empty" : "ok");
        return object({{"queue", "decompilation"},
                       {"tasks", std::move(tasks)},
                       {"nextCursor", next_cursor ? JsonValue{*next_cursor} : JsonValue{}}});
    }

private:
    /// Pins one immutable active bundle for a bounded DFG or PSM RPC read and its optional continuation.
    ///
    /// The first page creates the pin; a continuation must echo the returned capability and is renewed before
    /// touching the requested product. A terminal page releases it. Abandoned client cursors expire in SQLite.
    class AnalysisBundleReaderLease final {
    public:
        AnalysisBundleReaderLease(std::shared_ptr<api::ProjectFacade> facade, const JsonValue& params,
                                  std::string_view generation_id, bool psm_product)
            : facade_{std::move(facade)}, psm_product_{psm_product} {
            telemetry::Span span{"rpc.program_analysis.bundle_read_pin", telemetry::current_operation_id(),
                                 telemetry::SpanKind::internal, "rpc"};
            span.attribute("recode.program_analysis.reader_pin.product", psm_product_ ? "psm" : "global_dfg");
            span.attribute("recode.program_analysis.reader_pin.generation_id", generation_id);

            const auto* capability = params.find("readerPin");
            if (capability == nullptr || capability->is_null()) {
                created_here_ = true;
                auto pinned = facade_->pin_active_program_analysis_bundle(new_analysis_cursor_pin_owner(generation_id));
                if (!pinned) {
                    span.fail(pinned.error(), "pin_active_bundle");
                    throw RpcError{-32000, pinned.error().message};
                }
                pin_ = std::move(*pinned);
            } else {
                if (!capability->is_object())
                    throw RpcError{-32602, "readerPin must be null or an object with pinId, ownerId, and bundleId"};
                const auto* pin_id_value = capability->find("pinId");
                const auto* owner_value = capability->find("ownerId");
                const auto* bundle_value = capability->find("bundleId");
                const auto pin_id = TaskQueueRpcService::full_width_local_id(pin_id_value, "readerPin.pinId");
                if (!owner_value || !owner_value->is_string() || owner_value->string().empty() ||
                    owner_value->string().size() > 256U || !bundle_value || !bundle_value->is_string() ||
                    bundle_value->string().empty() || bundle_value->string().size() > 256U)
                    throw RpcError{-32602, "readerPin requires a bounded ownerId and bundleId"};
                auto renewed = facade_->renew_program_analysis_bundle_pin(pin_id, owner_value->string());
                if (!renewed) {
                    span.fail(renewed.error(), "renew_bundle_pin");
                    throw RpcError{-32000, renewed.error().message};
                }
                pin_ = std::move(*renewed);
                if (pin_->bundle.bundle_id != bundle_value->string())
                    throw RpcError{-32000, "readerPin bundle identity does not match the persisted lease"};
            }

            if (!matches_generation(generation_id)) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Requested analysis generation is not part of the pinned immutable bundle");
                span.fail(error, "validate_bundle_product_identity");
                if (created_here_)
                    release();
                throw RpcError{-32000, error.message};
            }
            span.attribute("recode.program_analysis.reader_pin.bundle_id", pin_->bundle.bundle_id);
            span.attribute("recode.program_analysis.reader_pin.id", static_cast<std::int64_t>(pin_->pin_id));
            span.result(created_here_ ? "created" : "renewed");
        }

        AnalysisBundleReaderLease(const AnalysisBundleReaderLease&) = delete;
        AnalysisBundleReaderLease& operator=(const AnalysisBundleReaderLease&) = delete;

        ~AnalysisBundleReaderLease() {
            // A page that failed before returning its continuation must not strand a newly created lease.
            if (created_here_ && !retained_ && !released_)
                release();
        }

        /// Returns a cursor capability only while the indexed query has another page to read.
        [[nodiscard]] JsonValue response_token(bool has_more) const {
            if (!has_more)
                return nullptr;
            return object({{"pinId", TaskQueueRpcService::full_width_local_id_json(pin_->pin_id)},
                           {"ownerId", pin_->owner_id}, {"bundleId", pin_->bundle.bundle_id}});
        }

        /// Retains a successful nonterminal cursor; every terminal page releases the durable bundle lease.
        void complete_page(bool has_more) noexcept {
            if (has_more) {
                retained_ = true;
                return;
            }
            release();
        }

    private:
        [[nodiscard]] bool matches_generation(std::string_view generation_id) const noexcept {
            if (psm_product_)
                return pin_->bundle.psm_generation_id && *pin_->bundle.psm_generation_id == generation_id;
            return pin_->bundle.dfg_generation_id == generation_id;
        }

        void release() noexcept {
            if (released_ || !pin_)
                return;
            const auto result = facade_->release_program_analysis_bundle_pin(pin_->pin_id, pin_->owner_id);
            if (!result)
                telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                          "rpc_reader_pin_release_failed", result.error());
            released_ = true;
        }

        std::shared_ptr<api::ProjectFacade> facade_;
        std::optional<program_analysis::ProgramAnalysisBundleReadPin> pin_;
        bool psm_product_{};
        bool created_here_{};
        bool retained_{};
        bool released_{};
    };

    /// Reads a graph-local identity without rounding an address in JavaScript or SQLite.
    /// @param value JSON value supplied as a safe integer or canonical unsigned decimal string.
    /// @param key Parameter name used in the validation diagnostic.
    /// @return Exact 64-bit graph-local identity.
    /// @throws RpcError unless the value is a safe nonnegative JSON integer or canonical uint64 decimal text.
    [[nodiscard]] static std::uint64_t full_width_local_id(const JsonValue* value, std::string_view key) {
        constexpr std::int64_t maximum_safe_json_integer{9'007'199'254'740'991LL};
        if (value != nullptr && value->is_integer()) {
            const auto integer = value->integer();
            if (integer >= 0 && integer <= maximum_safe_json_integer)
                return static_cast<std::uint64_t>(integer);
        } else if (value != nullptr && value->is_string()) {
            const auto& digits = value->string();
            if (!digits.empty() && digits.size() <= 20U && (digits.size() == 1U || digits.front() != '0')) {
                std::uint64_t parsed{};
                const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), parsed, 10);
                if (error == std::errc{} && end == digits.data() + digits.size())
                    return parsed;
            }
        }
        throw RpcError{-32602, std::string{key} + " must be a safe nonnegative integer or canonical uint64 decimal string"};
    }

    /// Encodes full-width identities as JSON numbers only while JavaScript can represent them exactly.
    /// @param value Exact local graph identity.
    /// @return A safe JSON integer or canonical decimal string.
    [[nodiscard]] static JsonValue full_width_local_id_json(std::uint64_t value) {
        constexpr std::uint64_t maximum_safe_json_integer{9'007'199'254'740'991ULL};
        return value <= maximum_safe_json_integer ? JsonValue{static_cast<std::int64_t>(value)}
                                                  : JsonValue{std::to_string(value)};
    }

    /// Requires an active facade before any endpoint attempts to read project-owned SQLite state.
    /// @return Project facade borrowed through shared ownership for this synchronous request.
    /// @throws RpcError when the backend has no open project.
    [[nodiscard]] std::shared_ptr<api::ProjectFacade> require_facade() const {
        if (!facade_)
            throw RpcError{-32001, "No project is open"};
        return facade_;
    }

    /// Parses an optional text member without silently accepting another JSON value type.
    /// @param params JSON object to inspect.
    /// @param key Member name to read.
    /// @return Text value or empty string when absent.
    /// @throws RpcError when a present value is not a string.
    [[nodiscard]] static std::string optional_string(const JsonValue& params, std::string_view key) {
        const auto* value = params.find(key);
        if (value == nullptr)
            return {};
        if (!value->is_string())
            throw RpcError{-32602, std::string(key) + " must be a string"};
        return value->string();
    }

    /// Parses a nonnegative integer cursor while preserving strict page-boundary semantics.
    /// @param params JSON object to inspect.
    /// @param key Member name to read.
    /// @param fallback Value used when the member is absent.
    /// @return Nonnegative cursor value.
    /// @throws RpcError for a noninteger, negative, or out-of-range value.
    [[nodiscard]] static std::int64_t optional_nonnegative_integer(const JsonValue& params, std::string_view key,
                                                                   std::int64_t fallback) {
        const auto* value = params.find(key);
        if (value == nullptr)
            return fallback;
        if (!value->is_integer() || value->integer() < 0)
            throw RpcError{-32602, std::string(key) + " must be a nonnegative integer"};
        return value->integer();
    }

    /// Parses and bounds one RPC page size before SQLite access.
    /// @param params JSON object to inspect.
    /// @param fallback Default page size when omitted.
    /// @return Page size between one and the queue/index hard limit.
    /// @throws RpcError for noninteger or out-of-range values.
    [[nodiscard]] static std::uint32_t bounded_limit(const JsonValue& params, std::uint32_t fallback) {
        const auto* value = params.find("limit");
        if (value == nullptr)
            return fallback;
        if (!value->is_integer() || value->integer() <= 0 || value->integer() > 500)
            throw RpcError{-32602, "limit must be an integer from 1 through 500"};
        return static_cast<std::uint32_t>(value->integer());
    }

    /// Saturates unsigned database values at JSON's signed integer limit.
    /// @param value Nonnegative durable counter or revision.
    /// @return A representable JSON integer that cannot wrap on large projects.
    [[nodiscard]] static std::int64_t bounded_count(std::uint64_t value) noexcept {
        return value > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())
                   ? std::numeric_limits<std::int64_t>::max()
                   : static_cast<std::int64_t>(value);
    }

    /// Limits and sanitizes queue diagnostics before returning them to UI clients.
    /// @param value Persisted bounded queue error text.
    /// @return At most 240 printable characters with line breaks collapsed.
    [[nodiscard]] static std::string bounded_error(std::string_view value) {
        constexpr std::size_t maximum_bytes = 240U;
        std::string result;
        result.reserve(std::min(value.size(), maximum_bytes));
        for (const unsigned char character : value) {
            if (result.size() >= maximum_bytes)
                break;
            result.push_back(std::isspace(character) != 0 ? ' ' : static_cast<char>(character));
        }
        return result;
    }

    /// Project lifecycle owner retained only for the duration of a serialized request.
    /// Project lifecycle owner retained only for the duration of a serialized request.
    std::shared_ptr<api::ProjectFacade> facade_;
};

} // namespace recode::runtime::rpc::service
