// Module purpose: This module implements function metadata and prototype endpoints, CFG and instruction queries,
// decompiler results, and related function operations using borrowed project snapshots.
export module recode.runtime.rpc.service.functions;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.rpc.json;
import recode.runtime.rpc.high_pcode_simplifier;
import recode.runtime.rpc.service.source.generated_function_artifact;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.runtime.rpc.service.source.type_rendering;
import recode.runtime.rpc.protocol.error;
import recode.observability.telemetry;
import std;

export namespace recode::runtime::rpc::service {

namespace core = recode::core;
namespace api = recode::runtime::api;
namespace telemetry = recode::observability::telemetry;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;
using recode::runtime::rpc::RpcError;
using recode::runtime::rpc::service::source::GeneratedFunctionArtifact;
using recode::runtime::rpc::service::source::GeneratedArtifactHandle;
using recode::runtime::rpc::service::source::GeneratedSourceRepository;
using recode::runtime::rpc::service::source::TypeRendering;

/// Provides function snapshots and narrow DTO, lookup, and address conversion callbacks.
/// Snapshot references and mutable state are borrowed from BackendService and require its request lock to remain held
/// for the lifetime of the per-request service; the project facade keeps shared ownership of the active project.
struct FunctionRpcContext final {
    /// Projected function records owned or indexed by this value.
    const std::vector<core::FunctionSnapshot>& functions;
    /// Decoded instructions that make up the represented function or range.
    const std::vector<core::Instruction>& instructions;
    /// Existing instruction ownership rows built with the model snapshot, avoiding new listing-cache admissions.
    const std::vector<std::vector<std::size_t>>& function_instruction_indices;
    /// Identity of the binary image loaded into the project.
    const std::string& image_id;
    /// Version of listing state associated with this snapshot.
    const std::uint64_t& listing_version;
    /// Public API facade through which project operations are invoked.
    std::shared_ptr<api::ProjectFacade> facade;
    /// Live query used for bounded lazy reads; each query method owns a short snapshot so decompilation can await commits.
    std::shared_ptr<const core::contracts::IProjectQuery> project_query;
    /// Callback that resolves the indexed function containing an address without scanning the project snapshot.
    std::function<std::optional<core::FunctionSnapshot>(core::Address)> function_containing;
    /// Callback that resolves a function identity to its immutable snapshot.
    std::function<const core::FunctionSnapshot&(std::string_view)> find_function;
    /// Callback that applies the bounded process-local source overlays to one selected snapshot.
    std::function<void(core::FunctionSnapshot&)> prepare_function_snapshot;
    /// Callback that builds the summary JSON value for a function.
    std::function<JsonValue(const core::FunctionSnapshot&)> function_summary;
    /// Callback that builds the metadata JSON value for a function.
    std::function<JsonValue(const core::FunctionSnapshot&,
                            std::shared_ptr<const core::contracts::IProjectQuery>)>
        function_metadata;
    /// Callback that converts an instruction into its RPC data-transfer object.
    std::function<JsonValue(const core::Instruction&)> instruction_dto;
    /// Callback that returns the instruction's low P-Code, decoding it on demand when its snapshot omitted it.
    std::function<std::vector<core::PcodeOp>(const core::Instruction&)> low_pcode_operations;
    /// Callback that parses a client address spelling into the core address type.
    std::function<core::Address(std::string_view)> parse_address;
    /// Callback that formats a core address for RPC output.
    std::function<std::string(const core::Address&)> address_string;
    /// Text representing the project ID in this function RPC context.
    const std::string& project_id;
    /// Name overrides applied to variables in generated function sources.
    std::map<std::string, std::pair<std::string, std::string>>& variable_renames;
    /// Stable symbol names assigned to function parameters.
    std::map<std::string, std::string>& parameter_symbol_names;
    /// Optional lock shared with concurrent generated-source artifact builders.
    std::shared_mutex* symbol_names_mutex{};
    /// Revision from which the generated source was produced.
    std::uint64_t& source_revision;
    /// Callback that returns generated function source and reports whether it was cached.
    std::function<std::string(const core::FunctionSnapshot&, bool&, std::span<const core::Instruction>,
                              std::shared_ptr<const core::contracts::IProjectQuery>)>
        generated_source;
    /// Callback that returns an unmodified current durable source artifact when no process-local source overlays apply.
    std::function<std::optional<std::string>(const core::FunctionSnapshot&)> durable_source;
    /// Callback that returns the current generated-source version.
    std::function<std::uint64_t()> source_version;
    /// Callback that retrieves the generated high-P-code artifact for a function.
    std::function<GeneratedArtifactHandle(const core::FunctionSnapshot&)> high_pcode_artifact;
    /// Callback that recovers a function signature for generated source.
    std::function<std::optional<core::FunctionSignature>(const core::FunctionSnapshot&, std::string_view)>
        recover_signature;
    /// Callback that formats a recoverable generated-source signature for report output.
    std::function<std::optional<std::string>(
        const core::FunctionSnapshot&, std::string_view,
        std::shared_ptr<const core::contracts::IProjectQuery>)>
        report_signature_from_source;
    /// Callback that refreshes the full model after an instruction-history edit that may change candidate membership.
    std::function<void()> refresh_model;
    /// Callback that replaces one canonical function snapshot without rebuilding unrelated project indexes.
    std::function<void(std::string_view)> refresh_function_snapshot;
    /// Callback that advances Listing revision and drops cached P-Code for one overridden instruction address.
    std::function<void(const core::Address&)> refresh_instruction_override;
    /// Callback that removes cached generated source for one changed function identity.
    std::function<void(std::string_view)> invalidate_function_source_artifacts;
    /// Callback that builds the RPC result for a data-type mutation.
    std::function<JsonValue(std::string, std::uint64_t, std::string)> type_mutation_result;
    /// Exact project-wide function-row count captured by the bounded model refresh, when supplied.
    const std::size_t* project_function_count{};
};

/// Owns function search, address, CFG, instruction-range, and dependency RPC endpoints.
class FunctionRpcService final {
public:
    /// Creates an endpoint service over the active function snapshots and DTO callbacks.
    /// @param context RPC context containing the project services needed by this endpoint.
    explicit FunctionRpcService(FunctionRpcContext context) : context_(std::move(context)) {}

    /// Returns function metadata for one stable function ID.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue function_get(const JsonValue& params) const {
        return context_.function_metadata(context_.find_function(required_string(params, "functionId")), {});
    }

    /// Generates one bounded page of Ghidra-oracle-style reports, or reports for at most 64 explicit function IDs.
    /// @param params Optional `functionIds`, `cursor`, and `limit` selectors.
    /// @return Report Markdown, cursor state, and per-function instruction counters for this bounded response.
    /// @throws RpcError when the project is unavailable or a selector is malformed or names an external function.
    [[nodiscard]] JsonValue function_reports_generate(const JsonValue& params) const {
        telemetry::Span span{"function.reports.generate", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "analysis"};
        try {
            if (!context_.facade)
                throw RpcError{-32001, "No project is open"};

            constexpr std::size_t default_report_page_size{16U};
            constexpr std::size_t maximum_report_page_size{64U};
            std::optional<std::size_t> limit;
            if (const auto* requested_limit = params.find("limit"); requested_limit != nullptr) {
                if (!requested_limit->is_number() || requested_limit->integer() <= 0)
                    throw RpcError{-32602, "limit must be a positive integer"};
                limit = static_cast<std::size_t>(requested_limit->integer());
                if (*limit > maximum_report_page_size)
                    throw RpcError{-32602, "limit cannot exceed 64 reports per request"};
                span.attribute("recode.function_report.limit", static_cast<std::int64_t>(*limit));
            }

            std::set<std::string> requested_ids;
            if (const auto* requested = params.find("functionIds"); requested != nullptr) {
                if (!requested->is_array() || requested->array().empty())
                    throw RpcError{-32602, "functionIds must be a non-empty array when provided"};
                for (const auto& value : requested->array()) {
                    if (!value.is_string() || value.string().empty())
                        throw RpcError{-32602, "functionIds must contain non-empty strings"};
                    if (!requested_ids.insert(value.string()).second)
                        throw RpcError{-32602, "functionIds must not contain duplicates"};
                    constexpr std::size_t maximum_selected_report_functions{64U};
                    if (requested_ids.size() > maximum_selected_report_functions)
                        throw RpcError{-32602, "functionIds cannot select more than 64 local reports at once"};
                }
            }

            std::optional<core::contracts::ProjectModelFunctionCursor> requested_cursor;
            if (const auto* cursor = params.find("cursor"); cursor != nullptr) {
                if (!requested_ids.empty())
                    throw RpcError{-32602, "cursor cannot be combined with functionIds"};
                if (!cursor->is_object())
                    throw RpcError{-32602, "cursor must be an object containing entryAddress and functionId"};
                const auto entry = context_.parse_address(required_string(*cursor, "entryAddress"));
                const auto function_id = required_string(*cursor, "functionId");
                if (function_id.empty())
                    throw RpcError{-32602, "cursor functionId must not be empty"};
                requested_cursor = core::contracts::ProjectModelFunctionCursor{
                    std::string{entry.space.name()}, entry.offset, function_id};
            }

            const auto page_size = limit.value_or(default_report_page_size);
            span.attribute("recode.function_report.page_size", static_cast<std::int64_t>(page_size));
            const auto listing_snapshot = context_.project_query ? context_.project_query->pinned_snapshot() : nullptr;
            bool has_more{};
            std::optional<core::contracts::ProjectModelFunctionCursor> next_cursor;
            std::vector<core::FunctionSnapshot> selected_page_functions;
            if (requested_ids.empty()) {
                const bool resident_catalog_complete = context_.project_function_count != nullptr
                                                           ? *context_.project_function_count == context_.functions.size()
                                                           : context_.functions.size() < 512U;
                if (resident_catalog_complete) {
                    // Projects that fit the established 512-function resident working set can page that bounded
                    // snapshot without SQLite row rehydration. Larger projects always seek the persistent index.
                    selected_page_functions = context_.functions;
                    const auto function_key = [](const core::FunctionSnapshot& function) {
                        return std::tuple{std::string_view{function.key.entry.space.name()},
                                          function.key.entry.offset,
                                          std::string_view{function.key.entity.value()}};
                    };
                    if (requested_cursor)
                        std::erase_if(selected_page_functions, [&](const auto& function) {
                            return !(std::tuple{std::string_view{requested_cursor->address_space},
                                                requested_cursor->entry_offset,
                                                std::string_view{requested_cursor->function_id}} < function_key(function));
                        });
                    std::ranges::sort(selected_page_functions,
                                      [&](const auto& left, const auto& right) {
                                          return function_key(left) < function_key(right);
                                      });
                    has_more = selected_page_functions.size() > page_size;
                    if (has_more)
                        selected_page_functions.resize(page_size);
                    if (!selected_page_functions.empty()) {
                        const auto& last = selected_page_functions.back();
                        next_cursor = core::contracts::ProjectModelFunctionCursor{
                            std::string{last.key.entry.space.name()}, last.key.entry.offset,
                            last.key.entity.value()};
                    }
                } else if (listing_snapshot) {
                    const core::contracts::ProjectModelFunctionCursorPageRequest request{requested_cursor, page_size};
                    auto page = listing_snapshot->project_model_function_cursor_page(request);
                    if (!page)
                        throw RpcError{-32001, "Unable to load the indexed function report page: " + page.error().message};
                    if (const auto valid = core::contracts::validate_project_model_function_cursor_page(*page, request);
                        !valid)
                        throw RpcError{-32001, "The indexed function report page is invalid: " + valid.error().message};
                    selected_page_functions = std::move(page->functions);
                    has_more = page->has_more;
                    next_cursor = std::move(page->next_cursor);
                } else {
                    throw RpcError{-32001,
                                   "The project query provider cannot page the complete function report catalog"};
                }
                if (context_.prepare_function_snapshot)
                    for (auto& function : selected_page_functions)
                        context_.prepare_function_snapshot(function);
            }

            struct SelectedFunction final {
                const core::FunctionSnapshot* snapshot{};
                std::size_t function_index{};
                std::size_t owned_snapshot_index{(std::numeric_limits<std::size_t>::max)()};
            };
            std::vector<SelectedFunction> selected_functions;
            std::vector<core::FunctionSnapshot> owned_selected_functions;
            selected_functions.reserve(requested_ids.empty() ? selected_page_functions.size() : requested_ids.size());
            if (requested_ids.empty()) {
                for (const auto& function : selected_page_functions) {
                    if (!function.external) {
                        const auto resident = std::ranges::find(
                            context_.functions, function.key.entity.value(),
                            [](const auto& candidate) { return candidate.key.entity.value(); });
                        const auto function_index = resident == context_.functions.end()
                                                        ? (std::numeric_limits<std::size_t>::max)()
                                                        : static_cast<std::size_t>(std::ranges::distance(
                                                              context_.functions.begin(), resident));
                        selected_functions.push_back(SelectedFunction{
                            std::addressof(function), function_index,
                            (std::numeric_limits<std::size_t>::max)()});
                    }
                }
            } else {
                // Explicit selectors are resolved by identity from the bounded front page or SQLite. Do not filter
                // them by walking every function retained in the RPC context.
                owned_selected_functions.reserve(requested_ids.size());
                for (const auto& function_id : requested_ids) {
                    const auto& requested_function = context_.find_function(function_id);
                    if (requested_function.external)
                        throw RpcError{-32602, "External functions do not have local function reports"};
                    const auto resident = std::ranges::find(
                        context_.functions, function_id,
                        [](const auto& function) { return function.key.entity.value(); });
                    if (resident != context_.functions.end()) {
                        selected_functions.push_back(SelectedFunction{
                            std::addressof(*resident),
                            static_cast<std::size_t>(std::ranges::distance(context_.functions.begin(), resident)),
                            (std::numeric_limits<std::size_t>::max)()});
                    } else {
                        const auto owned_index = owned_selected_functions.size();
                        owned_selected_functions.push_back(requested_function);
                        selected_functions.push_back(SelectedFunction{
                            nullptr, (std::numeric_limits<std::size_t>::max)(), owned_index});
                    }
                }
                for (auto& selected_function : selected_functions)
                    if (selected_function.snapshot == nullptr)
                        selected_function.snapshot =
                            std::addressof(owned_selected_functions[selected_function.owned_snapshot_index]);
            }
            // The oracle orders by entry address regardless of how a caller arranged an explicit ID list.
            std::ranges::sort(selected_functions, [](const auto& left, const auto& right) {
                const auto* left_function = left.snapshot;
                const auto* right_function = right.snapshot;
                const auto left_key = std::tuple{left_function->key.entry.space.name(),
                                                 left_function->key.entry.offset, left_function->key.entity.value()};
                const auto right_key = std::tuple{right_function->key.entry.space.name(),
                                                  right_function->key.entry.offset, right_function->key.entity.value()};
                return left_key < right_key;
            });
            std::vector<const core::FunctionSnapshot*> selected;
            std::vector<std::size_t> selected_function_indices;
            selected.reserve(selected_functions.size());
            selected_function_indices.reserve(selected_functions.size());
            for (const auto& selected_function : selected_functions) {
                selected.push_back(selected_function.snapshot);
                selected_function_indices.push_back(selected_function.function_index);
            }
            if (!requested_ids.empty() && selected.size() != requested_ids.size())
                throw RpcError{-32602, "functionIds must identify local functions in the active project"};
            if (!requested_ids.empty() && limit && selected.size() > *limit)
                selected.resize(*limit);
            const auto referenced_type_ids = function_report_type_ids(selected);
            const auto type_names = resolve_function_report_type_names(referenced_type_ids);
            span.attribute("recode.function_report.referenced_type_count",
                           static_cast<std::int64_t>(type_names.size()));
            // Keep one revision-pinned reader for page selection, indexed relationship discovery, and rendering.
            // Reusing the bounded Listing-scope cache avoids repeated full-catalog work and chunk deserialization.
            const auto call_relationships =
                build_selected_function_call_relationships(selected, selected_function_indices, listing_snapshot);
            std::set<std::string> exported_function_ids;
            for (const auto* function : selected)
                exported_function_ids.insert(function->key.entity.value());
            if (requested_ids.empty()) {
                // Catalog cursors represent one complete logical report set even though each response contains one
                // page. Keep cross-page links identical to the former whole-catalog response; explicit-ID samples
                // still annotate relationships whose report was not selected.
                for (const auto& [function_id, relationships] : call_relationships.by_function) {
                    exported_function_ids.insert(function_id);
                    for (const auto* related : relationships.callees)
                        exported_function_ids.insert(related->key.entity.value());
                    for (const auto* related : relationships.callers)
                        exported_function_ids.insert(related->key.entity.value());
                }
            }
            const FunctionCallRelationships no_call_relationships;

            // A small fixed batch hides durable decompilation waits without creating one thread per function or
            // retaining an unbounded set of in-flight report documents for large projects.
            constexpr std::size_t maximum_report_workers{4U};
            constexpr std::size_t maximum_in_flight_report_instructions{16'384U};
            const auto hardware_worker_count = static_cast<std::size_t>(std::thread::hardware_concurrency());
            const auto worker_count = selected.empty()
                                          ? 0U
                                          : std::min({selected.size(), maximum_report_workers,
                                                      std::max<std::size_t>(hardware_worker_count, 1U)});
            span.attribute("recode.function_report.worker_count", static_cast<std::int64_t>(worker_count));
            span.attribute("recode.function_report.in_flight_instruction_budget",
                           static_cast<std::int64_t>(maximum_in_flight_report_instructions));
            // Instruction ownership sizes estimate temporary listing and low-P-Code rows without copying any rows.
            const auto estimate_report_instruction_count = [&](const auto& function, std::size_t function_index) {
                if (function_index < context_.function_instruction_indices.size() &&
                    function_index < context_.functions.size() &&
                    context_.functions[function_index].key.entity == function.key.entity)
                    return context_.function_instruction_indices[function_index].size();
                std::size_t estimated_count{};
                for (const auto& range : function.body.ranges()) {
                    if (range.start.space != range.end.space || range.start.offset > range.end.offset)
                        continue;
                    const auto difference = range.end.offset - range.start.offset;
                    const auto range_bytes =
                        difference >= static_cast<std::uint64_t>((std::numeric_limits<std::size_t>::max)())
                            ? (std::numeric_limits<std::size_t>::max)()
                            : static_cast<std::size_t>(difference + 1U);
                    if (range_bytes > (std::numeric_limits<std::size_t>::max)() - estimated_count)
                        return (std::numeric_limits<std::size_t>::max)();
                    estimated_count += range_bytes;
                }
                // Every decoded instruction consumes at least one byte, so body bytes are a safe upper bound when
                // this function is outside the bounded front-page instruction-owner index.
                return estimated_count;
            };
            std::vector<std::size_t> report_instruction_counts;
            report_instruction_counts.reserve(selected.size());
            for (std::size_t index{}; index < selected.size(); ++index)
                report_instruction_counts.push_back(
                    estimate_report_instruction_count(*selected[index], selected_function_indices[index]));
            JsonValue::Array reports;
            reports.reserve(selected.size());
            std::size_t original_instruction_total{};
            std::size_t pcode_operation_total{};
            std::size_t markdown_byte_total{};
            std::size_t tail_branch_call_site_total{};
            // Completed Markdown is moved into the response immediately, so temporary report memory stays inside
            // the fixed-size worker window instead of growing with the project's function count.
            const auto append_rendered_report = [&](std::size_t index, RenderedFunctionReport rendered) {
                const auto* function = selected[index];
                const auto relationships = call_relationships.by_function.find(function->key.entity.value());
                if (relationships != call_relationships.by_function.end())
                    tail_branch_call_site_total += relationships->second.tail_branch_call_site_count;
                original_instruction_total += rendered.original_instruction_count;
                pcode_operation_total += rendered.pcode_operation_count;
                markdown_byte_total += rendered.markdown.size();
                reports.push_back(object({{"functionId", function->key.entity.value()},
                                          {"name", std::move(rendered.name)},
                                          {"entryAddress", context_.address_string(function->key.entry)},
                                          {"originalInstructionCount",
                                           static_cast<std::int64_t>(rendered.original_instruction_count)},
                                          {"pcodeOperationCount",
                                           static_cast<std::int64_t>(rendered.pcode_operation_count)},
                                          {"markdown", std::move(rendered.markdown)}}));
            };
            const auto worker_context = telemetry::capture_context(telemetry::current_operation_id());
            if (worker_count == 1U) {
                for (std::size_t index{}; index < selected.size(); ++index) {
                    const auto* function = selected[index];
                    const auto relationships = call_relationships.by_function.find(function->key.entity.value());
                    append_rendered_report(
                        index, render_function_report(
                                   *function, selected_function_indices[index],
                                   relationships == call_relationships.by_function.end() ? no_call_relationships
                                                                                         : relationships->second,
                                   exported_function_ids, type_names, nullptr, listing_snapshot));
                }
            } else if (worker_count > 1U) {
                // Each slot holds one in-flight report; modulo reuse is allowed only after the main thread consumes it.
                std::vector<std::optional<RenderedFunctionReport>> completed_reports(worker_count);
                std::vector<std::size_t> completed_indices(worker_count, std::numeric_limits<std::size_t>::max());
                std::vector<std::size_t> completed_instruction_charges(worker_count);
                std::mutex report_window_mutex;
                std::mutex instruction_query_mutex;
                std::condition_variable report_window_changed;
                std::size_t next_to_schedule{};
                std::size_t next_to_consume{};
                std::size_t in_flight_instruction_count{};
                bool stop_workers{};
                std::exception_ptr report_failure;
                const auto render_reports = [&] {
                    const telemetry::ContextScope context_scope{worker_context};
                    while (true) {
                        std::size_t index{};
                        {
                            std::unique_lock lock{report_window_mutex};
                            report_window_changed.wait(lock, [&] {
                                if (stop_workers || next_to_schedule >= selected.size())
                                    return true;
                                const auto window_available = next_to_schedule < next_to_consume + worker_count;
                                const auto estimated_instructions = report_instruction_counts[next_to_schedule];
                                const auto instruction_budget_available =
                                    in_flight_instruction_count == 0U ||
                                    (in_flight_instruction_count <= maximum_in_flight_report_instructions &&
                                     estimated_instructions <=
                                         maximum_in_flight_report_instructions - in_flight_instruction_count);
                                return window_available && instruction_budget_available;
                            });
                            if (stop_workers || next_to_schedule >= selected.size())
                                return;
                            index = next_to_schedule++;
                            const auto estimated_instructions = report_instruction_counts[index];
                            const auto charge = std::min(estimated_instructions,
                                                         maximum_in_flight_report_instructions);
                            in_flight_instruction_count += charge;
                            completed_instruction_charges[index % worker_count] = charge;
                        }

                        RenderedFunctionReport rendered;
                        try {
                            const auto* function = selected[index];
                            const auto relationships = call_relationships.by_function.find(function->key.entity.value());
                            rendered = render_function_report(
                                *function, selected_function_indices[index],
                                relationships == call_relationships.by_function.end() ? no_call_relationships
                                                                                       : relationships->second,
                                exported_function_ids, type_names, std::addressof(instruction_query_mutex),
                                listing_snapshot);
                        } catch (...) {
                            {
                                const std::scoped_lock lock{report_window_mutex};
                                if (!report_failure)
                                    report_failure = std::current_exception();
                                stop_workers = true;
                            }
                            report_window_changed.notify_all();
                            return;
                        }
                        {
                            const std::scoped_lock lock{report_window_mutex};
                            const auto slot = index % worker_count;
                            completed_reports[slot].emplace(std::move(rendered));
                            completed_indices[slot] = index;
                        }
                        report_window_changed.notify_all();
                    }
                };

                std::vector<std::jthread> workers;
                workers.reserve(worker_count);
                try {
                    for (std::size_t index = 0U; index < worker_count; ++index)
                        workers.emplace_back(render_reports);
                    for (std::size_t expected_index = 0U; expected_index < selected.size(); ++expected_index) {
                        std::optional<RenderedFunctionReport> rendered;
                        {
                            std::unique_lock lock{report_window_mutex};
                            const auto slot = expected_index % worker_count;
                            report_window_changed.wait(lock, [&] {
                                return report_failure || completed_indices[slot] == expected_index;
                            });
                            if (report_failure) {
                                stop_workers = true;
                                lock.unlock();
                                report_window_changed.notify_all();
                                std::rethrow_exception(report_failure);
                            }
                            rendered = std::move(completed_reports[slot]);
                            completed_reports[slot].reset();
                            completed_indices[slot] = std::numeric_limits<std::size_t>::max();
                            in_flight_instruction_count -= completed_instruction_charges[slot];
                            completed_instruction_charges[slot] = 0U;
                            ++next_to_consume;
                        }
                        report_window_changed.notify_all();
                        append_rendered_report(expected_index, std::move(*rendered));
                    }
                } catch (...) {
                    {
                        const std::scoped_lock lock{report_window_mutex};
                        stop_workers = true;
                    }
                    report_window_changed.notify_all();
                    for (auto& worker : workers)
                        if (worker.joinable())
                            worker.join();
                    throw;
                }
                {
                    const std::scoped_lock lock{report_window_mutex};
                    stop_workers = true;
                }
                report_window_changed.notify_all();
                for (auto& worker : workers)
                    worker.join();
            }

            span.attribute("recode.function_report.total_local_function_count",
                           static_cast<std::int64_t>(std::ranges::count_if(
                               context_.functions, [](const auto& function) { return !function.external; })));
            span.attribute("recode.function_report.generated_function_count", static_cast<std::int64_t>(reports.size()));
            span.attribute("recode.function_report.original_instruction_count",
                           static_cast<std::int64_t>(original_instruction_total));
            span.attribute("recode.function_report.pcode_operation_count",
                           static_cast<std::int64_t>(pcode_operation_total));
            span.attribute("recode.function_report.markdown_bytes", static_cast<std::int64_t>(markdown_byte_total));
            span.attribute("recode.function_report.tail_branch_call_site_count",
                           static_cast<std::int64_t>(tail_branch_call_site_total));
            span.attribute("recode.function_report.has_more", has_more);
            if (context_.project_function_count != nullptr)
                span.attribute("recode.function_report.total_function_count",
                               static_cast<std::int64_t>(*context_.project_function_count));
            span.result("completed");
            telemetry::log(
                telemetry::Severity::debug, "analysis", "Generated function comparison reports",
                std::array{telemetry::Field{"recode.function_report.generated_function_count",
                                             static_cast<std::int64_t>(reports.size())},
                           telemetry::Field{"recode.function_report.original_instruction_count",
                                            static_cast<std::int64_t>(original_instruction_total)},
                           telemetry::Field{"recode.function_report.pcode_operation_count",
                                            static_cast<std::int64_t>(pcode_operation_total)},
                           telemetry::Field{"recode.function_report.markdown_bytes",
                                            static_cast<std::int64_t>(markdown_byte_total)},
                           telemetry::Field{"recode.function_report.tail_branch_call_site_count",
                                            static_cast<std::int64_t>(tail_branch_call_site_total)},
                           telemetry::Field{"recode.result", std::string{"completed"}}});

            const bool resident_function_catalog_complete =
                context_.project_function_count != nullptr
                    ? *context_.project_function_count == context_.functions.size()
                    : context_.functions.size() < 512U;
            JsonValue total_local_function_count{};
            if (resident_function_catalog_complete)
                total_local_function_count = static_cast<std::int64_t>(std::ranges::count_if(
                    context_.functions, [](const auto& function) { return !function.external; }));
            const auto total_function_count = context_.project_function_count == nullptr
                                                  ? context_.functions.size()
                                                  : *context_.project_function_count;
            JsonValue next_cursor_value{};
            if (has_more && next_cursor) {
                next_cursor_value = object({
                    {"entryAddress",
                     context_.address_string(core::Address{core::AddressSpaceId{next_cursor->address_space},
                                                           next_cursor->entry_offset})},
                    {"functionId", next_cursor->function_id}});
            }
            return object({{"imageId", context_.image_id},
                           {"totalLocalFunctionCount", std::move(total_local_function_count)},
                           {"totalFunctionCount", static_cast<std::int64_t>(total_function_count)},
                           {"generatedFunctionCount", static_cast<std::int64_t>(reports.size())},
                           {"limit", requested_ids.empty() || limit
                                          ? JsonValue{static_cast<std::int64_t>(page_size)}
                                          : JsonValue{}},
                           {"hasMore", has_more},
                           {"nextCursor", std::move(next_cursor_value)},
                           {"functionOrder", "addressSpaceEntryAscending"},
                           {"reports", JsonValue{std::move(reports)}}});
        } catch (const RpcError& error) {
            span.attribute("rpc.error.code", error.code());
            span.fail(error.what());
            throw;
        } catch (const std::exception& error) {
            span.exception("std.exception", error.what());
            throw;
        } catch (...) {
            span.exception("unknown", "Function report generation failed with a non-standard exception");
            throw;
        }
    }

    /// Lists every body interpretation and body-owned name at one function entry.
    /// @param params JSON-RPC parameter object containing `functionId`.
    /// @return Revision-pinned candidate bodies, support state, and the current selection conflict.
    /// @throws RpcError when no project is open or the requested compatibility function is unknown.
    [[nodiscard]] JsonValue function_prototype_search(const JsonValue& params) const {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto* query_value = params.find("query");
        if (query_value == nullptr || !query_value->is_string())
            throw RpcError{-32602, "Prototype search query must be a string"};
        auto query = query_value->string();
        const auto first = query.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) {
            query.clear();
        } else {
            query.erase(0, first);
            const auto last = query.find_last_not_of(" \t\r\n");
            query.resize(last + 1U);
        }
        if (!query.empty() && query.size() < 2U)
            return object({{"results", JsonValue::Array{}}, {"hasMore", false}});

        std::size_t limit = 25U;
        if (const auto* requested_limit = params.find("limit"); requested_limit != nullptr) {
            if (!requested_limit->is_number() || requested_limit->integer() <= 0)
                throw RpcError{-32602, "Prototype search limit must be a positive integer"};
            limit = std::min<std::size_t>(static_cast<std::size_t>(requested_limit->integer()), 50U);
        }
        const auto lowercase = [](std::string_view text) {
            std::string value{text};
            std::ranges::transform(value, value.begin(),
                                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
            return value;
        };
        const auto folded_query = lowercase(query);
        using SearchKey = std::tuple<int, std::string, std::string>;
        using SearchHit = std::pair<SearchKey, JsonValue>;
        std::vector<SearchHit> hits;
        hits.reserve(limit);
        std::size_t match_count = 0U;
        const auto add_match = [&](std::string_view kind, const std::string& id, const std::string& name,
                                   const std::string& path, const std::string& entry) {
            const auto folded_name = lowercase(name);
            const auto folded_path = lowercase(path);
            const auto folded_id = lowercase(id);
            const auto folded_entry = lowercase(entry);
            if (!folded_query.empty() && folded_name.find(folded_query) == std::string::npos &&
                folded_path.find(folded_query) == std::string::npos &&
                folded_id.find(folded_query) == std::string::npos &&
                folded_entry.find(folded_query) == std::string::npos)
                return;
            const auto rank = folded_query.empty()                                  ? 4
                              : folded_name == folded_query                         ? 0
                              : folded_name.starts_with(folded_query)               ? 1
                              : folded_name.find(folded_query) != std::string::npos ? 2
                                                                                    : 3;
            ++match_count;
            JsonValue::Object item{{"kind", std::string{kind}}, {"id", id}, {"name", name}};
            if (!path.empty())
                item.emplace("path", path);
            if (!entry.empty())
                item.emplace("entry", entry);
            SearchHit candidate{{rank, folded_name, id}, JsonValue{std::move(item)}};
            if (hits.size() < limit) {
                hits.push_back(std::move(candidate));
                return;
            }
            const auto worst = std::ranges::max_element(hits, {}, &SearchHit::first);
            if (candidate.first < worst->first)
                *worst = std::move(candidate);
        };

        for (const auto& function : context_.functions)
            add_match("function", function.key.entity.value(), function.name, {},
                      context_.address_string(function.key.entry));
        std::map<std::string, std::string> type_paths;
        const auto project_query = context_.facade->query();
        const auto types = project_query->data_types();
        std::vector<core::GeneratedSourceFileMember> type_members;
        type_members.reserve(types.size());
        for (const auto& type : types)
            type_members.push_back({core::GeneratedSourceEntityKind::data_type, type.id,
                                    core::GeneratedSourceEntityRole::declaration});
        constexpr auto type_owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
        for (std::size_t offset{}; offset < type_members.size(); offset += type_owner_batch_size) {
            const auto count = std::min(type_owner_batch_size, type_members.size() - offset);
            const auto owners = project_query->generated_source_member_owners(
                std::span<const core::GeneratedSourceFileMember>{type_members}.subspan(offset, count));
            if (!owners)
                throw RpcError{-32001, "Unable to resolve generated type declaration files: " +
                                           owners.error().message};
            for (const auto& owner : *owners)
                type_paths.insert_or_assign(owner.member.entity_id, owner.relative_path);
        }
        for (const auto& type : types) {
            if (!type.function_signature)
                continue;
            const auto path = type_paths.contains(type.id) ? type_paths.at(type.id) : type.path;
            add_match("type", type.id, type.name, path, {});
        }
        std::ranges::sort(hits, {}, &SearchHit::first);
        JsonValue::Array results;
        for (auto& hit : hits)
            results.push_back(std::move(hit.second));
        return object({{"results", std::move(results)}, {"hasMore", match_count > limit}});
    }

    /// Resolves an address to a containing native function or JSON null.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue function_resolve_address(const JsonValue& params) const {
        telemetry::Span span{"rpc.function.resolve_address", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "rpc"};
        if (required_string(params, "imageId") != context_.image_id)
            throw RpcError{-32602, "Unknown image ID"};
        const auto address = context_.parse_address(required_string(params, "address"));
        if (context_.function_containing) {
            const auto function = context_.function_containing(address);
            span.attribute("recode.function.address_lookup", "indexed_body_range");
            span.result(function ? "function_found" : "no_function");
            return function ? context_.function_summary(*function) : JsonValue{};
        }
        for (const auto& function : context_.functions)
            if (function.body.contains(address)) {
                span.attribute("recode.function.address_lookup", "legacy_snapshot_scan");
                span.result("function_found");
                return context_.function_summary(function);
            }
        span.attribute("recode.function.address_lookup", "legacy_snapshot_scan");
        span.result("no_function");
        return JsonValue{};
    }

    /// Returns a CFG DTO, recovering omitted blocks only for the requested function.
    /// @param params JSON-RPC parameter object containing the selected function identity.
    /// @return Basic blocks, entry identity, and typed intra-function edges.
    /// @throws RpcError when the requested function identity is invalid.
    [[nodiscard]] JsonValue cfg_get(const JsonValue& params) const {
        const auto& function = context_.find_function(required_string(params, "functionId"));
        std::vector<core::Instruction> owned_instructions;
        const std::vector<core::Instruction>* function_instructions = std::addressof(context_.instructions);
        if (context_.instructions.empty() && context_.project_query && !function.body.empty()) {
            const auto query = context_.project_query->pinned_snapshot();
            if (query) {
                owned_instructions = query->instructions_in(function.body);
                function_instructions = std::addressof(owned_instructions);
            }
        }
        std::vector<core::BasicBlock> recovered_blocks;
        if (function.blocks.empty() && !function.listing_state_stale) {
            // Resolve only this function's SQLite body ranges instead of searching the project-wide instruction
            // snapshot for its members. The range query uses the address index and is proportional to this body.
            const auto function_index = static_cast<std::size_t>(std::addressof(function) - context_.functions.data());
            if (function_instructions == std::addressof(context_.instructions))
                for (const auto index : core::instruction_indices_in_function(function, context_.instructions))
                    if (index < context_.instructions.size())
                        owned_instructions.push_back(context_.instructions[index]);
            if (function_instructions == std::addressof(context_.instructions))
                function_instructions = std::addressof(owned_instructions);
            telemetry::Span cfg_recovery_span{"rpc.backend.cfg.recover_missing_blocks",
                                              telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                              "project"};
            cfg_recovery_span.attribute("recode.cfg.function_index", static_cast<std::int64_t>(function_index));
            cfg_recovery_span.attribute("recode.cfg.candidate_instruction_count",
                                        static_cast<std::int64_t>(function_instructions->size()));
            cfg_recovery_span.attribute("recode.cfg.instruction_lookup",
                                        function_instructions != std::addressof(context_.instructions)
                                            ? "sqlite_body_ranges"
                                            : "legacy_snapshot_scan");
            recovered_blocks = core::build_basic_blocks(function, *function_instructions);
            cfg_recovery_span.attribute("recode.cfg.block_count", static_cast<std::int64_t>(recovered_blocks.size()));
            cfg_recovery_span.result("recovered");
        }
        const auto& function_blocks = recovered_blocks.empty() ? function.blocks : recovered_blocks;
        JsonValue::Array blocks;
        JsonValue::Array edges;
        const auto entry_block = std::ranges::find(function_blocks, core::BasicBlockKind::entry,
                                                   &core::BasicBlock::kind);
        std::string entry_id = entry_block != function_blocks.end() ? entry_block->id.value()
                               : function_blocks.empty()             ? "block.unknown"
                                                                     : function_blocks.front().id.value();
        const auto block_instruction_facts = [&](const core::BasicBlock& block)
            -> std::pair<std::size_t, const core::Instruction*> {
            std::size_t count{};
            const core::Instruction* last{};
            // The sorted instruction vector is the canonical address index, so range traversal avoids a duplicate tree.
            for (const auto& range : block.ranges.ranges()) {
                auto current = std::ranges::lower_bound(
                    *function_instructions, range.start, std::ranges::less{},
                    [](const core::Instruction& instruction) -> const core::Address& {
                        return instruction.key.address;
                    });
                while (current != function_instructions->end() && current->key.address <= range.end) {
                    ++count;
                    last = std::addressof(*current);
                    const auto& current_address = current->key.address;
                    current = std::ranges::upper_bound(
                        *function_instructions, current_address, std::ranges::less{},
                        [](const core::Instruction& instruction) -> const core::Address& {
                            return instruction.key.address;
                        });
                }
            }
            return {count, last};
        };
        for (const auto& block : function_blocks) {
            const auto start = block.ranges.ranges().empty() ? function.key.entry : block.ranges.ranges().front().start;
            const auto end = block.ranges.ranges().empty() ? start : block.ranges.ranges().back().end;
            const auto [instruction_count, terminal_instruction] = block_instruction_facts(block);
            blocks.push_back(object({{"id", block.id.value()},
                                     {"functionId", function.key.entity.value()},
                                     {"start", context_.address_string(start)},
                                     {"end", context_.address_string(end)},
                                     {"instructionCount", static_cast<std::int64_t>(instruction_count)},
                                     {"isEntry", block.id.value() == entry_id}}));
            for (const auto& successor : block.successors) {
                std::string kind = "unconditional";
                std::string label;
                const auto target_block = std::ranges::find(function_blocks, successor, &core::BasicBlock::id);
                if (terminal_instruction != nullptr &&
                    terminal_instruction->flow.kind == core::FlowKind::conditional_branch &&
                    target_block != function_blocks.end() && !target_block->ranges.ranges().empty()) {
                    const auto target_start = target_block->ranges.ranges().front().start;
                    if (terminal_instruction->flow.target == target_start) {
                        kind = "conditional-true";
                        label = "taken";
                    } else if (terminal_instruction->flow.has_fallthrough && terminal_instruction->length > 0 &&
                               terminal_instruction->length <= std::numeric_limits<std::uint64_t>::max() -
                                                                   terminal_instruction->key.address.offset &&
                               target_start.offset ==
                                   terminal_instruction->key.address.offset + terminal_instruction->length) {
                        kind = "conditional-false";
                        label = "fallthrough";
                    }
                }
                auto edge = object({{"id", "edge." + block.id.value() + "." + successor.value()},
                                    {"from", block.id.value()},
                                    {"to", successor.value()},
                                    {"kind", std::move(kind)}})
                                .object();
                if (!label.empty())
                    edge.emplace("label", std::move(label));
                edges.emplace_back(std::move(edge));
            }
        }
        return object({{"functionId", function.key.entity.value()},
                       {"entryBlockId", entry_id},
                       {"blocks", std::move(blocks)},
                       {"edges", std::move(edges)},
                       {"version", static_cast<std::int64_t>(context_.listing_version)}});
    }

    /// Returns one bounded instruction address range from the revision-pinned lazy listing query.
    /// @param params JSON-RPC parameter object containing image ID, inclusive address bounds, and an optional cap.
    /// @return Unique active instruction per address, with an accurate continuation flag.
    /// @throws RpcError when the image, address range, cap, or pinned project listing is invalid.
    [[nodiscard]] JsonValue instructions_get(const JsonValue& params) const {
        if (required_string(params, "imageId") != context_.image_id)
            throw RpcError{-32602, "Unknown image ID"};
        const auto start = context_.parse_address(required_string(params, "startAddress"));
        const auto end = context_.parse_address(required_string(params, "endAddress"));
        if (start.space != end.space)
            throw RpcError{-32602, "startAddress and endAddress must use the same address space"};
        if (start.offset > end.offset)
            throw RpcError{-32602, "startAddress must not exceed endAddress"};
        std::size_t limit = 512U;
        if (const auto* max = params.find("maxInstructions"); max != nullptr) {
            if (!max->is_number() || max->integer() <= 0)
                throw RpcError{-32602, "maxInstructions must be positive"};
            limit = std::min<std::size_t>(static_cast<std::size_t>(max->integer()), 512U);
        }
        std::vector<core::Instruction> instructions;
        bool has_more_after{};
        bool lazy_listing_available = static_cast<bool>(context_.project_query);
        if (context_.project_query) {
            const auto& query = context_.project_query;
            std::size_t offset{};
            for (;;) {
                const core::contracts::ListingQueryRange range{
                    .address_space = start.space,
                    .start_offset = start.offset,
                    .end_offset_inclusive = end.offset,
                    .offset = offset,
                    .limit = core::contracts::maximum_listing_query_page_size,
                    .direction = core::contracts::ListingQueryDirection::forward,
                };
                const auto page = query->listing_range_page(
                    range, {}, core::contracts::QueryAccessPattern::bounded_transient);
                if (!page && page.error().code == core::DiagnosticCode::unsupported) {
                    // Older focused providers can still answer through their direct instruction snapshot.
                    lazy_listing_available = false;
                    break;
                }
                if (!page)
                    throw RpcError{-32001, "Unable to read the active instruction range: " + page.error().message};
                for (const auto& record : page->records) {
                    if (!instructions.empty() &&
                        instructions.back().key.address == record.instruction.key.address)
                        throw RpcError{-32001,
                                       "The active Listing contains more than one instruction at the same address"};
                    instructions.push_back(record.instruction);
                }
                if (instructions.size() > limit) {
                    has_more_after = true;
                    break;
                }
                if (!page->has_more || page->records.empty())
                    break;
                offset += page->records.size();
            }
        }
        // Direct snapshots remain a fallback for project query providers that only implement the earlier row contract.
        if (!lazy_listing_available || !context_.project_query) {
            std::set<core::Address> seen_addresses;
            for (const auto& instruction : context_.instructions)
                if (instruction.key.address.space == start.space && instruction.key.address.offset >= start.offset &&
                    instruction.key.address.offset <= end.offset) {
                    if (!seen_addresses.insert(instruction.key.address).second)
                        throw RpcError{-32001,
                                       "The active Listing contains more than one instruction at the same address"};
                    instructions.push_back(instruction);
                    if (instructions.size() > limit) {
                        has_more_after = true;
                        break;
                    }
                }
        }
        has_more_after = has_more_after || instructions.size() > limit;

        JsonValue::Array values;
        values.reserve(std::min(limit, instructions.size()));
        for (const auto& instruction : instructions) {
            if (values.size() == limit)
                break;
            values.push_back(context_.instruction_dto(instruction));
        }
        return object(
            {{"imageId", context_.image_id},
             {"startAddress", values.empty() ? context_.address_string(start) : values.front().at("address").string()},
             {"endAddress", values.empty() ? context_.address_string(end) : values.back().at("address").string()},
             {"instructions", std::move(values)},
             {"hasMoreBefore", false},
             {"hasMoreAfter", has_more_after},
             {"version", static_cast<std::int64_t>(context_.listing_version)}});
    }

    /// Deletes the sole instruction at an address by appending an undefinition overlay event.
    /// @param params JSON-RPC request containing image, function, and address.
    /// @return Existing delete response shape refreshed from the committed project revision.
    [[nodiscard]] JsonValue instruction_delete(const JsonValue& params) const {
        return instruction_override_impl(params, std::string_view{"undefine"}, true);
    }

    /// Applies a replacement, mask, context, undefinition, or history toggle to the sole instruction at an address.
    /// @param params JSON-RPC request containing the instruction's base publication precondition and operation fields.
    /// @return Stable override identity and committed project revision.
    [[nodiscard]] JsonValue instruction_override(const JsonValue& params) const {
        return instruction_override_impl(params, std::nullopt, false);
    }

    /// Validates and durably replaces an ordinary function prototype through the shared core command.
    /// It also preserves ordinal parameter identity by mapping the native decompiler names to the new editable names,
    /// so generated declarations and body references remain consistent after a prototype edit.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @return Mutation result containing the stable function ID, revision, and generated-file impact.
    /// @throws RpcError when the project, prototype, referenced types, or durable command is invalid.
    [[nodiscard]] JsonValue function_prototype_set(const JsonValue& params) {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        const auto function_id = required_string(params, "functionId");
        const auto& function = context_.find_function(function_id);
        const auto* prototype = params.find("prototype");
        if (prototype == nullptr || !prototype->is_object())
            throw RpcError{-32602, "prototype must be an object"};

        core::FunctionSignature signature;
        const auto return_type = required_string(*prototype, "returnTypeId");
        if (!context_.facade->query()->data_type(return_type))
            throw RpcError{-32602, "Function prototype references an unknown return type: " + return_type};
        signature.return_type = core::DataTypeId{return_type};
        signature.calling_convention.name = descriptor_string(*prototype, "callingConvention", "unknown");
        if (signature.calling_convention.name.empty())
            throw RpcError{-32602, "Function prototype calling convention cannot be empty"};
        signature.calling_convention.compiler_spec_id = descriptor_string(*prototype, "compilerSpecId");
        const auto flag = [prototype](std::string_view key) {
            const auto* value = prototype->find(key);
            if (value == nullptr)
                return false;
            if (!value->is_boolean())
                throw RpcError{-32602, "Function prototype flag must be boolean: " + std::string(key)};
            return value->boolean();
        };
        signature.variadic = flag("varargs");
        signature.no_return = flag("noReturn");
        signature.inline_hint = flag("inline");
        signature.this_call = flag("thisCall");
        const auto* parameters = prototype->find("parameters");
        if (parameters == nullptr || !parameters->is_array())
            throw RpcError{-32602, "Function prototype parameters must be an array"};
        std::set<std::string> parameter_names;
        std::set<std::string> parameter_ids;
        for (std::size_t index = 0; index < parameters->array().size(); ++index) {
            const auto& value = parameters->array()[index];
            if (!value.is_object())
                throw RpcError{-32602, "Function prototype parameters must be objects"};
            const auto name = required_string(value, "name");
            if (!std::regex_match(name, std::regex("[A-Za-z_][A-Za-z0-9_]*")))
                throw RpcError{-32602, "Function prototype parameter name must be a valid C++ identifier"};
            if (!parameter_names.insert(name).second)
                throw RpcError{-32602, "Function prototype parameter names must be unique"};
            const auto id = descriptor_string(value, "id", "parameter." + std::to_string(index));
            if (id.empty() || id.size() > 256 || !std::regex_match(id, std::regex("[A-Za-z_][A-Za-z0-9_.-]*")))
                throw RpcError{-32602, "Function prototype parameter ID must be a stable identifier"};
            if (!parameter_ids.insert(id).second)
                throw RpcError{-32602, "Function prototype parameter IDs must be unique"};
            const auto type_id = required_string(value, "typeId");
            if (!context_.facade->query()->data_type(type_id))
                throw RpcError{-32602, "Function prototype references an unknown parameter type: " + type_id};
            core::FunctionParameter parameter{name,  core::DataTypeId{type_id},
                                              {},    static_cast<std::uint32_t>(index),
                                              false, descriptor_string(value, "comment")};
            parameter.id = id;
            signature.parameters.push_back(std::move(parameter));
        }
        auto previous_signature = function.signature;
        std::vector<std::string> native_source_parameter_names;
        if (context_.high_pcode_artifact) {
            // Prototype edits need the native declaration's parameter spellings, but a durable RPC artifact already
            // owns that source and can recover it without starting another native decompilation pass.
            const auto generated = context_.high_pcode_artifact(function);
            if (generated && !generated->source.empty()) {
                if (!previous_signature)
                    previous_signature = context_.recover_signature(function, generated->source);
                // An analyzed signature can use PDB names while its body retains native param_N identifiers.
                native_source_parameter_names = source_parameter_names(generated->source, function.name);
            }
        }
        std::vector<std::string> native_parameter_names;
        std::vector<std::string> requested_parameter_names;
        native_parameter_names.reserve(signature.parameters.size());
        requested_parameter_names.reserve(signature.parameters.size());
        for (std::size_t index = 0; index < signature.parameters.size(); ++index) {
            const auto parameter_id = function_id + ".parameter." + std::to_string(index);
            requested_parameter_names.push_back(signature.parameters[index].name);
            if (const auto existing = context_.variable_renames.find(parameter_id);
                existing != context_.variable_renames.end()) {
                native_parameter_names.push_back(existing->second.first);
            } else if (index < native_source_parameter_names.size() && !native_source_parameter_names[index].empty()) {
                native_parameter_names.push_back(native_source_parameter_names[index]);
            } else if (previous_signature && index < previous_signature->parameters.size()) {
                native_parameter_names.push_back(previous_signature->parameters[index].name);
            } else {
                std::optional<std::string> known_name;
                {
                    std::shared_lock<std::shared_mutex> symbol_names_lock;
                    if (context_.symbol_names_mutex != nullptr)
                        symbol_names_lock = std::shared_lock<std::shared_mutex>{*context_.symbol_names_mutex};
                    if (const auto known = context_.parameter_symbol_names.find(parameter_id);
                        known != context_.parameter_symbol_names.end())
                        known_name = known->second;
                }
                if (known_name)
                    native_parameter_names.push_back(std::move(*known_name));
                else
                    native_parameter_names.emplace_back();
            }
        }
        signature.comment = prototype->find("comment") == nullptr
                                ? (previous_signature ? previous_signature->comment : std::string{})
                                : descriptor_string(*prototype, "comment");
        if (previous_signature && previous_signature->calling_convention.name == signature.calling_convention.name &&
            previous_signature->calling_convention.compiler_spec_id == signature.calling_convention.compiler_spec_id) {
            if (previous_signature->return_type == signature.return_type)
                signature.return_storage = previous_signature->return_storage;
            // Keep ABI assignments for unchanged parameters without carrying stale locations across ABI changes.
            for (auto& parameter : signature.parameters) {
                const auto same_parameter =
                    std::ranges::find_if(previous_signature->parameters, [&](const auto& previous) {
                        return previous.name == parameter.name && previous.type == parameter.type &&
                               previous.ordinal == parameter.ordinal;
                    });
                if (same_parameter != previous_signature->parameters.end()) {
                    parameter.storage = same_parameter->storage;
                    parameter.indirect = same_parameter->indirect;
                    continue;
                }
                const auto same_ordinal =
                    std::ranges::find_if(previous_signature->parameters, [&](const auto& previous) {
                        return previous.ordinal == parameter.ordinal && previous.type == parameter.type;
                    });
                if (same_ordinal != previous_signature->parameters.end()) {
                    parameter.storage = same_ordinal->storage;
                    parameter.indirect = same_ordinal->indirect;
                }
            }
        }
        // Snapshot ABI repair must be able to distinguish an explicit user prototype from analyzer-derived guesses.
        signature.source = "user";
        core::contracts::CommandRequest request{
            core::CommandId{"rpc-set-function-prototype-" + function_id + "-" +
                            std::to_string(context_.source_version())},
            core::ProjectId{context_.project_id},
            core::CorrelationId{"rpc-set-function-prototype-correlation-" + function_id},
            std::nullopt,
            context_.facade->query()->current_revision(),
            core::contracts::AssignFunctionSignature{function.key, std::move(signature)}};
        auto committed = context_.facade->execute(request);
        // A completing native delta wave can publish several small revisions after this RPC reads the current
        // prototype. The explicit user prototype is safe to replay, so allow a bounded one-second settling window.
        constexpr std::size_t maximum_revision_conflict_retries = 40U;
        std::size_t revision_conflict_retries{};
        while (!committed && revision_conflict_retries < maximum_revision_conflict_retries &&
               committed.error().message.find("Project revision changed before commit") != std::string::npos) {
            // This RPC has no caller-supplied revision fence; retrying its unchanged explicit prototype is safe when
            // an analysis update wins the short interval between our fresh query and the project writer commit.
            ++revision_conflict_retries;
            telemetry::log(
                telemetry::Severity::debug, "rpc",
                "Retrying function prototype assignment after a concurrent project revision change",
                std::array{telemetry::Field{"recode.rpc.method", std::string{"function/prototype/set"}},
                           telemetry::Field{"recode.rpc.revision_conflict_retry",
                                            static_cast<std::int64_t>(revision_conflict_retries)}});
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
            request.expected_revision = context_.facade->query()->current_revision();
            committed = context_.facade->execute(request);
        }
        if (!committed)
            throw RpcError{-32602, committed.error().message};
        if (committed->status != core::contracts::CommandStatus::completed)
            throw RpcError{-32001, "Function prototype assignment did not complete"};
        // Rebuild name overlays from native spellings so parameter identifiers in the retained decompiler body follow
        // the persisted prototype by ordinal, including edits made after an earlier rename overlay.
        const auto parameter_prefix = function_id + ".parameter.";
        std::erase_if(context_.variable_renames,
                      [&](const auto& rename) { return rename.first.starts_with(parameter_prefix); });
        {
            std::unique_lock<std::shared_mutex> symbol_names_lock;
            if (context_.symbol_names_mutex != nullptr)
                symbol_names_lock = std::unique_lock<std::shared_mutex>{*context_.symbol_names_mutex};
            std::erase_if(context_.parameter_symbol_names,
                          [&](const auto& parameter) { return parameter.first.starts_with(parameter_prefix); });
            for (std::size_t index = 0; index < requested_parameter_names.size(); ++index) {
                const auto parameter_id = parameter_prefix + std::to_string(index);
                context_.parameter_symbol_names[parameter_id] = requested_parameter_names[index];
            }
        }
        for (std::size_t index = 0; index < requested_parameter_names.size(); ++index) {
            const auto parameter_id = parameter_prefix + std::to_string(index);
            const auto& native_name = native_parameter_names[index];
            const auto& requested_name = requested_parameter_names[index];
            if (!native_name.empty() && native_name != requested_name)
                context_.variable_renames[parameter_id] = {native_name, requested_name};
        }
        // A full prototype edit changes one function snapshot; unrelated indexes and source artifacts remain valid.
        context_.refresh_function_snapshot(function_id);
        context_.invalidate_function_source_artifacts(function_id);
        ++context_.source_revision;
        const auto revision = committed->committed_revision.value_or(core::Revision{context_.source_version()});
        return context_.type_mutation_result(function_id, revision.value, {});
    }

    /// Returns generated C for a function and records lookup duration, source revision, and cache outcome.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue decompiler_get(const JsonValue& params) const {
        telemetry::Span span{"decompiler.artifact.get", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "decompiler"};
        bool cache_hit{};
        try {
            const auto function_id = required_string(params, "functionId");
            span.attribute("recode.function.id", function_id);
            const auto& function = context_.find_function(function_id);
            span.attribute("recode.function.address", static_cast<std::int64_t>(function.key.entry.offset));

            std::string durable_text;
            std::string generated_text;
            // Prefer the RPC artifact builder whenever it is wired: native durable C can be empty or omit current
            // prototype and symbol overlays, while the builder reconciles those with SQLite-backed provenance.
            const bool can_build_current_artifact = static_cast<bool>(context_.generated_source);
            const auto durable = !can_build_current_artifact && context_.durable_source
                                     ? context_.durable_source(function)
                                     : std::nullopt;
            if (!can_build_current_artifact && !durable)
                throw RpcError{-32001, "No project is open"};
            const std::string* artifact{};
            if (!can_build_current_artifact) {
                durable_text = *durable;
                artifact = &durable_text;
                cache_hit = true;
                span.attribute("recode.decompiler.source_artifact.durable_hit", true);
            } else {
                // The callback returns by value; retain its bytes until the JSON response has copied them.
                generated_text = context_.generated_source(function, cache_hit, {}, {});
                if (generated_text.empty())
                    throw RpcError{-32001, "Generated function artifact has no C source for " + function_id};
                artifact = &generated_text;
                span.attribute("recode.decompiler.source_artifact.durable_hit", false);
            }
            span.attribute("recode.decompiler.source_artifact.cache_hit", cache_hit);
            span.attribute("recode.decompiler.source_artifact.cache_outcome",
                           durable ? "durable_hit" : cache_hit ? "memory_hit" : "generated");
            span.attribute("recode.source.version", static_cast<std::int64_t>(context_.source_version()));
            const std::string_view cache_outcome = durable ? "durable_hit" : cache_hit ? "cache_hit" : "generated";
            span.result(cache_outcome);
            // One bounded DEBUG record makes cache-only reads visible in focused decompiler Loki queries.
            telemetry::log(
                telemetry::Severity::debug, "decompiler", "Generated function source artifact returned",
                std::array{
                    telemetry::Field{"recode.function.id", function.key.entity.value()},
                    telemetry::Field{"recode.function.address", static_cast<std::int64_t>(function.key.entry.offset)},
                    telemetry::Field{"recode.decompiler.source_artifact.cache_hit", cache_hit},
                    telemetry::Field{"recode.decompiler.source_artifact.cache_outcome", std::string{cache_outcome}},
                    telemetry::Field{"recode.source.version", static_cast<std::int64_t>(context_.source_version())},
                    telemetry::Field{"recode.result", std::string{cache_outcome}}});
            return object({{"functionId", function.key.entity.value()},
                           {"language", "c"},
                           {"source", *artifact},
                           {"version", static_cast<std::int64_t>(context_.source_version())}});
        } catch (const RpcError& error) {
            // Missing source is an accepted queue state, not a failed read. Returning it as data lets the UI keep
            // the selected listing function usable while the durable worker publishes its .cpp/.h pair.
            constexpr std::string_view queued_prefix{
                "Function source is queued for asynchronous generation: "};
            const std::string_view message{error.what()};
            if (error.code() == -32001 && message.starts_with(queued_prefix)) {
                span.attribute("recode.decompiler.source_artifact.cache_outcome", "queued");
                span.attribute("recode.decompiler.source_artifact.queued", true);
                span.result("queued");
                return object({{"functionId", required_string(params, "functionId")},
                               {"language", "c"},
                               {"source", ""},
                               {"version", static_cast<std::int64_t>(context_.source_version())},
                               {"status", "queued"}});
            }
            // Keep the failed source stage useful in Tempo while the span helper bounds and sanitizes the exception.
            span.exception("std.exception", error.what());
            throw;
        } catch (const std::exception& error) {
            // Keep the failed source stage useful in Tempo while the span helper bounds and sanitizes the exception.
            span.exception("std.exception", error.what());
            throw;
        } catch (...) {
            // Preserve a bounded diagnostic for non-standard exceptions without exposing request or source payloads.
            span.exception("unknown", "Function source artifact retrieval failed with a non-standard exception");
            throw;
        }
    }

    /// Returns one function's native High P-Code graph with exact local storage and stable function identity.
    /// @param params JSON-RPC object containing `functionId` and an optional `mode` selector.
    /// @return Function-specific C, High P-Code values, recovered local storage, control-flow data, and source
    /// revision.
    /// @throws RpcError when the function or mode is invalid, the project/function is unavailable, or graph generation
    /// fails.
    [[nodiscard]] JsonValue high_pcode_get(const JsonValue& params) const {
        telemetry::Span span{"high_pcode.graph.get", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "decompiler"};
        try {
            const auto function_id = required_string(params, "functionId");
            const auto* requested_mode = params.find("mode");
            const std::string mode = requested_mode == nullptr     ? "full"
                                     : requested_mode->is_string() ? requested_mode->string()
                                                                   : std::string{};
            if (mode != "full" && mode != "simplified")
                throw RpcError{-32602, "mode must be either full or simplified"};

            const auto& function = context_.find_function(function_id);
            const auto artifact = context_.high_pcode_artifact(function);
            if (!artifact)
                throw RpcError{-32001, "Generated High-Pcode artifact could not be pinned for this request"};
            if (!artifact->high_pcode_complete)
                throw RpcError{-32000, "Generated High-Pcode artifact is incomplete for this request"};
            auto graph = object({
                {"functionId", function.key.entity.value()},
                {"version", static_cast<std::int64_t>(context_.source_version())},
                {"text", artifact->high_pcode},
                {"operations", artifact->high_pcode_operations},
                {"values", artifact->high_pcode_values},
                {"instructions", artifact->high_pcode_instructions},
                {"highControlFlowBlocks", artifact->high_control_flow_blocks},
                {"highControlFlowEdges", artifact->high_control_flow_edges},
                {"mode", "full"},
            });
            const auto original_operation_count = graph.at("operations").array().size();
            span.attribute("recode.function.id", function_id);
            span.attribute("recode.high_pcode.mode", mode);
            span.attribute("recode.high_pcode.input_operation_count",
                           static_cast<std::int64_t>(original_operation_count));

            if (mode == "simplified") {
                telemetry::Span simplification_span{"high_pcode.graph.simplify", telemetry::current_operation_id(),
                                                    telemetry::SpanKind::internal, "decompiler"};
                try {
                    graph = simplify_high_pcode_graph(graph);
                    const auto simplified_operation_count = graph.at("operations").array().size();
                    const auto edge_only_value_count = graph.at("edgeOnlyValueIds").array().size();
                    simplification_span.attribute("recode.high_pcode.input_operation_count",
                                                  static_cast<std::int64_t>(original_operation_count));
                    simplification_span.attribute("recode.high_pcode.output_operation_count",
                                                  static_cast<std::int64_t>(simplified_operation_count));
                    simplification_span.attribute(
                        "recode.high_pcode.contracted_operation_count",
                        static_cast<std::int64_t>(original_operation_count - simplified_operation_count));
                    simplification_span.attribute("recode.high_pcode.edge_only_value_count",
                                                  static_cast<std::int64_t>(edge_only_value_count));
                    simplification_span.result("completed");
                    telemetry::log(telemetry::Severity::debug, "decompiler", "High P-Code graph simplified",
                                   std::array{telemetry::Field{"recode.function.id", function_id},
                                              telemetry::Field{"recode.high_pcode.input_operation_count",
                                                               static_cast<std::int64_t>(original_operation_count)},
                                              telemetry::Field{"recode.high_pcode.output_operation_count",
                                                               static_cast<std::int64_t>(simplified_operation_count)},
                                              telemetry::Field{"recode.high_pcode.contracted_operation_count",
                                                               static_cast<std::int64_t>(original_operation_count -
                                                                                         simplified_operation_count)},
                                              telemetry::Field{"recode.high_pcode.edge_only_value_count",
                                                               static_cast<std::int64_t>(edge_only_value_count)},
                                              telemetry::Field{"recode.result", std::string{"completed"}}});
                } catch (...) {
                    simplification_span.fail("High P-Code graph simplification failed");
                    throw;
                }
            }

            // Keep source symbols beside SSA values in either graph mode; this includes recovered arrays that do
            // not emit a selectable Clang variable token and therefore cannot be reconstructed from values alone.
            graph.object().emplace("localVariables", artifact->high_pcode_local_variables);
            span.attribute("recode.high_pcode.local_variable_count",
                           static_cast<std::int64_t>(artifact->high_pcode_local_variables.size()));

            span.attribute("recode.high_pcode.output_operation_count",
                           static_cast<std::int64_t>(graph.at("operations").array().size()));
            span.result(mode);
            return graph;
        } catch (...) {
            span.fail("High P-Code graph retrieval failed");
            throw;
        }
    }

private:
    /// Decodes byte text for an instruction edit without accepting separators or partial hex pairs.
    /// @param text Even-length hexadecimal byte string from an RPC request.
    /// @return Decoded bytes, or an invalid-parameter RPC error for malformed user input.
    [[nodiscard]] static std::vector<std::uint8_t> parse_instruction_bytes(std::string_view text) {
        if (text.empty() || (text.size() % 2U) != 0U)
            throw RpcError{-32602, "Instruction bytes must be a non-empty even-length hexadecimal string"};
        const auto nibble = [](char value) -> std::optional<std::uint8_t> {
            if (value >= '0' && value <= '9')
                return static_cast<std::uint8_t>(value - '0');
            if (value >= 'a' && value <= 'f')
                return static_cast<std::uint8_t>(value - 'a' + 10);
            if (value >= 'A' && value <= 'F')
                return static_cast<std::uint8_t>(value - 'A' + 10);
            return std::nullopt;
        };
        std::vector<std::uint8_t> result;
        result.reserve(text.size() / 2U);
        for (std::size_t index = 0U; index < text.size(); index += 2U) {
            const auto high = nibble(text[index]);
            const auto low = nibble(text[index + 1U]);
            if (!high || !low)
                throw RpcError{-32602, "Instruction bytes contain a non-hexadecimal character"};
            result.push_back(static_cast<std::uint8_t>((*high << 4U) | *low));
        }
        return result;
    }

    /// Resolves the sole instruction at an address and commits one typed project command.
    /// @param params JSON-RPC request containing image, address, scope, and operation-specific fields.
    /// @param forced_operation Optional operation name used by the legacy delete endpoint.
    /// @param legacy_delete True when the response must preserve DeleteInstructionResponse compatibility.
    /// @return Mutation response after refreshing only affected source artifacts.
    [[nodiscard]] JsonValue instruction_override_impl(const JsonValue& params,
                                                       std::optional<std::string_view> forced_operation,
                                                       bool legacy_delete) const {
        if (!context_.facade)
            throw RpcError{-32001, "No project is open"};
        if (required_string(params, "imageId") != context_.image_id)
            throw RpcError{-32602, "Unknown image ID"};

        const auto operation_name = forced_operation ? std::string{*forced_operation}
                                                     : required_string(params, "operation");
        core::events::InstructionOverrideOperation operation;
        // Keep the wire spelling explicit so unknown operations cannot fall through to a destructive default.
        if (operation_name == "replace")
            operation = core::events::InstructionOverrideOperation::replace;
        else if (operation_name == "undefine")
            operation = core::events::InstructionOverrideOperation::undefine;
        else if (operation_name == "set_mask")
            operation = core::events::InstructionOverrideOperation::set_mask;
        else if (operation_name == "set_context")
            operation = core::events::InstructionOverrideOperation::set_context;
        else if (operation_name == "revert")
            operation = core::events::InstructionOverrideOperation::revert;
        else if (operation_name == "restore")
            operation = core::events::InstructionOverrideOperation::restore;
        else
            throw RpcError{-32602, "Unsupported instruction override operation"};

        const auto project_query = context_.facade->query();
        core::events::InstructionOverride edit;
        edit.operation = operation;
        edit.override_identity = descriptor_string(params, "overrideId");
        edit.target_override_identity = descriptor_string(params, "targetOverrideId");
        const auto expected_revision = [&]() -> std::optional<core::Revision> {
            const auto* value = params.find("expectedRevision");
            if (value == nullptr)
                return std::nullopt;
            if (!value->is_integer() || value->integer() < 0)
                throw RpcError{-32602, "expectedRevision must be a non-negative integer"};
            return core::Revision{static_cast<std::uint64_t>(value->integer())};
        }();
        // Reverts and restores address an earlier stable event; edits address the sole visible instruction.
        const bool toggles_history = operation == core::events::InstructionOverrideOperation::revert ||
                                     operation == core::events::InstructionOverrideOperation::restore;
        std::vector<std::string> affected_function_ids;
        core::Address edited_address{};
        std::string legacy_function_id;
        if (toggles_history) {
            if (edit.target_override_identity.empty())
                throw RpcError{-32602, "targetOverrideId is required for revert and restore"};
        } else {
            edited_address = context_.parse_address(required_string(params, "address"));
            if (legacy_delete) {
                legacy_function_id = required_string(params, "functionId");
                const auto& function = context_.find_function(legacy_function_id);
                if (!function.body.contains(edited_address))
                    throw RpcError{-32602, "Instruction address is outside the selected function"};
            }
            const auto lookup = project_query->lookup_listing_address(edited_address);
            if (!lookup)
                throw RpcError{-32001, lookup.error().message};
            const auto* selected = lookup->instruction && lookup->instruction->instruction.key.address == edited_address
                                       ? std::addressof(*lookup->instruction)
                                       : nullptr;
            if (selected == nullptr)
                throw RpcError{-32009, "No active instruction exists at the requested address"};

            edit.address = edited_address;
            edit.module_identity = selected->module_id;
            edit.base_candidate_identity = selected->base_candidate_identity.empty()
                                               ? selected->candidate_identity
                                               : selected->base_candidate_identity;
            edit.candidate_identity = selected->candidate_identity;
            edit.base_producer_identity = selected->base_producer_identity.empty()
                                              ? selected->producer_id
                                              : selected->base_producer_identity;
            edit.base_publication_identity = selected->base_publication_identity.empty()
                                                 ? selected->publication_identity
                                                 : selected->base_publication_identity;
            if (edit.base_candidate_identity.empty() || edit.candidate_identity.empty() ||
                edit.base_producer_identity.empty() || edit.module_identity.empty())
                throw RpcError{-32001, "The active instruction has incomplete publication metadata"};
            if (!selected->base_publication_identity.empty() &&
                selected->base_publication_identity != edit.base_publication_identity)
                throw RpcError{-32009, "Instruction candidate base publication has changed"};

            if (operation == core::events::InstructionOverrideOperation::replace) {
                const auto bytes = parse_instruction_bytes(required_string(params, "bytes"));
                core::ProcessorContext processor_context;
                if (const auto* context = params.find("context"); context != nullptr) {
                    if (!context->is_object())
                        throw RpcError{-32602, "context must be an object of processor register values"};
                    for (const auto& [name, value] : context->object()) {
                        if (!value.is_integer() || value.integer() < 0)
                            throw RpcError{-32602, "processor context values must be non-negative integers"};
                        processor_context.values.emplace_back(name, static_cast<std::uint64_t>(value.integer()));
                    }
                    std::ranges::sort(processor_context.values, {},
                                      &std::pair<std::string, std::uint64_t>::first);
                }
                const core::contracts::DecodeRequest decode_request{
                    edited_address, core::Bytes{bytes}, processor_context};
                const auto decoded = context_.facade->decode_instruction(decode_request);
                if (!decoded)
                    throw RpcError{-32602, "Instruction bytes could not be decoded: " + decoded.error().message};
                edit.instruction = core::materialize_decoded_instruction(*decoded, edited_address);
                edit.processor_context = std::move(processor_context);
            } else if (operation == core::events::InstructionOverrideOperation::set_mask) {
                edit.instruction_mask = parse_instruction_bytes(required_string(params, "instructionMask"));
            } else if (operation == core::events::InstructionOverrideOperation::set_context) {
                const auto* context = params.find("context");
                if (context == nullptr || !context->is_object() || context->object().empty())
                    throw RpcError{-32602, "context must contain at least one processor register value"};
                for (const auto& [name, value] : context->object()) {
                    if (name.empty() || !value.is_integer() || value.integer() < 0)
                        throw RpcError{-32602, "processor context values must have names and non-negative integers"};
                    edit.processor_context.values.emplace_back(name, static_cast<std::uint64_t>(value.integer()));
                }
            }

            // The revision participates in the generated identity so retrying the same edit remains idempotent.
            const auto current_revision = project_query->current_revision();
            if (edit.override_identity.empty())
                edit.override_identity = "instruction-override-" + std::to_string(current_revision.value) + "-" +
                                         std::to_string(edited_address.offset) + "-" + edit.candidate_identity + "-" +
                                         operation_name;
            const auto affected_functions = project_query->function_candidates_containing(edited_address);
            if (affected_functions) {
                for (const auto& function : *affected_functions)
                    affected_function_ids.push_back(function.key.entity.value());
            } else if (affected_functions.error().code == core::DiagnosticCode::unsupported) {
                // Custom non-SQLite providers can retain the prior compatibility scan until they add indexed lookup.
                for (const auto& function : project_query->functions()) {
                    if (function.key.entry.space != edited_address.space)
                        continue;
                    const bool affected = std::ranges::any_of(function.body.ranges(), [&](const auto& range) {
                        return range.contains(edited_address);
                    });
                    if (affected)
                        affected_function_ids.push_back(function.key.entity.value());
                }
            } else {
                throw RpcError{-32001, "Could not identify functions affected by the instruction edit: " +
                                            affected_functions.error().message};
            }
        }
        if (edit.override_identity.empty())
            edit.override_identity = "instruction-override-" +
                                     std::to_string(project_query->current_revision().value) + "-" + operation_name +
                                     "-" + edit.target_override_identity;

        const auto revision = expected_revision.value_or(project_query->current_revision());
        core::contracts::CommandRequest request{
            core::CommandId{"rpc-" + edit.override_identity}, core::ProjectId{context_.project_id},
            core::CorrelationId{"rpc-instruction-override-" + edit.override_identity}, std::nullopt, revision,
            core::contracts::SetInstructionOverride{edit}};
        const auto committed = context_.facade->execute(request);
        if (!committed) {
            const auto code = committed.error().code == core::DiagnosticCode::conflict ? -32009 : -32602;
            throw RpcError{code, committed.error().message};
        }
        if (committed->status != core::contracts::CommandStatus::completed)
            throw RpcError{-32001, "Instruction override did not complete"};

        // History toggles can change instruction visibility; ordinary overrides only invalidate one address.
        if (toggles_history) {
            context_.refresh_model();
        } else {
            context_.refresh_instruction_override(edited_address);
            for (const auto& function_id : affected_function_ids)
                context_.invalidate_function_source_artifacts(function_id);
        }
        ++context_.source_revision;
        const auto committed_revision = committed->committed_revision.value_or(revision);
        if (!legacy_delete) {
            auto response = object({{"overrideId", edit.override_identity},
                                    {"operation", operation_name},
                                    {"revision", static_cast<std::int64_t>(committed_revision.value)}});
            if (!toggles_history)
                response.object().emplace("address", context_.address_string(edited_address));
            return response;
        }

        const auto& function = context_.find_function(legacy_function_id);
        const auto cfg = cfg_get(object({{"functionId", legacy_function_id}}));
        return object({{"deletedAddress", context_.address_string(edited_address)},
                       {"function", context_.function_metadata(function, {})},
                       {"instructionVersion", static_cast<std::int64_t>(committed_revision.value)},
                       {"cfg", cfg}});
    }

    /// Holds the rendered document and bounded semantic counts returned beside its Markdown.
    struct RenderedFunctionReport final {
        /// Display name used in the report heading and RPC result.
        std::string name;
        /// Complete Ghidra-oracle-style Markdown document for one function.
        std::string markdown;
        /// Number of owned machine instructions included in the low-P-Code section.
        std::size_t original_instruction_count{};
        /// Number of low-P-Code operations successfully rendered for the function.
        std::size_t pcode_operation_count{};
    };

    /// Stores the address-ordered local functions reached by or targeting one function.
    struct FunctionCallRelationships final {
        /// Unique local callees resolved from direct call flow or cross-function tail branches.
        std::vector<const core::FunctionSnapshot*> callees;
        /// Unique local caller functions whose direct calls or cross-function branches resolve here.
        std::vector<const core::FunctionSnapshot*> callers;
        /// Number of cross-function branch sites reported as tail-call relationships.
        std::size_t tail_branch_call_site_count{};
    };

    /// Joins one entity's namespace and local spelling for human-readable Markdown output.
    /// @param name_space Namespace path without a trailing separator; empty means project-global scope.
    /// @param name Unqualified entity spelling.
    /// @return Fully qualified display spelling, or the local spelling for global entities.
    [[nodiscard]] static std::string report_qualified_name(std::string_view name_space, std::string_view name) {
        return name_space.empty() ? std::string{name} : std::string{name_space} + "::" + std::string{name};
    }


    /// Owns the selected call graph and any compact related-function snapshots needed by its stable pointers.
    struct FunctionCallRelationshipGraph final {
        /// Relationships keyed by the function IDs included in this report batch.
        std::map<std::string, FunctionCallRelationships, std::less<>> by_function;
        /// Minimal function rows for related entities outside the bounded RPC context.
        std::map<std::string, core::FunctionSnapshot, std::less<>> owned_related_functions;
    };

    /// Deduplicates relationship rows while the full or selected graph is assembled.
    struct FunctionCallRelationshipAccumulator final {
        /// Unique callees keyed by stable function identity.
        std::map<std::string, const core::FunctionSnapshot*, std::less<>> callees_by_id;
        /// Unique callers keyed by stable function identity.
        std::map<std::string, const core::FunctionSnapshot*, std::less<>> callers_by_id;
        /// Number of cross-function branch sites reported as tail-call relationships.
        std::size_t tail_branch_call_site_count{};
    };

    /// Owns an indexed range read when the project listing is not present in the bounded RPC snapshot.
    struct FunctionListingInstructionView final {
        /// On-demand instruction rows returned from the project query for this function's body ranges.
        std::vector<core::Instruction> owned_instructions;
        /// Address-ordered pointers into either the bounded RPC snapshot or `owned_instructions`.
        std::vector<const core::Instruction*> instructions;
    };

    /// Maps one current type identity to the signature or variable roles that use it.
    using FunctionTypeUsageMap = std::map<std::string, std::set<std::string>, std::less<>>;

    /// Maps current type identities to indexed display names and kinds resolved for one report batch.
    using FunctionTypeNameMap =
        std::map<std::string, core::contracts::ProjectModelDataTypeName, std::less<>>;

    /// Collects return, parameter, and variable type uses for one function report.
    /// @param function Current function snapshot whose signature and variable facts define direct type use.
    /// @return Stable type-ID order with unique human-readable roles for each referenced type.
    [[nodiscard]] static FunctionTypeUsageMap function_report_type_usages(const core::FunctionSnapshot& function) {
        FunctionTypeUsageMap usages;
        if (function.signature) {
            if (!function.signature->return_type.empty())
                usages[function.signature->return_type.value()].emplace("Return type");
            for (const auto& parameter : function.signature->parameters) {
                if (parameter.type.empty())
                    continue;
                const auto role = parameter.name.empty() ? std::string{"Parameter"}
                                                         : "Parameter " + report_inline_code(parameter.name);
                usages[parameter.type.value()].emplace(role);
            }
        }
        for (const auto& variable : function.variables) {
            if (variable.type.empty())
                continue;
            const auto role = variable.name.empty() ? std::string{"Variable"}
                                                    : "Variable " + report_inline_code(variable.name);
            usages[variable.type.value()].emplace(role);
        }
        return usages;
    }

    /// Gathers unique direct type identities needed by the selected function report batch.
    /// @param functions Local functions retained after function-ID and report-limit selection.
    /// @return Sorted distinct non-empty type IDs used by those functions' signatures and variables.
    [[nodiscard]] static std::set<std::string> function_report_type_ids(
        const std::vector<const core::FunctionSnapshot*>& functions) {
        std::set<std::string> identities;
        for (const auto* function : functions) {
            if (function->signature) {
                if (!function->signature->return_type.empty())
                    identities.emplace(function->signature->return_type.value());
                for (const auto& parameter : function->signature->parameters)
                    if (!parameter.type.empty())
                        identities.emplace(parameter.type.value());
            }
            for (const auto& variable : function->variables)
                if (!variable.type.empty())
                    identities.emplace(variable.type.value());
        }
        return identities;
    }

    /// Resolves names only for the selected reports' direct types through bounded indexed batches.
    /// @param type_ids Distinct type identities referenced by the selected functions.
    /// @return Existing names and kinds; unavailable names remain as a generic label without exposing stable IDs.
    /// @throws RpcError when the project query reports a non-compatibility storage failure.
    [[nodiscard]] FunctionTypeNameMap resolve_function_report_type_names(const std::set<std::string>& type_ids) const {
        FunctionTypeNameMap names;
        if (type_ids.empty())
            return names;
        const auto query = context_.project_query ? context_.project_query
                                                  : context_.facade ? context_.facade->query() : nullptr;
        if (!query)
            return names;

        constexpr std::size_t lookup_batch_limit{core::contracts::maximum_project_model_type_name_lookup_count};
        std::vector<std::string> batch;
        batch.reserve(std::min(type_ids.size(), lookup_batch_limit));
        for (auto type_id = type_ids.begin(); type_id != type_ids.end();) {
            batch.clear();
            for (std::size_t count{}; type_id != type_ids.end() && count < lookup_batch_limit; ++count, ++type_id)
                batch.push_back(*type_id);
            const auto resolved = query->data_type_names_checked(batch);
            if (!resolved) {
                // Older focused providers may not implement the compact name query; keep labels readable and unlinked.
                if (resolved.error().code == core::DiagnosticCode::unsupported)
                    return {};
                throw RpcError{-32001, "Unable to resolve function report type names: " + resolved.error().message};
            }
            for (const auto& type : *resolved)
                names.emplace(type.type_id, type);
        }
        return names;
    }

    /// Selects immutable instruction references from the bounded snapshot or reads only this function's body ranges.
    /// Listing rows are intentionally absent from `refresh_model`; report and call-graph work therefore falls back to
    /// the indexed SQLite/chunk query instead of silently treating an empty RAM cache as an empty function.
    /// @param function Function whose body ranges bound the indexed instruction rows.
    /// @param function_index Function's positional index in the immutable snapshot vector.
    /// @return Unique address-ordered instructions, or an invariant error for duplicate boundaries.
    [[nodiscard]] FunctionListingInstructionView
    function_listing_instructions(
        const core::FunctionSnapshot& function, std::size_t function_index,
        const std::shared_ptr<const core::contracts::IProjectQuery>& listing_snapshot = {}) const {
        FunctionListingInstructionView result;
        const bool owner_index_available = function_index < context_.function_instruction_indices.size() &&
                                           function_index < context_.functions.size() &&
                                           context_.functions[function_index].key.entity == function.key.entity &&
                                           !context_.function_instruction_indices[function_index].empty();
        std::vector<std::size_t> ordered_indices;
        if (owner_index_available) {
            ordered_indices = context_.function_instruction_indices[function_index];
        } else if (context_.project_query || listing_snapshot) {
            const auto query = listing_snapshot ? listing_snapshot : context_.project_query->pinned_snapshot();
            if (query) {
                result.owned_instructions = query->instructions_in(function.body);
                if (result.owned_instructions.empty()) {
                    telemetry::log(
                        telemetry::Severity::debug, "rpc",
                        "Function report indexed instruction lookup returned an empty body",
                        std::array{telemetry::Field{"recode.function.id", function.key.entity.value()},
                                   telemetry::Field{"recode.function.entry",
                                                    std::to_string(function.key.entry.offset)},
                                   telemetry::Field{"recode.function.body_range_count",
                                                    static_cast<std::int64_t>(function.body.ranges().size())}});
                }
            }
            result.instructions.reserve(result.owned_instructions.size());
            std::optional<core::Address> previous_address;
            for (const auto& instruction : result.owned_instructions) {
                if (previous_address && *previous_address == instruction.key.address)
                    throw RpcError{-32001, "The active Listing contains more than one instruction at the same address"};
                previous_address = instruction.key.address;
                result.instructions.push_back(std::addressof(instruction));
            }
            return result;
        } else {
            ordered_indices = core::instruction_indices_in_function(function, context_.instructions);
        }

        result.instructions.reserve(ordered_indices.size());
        std::optional<core::Address> previous_address;
        for (const auto instruction_index : ordered_indices) {
            if (instruction_index >= context_.instructions.size())
                continue;
            const auto* instruction = std::addressof(context_.instructions[instruction_index]);
            if (previous_address && *previous_address == instruction->key.address)
                throw RpcError{-32001, "The active Listing contains more than one instruction at the same address"};
            previous_address = instruction->key.address;
            result.instructions.push_back(instruction);
        }
        return result;
    }

    /// Creates the small function value retained only to render one related-function link.
    /// @param id Stable identity used to deduplicate caller or callee links.
    /// @param entry Address used by the report filename and link text.
    /// @param name Current display name; an empty name is formatted from the entry address at render time.
    /// @return A snapshot containing only the three fields consumed by the Markdown relationship renderer.
    [[nodiscard]] static core::FunctionSnapshot minimal_report_function(std::string_view id, core::Address entry,
                                                                        std::string_view name) {
        return core::FunctionSnapshot{.key = core::FunctionKey{core::EntityId{std::string{id}}, std::move(entry)},
                                      .name = std::string{name}};
    }

    /// Returns a stable graph pointer for one selected function or a compact related-function value.
    /// @param graph Graph owner for snapshots outside the selected report batch.
    /// @param selected_by_id Full selected snapshots already owned by this RPC request.
    /// @param id Stable identity of the relationship endpoint.
    /// @param entry Entry address of the endpoint.
    /// @param name Current display name of the endpoint.
    /// @return Pointer whose owner remains alive through rendering of this report batch.
    [[nodiscard]] static const core::FunctionSnapshot* relationship_function(
        FunctionCallRelationshipGraph& graph,
        const std::map<std::string, const core::FunctionSnapshot*, std::less<>>& selected_by_id,
        std::string_view id, core::Address entry, std::string_view name) {
        if (const auto selected = selected_by_id.find(id); selected != selected_by_id.end())
            return selected->second;
        if (const auto existing = graph.owned_related_functions.find(id);
            existing != graph.owned_related_functions.end())
            return std::addressof(existing->second);
        auto function = minimal_report_function(id, std::move(entry), name);
        const auto [inserted, unused] =
            graph.owned_related_functions.emplace(std::string{id}, std::move(function));
        static_cast<void>(unused);
        return std::addressof(inserted->second);
    }

    /// Finalizes deduplicated adjacency maps into stable address-ordered relationship vectors.
    /// @param graph Graph and compact related-function snapshot owner.
    /// @param accumulators Per-function relationship IDs and tail-site counts.
    /// @return The completed graph with deterministic link ordering.
    [[nodiscard]] static FunctionCallRelationshipGraph finalize_function_call_relationships(
        FunctionCallRelationshipGraph graph,
        std::map<std::string, FunctionCallRelationshipAccumulator, std::less<>> accumulators) {
        for (auto& [function_id, accumulator] : accumulators) {
            auto& relationships = graph.by_function[function_id];
            for (const auto& [unused, function] : accumulator.callees_by_id) {
                static_cast<void>(unused);
                relationships.callees.push_back(function);
            }
            for (const auto& [unused, function] : accumulator.callers_by_id) {
                static_cast<void>(unused);
                relationships.callers.push_back(function);
            }
            relationships.tail_branch_call_site_count = accumulator.tail_branch_call_site_count;
            const auto by_entry = [](const auto* left, const auto* right) {
                if (left->key.entry != right->key.entry)
                    return left->key.entry < right->key.entry;
                return left->key.entity < right->key.entity;
            };
            std::ranges::sort(relationships.callees, by_entry);
            std::ranges::sort(relationships.callers, by_entry);
        }
        return graph;
    }

    /// Builds complete local relationships for the explicit whole-catalog report operation.
    /// @return Relationships derived from all currently represented local functions.
    [[nodiscard]] FunctionCallRelationshipGraph build_function_call_relationships(
        const std::shared_ptr<const core::contracts::IProjectQuery>& listing_snapshot = {}) const {
        FunctionCallRelationshipGraph graph;
        std::map<core::Address, std::vector<const core::FunctionSnapshot*>> functions_by_entry;
        std::map<std::string, FunctionCallRelationshipAccumulator, std::less<>> accumulators;

        for (const auto& function : context_.functions) {
            if (function.external)
                continue;
            const auto* function_pointer = std::addressof(function);
            const auto& function_id = function.key.entity.value();
            functions_by_entry[function.key.entry].push_back(function_pointer);
            accumulators.try_emplace(function_id);
        }

        for (std::size_t caller_index{}; caller_index < context_.functions.size(); ++caller_index) {
            const auto& caller = context_.functions[caller_index];
            if (caller.external)
                continue;
            const auto caller_id = caller.key.entity.value();
            const auto caller_instructions = function_listing_instructions(caller, caller_index, listing_snapshot);
            for (const auto* instruction : caller_instructions.instructions) {
                const auto kind = instruction->flow.kind;
                const bool direct_call_flow = kind == core::FlowKind::call || kind == core::FlowKind::conditional_call;
                const bool direct_branch_candidate = kind == core::FlowKind::branch;
                if ((!direct_call_flow && !direct_branch_candidate) || !instruction->flow.target)
                    continue;
                const auto callees = functions_by_entry.find(*instruction->flow.target);
                // Imported or unresolved targets have no local address-named function report to link from this export.
                if (callees == functions_by_entry.end())
                    continue;
                bool is_tail_call_site{};
                for (const auto* callee : callees->second) {
                    const auto& callee_id = callee->key.entity.value();
                    if (direct_branch_candidate) {
                        // A branch outside the caller's body transfers its continuation to each target candidate.
                        if (caller_id == callee_id || caller.body.contains(*instruction->flow.target))
                            continue;
                        is_tail_call_site = true;
                    }
                    accumulators[caller_id].callees_by_id.insert_or_assign(callee_id, callee);
                    accumulators[callee_id].callers_by_id.insert_or_assign(caller_id, std::addressof(caller));
                }
                if (is_tail_call_site)
                    ++accumulators[caller_id].tail_branch_call_site_count;
            }
        }

        return finalize_function_call_relationships(std::move(graph), std::move(accumulators));
    }

    /// Builds relationships for explicit function IDs using only their bodies and indexed incoming flow references.
    /// @param selected Selected local snapshots in report order.
    /// @param selected_function_indices Matching positions in the bounded RPC function page, or size_t max on misses.
    /// @param listing_snapshot Revision-pinned listing, function, and reference query for this report batch.
    /// @return Relationships indexed by the requested IDs; cost follows selected body instructions and matching edges.
    [[nodiscard]] FunctionCallRelationshipGraph build_selected_function_call_relationships(
        const std::vector<const core::FunctionSnapshot*>& selected,
        const std::vector<std::size_t>& selected_function_indices,
        const std::shared_ptr<const core::contracts::IProjectQuery>& listing_snapshot) const {
        telemetry::Span span{"rpc.function_report.indexed_relationships", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        if (!listing_snapshot || selected.size() != selected_function_indices.size()) {
            span.attribute("recode.function_report.relationship_mode", "bounded_context_fallback");
            span.result("fallback_full_snapshot");
            return build_function_call_relationships(listing_snapshot);
        }

        constexpr std::size_t reference_target_batch_size{64U};
        constexpr std::size_t reference_page_size{64U};
        constexpr std::size_t function_owner_batch_size{core::contracts::maximum_listing_query_page_size};
        constexpr std::size_t prototype_batch_size{core::contracts::maximum_function_prototype_lookup_batch_size};

        struct CallSite final {
            core::Address target;
            bool tail_branch_candidate{};
        };
        struct IncomingFlow final {
            core::Address target;
            core::ReferenceKind kind{core::ReferenceKind::data};
        };

        FunctionCallRelationshipGraph graph;
        std::map<std::string, FunctionCallRelationshipAccumulator, std::less<>> accumulators;
        std::map<std::string, const core::FunctionSnapshot*, std::less<>> selected_by_id;
        std::map<core::Address, std::vector<const core::FunctionSnapshot*>> selected_by_entry;
        for (const auto* function : selected) {
            const auto& id = function->key.entity.value();
            accumulators.try_emplace(id);
            selected_by_id.emplace(id, function);
            selected_by_entry[function->key.entry].push_back(function);
        }

        std::size_t scanned_instruction_count{};
        std::size_t prototype_query_count{};
        std::size_t incoming_reference_count{};
        std::size_t function_owner_query_count{};

        for (std::size_t caller_index{}; caller_index < selected.size(); ++caller_index) {
            const auto& caller = *selected[caller_index];
            if (caller.external)
                continue;
            const auto& caller_id = caller.key.entity.value();
            const auto instruction_view =
                function_listing_instructions(caller, selected_function_indices[caller_index], listing_snapshot);
            scanned_instruction_count += instruction_view.instructions.size();
            std::vector<CallSite> call_sites;
            std::map<core::AddressSpaceId, std::set<core::Address>> targets_by_space;
            for (const auto* instruction : instruction_view.instructions) {
                const auto kind = instruction->flow.kind;
                const bool direct_call = kind == core::FlowKind::call || kind == core::FlowKind::conditional_call;
                const bool direct_branch = kind == core::FlowKind::branch;
                if ((!direct_call && !direct_branch) || !instruction->flow.target)
                    continue;
                call_sites.push_back(CallSite{*instruction->flow.target, direct_branch});
                targets_by_space[instruction->flow.target->space].insert(*instruction->flow.target);
            }

            std::map<core::Address, core::contracts::FunctionPrototypeMetadata> local_targets;
            for (const auto& [unused_space, addresses] : targets_by_space) {
                static_cast<void>(unused_space);
                auto address = addresses.begin();
                while (address != addresses.end()) {
                    std::vector<core::Address> batch;
                    batch.reserve(std::min(prototype_batch_size,
                                           static_cast<std::size_t>(std::distance(address, addresses.end()))));
                    for (std::size_t count{}; address != addresses.end() && count < prototype_batch_size;
                         ++count, ++address)
                        batch.push_back(*address);
                    ++prototype_query_count;
                    const auto prototypes = listing_snapshot->function_prototypes_at(batch);
                    if (!prototypes) {
                        if (prototypes.error().code == core::DiagnosticCode::unsupported) {
                            span.attribute("recode.function_report.relationship_mode", "bounded_context_fallback");
                            span.attribute("recode.function_report.prototype_fallback", prototypes.error().message);
                            span.result("fallback_full_snapshot");
                            return build_function_call_relationships(listing_snapshot);
                        }
                        span.fail(prototypes.error(), "resolve_selected_callees");
                        throw RpcError{-32001, "Unable to resolve selected function report callees: " +
                                                  prototypes.error().message};
                    }
                    for (const auto& prototype : *prototypes)
                        if (!prototype.external)
                            local_targets.insert_or_assign(prototype.entry, prototype);
                }
            }

            auto& caller_relationships = accumulators[caller_id];
            for (const auto& site : call_sites) {
                const auto target = local_targets.find(site.target);
                if (target == local_targets.end())
                    continue;
                if (site.tail_branch_candidate &&
                    (caller_id == target->second.identity.value() || caller.body.contains(site.target)))
                    continue;
                const auto* callee = relationship_function(
                    graph, selected_by_id, target->second.identity.value(), target->second.entry, target->second.name);
                caller_relationships.callees_by_id.insert_or_assign(target->second.identity.value(), callee);
                if (site.tail_branch_candidate)
                    ++caller_relationships.tail_branch_call_site_count;
            }
        }

        std::vector<core::Address> selected_entries;
        selected_entries.reserve(selected_by_entry.size());
        for (const auto& [entry, unused] : selected_by_entry) {
            static_cast<void>(unused);
            selected_entries.push_back(entry);
        }

        for (std::size_t target_start{}; target_start < selected_entries.size();
             target_start += reference_target_batch_size) {
            const auto target_count =
                std::min(reference_target_batch_size, selected_entries.size() - target_start);
            const std::span<const core::Address> target_batch{selected_entries.data() + target_start, target_count};
            std::size_t reference_offset{};
            bool has_more_references{};
            do {
                const auto pages = listing_snapshot->control_flow_references_to_pages(
                    target_batch, reference_offset, reference_page_size);
                if (!pages) {
                    if (pages.error().code == core::DiagnosticCode::unsupported) {
                        span.attribute("recode.function_report.relationship_mode", "bounded_context_fallback");
                        span.attribute("recode.function_report.reference_fallback", pages.error().message);
                        span.result("fallback_full_snapshot");
                        return build_function_call_relationships(listing_snapshot);
                    }
                    span.fail(pages.error(), "load_selected_incoming_calls");
                    throw RpcError{-32001, "Unable to load indexed function report callers: " +
                                              pages.error().message};
                }

                std::map<core::Address, std::vector<IncomingFlow>> incoming_by_source;
                has_more_references = false;
                for (std::size_t target_index{}; target_index < pages->size(); ++target_index) {
                    const auto& page = (*pages)[target_index];
                    has_more_references = has_more_references ||
                                          page.offset + page.references.size() < page.total_count;
                    const auto& target_entry = target_batch[target_index];
                    for (const auto& reference : page.references) {
                        const bool direct_call = reference.kind == core::ReferenceKind::conditional_call ||
                                                 reference.kind == core::ReferenceKind::unconditional_call;
                        const bool direct_branch = reference.kind == core::ReferenceKind::conditional_jump ||
                                                   reference.kind == core::ReferenceKind::unconditional_jump;
                        if (!direct_call && !direct_branch)
                            continue;
                        incoming_by_source[reference.source].push_back(IncomingFlow{target_entry, reference.kind});
                        ++incoming_reference_count;
                    }
                }

                std::map<core::AddressSpaceId, std::vector<core::Address>> sources_by_space;
                for (const auto& [source, unused] : incoming_by_source) {
                    static_cast<void>(unused);
                    sources_by_space[source.space].push_back(source);
                }
                for (const auto& [unused_space, sources] : sources_by_space) {
                    static_cast<void>(unused_space);
                    for (std::size_t source_start{}; source_start < sources.size();
                         source_start += function_owner_batch_size) {
                        const auto source_count =
                            std::min(function_owner_batch_size, sources.size() - source_start);
                        const std::span<const core::Address> source_batch{sources.data() + source_start,
                                                                         source_count};
                        ++function_owner_query_count;
                        const auto owners = listing_snapshot->function_candidates_containing_batch(source_batch);
                        if (!owners) {
                            if (owners.error().code == core::DiagnosticCode::unsupported) {
                                span.attribute("recode.function_report.relationship_mode", "bounded_context_fallback");
                                span.attribute("recode.function_report.owner_fallback", owners.error().message);
                                span.result("fallback_full_snapshot");
                                return build_function_call_relationships(listing_snapshot);
                            }
                            span.fail(owners.error(), "resolve_selected_callers");
                            throw RpcError{-32001, "Unable to resolve indexed function report callers: " +
                                                      owners.error().message};
                        }

                        for (const auto& owner_match : *owners) {
                            if (owner_match.address_index >= source_batch.size()) {
                                const auto error = core::Error::make(
                                    core::DiagnosticCode::event_corrupt,
                                    "Function report caller lookup returned an invalid source ordinal");
                                span.fail(error, "validate_selected_caller_ordinal");
                                throw RpcError{-32001, error.message};
                            }
                            const auto& caller = owner_match.function;
                            if (caller.external)
                                continue;
                            const auto& source = source_batch[owner_match.address_index];
                            const auto references = incoming_by_source.find(source);
                            if (references == incoming_by_source.end())
                                continue;
                            for (const auto& reference : references->second) {
                                const auto selected_callees = selected_by_entry.find(reference.target);
                                if (selected_callees == selected_by_entry.end())
                                    continue;
                                const bool direct_branch = reference.kind == core::ReferenceKind::conditional_jump ||
                                                           reference.kind == core::ReferenceKind::unconditional_jump;
                                for (const auto* callee : selected_callees->second) {
                                    const auto& callee_id = callee->key.entity.value();
                                    if (direct_branch &&
                                        (caller.key.entity.value() == callee_id ||
                                         caller.body.contains(reference.target)))
                                        continue;
                                    const auto* caller_link = relationship_function(
                                        graph, selected_by_id, caller.key.entity.value(), caller.key.entry,
                                        caller.name);
                                    accumulators[callee_id].callers_by_id.insert_or_assign(
                                        caller.key.entity.value(), caller_link);
                                }
                            }
                        }
                    }
                }

                if (has_more_references) {
                    if (reference_offset > (std::numeric_limits<std::size_t>::max)() - reference_page_size) {
                        const auto error = core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "Indexed function report caller paging exceeded its addressable row limit");
                        span.fail(error, "advance_selected_caller_page");
                        throw RpcError{-32001, error.message};
                    }
                    reference_offset += reference_page_size;
                }
            } while (has_more_references);
        }

        span.attribute("recode.function_report.relationship_mode", "indexed_selected");
        span.attribute("recode.function_report.selected_function_count", static_cast<std::int64_t>(selected.size()));
        span.attribute("recode.function_report.outgoing_instruction_count",
                       static_cast<std::int64_t>(scanned_instruction_count));
        span.attribute("recode.function_report.prototype_query_count", static_cast<std::int64_t>(prototype_query_count));
        span.attribute("recode.function_report.incoming_reference_count",
                       static_cast<std::int64_t>(incoming_reference_count));
        span.attribute("recode.function_report.function_owner_query_count",
                       static_cast<std::int64_t>(function_owner_query_count));
        span.result("indexed_selected");
        return finalize_function_call_relationships(std::move(graph), std::move(accumulators));
    }

    /// Escapes table metadata using the same pipe and line-break rules as the PyGhidra report.
    /// @param value Arbitrary metadata value that will appear in a Markdown table cell.
    /// @return Text with table separators escaped and line breaks represented as `<br>`.
    [[nodiscard]] static std::string report_markdown_cell(std::string_view value) {
        std::string rendered;
        rendered.reserve(value.size());
        for (const auto character : value) {
            if (character == '|')
                rendered += "\\|";
            else if (character == '\r')
                continue;
            else if (character == '\n')
                rendered += "<br>";
            else
                rendered.push_back(character);
        }
        return rendered;
    }

    /// Wraps one report value in a code span whose delimiter cannot be closed by that value.
    /// @param value Text displayed as inline code in the Markdown report.
    /// @return A valid inline-code span with a delimiter longer than any run in the value.
    [[nodiscard]] static std::string report_inline_code(std::string_view value) {
        std::size_t longest_backtick_run{};
        std::size_t current_backtick_run{};
        for (const auto character : value) {
            if (character == '`') {
                ++current_backtick_run;
                longest_backtick_run = std::max(longest_backtick_run, current_backtick_run);
            } else {
                current_backtick_run = 0U;
            }
        }
        const std::string delimiter(std::max<std::size_t>(longest_backtick_run + 1U, 1U), '`');
        const bool needs_padding = !value.empty() &&
                                   (value.front() == '`' || value.back() == '`' || value.front() == ' ' ||
                                    value.back() == ' ');
        return delimiter + (needs_padding ? " " : "") + std::string{value} + (needs_padding ? " " : "") + delimiter;
    }

    /// Recovers the emitted declarator spelling when the projected summary has no usable signature.
    /// @param source Generated function source already built for this report.
    /// @param function_name Current unqualified function name.
    /// @return The source declaration through its balanced parameter list, or no value if absent.
    [[nodiscard]] static std::optional<std::string>
    report_signature_from_generated_source(std::string_view source, std::string_view function_name) {
        if (source.empty() || function_name.empty())
            return std::nullopt;
        const auto is_identifier_character = [](char character) {
            const auto value = static_cast<unsigned char>(character);
            return std::isalnum(value) || character == '_';
        };
        for (auto name_offset = source.find(function_name); name_offset != std::string_view::npos;
             name_offset = source.find(function_name, name_offset + 1U)) {
            const auto name_end = name_offset + function_name.size();
            if (is_identifier_character(function_name.front()) && name_offset > 0U &&
                is_identifier_character(source[name_offset - 1U]))
                continue;
            if (is_identifier_character(function_name.back()) && name_end < source.size() &&
                is_identifier_character(source[name_end]))
                continue;
            const auto open = source.find_first_not_of(" \t\r\n", name_end);
            if (open == std::string_view::npos || source[open] != '(')
                continue;

            const auto line_start = source.rfind('\n', name_offset);
            const auto declaration_start = line_start == std::string_view::npos ? 0U : line_start + 1U;
            auto return_prefix = source.substr(declaration_start, name_offset - declaration_start);
            const auto first = return_prefix.find_first_not_of(" \t\r");
            if (first == std::string_view::npos)
                continue;
            return_prefix.remove_prefix(first);
            if (return_prefix.starts_with("#") || return_prefix.starts_with("//") ||
                return_prefix.starts_with("/*") || return_prefix.starts_with("*"))
                continue;
            const auto last = return_prefix.find_last_not_of(" \t\r");
            if (last == std::string_view::npos)
                continue;
            return_prefix = return_prefix.substr(0U, last + 1U);

            // A namespace-level definition may spell `namespace::name`; report only the current function name,
            // matching the existing report formatter while retaining the emitted return type.
            if (return_prefix.ends_with("::")) {
                const auto return_type_end = return_prefix.find_last_of(" \t\r");
                if (return_type_end == std::string_view::npos)
                    continue;
                return_prefix = return_prefix.substr(0U, return_type_end);
                const auto trimmed_end = return_prefix.find_last_not_of(" \t\r");
                if (trimmed_end == std::string_view::npos)
                    continue;
                return_prefix = return_prefix.substr(0U, trimmed_end + 1U);
            }

            std::size_t depth{};
            auto close = std::string_view::npos;
            for (auto cursor = open; cursor < source.size(); ++cursor) {
                if (source[cursor] == '(')
                    ++depth;
                else if (source[cursor] == ')' && depth > 0U && --depth == 0U) {
                    close = cursor;
                    break;
                }
            }
            if (close == std::string_view::npos)
                continue;
            std::string signature{return_prefix};
            signature.push_back(' ');
            signature.append(function_name);
            signature.append(source.substr(name_end, close + 1U - name_end));
            return signature;
        }
        return std::nullopt;
    }

    /// Builds a fenced code block that remains valid when decompiler output contains backticks.
    /// @param content Decompiled source or low-P-Code text placed inside the fence.
    /// @param language Optional Markdown code-language hint such as `c` or `text`.
    /// @return Complete fenced block with trailing content whitespace normalized.
    [[nodiscard]] static std::string report_code_fence(std::string_view content, std::string_view language = {}) {
        std::size_t longest_backtick_run{};
        std::size_t current_backtick_run{};
        for (const auto character : content) {
            if (character == '`') {
                ++current_backtick_run;
                longest_backtick_run = std::max(longest_backtick_run, current_backtick_run);
            } else {
                current_backtick_run = 0U;
            }
        }
        const std::string delimiter(std::max<std::size_t>(longest_backtick_run + 1U, 3U), '`');
        const auto end = content.find_last_not_of(" \t\r\n");
        const auto trimmed = end == std::string_view::npos ? std::string_view{} : content.substr(0U, end + 1U);
        std::string normalized;
        normalized.reserve(trimmed.size());
        std::size_t line_start{};
        while (line_start < trimmed.size()) {
            const auto newline = trimmed.find('\n', line_start);
            const auto line_end = newline == std::string_view::npos ? trimmed.size() : newline;
            const auto content_end = trimmed.substr(line_start, line_end - line_start).find_last_not_of(" \t\r");
            if (content_end != std::string_view::npos)
                normalized.append(trimmed.substr(line_start, content_end + 1U));
            if (newline != std::string_view::npos) {
                // Markdown code blocks should not retain decompiler padding as trailing-space syntax.
                normalized.push_back('\n');
                line_start = newline + 1U;
            } else {
                line_start = trimmed.size();
            }
        }
        return delimiter + std::string{language} + "\n" + normalized + "\n" + delimiter;
    }

    /// Formats one p-code storage location with the symbol spelling used by the oracle report.
    /// @param location Register, constant, unique, or address-space value carried by the operation.
    /// @return Ghidra-style varnode text with explicit byte width where applicable.
    [[nodiscard]] std::string report_pcode_varnode(const core::StorageLocation& location) const {
        const auto& space = location.space.name();
        if (space == "const")
            return std::format("0x{:X}:{}", location.offset, location.size);
        if (space == "register") {
            if (context_.facade) {
                const auto name = context_.facade->register_name(space, location.offset, location.size);
                if (!name.empty())
                    return name;
            }
            return std::format("register[0x{:X}]:{}", location.offset, location.size);
        }
        if (space == "unique")
            return std::format("unique_{:X}:{}", location.offset, location.size);
        return std::format("{}[0x{:X}]:{}", space, location.offset, location.size);
    }

    /// Renders one low-P-Code operation in the same function-call notation as Ghidra's PcodeOp mnemonic.
    /// @param operation Canonical p-code operation whose output and ordered inputs are preserved.
    /// @return Assignment-like mnemonic text with every input varnode shown in order.
    [[nodiscard]] std::string report_pcode_operation(const core::PcodeOp& operation) const {
        std::string expression{core::pcode_opcode_name(operation.opcode)};
        expression.push_back('(');
        const bool memory_access = operation.memory_space &&
                                   (operation.opcode == core::PcodeOpcode::load ||
                                    operation.opcode == core::PcodeOpcode::store);
        for (std::size_t index = 0; index < operation.inputs.size(); ++index) {
            if (index != 0U)
                expression += ", ";
            if (memory_access && index == 0U) {
                // The persisted selector offset is provider-specific; its canonical address-space name is stable.
                expression += operation.memory_space->name();
            } else {
                expression += report_pcode_varnode(operation.inputs[index]);
            }
        }
        expression.push_back(')');
        if (operation.output)
            return report_pcode_varnode(*operation.output) + " = " + expression;
        return expression;
    }

    /// Restores the mnemonic prefix when the persisted assembly field contains operands only.
    /// @param instruction Decoded instruction carrying a mnemonic and its native assembly spelling.
    /// @return One full display line matching Ghidra's instruction string convention.
    [[nodiscard]] static std::string report_instruction_assembly(const core::Instruction& instruction) {
        const auto first = instruction.assembly.find_first_not_of(" \t\r\n");
        const auto operand_text = first == std::string::npos
                                      ? std::string_view{}
                                      : std::string_view{instruction.assembly}.substr(first);
        if (operand_text.empty())
            return instruction.mnemonic;
        if (instruction.mnemonic.empty())
            return std::string{operand_text};

        const auto begins_with_mnemonic = operand_text.size() >= instruction.mnemonic.size() &&
                                          std::ranges::equal(
                                              instruction.mnemonic,
                                              operand_text.substr(0U, instruction.mnemonic.size()),
                                              [](char expected, char actual) {
                                                  return std::toupper(static_cast<unsigned char>(expected)) ==
                                                         std::toupper(static_cast<unsigned char>(actual));
                                              });
        return begins_with_mnemonic ? std::string{operand_text}
                                   : instruction.mnemonic + " " + std::string{operand_text};
    }

    /// Appends stable Markdown links for the unique direct callees and callers of one function.
    /// @param lines Report lines receiving the call-relationship section.
    /// @param relationships Address-ordered local caller and callee snapshots for the current function.
    /// @param exported_function_ids IDs whose Markdown files are included in this RPC response.
    void append_call_relationships(std::vector<std::string>& lines, const FunctionCallRelationships& relationships,
                                  const std::set<std::string>& exported_function_ids) const {
        // Keep graph cardinalities visible in previews so callers can validate graph coverage without expanding links.
        lines.insert(lines.end(), {"", "## Call relationships", "",
                                   "- **Called functions:** " +
                                       report_inline_code(std::to_string(relationships.callees.size())),
                                   "- **Calling functions:** " +
                                       report_inline_code(std::to_string(relationships.callers.size())),
                                   "", "<details>",
                                   "<summary>Show called and calling functions</summary>", "",
                                   "### Functions called", ""});
        const auto append_group = [&](const std::vector<const core::FunctionSnapshot*>& related_functions) {
            if (related_functions.empty()) {
                lines.emplace_back("- None");
                lines.emplace_back("");
                return;
            }
            for (const auto* related : related_functions) {
                const auto filename = std::format("FUN_{:X}.md", related->key.entry.offset);
                const auto local_name = related->name.empty()
                                            ? std::format("FUN_{:X}", related->key.entry.offset)
                                            : related->name;
                const auto name = report_qualified_name(related->namespace_name, local_name);
                const auto export_note = exported_function_ids.contains(related->key.entity.value())
                                             ? std::string{}
                                             : std::string{" *(report not included in this sample)*"};
                lines.push_back("- [" + filename + "](" + filename + ") — " + report_inline_code(name) + " at " +
                                report_inline_code(context_.address_string(related->key.entry)) + export_note);
            }
            lines.emplace_back("");
        };
        append_group(relationships.callees);
        lines.insert(lines.end(), {"### Calling functions", ""});
        append_group(relationships.callers);
        lines.emplace_back("</details>");
        lines.emplace_back("");
    }

    /// Assembles one per-function report from canonical snapshots, decoded low P-Code, and generated C source.
    /// @param function Local function snapshot selected from the active project.
    /// @param function_index Function's positional index in the immutable snapshot vector.
    /// @param call_relationships Unique local callers and callees detected for the selected function.
    /// @param exported_function_ids IDs whose Markdown files are included in this RPC response.
    /// @param type_names Names for current directly referenced types, resolved once for the complete report batch.
    /// @return Markdown and instruction counters used by the batch response and telemetry.
    [[nodiscard]] RenderedFunctionReport render_function_report(
        const core::FunctionSnapshot& function, std::size_t function_index,
        const FunctionCallRelationships& call_relationships,
        const std::set<std::string>& exported_function_ids,
        const FunctionTypeNameMap& type_names,
        std::mutex* instruction_query_mutex = nullptr,
        const std::shared_ptr<const core::contracts::IProjectQuery>& listing_snapshot = {}) const {
        RenderedFunctionReport rendered;
        rendered.name = function.name.empty() ? std::format("FUN_{:X}", function.key.entry.offset) : function.name;
        const auto entry = context_.address_string(function.key.entry);
        // Reuse the report's revision-pinned query across functions. A live query here would create another SQLite
        // snapshot per report and replay its event-row reads even though the page already owns a consistent snapshot.
        const auto metadata = context_.function_metadata(function, listing_snapshot);
        const auto* signature_value = metadata.find("signature");
        std::string signature = signature_value != nullptr && signature_value->is_string()
                                    ? signature_value->string()
                                    : rendered.name;
        const auto* namespace_value = metadata.find("namespace");
        const auto namespace_path = namespace_value != nullptr && namespace_value->is_string()
                                        ? namespace_value->string()
                                        : function.namespace_name;
        const auto namespace_name = namespace_path.empty() ? std::string{"Global"} : namespace_path;
        const auto qualified_name = report_qualified_name(namespace_path, rendered.name);

        std::uint64_t body_address_count{};
        std::vector<std::string> body_ranges;
        body_ranges.reserve(function.body.ranges().size());
        for (const auto& range : function.body.ranges()) {
            body_ranges.push_back(context_.address_string(range.start) + "-" + context_.address_string(range.end));
            const auto difference = range.end.offset - range.start.offset;
            const auto range_count = difference == std::numeric_limits<std::uint64_t>::max()
                                         ? difference
                                         : difference + 1U;
            if (range_count > std::numeric_limits<std::uint64_t>::max() - body_address_count)
                body_address_count = std::numeric_limits<std::uint64_t>::max();
            else
                body_address_count += range_count;
        }
        std::string body_ranges_text;
        for (const auto& range : body_ranges) {
            if (!body_ranges_text.empty())
                body_ranges_text += ", ";
            body_ranges_text += range;
        }
        if (body_ranges_text.empty())
            body_ranges_text = "<empty body>";

        FunctionListingInstructionView instruction_view;
        if (instruction_query_mutex != nullptr) {
            // SQLite's read snapshot provider is shared with projection publication. Keep only the indexed body read
            // serialized; p-code formatting and Markdown construction remain parallel and bounded below.
            const std::scoped_lock lock{*instruction_query_mutex};
            instruction_view = function_listing_instructions(function, function_index, listing_snapshot);
        } else {
            instruction_view = function_listing_instructions(function, function_index, listing_snapshot);
        }
        const auto& owned_instructions = instruction_view.instructions;

        // The generated-source callback consumes a contiguous view. The indexed report path deliberately stores
        // pointers so it can merge resident and on-demand rows in address order, so materialize this bounded body
        // once for the callback rather than reopening the instruction query.
        std::vector<core::Instruction> generated_source_instructions;
        generated_source_instructions.reserve(owned_instructions.size());
        for (const auto* instruction : owned_instructions)
            generated_source_instructions.push_back(*instruction);

        std::string decompiled_source;
        try {
            if (!context_.generated_source)
                throw std::runtime_error("generated source callback is unavailable");
            bool cache_hit{};
            // Source-map construction uses the same function body rows as the report's low-P-Code section. Keep the
            // bounded owning buffer alive through the callback so source generation does not deserialize that body
            // from SQLite a second time.
            decompiled_source = context_.generated_source(function, cache_hit,
                                                           std::span<const core::Instruction>{generated_source_instructions},
                                                           listing_snapshot);
        } catch (const std::exception& error) {
            // Preserve useful address and P-Code evidence when source generation fails for one function.
            decompiled_source = "<decompilation failed: " + std::string{error.what()} + ">";
        } catch (...) {
            decompiled_source = "<decompilation failed: unknown error>";
        }
        if (signature.find('(') == std::string::npos && context_.report_signature_from_source) {
            if (const auto recovered =
                    context_.report_signature_from_source(function, decompiled_source, listing_snapshot))
                signature = *recovered;
        }
        if (signature.find('(') == std::string::npos) {
            if (const auto recovered = report_signature_from_generated_source(decompiled_source, rendered.name))
                signature = *recovered;
        }
        const auto calling_convention = function.signature ? function.signature->calling_convention.name : std::string{};
        if (!calling_convention.empty() && calling_convention != "unknown") {
            const auto argument_list = signature.find('(');
            const auto function_name_offset = signature.rfind(rendered.name, argument_list);
            // The final name occurrence before arguments is the function identifier; an earlier one may belong to a
            // qualified return type such as `engine::Asset*` for the `Asset` constructor.
            if (function_name_offset != std::string::npos)
                signature.insert(function_name_offset, calling_convention + " ");
        }

        std::vector<std::pair<const core::Instruction*, std::vector<std::string>>> low_pcode_rows;
        low_pcode_rows.reserve(owned_instructions.size());
        for (const auto* instruction : owned_instructions) {
            std::vector<std::string> operations_text;
            try {
                // Persisted snapshot P-Code is immutable, so format it in place and decode only legacy rows that lack
                // operations; copying every instruction's operation vector here multiplies report CPU and heap use.
                std::vector<core::PcodeOp> decoded_operations;
                const auto* operations = std::addressof(instruction->pcode.operations);
                if (operations->empty() && context_.low_pcode_operations) {
                    decoded_operations = context_.low_pcode_operations(*instruction);
                    operations = std::addressof(decoded_operations);
                }
                if (operations->empty()) {
                    operations_text.emplace_back("<instruction has no p-code operations>");
                } else {
                    rendered.pcode_operation_count += operations->size();
                    operations_text.reserve(operations->size());
                    for (const auto& operation : *operations)
                        operations_text.push_back(report_pcode_operation(operation));
                }
            } catch (const std::exception& error) {
                // A single missing low-P-Code decode remains visible without suppressing the rest of the function.
                operations_text.push_back("<p-code extraction failed: " + std::string{error.what()} + ">");
            } catch (...) {
                operations_text.emplace_back("<p-code extraction failed: unknown error>");
            }
            low_pcode_rows.emplace_back(instruction, std::move(operations_text));
        }
        rendered.original_instruction_count = low_pcode_rows.size();

        std::vector<std::string> lines{
            "# Function " + report_inline_code(qualified_name) + " at " + report_inline_code(entry),
            "",
            "## Function information",
            "",
            "- **Entry address:** " + report_inline_code(entry),
            "- **Name:** " + report_inline_code(report_markdown_cell(qualified_name)),
            "- **Namespace:** " + report_inline_code(report_markdown_cell(namespace_name)),
            "- **Signature:** " + report_inline_code(report_markdown_cell(signature)),
            "- **Body ranges:** " + report_inline_code(body_ranges_text),
            "- **Body address count:** " + report_inline_code(std::to_string(body_address_count)),
            "- **Function kind:** " + report_inline_code(function.thunk_target ? "thunk" : "ordinary"),
            "- **Thunk:** " + report_inline_code(function.thunk_target ? "true" : "false"),
            "- **No return:** " + report_inline_code(function.no_return ||
                                                               (function.signature && function.signature->no_return)
                                                           ? "true"
                                                           : "false"),
            "- **Calling convention:** " +
                report_inline_code(function.signature && !function.signature->calling_convention.name.empty()
                                       ? function.signature->calling_convention.name
                                       : "unknown"),
        };
        append_call_relationships(lines, call_relationships, exported_function_ids);
        lines.insert(lines.end(), {"## Low p-code", "",
                                   "- **Original instructions:** " +
                                       report_inline_code(std::to_string(rendered.original_instruction_count)),
                                   "- **P-code instructions (operations):** " +
                                       report_inline_code(std::to_string(rendered.pcode_operation_count)),
                                   "", "<details>", "<summary>Expand low p-code</summary>", ""});
        for (const auto& [instruction, operations] : low_pcode_rows) {
            const auto assembly = report_instruction_assembly(*instruction);
            lines.push_back("### " + report_inline_code(context_.address_string(instruction->key.address)) + " " +
                            report_inline_code(assembly));
            lines.emplace_back("");
            std::string operation_text;
            for (const auto& operation : operations) {
                if (!operation_text.empty())
                    operation_text.push_back('\n');
                operation_text += operation;
            }
            lines.push_back(report_code_fence(operation_text, "text"));
            lines.emplace_back("");
        }
        lines.insert(lines.end(), {"</details>", "", "## Types", ""});
        const auto type_usages = function_report_type_usages(function);
        if (type_usages.empty()) {
            lines.emplace_back("No current types are assigned to this function.");
        } else {
            lines.insert(lines.end(), {"| Usage | Type |", "| --- | --- |"});
            for (const auto& [type_id, roles] : type_usages) {
                const auto resolved_name = type_names.find(type_id);
                const bool type_is_current = resolved_name != type_names.end();
                const auto type_name = type_is_current
                                           ? report_qualified_name(
                                                 resolved_name->second.namespace_name,
                                                 TypeRendering::report_display_name(resolved_name->second.name))
                                           : std::string{"Unknown type"};
                const auto type_filename = type_is_current
                                               ? TypeRendering::report_filename(
                                                     TypeRendering::report_display_name(resolved_name->second.name))
                                               : std::string{};
                const bool has_standalone_report = type_is_current && resolved_name->second.kind != "pointer" &&
                                                   resolved_name->second.kind != "array";
                const auto reference = has_standalone_report
                                           ? "[" + report_inline_code(type_name) + "](types/" +
                                                 type_filename + ")"
                                           : report_inline_code(type_name);
                std::string usage_text;
                for (const auto& role : roles) {
                    if (!usage_text.empty())
                        usage_text += "<br>";
                    usage_text += role;
                }
                lines.push_back("| " + report_markdown_cell(usage_text) + " | " + reference + " |");
            }
        }
        lines.insert(lines.end(), {"", "## Decompiled C", ""});
        lines.push_back(report_code_fence(decompiled_source, "c"));
        lines.emplace_back("");

        for (std::size_t index = 0; index < lines.size(); ++index) {
            if (index != 0U)
                rendered.markdown.push_back('\n');
            rendered.markdown += lines[index];
        }
        return rendered;
    }

    /// Extracts native parameter identifiers from one decompiler declaration for prototype-to-body overlays.
    /// @param source Decompiled function text whose declaration and body remain owned by the facade.
    /// @param function_name Canonical function name used to locate the declaration before its parameter list.
    /// @return Parameter names in declaration order, excluding the special empty `void` parameter list.
    [[nodiscard]] static std::vector<std::string> source_parameter_names(std::string_view source,
                                                                          std::string_view function_name) {
        auto name_offset = function_name.empty() ? std::string_view::npos : source.find(function_name);
        auto open = name_offset == std::string_view::npos ? std::string_view::npos
                                                         : source.find('(', name_offset + function_name.size());
        if (open == std::string_view::npos)
            open = source.find('(');
        if (open == std::string_view::npos)
            return {};

        std::size_t close = open + 1U;
        std::size_t depth = 1U;
        for (; close < source.size() && depth != 0U; ++close) {
            if (source[close] == '(')
                ++depth;
            else if (source[close] == ')')
                --depth;
        }
        if (depth != 0U)
            return {};
        --close;

        /// Removes only surrounding declaration whitespace before extracting one identifier.
        /// @param value One native C parameter declaration or subrange.
        /// @return The same view without leading or trailing ASCII whitespace.
        const auto trim = [](std::string_view value) {
            const auto start = value.find_first_not_of(" \t\r\n");
            if (start == std::string_view::npos)
                return value.substr(value.size());
            const auto end = value.find_last_not_of(" \t\r\n");
            return value.substr(start, end - start + 1U);
        };
        std::vector<std::string> names;
        std::size_t parameter_start = open + 1U;
        std::size_t nested_parentheses = 0U;
        std::size_t nested_brackets = 0U;
        /// Appends the final ordinary identifier from one comma-delimited parameter declaration.
        /// @param parameter Parameter declaration text with nested function/array commas already isolated.
        /// @return No value; unidentifiable declarations are skipped so only exact source names become overlays.
        const auto append_parameter_name = [&](std::string_view parameter) {
            parameter = trim(parameter);
            if (parameter.empty() || parameter == "void" || parameter == "...")
                return;
            auto end = parameter.size();
            while (end > 0U && std::isspace(static_cast<unsigned char>(parameter[end - 1U])))
                --end;
            auto start = end;
            while (start > 0U) {
                const auto character = static_cast<unsigned char>(parameter[start - 1U]);
                if (std::isalnum(character) == 0 && parameter[start - 1U] != '_')
                    break;
                --start;
            }
            if (start == end)
                return;
            const auto candidate = parameter.substr(start, end - start);
            if (!std::isalpha(static_cast<unsigned char>(candidate.front())) && candidate.front() != '_')
                return;
            names.emplace_back(candidate);
        };
        for (std::size_t cursor = open + 1U; cursor < close; ++cursor) {
            if (source[cursor] == '(')
                ++nested_parentheses;
            else if (source[cursor] == ')' && nested_parentheses != 0U)
                --nested_parentheses;
            else if (source[cursor] == '[')
                ++nested_brackets;
            else if (source[cursor] == ']' && nested_brackets != 0U)
                --nested_brackets;
            else if (source[cursor] == ',' && nested_parentheses == 0U && nested_brackets == 0U) {
                append_parameter_name(source.substr(parameter_start, cursor - parameter_start));
                parameter_start = cursor + 1U;
            }
        }
        append_parameter_name(source.substr(parameter_start, close - parameter_start));
        return names;
    }

    /// Encodes arbitrary UTF-8 filter bytes as lowercase hexadecimal for an unambiguous opaque cursor.
    /// @param value Subject, kind, or scope string carried by the query.
    /// @return Two lowercase hexadecimal digits for every input byte.
    [[nodiscard]] static std::string_view decompilation_status(core::DecompilationStatus status) noexcept {
        switch (status) {
            case core::DecompilationStatus::complete:
                return "complete";
            case core::DecompilationStatus::timeout:
                return "timeout";
            case core::DecompilationStatus::cancelled:
                return "cancelled";
            case core::DecompilationStatus::failed:
                return "failed";
        }
        return "failed";
    }

    /// Project callbacks and services used by function-related RPC methods.
    FunctionRpcContext context_;

    /// Reads a required non-empty string from function endpoint parameters.
    /// @param value JSON value to encode, validate, or store.
    /// @param key Key identifying the attribute, header, or map entry to access.
    [[nodiscard]] static std::string required_string(const JsonValue& value, std::string_view key) {
        const auto* member = value.find(key);
        if (member == nullptr || !member->is_string() || member->string().empty())
            throw RpcError{-32602, "Missing or invalid parameter: " + std::string(key)};
        return member->string();
    }

    /// Reads an optional string member and preserves the established editable-descriptor diagnostic.
    /// @param value JSON value to encode, validate, or store.
    /// @param key Key identifying the attribute, header, or map entry to access.
    /// @param fallback Fallback value used when the preferred value is unavailable.
    [[nodiscard]] static std::string descriptor_string(const JsonValue& value, std::string_view key,
                                                       std::string fallback = {}) {
        const auto* member = value.find(key);
        if (member == nullptr)
            return fallback;
        if (!member->is_string())
            throw RpcError{-32602, "Type field must be a string: " + std::string(key)};
        return member->string();
    }
};

} // namespace recode::runtime::rpc::service
