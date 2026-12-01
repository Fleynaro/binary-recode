// Module purpose: This module implements deterministic global search and paging, marker deletion, function
// dependencies, and generated-source symbol reference queries.
export module recode.runtime.rpc.service.search;

import recode.core;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.service.source.generated_function_artifact;
import recode.runtime.rpc.service.source.generated_global_symbol;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.runtime.rpc.service.source.type_rendering;
import recode.observability.telemetry;
import std;

export namespace recode::runtime::rpc::service {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;
using recode::runtime::rpc::RpcError;
using recode::runtime::rpc::service::source::GeneratedArtifactHandle;
using recode::runtime::rpc::service::source::GeneratedGlobalSymbolsHandle;
using recode::runtime::rpc::service::source::GeneratedSourceRepository;
using recode::runtime::rpc::service::source::TypeRendering;

/// Supplies canonical query values and narrow presentation/debugger callbacks to search endpoints.
struct SearchRpcContext final {
    /// Read-only project query used to inspect the current model.
    std::shared_ptr<const core::contracts::IProjectQuery> query;
    /// Projected function records owned or indexed by this value.
    const std::vector<core::FunctionSnapshot>& functions;
    /// Identity of the binary image loaded into the project.
    const std::string& image_id;
    /// Root directory that contains the project files and generated sources.
    std::string project_root;
    /// The bookmarks associated with this search RPC context.
    JsonValue::Array& bookmarks;
    /// Breakpoint definitions owned by the session.
    JsonValue::Array& breakpoints;
    /// Callback that resolves a function identity to its immutable snapshot.
    std::function<const core::FunctionSnapshot&(std::string_view)> find_function;
    /// Callback that formats a core address for RPC output.
    std::function<std::string(const core::Address&)> address_string;
    /// Callback that pins cached generated globals without scheduling additional decompilation.
    std::function<GeneratedGlobalSymbolsHandle()> generated_global_symbols;
    /// Callback that returns source mappings for a generated function.
    std::function<JsonValue(std::string_view)> source_map;
    /// Callback that maps source using an already pinned project revision.
    std::function<JsonValue(std::string_view, std::string_view, std::string_view,
                            std::shared_ptr<const core::contracts::IProjectQuery>)> source_map_with_query;
    /// Callback that resolves one global's assigned header and maps only its stable declaration identity.
    std::function<std::pair<std::string, JsonValue>(std::string_view,
                                                    std::shared_ptr<const core::contracts::IProjectQuery>)>
        generated_global_reference_map;
    /// Callback that resolves an imported namespace path to its current user-visible path.
    std::function<std::string(std::string_view, std::shared_ptr<const core::contracts::IProjectQuery>)>
        current_namespace_path;
    /// Callback that resolves a stable namespace identity to its current user-visible path.
    std::function<std::string(const core::NamespaceId&,
                              std::shared_ptr<const core::contracts::IProjectQuery>)>
        current_namespace_path_by_id;
    /// Callback that maps a current user-visible namespace query back to the indexed imported spelling.
    std::function<std::string(std::string_view, std::shared_ptr<const core::contracts::IProjectQuery>)>
        original_namespace_path;
    /// Callback that reports whether a function's generated source pair is already materialized.
    std::function<bool(std::string_view)> function_source_materialized;
    /// Callback that retrieves an existing generated artifact without queueing missing decompilation work.
    std::function<GeneratedArtifactHandle(const core::FunctionSnapshot&)> generated_function_artifact;
    /// Callback that builds a source map for the generated function text.
    std::function<JsonValue(const core::FunctionSnapshot&, std::string_view, const GeneratedArtifactHandle&)>
        generated_function_source_map;
    /// Callback that reports whether an identity names a generated global symbol.
    std::function<bool(std::string_view)> is_generated_global_symbol;
    /// Callback that returns the current live debugger sessions as JSON.
    std::function<JsonValue()> live_sessions;
    /// Callback that returns watchpoints for the requested debugger session.
    std::function<JsonValue(std::string_view)> live_watchpoints;
    /// Callback that removes a watchpoint from the requested debugger session.
    std::function<void(std::string_view, std::uint64_t)> remove_watchpoint;
    /// Callback that synchronizes a static address with the debugger listing.
    std::function<void(std::string_view, bool)> synchronize_listing_address;
    /// Searches the canonical bookmark table and returns an exact match count plus a bounded ordered page.
    std::function<std::pair<std::int64_t, JsonValue::Array>(std::string_view, std::optional<std::uint64_t>,
                                                            std::string_view, std::size_t)> search_bookmarks;
    /// Removes one bookmark through its durable tombstone event.
    std::function<bool(std::string_view)> remove_bookmark;
};

/// Owns global search, search deletion, direct function dependencies, and generated-source symbol references.
class SearchRpcService final {
public:
    /// Creates the service for one dispatch while the backend request lock protects borrowed state.
    /// @param context RPC context containing the project services needed by this endpoint.
    explicit SearchRpcService(SearchRpcContext context) : context_(std::move(context)) {}

    /// Searches indexed entities and records bounded outcome metadata for the RPC operation.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @return A bounded, deterministically ordered page and counts for each matching result group.
    /// @throws RpcError when the request filter or paging parameters are invalid.
    [[nodiscard]] JsonValue search_global(const JsonValue& params) {
        telemetry::Span span{"rpc.search.global", telemetry::current_operation_id(), telemetry::SpanKind::server,
                             "search"};
        const auto* filter_value = params.find("filter");
        // Keep telemetry limited to the closed filter vocabulary and never attach user-entered query text.
        constexpr std::array<std::string_view, 8> filters{"all",       "functions", "globals", "types",
                                                          "fields",    "strings",   "bookmarks", "breakpoints"};
        const auto filter = filter_value != nullptr && filter_value->is_string() &&
                                    std::ranges::find(filters, filter_value->string()) != filters.end()
                                ? std::string_view{filter_value->string()}
                                : std::string_view{"invalid"};
        span.attribute("rpc.method", "search/global");
        span.attribute("recode.search.filter", filter);
        try {
            bool missing_source{};
            auto response = search_global_impl(params, span, missing_source);
            const auto returned_count = static_cast<std::int64_t>(response.at("results").array().size());
            const auto matched_count = response.at("totalCount").integer();
            span.attribute("recode.search.result_count",
                           returned_count);
            span.attribute("recode.search.matched_count_before_paging", matched_count);
            span.attribute("recode.search.page_limited_count",
                           std::max<std::int64_t>(0, matched_count - returned_count));
            span.attribute("recode.search.scan_complete", !missing_source);
            const auto outcome = missing_source ? "completed_with_missing_sources" : "completed";
            span.result(outcome);
            telemetry::log(telemetry::Severity::info, "search", "Global search completed",
                           std::array{telemetry::Field{"rpc.method", std::string{"search/global"}},
                                      telemetry::Field{"recode.search.filter", std::string{filter}},
                                      telemetry::Field{"recode.search.result_count", returned_count},
                                      telemetry::Field{"recode.search.matched_count_before_paging", matched_count},
                                      telemetry::Field{"recode.search.page_limited_count",
                                                       std::max<std::int64_t>(0, matched_count - returned_count)},
                                      telemetry::Field{"recode.search.scan_complete", !missing_source}});
            return response;
        } catch (const RpcError& error) {
            span.attribute("rpc.error.code", error.code());
            span.attribute("recode.error.category", "rpc_error");
            span.fail("Global search request failed");
            telemetry::log(telemetry::Severity::warning, "search", "Global search request failed",
                           std::array{telemetry::Field{"rpc.method", std::string{"search/global"}},
                                      telemetry::Field{"recode.search.filter", std::string{filter}},
                                      telemetry::Field{"rpc.error.code", error.code()}});
            throw;
        } catch (const std::exception&) {
            span.attribute("recode.error.category", "internal_error");
            span.fail("Global search request failed");
            telemetry::log(telemetry::Severity::error, "search", "Global search request failed",
                           std::array{telemetry::Field{"rpc.method", std::string{"search/global"}},
                                      telemetry::Field{"recode.search.filter", std::string{filter}},
                                      telemetry::Field{"recode.error.category", std::string{"internal_error"}}});
            throw;
        }
    }

    /// Applies the request filter and pages matching entities without logging query contents.
    /// @param params JSON-RPC parameter object validated by the public telemetry boundary.
    /// @param span Parent request span receiving bounded source and page completeness fields.
    /// @param missing_source Set when an optional live result source could not be inspected.
    /// @return A bounded, deterministically ordered page and counts for each matching result group.
    /// @throws RpcError when request fields, categories, or cursors violate the search contract.
    [[nodiscard]] JsonValue search_global_impl(const JsonValue& params, telemetry::Span& span, bool& missing_source) {
        const auto* query_value = params.find("query");
        if (query_value == nullptr || !query_value->is_string())
            throw RpcError{-32602, "Missing or invalid parameter: query"};
        const auto raw_query = query_value->string();
        const auto filter = required_string(params, "filter");
        const auto request_id = required_string(params, "requestId");
        static constexpr std::array<std::string_view, 9> filters{"all",       "functions", "globals", "types",
                                                                 "fields",    "strings",   "bookmarks", "breakpoints",
                                                                 "namespaces"};
        if (std::ranges::find(filters, filter) == filters.end())
            throw RpcError{-32602, "Unsupported search filter: " + filter};
        const auto first_query_character = raw_query.find_first_not_of(" \t\r\n");
        const auto query = first_query_character == std::string::npos
                               ? std::string{}
                               : raw_query.substr(first_query_character,
                                                  raw_query.find_last_not_of(" \t\r\n") - first_query_character + 1U);
        const auto lowered_query = lower(query);
        const auto* category_filter_value = params.find("categoryFilter");
        if (category_filter_value != nullptr && !category_filter_value->is_string())
            throw RpcError{-32602, "Invalid categoryFilter"};
        const auto category_filter =
            category_filter_value == nullptr ? std::string{"all"} : category_filter_value->string();
        const auto* type_picker_value = params.find("typePicker");
        if (type_picker_value != nullptr && !type_picker_value->is_boolean())
            throw RpcError{-32602, "Invalid typePicker"};
        const bool type_picker = type_picker_value != nullptr && type_picker_value->boolean();
        const auto* page_category_value = params.find("pageCategory");
        if (page_category_value != nullptr &&
            (!page_category_value->is_string() || page_category_value->string().empty()))
            throw RpcError{-32602, "Invalid pageCategory"};
        const auto page_category = page_category_value == nullptr ? std::string{} : page_category_value->string();
        if (type_picker &&
            (filter != "types" || category_filter != "all" || !page_category.empty() || query.empty()))
            throw RpcError{-32602, "Type picker search requires a nonempty query with filter=types and no category paging"};
        const auto is_function_category = [](std::string_view value) {
            return value == "export" || value == "import" || value == "internal" || value == "undefined";
        };
        const auto is_type_category = [](std::string_view value) {
            return value == "primitive" || value == "struct" || value == "enum" ||
                   value == "typedef" || value == "pointer" || value == "array" || value == "function-signature" ||
                   value == "field";
        };
        const auto valid_group = [&](std::string_view value) {
            if (filter == "all")
                return value == "functions" || value == "globals" || value == "types" || value == "fields" ||
                       value == "strings" || value == "bookmarks" || value == "breakpoints" ||
                       value == "namespaces";
            if (filter == "functions")
                return is_function_category(value);
            if (filter == "types")
                return is_type_category(value);
            if (filter == "fields")
                return value == "fields";
            return value == filter;
        };
        const auto valid_category_filter =
            category_filter == "all" || ((filter == "functions" && is_function_category(category_filter)) ||
                                         (filter == "types" && is_type_category(category_filter)));
        if (!valid_category_filter)
            throw RpcError{-32602, "Unsupported categoryFilter: " + category_filter};
        if (!page_category.empty() && !valid_group(page_category))
            throw RpcError{-32602, "Unsupported pageCategory: " + page_category};

        constexpr std::int64_t initial_page_size = 5;
        constexpr std::int64_t maximum_page_size = 30;
        auto page_size = page_category.empty() ? initial_page_size : maximum_page_size;
        if (const auto* limit = params.find("limit"); limit != nullptr) {
            if (!limit->is_number() || limit->integer() <= 0 || limit->integer() > maximum_page_size)
                throw RpcError{-32602, "Search page limit must be between 1 and 30"};
            page_size = limit->integer();
        }
        std::optional<std::int64_t> cursor_timestamp;
        std::string cursor_id;
        if (const auto* cursor = params.find("cursor"); cursor != nullptr) {
            if (!cursor->is_object())
                throw RpcError{-32602, "Invalid search cursor"};
            const auto* timestamp = cursor->find("lastModified");
            const auto* id = cursor->find("id");
            if (timestamp == nullptr || !timestamp->is_number() || timestamp->integer() < 0 || id == nullptr ||
                !id->is_string() || id->string().empty() || page_category.empty())
                throw RpcError{-32602, "Invalid search cursor"};
            cursor_timestamp = timestamp->integer();
            cursor_id = id->string();
        }
        if (type_picker && cursor_timestamp)
            throw RpcError{-32602, "Type picker search does not support continuation cursors"};
        span.attribute("recode.search.type_picker", type_picker);
        span.attribute("recode.search.page_size", page_size);
        span.attribute("recode.search.cursor_present", cursor_timestamp.has_value());
        span.attribute("recode.search.page_category", page_category.empty() ? "all" : page_category);
        span.attribute("recode.search.category_filter", category_filter);

        /// Keeps only one bounded, ordered page candidate instead of retaining every matching entity.
        struct SearchCandidate {
            /// Value produced by the operation.
            JsonValue result;
            /// Text representing the bucket in this search candidate.
            std::string bucket;
            /// Text representing the source path in this search candidate.
            std::string source_path;
            /// Text representing the source kind in this search candidate.
            std::string source_kind;
            /// Whether a generated-global overlay supplied this result and its optional comment must be hydrated.
            bool generated_global_overlay{};
        };
        const auto candidate_precedes = [](const SearchCandidate& left, const SearchCandidate& right) {
            if (left.bucket == "namespaces" && right.bucket == "namespaces") {
                const auto& left_name = left.result.at("name").string();
                const auto& right_name = right.result.at("name").string();
                return left_name == right_name ? left.result.at("id").string() < right.result.at("id").string()
                                               : left_name < right_name;
            }
            const auto left_time = left.result.at("lastModified").integer();
            const auto right_time = right.result.at("lastModified").integer();
            if (left_time != right_time)
                return left_time > right_time;
            return left.result.at("id").string() < right.result.at("id").string();
        };
        std::map<std::string, std::vector<SearchCandidate>> pages;
        std::map<std::string, std::int64_t> category_counts;
        // Pin one revision for the complete search so ranking, entity pages, and derived-global timestamps share one
        // stable projection view.
        const auto query_view = context_.query ? context_.query->pinned_snapshot() : nullptr;
        // Namespace IDs identify entities. Reverse-mapping a current path to an imported spelling can select a
        // different namespace after the old path is reused, so search the current namespace path directly.
        const auto indexed_query = query;
        const auto lowered_indexed_query = lower(indexed_query);
        std::size_t generated_global_cache_scan_count{};
        std::size_t generated_global_cache_match_count{};
        std::size_t generated_global_timestamp_batch_count{};
        const auto add_result = [&](JsonValue result, std::string source_path = {}, std::string source_kind = {},
                                    bool record_category_count = true, bool cursor_applied_in_storage = false,
                                    bool generated_global_overlay = false) {
            const auto& kind = result.at("kind").string();
            const auto bucket = (filter == "functions" || filter == "types") ? result.at("category").string() : kind;
            if (record_category_count)
                ++category_counts[bucket];
            if ((!page_category.empty() && page_category != bucket) ||
                (category_filter != "all" && category_filter != bucket))
                return;
            if (cursor_timestamp.has_value() && !cursor_applied_in_storage) {
                const auto timestamp = result.at("lastModified").integer();
                const auto& id = result.at("id").string();
                if (timestamp > *cursor_timestamp || (timestamp == *cursor_timestamp && id <= cursor_id))
                    return;
            }
            SearchCandidate candidate{std::move(result), bucket, std::move(source_path), std::move(source_kind),
                                      generated_global_overlay};
            auto& page = pages[bucket];
            const auto position = std::ranges::lower_bound(page, candidate, candidate_precedes);
            if (position == page.end() && page.size() >= static_cast<std::size_t>(page_size))
                return;
            page.insert(position, std::move(candidate));
            if (page.size() > static_cast<std::size_t>(page_size))
                page.pop_back();
        };
        const auto query_matches = [&lowered_query, &lowered_indexed_query](std::string_view value) {
            if (lowered_query.empty())
                return true;
            const auto lowered_value = lower(std::string{value});
            return lowered_value.find(lowered_query) != std::string::npos ||
                   lowered_value.find(lowered_indexed_query) != std::string::npos;
        };
        std::unordered_map<std::string, std::string> current_namespace_paths_by_id;
        const auto preload_namespace_paths = [&](std::span<const core::NamespaceId> namespace_ids) {
            if (!query_view)
                return;
            std::vector<core::NamespaceId> missing_ids;
            std::unordered_set<std::string> seen;
            seen.reserve(namespace_ids.size());
            for (const auto& namespace_id : namespace_ids) {
                if (namespace_id.empty() || current_namespace_paths_by_id.contains(namespace_id.value()) ||
                    !seen.emplace(namespace_id.value()).second)
                    continue;
                missing_ids.push_back(namespace_id);
            }
            constexpr std::size_t namespace_batch_size{400U};
            for (std::size_t offset{}; offset < missing_ids.size(); offset += namespace_batch_size) {
                const auto count = std::min(namespace_batch_size, missing_ids.size() - offset);
                const auto mappings = query_view->namespace_paths_by_identity_checked(
                    std::span<const core::NamespaceId>{missing_ids}.subspan(offset, count));
                if (!mappings)
                    throw RpcError{-32001, "Global search could not resolve current namespace paths: " +
                                               mappings.error().message};
                for (const auto& mapping : *mappings)
                    current_namespace_paths_by_id.insert_or_assign(mapping.namespace_id.value(),
                                                                    mapping.current_path);
            }
            for (const auto& namespace_id : missing_ids)
                if (!current_namespace_paths_by_id.contains(namespace_id.value()))
                    throw RpcError{-32001, "Global search could not resolve namespace identity " +
                                               namespace_id.value()};
        };
        const auto display_qualified_name = [this, &query_view,
                                             &current_namespace_paths_by_id](const core::NamespaceId& namespace_id,
                                                                             std::string_view namespace_name,
                                                                             std::string_view name) {
            std::string current_namespace;
            if (!namespace_id.empty()) {
                if (const auto path = current_namespace_paths_by_id.find(namespace_id.value());
                    path != current_namespace_paths_by_id.end())
                    current_namespace = path->second;
                else if (context_.current_namespace_path_by_id)
                    current_namespace = context_.current_namespace_path_by_id(namespace_id, query_view);
            } else if (context_.current_namespace_path) {
                current_namespace = context_.current_namespace_path(namespace_name, query_view);
            } else {
                current_namespace = namespace_name;
            }
            return current_namespace.empty() ? std::string{name}
                                             : current_namespace + "::" + std::string{name};
        };
        // Global addresses are the shared identity across PDB symbols and decompiler-generated source declarations.
        const auto global_location_key = [this](std::string_view space, std::uint64_t offset) {
            const auto address =
                context_.address_string(core::Address{core::AddressSpaceId{std::string{space}}, offset});
            return std::string{space} + "\n" + address;
        };
        std::set<std::string> indexed_global_locations;
        JsonValue::Array results;
        const auto source_target = [&](std::string_view relative_path, std::int64_t line, std::int64_t column) {
            return object({{"kind", "source"},
                           {"file", (std::filesystem::path(context_.project_root) / "recode" /
                                     std::filesystem::path(relative_path))
                                        .generic_string()},
                           {"line", line},
                           {"column", column}});
        };
        std::unordered_map<std::string, JsonValue> source_maps_by_path;
        const auto source_navigation = [&](std::string_view relative_path, std::string_view entity_id,
                                           std::string_view entity_type) {
            const auto absolute_path =
                (std::filesystem::path(context_.project_root) / "recode" / relative_path).generic_string();
            auto navigation = source_target(relative_path, std::int64_t{0}, std::int64_t{0});
            if (entity_type == "type" || entity_type == "field") {
                // A search page can contain hundreds of type rows across many headers, so defer full-file mapping
                // until the user opens one result and keep only its stable identity and indexed relative path here.
                navigation.object()["entityId"] = std::string{entity_id};
                navigation.object()["entityType"] = std::string{entity_type};
                navigation.object()["generatedFileRelativePath"] = std::string{relative_path};
                return navigation;
            }
            // Several search results can point into one generated source file. Reuse its mapping and the search's
            // pinned query so navigation cannot reopen a project snapshot for every result and type token.
            auto mapping = source_maps_by_path.find(absolute_path);
            if (mapping == source_maps_by_path.end())
                mapping = source_maps_by_path
                              .emplace(absolute_path,
                                       context_.source_map_with_query(absolute_path, relative_path, request_id, query_view))
                              .first;
            for (const auto& entry : mapping->second.at("entries").array()) {
                if (entry.at("entityId").string() != entity_id || entry.at("entityType").string() != entity_type)
                    continue;
                navigation.object()["line"] = entry.at("range").at("startLine");
                navigation.object()["column"] = entry.at("range").at("startCharacter");
                break;
            }
            return navigation;
        };
        if (query_view && (filter == "all" || filter == "functions")) {
            // The dedicated Functions filter is a view of FunctionSnapshots only. Query each snapshot category
            // separately so non-function symbol aliases can never become results or inflate category totals.
            const std::array<std::string_view, 4> function_categories{"internal", "import", "export", "undefined"};
            const auto categories_to_query = filter == "functions" ? function_categories.size() : 1U;
            for (std::size_t category_index{}; category_index < categories_to_query; ++category_index) {
                const auto function_category = filter == "functions" ? function_categories[category_index]
                                                                       : std::string_view{"all"};
                core::contracts::ProjectModelFunctionTextSearchRequest request;
                request.query = indexed_query;
                request.category_filter = std::string{function_category};
                request.limit = static_cast<std::size_t>(page_size);
                if (filter == "all") {
                    // The combined search keeps its existing symbol stream for imports and exports.
                    request.exclude_external = true;
                } else if ((category_filter != "all" && category_filter != function_category) ||
                           (!page_category.empty() && page_category != function_category)) {
                    // Counts remain complete for all category tabs, but only the requested bucket needs a page.
                    request.limit = 1U;
                }
                const auto function_page_group = filter == "functions" ? function_category : std::string_view{"functions"};
                if (cursor_timestamp && page_category == function_page_group) {
                    request.cursor_last_modified_at = static_cast<std::uint64_t>(*cursor_timestamp);
                    request.cursor_entity_id = cursor_id;
                }
                const auto selected = query_view->project_model_function_text_search_page(request);
                if (!selected)
                    throw RpcError{-32001, "Global function search failed: " + selected.error().message};
                const auto function_bucket = filter == "functions" ? function_category : std::string_view{"functions"};
                category_counts[std::string{function_bucket}] += static_cast<std::int64_t>(selected->total_count);
                span.attribute("recode.search.function_catalog_scan_count", std::int64_t{0});
                span.attribute("recode.search.function_search_source", "sqlite_projection");
                std::vector<core::NamespaceId> namespace_ids;
                namespace_ids.reserve(selected->rows.size());
                for (const auto& match : selected->rows)
                    namespace_ids.push_back(match.function.namespace_id);
                preload_namespace_paths(namespace_ids);
                for (const auto& match : selected->rows) {
                    const auto& function = match.function;
                    const auto simple_name = function.name.empty()
                                                 ? core::make_function_identifier(function.key.entry.offset)
                                                 : function.name;
                    const auto name = display_qualified_name(function.namespace_id, function.namespace_name, simple_name);
                    // SQL applies category, literal name, stable ordering, and the continuation cursor before hydration.
                    const auto address_text = context_.address_string(function.key.entry);
                    auto result = object(
                                   {{"id", function.key.entity.value()},
                                    {"kind", "functions"},
                                    {"entityKind", "functions"},
                                    {"category", function.undefined ? "undefined"
                                                                     : filter == "functions"
                                                                           ? std::string{function_category}
                                                                           : "internal"},
                                    {"name", name},
                                    {"detail", function_category == "import"
                                                    ? "imported function at " + address_text
                                                    : function_category == "export" ? "exported function at " + address_text
                                                    : function.undefined ? "undefined function at " + address_text
                                                                         : "native function at " + address_text},
                                    {"lastModified", static_cast<std::int64_t>(match.last_modified_at)},
                                    {"navigation", object({{"kind", "listing"}, {"imageId", context_.image_id},
                                                           {"address", address_text}})}});
                    if (function.signature && !function.signature->comment.empty())
                        result.object()["comment"] = function.signature->comment;
                    add_result(std::move(result), {}, {}, false,
                               cursor_timestamp.has_value() && page_category == function_page_group);
                }
            }
        } else if (filter == "all" || filter == "functions") {
            throw RpcError{-32001, "Global function search requires a pinned SQLite project query"};
        }
        if (query_view && (filter == "all" || filter == "globals")) {
            core::contracts::ProjectModelSymbolTextSearchRequest request;
            request.query = indexed_query;
            request.filter = std::string{filter};
            request.category_filter = category_filter;
            const bool valid_symbol_page_category =
                page_category.empty() ||
                (filter == "all" && (page_category == "functions" || page_category == "globals")) ||
                (filter == "functions" && (page_category == "import" || page_category == "export"));
            request.page_category = valid_symbol_page_category ? page_category : std::string{};
            if (cursor_timestamp && !request.page_category.empty()) {
                request.cursor_last_modified_at = static_cast<std::uint64_t>(*cursor_timestamp);
                request.cursor_entity_id = cursor_id;
            }
            request.limit = static_cast<std::size_t>(page_size);
            const auto selected = query_view->project_model_symbol_text_search_page(request);
            if (!selected)
                throw RpcError{-32001, "Global symbol search failed: " + selected.error().message};
            for (const auto& [category, count] : selected->category_counts)
                category_counts[category] += static_cast<std::int64_t>(count);

            // Search can match any alias at an address, but generated globals publish one preferred data symbol.
            // Resolve the aliases for this bounded page in one indexed query so the displayed name follows the
            // same data-type, primary-symbol, source-priority, and stable-ID ordering as generated source.
            std::vector<core::AddressRange> global_address_ranges;
            std::set<std::string> queried_global_locations;
            for (const auto& match : selected->rows) {
                if (match.category != "global" || !match.address)
                    continue;
                const auto location = global_location_key(match.address->space.name(), match.address->offset);
                if (queried_global_locations.insert(location).second)
                    global_address_ranges.emplace_back(*match.address, *match.address);
            }
            std::vector<core::Symbol> address_symbols;
            if (!global_address_ranges.empty()) {
                const auto selected_symbols =
                    query_view->symbols_of_kind_in_address_ranges(core::SymbolKind::data, global_address_ranges);
                if (!selected_symbols)
                    throw RpcError{-32001, "Unable to resolve canonical global search names: " +
                                               selected_symbols.error().message};
                address_symbols = std::move(*selected_symbols);
            }
            std::unordered_map<std::string, const core::Symbol*> preferred_globals_by_address;
            preferred_globals_by_address.reserve(address_symbols.size());
            for (const auto& symbol : address_symbols) {
                if (!symbol.address || symbol.name.empty())
                    continue;
                const auto location = global_location_key(symbol.address->space.name(), symbol.address->offset);
                const auto [existing, inserted] = preferred_globals_by_address.try_emplace(location, &symbol);
                if (inserted)
                    continue;
                const auto* current = existing->second;
                const auto candidate_rank =
                    std::tuple{symbol.data_type.has_value(), symbol.primary, symbol.source_priority};
                const auto current_rank =
                    std::tuple{current->data_type.has_value(), current->primary, current->source_priority};
                if (candidate_rank > current_rank ||
                    (candidate_rank == current_rank && symbol.id.value() < current->id.value()))
                    existing->second = &symbol;
            }
            // Preload current namespace paths for both the search matches and the preferred address aliases.
            // The displayed alias can differ from the matched identity while remaining stable across namespace renames.
            std::vector<core::NamespaceId> namespace_ids;
            namespace_ids.reserve(selected->rows.size() + address_symbols.size());
            for (const auto& match : selected->rows)
                namespace_ids.emplace_back(match.namespace_id);
            for (const auto& symbol : address_symbols)
                if (!symbol.namespace_id.empty())
                    namespace_ids.push_back(symbol.namespace_id);
            preload_namespace_paths(namespace_ids);

            for (const auto& match : selected->rows) {
                if (match.category == "global") {
                    if (!match.address)
                        throw RpcError{-32001, "Indexed global-symbol search returned a symbol without an address"};
                    const auto address_text = context_.address_string(*match.address);
                    const auto key = global_location_key(match.address->space.name(), match.address->offset);
                    if (!indexed_global_locations.insert(key).second)
                        continue;
                    // Keep the matched identity for cursor stability, while presenting the same preferred alias as
                    // generated source and resolving its namespace by stable identity after namespace renames.
                    const auto preferred = preferred_globals_by_address.find(key);
                    const auto* display_symbol =
                        preferred == preferred_globals_by_address.end() ? nullptr : preferred->second;
                    const auto display_name =
                        display_symbol == nullptr
                            ? display_qualified_name(core::NamespaceId{match.namespace_id}, match.namespace_name,
                                                     match.name)
                            : display_qualified_name(display_symbol->namespace_id, display_symbol->namespace_name,
                                                     display_symbol->name);
                    auto result = object(
                        {{"id", match.entity_id},
                                       {"kind", "globals"},
                                       {"entityKind", "globals"},
                         {"dependencyEntityId", "global." + match.address->space.name() + "." + address_text},
                         {"name", display_name},
                                       {"detail", "global variable at " + address_text},
                                       {"lastModified", static_cast<std::int64_t>(match.last_modified_at)},
                         {"navigation",
                          object({{"kind", "listing"}, {"imageId", context_.image_id}, {"address", address_text}})}});
                    if (display_symbol != nullptr ? !display_symbol->comment.empty() : !match.comment.empty())
                        result.object()["comment"] =
                            display_symbol != nullptr ? display_symbol->comment : match.comment;
                    add_result(std::move(result), {}, {}, false);
                    continue;
                }
                const auto address = match.function_address.value_or(
                    match.address.value_or(core::Address{core::AddressSpaceId{"ram"}, 0U}));
                const bool imported = match.category == "import";
                const auto& result_entity_id = match.function_entity_id.value_or(match.entity_id);
                auto result = object({{"id", result_entity_id},
                                   {"kind", "functions"},
                                   {"entityKind", "functions"},
                                   {"category", match.category},
                                      {"name", display_qualified_name(core::NamespaceId{match.namespace_id},
                                                                      match.namespace_name, match.name)},
                                   {"detail", imported && match.function_entity_id
                                                  ? "imported function at " + context_.address_string(address)
                                                  : imported ? "external symbol" : "exported symbol"},
                                   {"lastModified", static_cast<std::int64_t>(match.last_modified_at)},
                                   {"navigation", object({{"kind", "listing"},
                                                          {"imageId", context_.image_id},
                                                             {"address", context_.address_string(address)}})}});
                if (!match.comment.empty())
                    result.object()["comment"] = match.comment;
                add_result(std::move(result), {}, {}, false);
            }
        } else if (filter == "all" || filter == "globals") {
            throw RpcError{-32001, "Global symbol search requires a pinned SQLite project query"};
        }
        if ((filter == "all" || filter == "globals") && (page_category.empty() || page_category == "globals") &&
            !lowered_query.empty()) {
            // Empty-query pages already come from the indexed canonical symbol tables. Walking the derived artifact
            // cache there would duplicate those rows and used to issue one event-history query per cached global.
            // Text searches retain artifact-only aliases, but resolve timestamps in bounded set-oriented batches.
            const auto generated_globals = context_.generated_global_symbols();
            if (generated_globals) {
                using GeneratedGlobal = recode::runtime::rpc::service::source::GeneratedGlobalSymbol;
                constexpr auto timestamp_batch_limit =
                    core::contracts::maximum_entity_last_modified_batch_size;
                const auto candidate_ordinals = generated_globals->search_candidates(lowered_query);
                span.attribute("recode.search.generated_global_cache.search_index_complete",
                               generated_globals->search_index_complete);
                if (!candidate_ordinals) {
                    // A too-large retained cache cannot be searched within this RPC's explicit candidate budget.
                    // Keep canonical SQLite results, and surface that the optional artifact-derived source is partial.
                    missing_source = true;
                    span.attribute("recode.search.generated_global_cache.candidate_budget_exceeded", true);
                }
                std::vector<const GeneratedGlobal*> pending_globals;
                pending_globals.reserve(timestamp_batch_limit);
                const auto flush_generated_globals = [&] {
                    if (pending_globals.empty()) {
                        pending_globals.clear();
                        return;
                    }
                    std::vector<core::NamespaceId> namespace_ids;
                    namespace_ids.reserve(pending_globals.size());
                    for (const auto* global : pending_globals)
                        namespace_ids.push_back(global->namespace_id);
                    preload_namespace_paths(namespace_ids);
                    std::erase_if(pending_globals, [&](const GeneratedGlobal* global) {
                        return !query_matches(display_qualified_name(global->namespace_id, global->namespace_name,
                                                                     global->name));
                    });
                    if (pending_globals.empty())
                        return;
                    std::vector<std::string> entity_ids;
                    entity_ids.reserve(pending_globals.size());
                    for (const auto* global : pending_globals)
                        entity_ids.push_back(global->id);

                    std::vector<std::uint64_t> timestamps(pending_globals.size(), 0U);
                    ++generated_global_timestamp_batch_count;
                    const auto selected_timestamps = query_view->last_modified_at_batch(entity_ids, "symbol");
                    if (selected_timestamps) {
                        timestamps = std::move(*selected_timestamps);
                    } else {
                        // Derived globals remain searchable even if optional history timestamps are unavailable.
                        telemetry::log(telemetry::Severity::warning, "search",
                                       "Generated global timestamps could not be loaded as a batch",
                                       std::array{telemetry::Field{"recode.error.category",
                                                                   std::string{"generated_global_timestamps"}},
                                                  telemetry::Field{"recode.search.generated_global.batch_size",
                                                                   static_cast<std::int64_t>(pending_globals.size())}});
                    }

                    for (std::size_t index{}; index < pending_globals.size(); ++index) {
                        const auto& global = *pending_globals[index];
                        const auto address_text =
                            context_.address_string(core::Address{core::AddressSpaceId{global.space}, global.address});
                        const auto display_name =
                            display_qualified_name(global.namespace_id, global.namespace_name, global.name);
                        auto result = object({{"id", global.id},
                                           {"kind", "globals"},
                                           {"entityKind", "globals"},
                                           {"dependencyEntityId", "global." + global.space + "." + address_text},
                                              {"name", display_name},
                                           {"detail", "global variable at " + address_text},
                                           {"lastModified", static_cast<std::int64_t>(timestamps[index])},
                                           {"navigation", object({{"kind", "listing"},
                                                                  {"imageId", context_.image_id},
                                                                     {"address", address_text}})}});
                        add_result(std::move(result), {}, {}, false, false, true);
                    }
                    pending_globals.clear();
                };

                // The snapshot's bounded n-gram postings select only candidate identities. Keep every timestamp
                // request under the query contract's 500-identity cap while reusing the pinned SQLite snapshot.
                if (candidate_ordinals) {
                    for (const auto ordinal : *candidate_ordinals) {
                        const auto* global = generated_globals->symbol(ordinal);
                        if (global == nullptr)
                            continue;
                        ++generated_global_cache_scan_count;
                        if (generated_globals->text(ordinal).find(lowered_query) == std::string_view::npos)
                            continue;
                        const auto key = global_location_key(global->space, global->address);
                        if (!indexed_global_locations.insert(key).second)
                            continue;
                        ++generated_global_cache_match_count;
                        pending_globals.push_back(global);
                        if (pending_globals.size() == timestamp_batch_limit)
                            flush_generated_globals();
                    }
                }
                flush_generated_globals();
            }
        }
        if (filter == "all" || filter == "bookmarks") {
            if (context_.search_bookmarks) {
                const auto [matched_count, bookmark_page] = context_.search_bookmarks(
                    lowered_query, cursor_timestamp ? std::optional<std::uint64_t>{
                        static_cast<std::uint64_t>(*cursor_timestamp)} : std::nullopt,
                    cursor_id, static_cast<std::size_t>(page_size));
                category_counts["bookmarks"] = matched_count;
                for (const auto& bookmark : bookmark_page) {
                    const auto* bookmark_name = bookmark.find("name");
                    const auto& name = bookmark_name != nullptr && bookmark_name->is_string()
                                           ? bookmark_name->string()
                                           : bookmark.at("id").string();
                    add_result(object({{"id", bookmark.at("id")},
                                       {"kind", "bookmarks"},
                                       {"entityKind", "bookmarks"},
                                       {"name", name},
                                       {"detail", bookmark.at("address")},
                                       {"comment", bookmark.at("comment")},
                                       {"lastModified", bookmark.at("lastModified")},
                                       {"navigation", object({{"kind", "listing"},
                                                              {"imageId", context_.image_id},
                                                              {"address", bookmark.at("address")}})}}), {}, {}, false);
                }
            } else for (const auto& bookmark : context_.bookmarks) {
                    const auto* bookmark_name = bookmark.find("name");
                    const auto& name = bookmark_name != nullptr && bookmark_name->is_string()
                                           ? bookmark_name->string()
                                           : bookmark.at("id").string();
                    if (!lowered_query.empty() &&
                        !query_matches(bookmark.at("id").string() + " " + name + " " +
                                       bookmark.at("comment").string() + " " + bookmark.at("address").string()))
                        continue;
                    add_result(object({{"id", bookmark.at("id")},
                                       {"kind", "bookmarks"},
                                       {"entityKind", "bookmarks"},
                                       {"name", name},
                                       {"detail", bookmark.at("address")},
                                       {"comment", bookmark.at("comment")},
                                       {"lastModified", bookmark.at("lastModified")},
                                       {"navigation", object({{"kind", "listing"},
                                                              {"imageId", context_.image_id},
                                                              {"address", bookmark.at("address")}})}}));
            }
        }
        if (filter == "all" || filter == "breakpoints") {
                for (const auto& breakpoint : context_.breakpoints) {
                    if (!lowered_query.empty() &&
                        !query_matches(breakpoint.at("name").string() + " " + breakpoint.at("id").string() + " " +
                                       breakpoint.at("entryId").string() + " " + breakpoint.at("address").string()))
                        continue;
                    add_result(object({{"id", breakpoint.at("id")},
                                       {"kind", "breakpoints"},
                                       {"entityKind", "breakpoints"},
                                       {"name", breakpoint.at("name")},
                                       {"detail", breakpoint.at("address")},
                                       {"lastModified", breakpoint.at("lastModified")},
                                       {"navigation", object({{"kind", "listing"},
                                                              {"imageId", context_.image_id},
                                                              {"address", breakpoint.at("address")}})}}));
                }
                // Live memory watchpoints are session-owned rather than PE-owned, so enumerate them on demand.
                try {
                    const auto sessions = context_.live_sessions();
                    for (const auto& session : sessions.array()) {
                        if (session.at("kind").string() != "live")
                            continue;
                        const auto session_id = session.at("sessionId").string();
                        const auto watchpoints = context_.live_watchpoints(session_id);
                        for (const auto& watchpoint : watchpoints.array()) {
                            const auto id =
                                "watchpoint." + session_id + "." + std::to_string(watchpoint.at("id").integer());
                            const auto name = watchpoint.at("name").string();
                            const auto address = watchpoint.at("address").string();
                            const auto detail = watchpoint.at("access").string() + " " +
                                                std::to_string(watchpoint.at("size").integer()) + " byte(s) at " +
                                                address;
                            if (!lowered_query.empty() &&
                                !query_matches(name + " " + id + " " + address + " " + detail))
                                continue;
                            add_result(object({{"id", id},
                                               {"kind", "breakpoints"},
                                               {"entityKind", "breakpoints"},
                                               {"name", name},
                                               {"detail", detail},
                                               {"lastModified", std::int64_t{0}},
                                               {"navigation", object({{"kind", "listing"},
                                                                      {"imageId", context_.image_id},
                                                                      {"address", address}})}}));
                        }
                    }
                } catch (const std::exception& error) {
                    missing_source = true;
                    telemetry::log(telemetry::Severity::warning, "search",
                                   "Live watchpoints could not be included in global search",
                                   std::array{telemetry::Field{"recode.error.category", std::string{"watchpoint_source"}},
                                              telemetry::Field{"recode.error.message",
                                                               std::string{error.what()}.substr(0U, 256U)}});
                }
        }
        if ((filter == "all" || filter == "namespaces") && !type_picker) {
            if (!query_view)
                throw RpcError{-32001, "Global namespace search requires a pinned SQLite project query"};
            core::contracts::ProjectModelNamespaceTextSearchRequest request;
            request.query = indexed_query;
            request.limit = static_cast<std::size_t>(page_size);
            if (cursor_timestamp && page_category == "namespaces")
                request.cursor_namespace_id = cursor_id;
            const auto selected = query_view->project_model_namespace_text_search_page(request);
            if (!selected)
                throw RpcError{-32001, "Global namespace search failed: " + selected.error().message};
            category_counts["namespaces"] += static_cast<std::int64_t>(selected->total_count);
            for (const auto& match : selected->rows) {
                const auto namespace_id = match.namespace_id.value();
                add_result(object({{"id", namespace_id},
                                   {"kind", "namespaces"},
                                   {"entityKind", "namespaces"},
                                   {"name", match.current_path},
                                   {"detail", "child namespace"},
                                   {"lastModified", std::int64_t{0}},
                                   {"navigation", object({{"kind", "namespace"},
                                                          {"namespaceId", namespace_id}})}}),
                           {}, {}, false, true);
            }
        }

        const auto type_category = [](core::DataTypeKind kind) -> std::string_view {
            switch (kind) {
                case core::DataTypeKind::pointer:
                    return "pointer";
                case core::DataTypeKind::array:
                    return "array";
                case core::DataTypeKind::structure:
                    return "struct";
                case core::DataTypeKind::union_type:
                    return "union";
                case core::DataTypeKind::enumeration:
                    return "enum";
                case core::DataTypeKind::typedef_type:
                    return "typedef";
                case core::DataTypeKind::function_definition:
                    return "function-signature";
                default:
                    return "primitive";
            }
        };
        if (filter == "all" || filter == "types" || filter == "fields") {
            if (!query_view)
                throw RpcError{-32001, "Global type search requires a pinned SQLite project query"};
            core::contracts::ProjectModelTypeTextSearchRequest request;
            request.query = indexed_query;
            request.filter = std::string{filter};
            request.category_filter = category_filter;
            request.type_candidates_only = type_picker;
            const bool valid_type_page_category =
                page_category.empty() ||
                (filter == "all" && (page_category == "types" || page_category == "fields")) ||
                (filter == "types" && is_type_category(page_category));
            request.page_category = valid_type_page_category ? page_category : std::string{};
            if (cursor_timestamp && !request.page_category.empty()) {
                request.cursor_last_modified_at = static_cast<std::uint64_t>(*cursor_timestamp);
                request.cursor_entity_id = cursor_id;
            }
            request.limit = static_cast<std::size_t>(page_size);
            auto selected = query_view->project_model_type_text_search_page(request);
            if (selected) {
                for (const auto& [category, count] : selected->category_counts)
                    category_counts[category] += static_cast<std::int64_t>(count);

                std::vector<core::NamespaceId> namespace_ids;
                namespace_ids.reserve(selected->types.size());
                for (const auto& type : selected->types)
                    namespace_ids.push_back(type.namespace_id);
                preload_namespace_paths(namespace_ids);

                std::unordered_map<std::string_view, const core::DataTypeDescriptor*> types_by_id;
                types_by_id.reserve(selected->types.size());
                for (const auto& type : selected->types)
                    types_by_id.emplace(type.id, &type);
                std::unordered_map<std::string, std::optional<core::DataTypeDescriptor>> fetched_types;
                const auto find_type = [&](std::string_view id) -> const core::DataTypeDescriptor* {
                    if (const auto cached = types_by_id.find(id); cached != types_by_id.end())
                        return cached->second;
                    const auto [type, inserted] = fetched_types.try_emplace(std::string{id});
                    if (inserted) {
                        type->second = query_view->data_type(id);
                        if (type->second) {
                            const std::array<core::NamespaceId, 1U> namespace_ids{type->second->namespace_id};
                            preload_namespace_paths(namespace_ids);
                        }
                    }
                    return type->second ? &*type->second : nullptr;
                };
                const auto render_type_name = [&](const auto& self, std::string_view id,
                                                  std::set<std::string_view>& active) ->
                    std::pair<std::string, core::DataTypeKind> {
                    const auto* type = find_type(id);
                    if (type == nullptr)
                        return {std::string{id}, core::DataTypeKind::unknown};
                    const auto qualified_name = [&display_qualified_name, type] {
                        return display_qualified_name(type->namespace_id, type->namespace_name, type->name);
                    };
                    if (!active.emplace(type->id).second)
                        return {qualified_name(), type->kind};
                    std::pair<std::string, core::DataTypeKind> rendered;
                    if (type->kind == core::DataTypeKind::pointer) {
                        const auto target = self(self, type->element_type, active);
                        rendered = {target.second == core::DataTypeKind::array ? "(" + target.first + ")*"
                                                                                : target.first + "*",
                                    type->kind};
                    } else if (type->kind == core::DataTypeKind::array) {
                        const auto element = self(self, type->element_type, active);
                        const auto suffix = "[" + std::to_string(type->element_count) + "]";
                        rendered = {element.second == core::DataTypeKind::pointer
                                        ? "(" + element.first + ")" + suffix
                                        : element.first + suffix,
                                    type->kind};
                    } else {
                        rendered = {qualified_name(), type->kind};
                    }
                    active.erase(type->id);
                    return rendered;
                };
                const auto field_type_name = [&](std::string_view id) {
                    std::set<std::string_view> active;
                    return render_type_name(render_type_name, id, active).first;
                };

                for (const auto& match : selected->matches) {
                    const auto parent = types_by_id.find(match.type_id);
                    if (parent == types_by_id.end())
                        throw RpcError{-32001, "Indexed type search returned a missing parent descriptor"};
                    const auto& type = *parent->second;
                    const auto relative_path = match.relative_path;
                    if (match.category == "field") {
                        const auto field = std::ranges::find(type.fields, match.entity_id, &core::DataTypeField::id);
                        if (field == type.fields.end())
                            throw RpcError{-32001, "Indexed type search returned a missing field descriptor"};
                        const auto parent_name = display_qualified_name(type.namespace_id, type.namespace_name,
                                                                         type.name);
                        const auto detail = parent_name + "." + field->name + " : " + field_type_name(field->type_id);
                        auto result = object({{"id", field->id},
                                           {"kind", "fields"},
                                           {"entityKind", "fields"},
                                           {"category", "field"},
                                           {"name", field->name},
                                           {"detail", detail},
                                              {"parentName", parent_name},
                                              {"lastModified", static_cast<std::int64_t>(match.last_modified_at)}});
                        if (!field->comment.empty())
                            result.object()["comment"] = field->comment;
                        add_result(std::move(result), relative_path, "field", false);
                    } else {
                        const auto detail = relative_path + " | " + std::to_string(type.size) + " B | " +
                                            std::to_string(type.fields.size()) + " fields";
                        auto result = object({{"id", type.id},
                                           {"kind", "types"},
                                           {"entityKind", "types"},
                                           {"category", std::string{type_category(type.kind)}},
                                              {"name", display_qualified_name(type.namespace_id, type.namespace_name,
                                                                               type.name)},
                                           {"detail", detail},
                                              {"lastModified", static_cast<std::int64_t>(match.last_modified_at)}});
                        if (type_picker &&
                            (type.kind == core::DataTypeKind::pointer || type.kind == core::DataTypeKind::array)) {
                            result.object()["elementTypeId"] = type.element_type;
                            if (type.kind == core::DataTypeKind::array)
                                result.object()["elementCount"] = static_cast<std::int64_t>(type.element_count);
                        }
                        if (!type.comment.empty())
                            result.object()["comment"] = type.comment;
                        add_result(std::move(result), relative_path, "type", false);
                    }
                }
            } else {
                throw RpcError{-32001, "Global type search failed: " + selected.error().message};
            }
        }
        if (filter == "all" || filter == "strings") {
            if (!query_view)
                throw RpcError{-32001, "Global string search requires a pinned SQLite project query"};
            core::contracts::ProjectModelStringTextSearchRequest request;
            request.query = query;
            request.limit = static_cast<std::size_t>(page_size);
            // A continuation token belongs to one visible group; ignore it while SQL gathers the other All groups.
            if (cursor_timestamp && page_category == "strings") {
                request.cursor_last_modified_at = static_cast<std::uint64_t>(*cursor_timestamp);
                request.cursor_entity_id = cursor_id;
            }
            auto selected = query_view->project_model_string_text_search_page(request);
            if (!selected)
                throw RpcError{-32001, "Global string search failed: " + selected.error().message};
            category_counts["strings"] += static_cast<std::int64_t>(selected->total_count);
            for (const auto& match : selected->matches) {
                const core::Address address{core::AddressSpaceId{match.address_space}, match.address};
                const auto address_text = context_.address_string(address);
                add_result(object({{"id", match.entity_id},
                                   {"kind", "strings"},
                                   {"entityKind", "strings"},
                                   {"name", match.name},
                                   {"detail", "string at " + address_text},
                                   {"lastModified", static_cast<std::int64_t>(match.last_modified_at)},
                                   {"navigation", object({{"kind", "listing"},
                                                          {"imageId", context_.image_id},
                                                          {"address", address_text}})}}),
                           {}, {}, false);
            }
        }
        // Candidate overlays may contain thousands of matching declarations. Their timestamps are cheap indexed
        // batches, but decoding every matching Symbol event just to recover optional comments made large searches
        // scale with all matches and added a full event-history read per 500 rows. Hydrate comments only for the
        // overlay entries that survived the bounded result-page ranking.
        std::vector<std::string> selected_overlay_ids;
        for (const auto& [bucket, page] : pages) {
            static_cast<void>(bucket);
            for (const auto& candidate : page)
                if (candidate.generated_global_overlay)
                    selected_overlay_ids.push_back(candidate.result.at("id").string());
        }
        if (!selected_overlay_ids.empty() && query_view) {
            span.attribute("recode.search.generated_global_cache.comment_identity_count",
                           static_cast<std::int64_t>(selected_overlay_ids.size()));
            const auto selected_symbols = query_view->symbols_by_identity_checked(selected_overlay_ids);
            if (selected_symbols) {
                for (const auto& symbol : *selected_symbols) {
                    if (symbol.comment.empty())
                        continue;
                    for (auto& [bucket, page] : pages) {
                        static_cast<void>(bucket);
                        for (auto& candidate : page)
                            if (candidate.generated_global_overlay &&
                                candidate.result.at("id").string() == symbol.id.value())
                                candidate.result.object()["comment"] = symbol.comment;
                    }
                }
            } else {
                telemetry::log(telemetry::Severity::warning, "search",
                               "Selected generated global comments could not be loaded as a bounded batch",
                               std::array{telemetry::Field{"recode.error.category",
                                                           std::string{"generated_global_comments"}},
                                          telemetry::Field{"recode.search.generated_global.batch_size",
                                                           static_cast<std::int64_t>(selected_overlay_ids.size())}});
            }
        }

        for (auto& [bucket, page] : pages) {
            static_cast<void>(bucket);
            for (auto& candidate : page) {
                if (!candidate.source_kind.empty())
                    candidate.result.object()["navigation"] = source_navigation(
                        candidate.source_path, candidate.result.at("id").string(), candidate.source_kind);
                results.emplace_back(std::move(candidate.result));
            }
        }
        std::ranges::stable_sort(results, [](const auto& left, const auto& right) {
            const auto left_time = left.at("lastModified").integer();
            const auto right_time = right.at("lastModified").integer();
            if (left_time != right_time)
                return left_time > right_time;
            const auto& left_kind = left.at("kind").string();
            const auto& right_kind = right.at("kind").string();
            if (left_kind != right_kind)
                return left_kind < right_kind;
            if (left_kind == "namespaces") {
                const auto& left_name = left.at("name").string();
                const auto& right_name = right.at("name").string();
                if (left_name != right_name)
                    return left_name < right_name;
            }
            return left.at("id").string() < right.at("id").string();
        });
        auto serialized_category_counts = object({});
        std::int64_t total_count{};
        if (category_filter == "all") {
            for (const auto& [category, count] : category_counts) {
                serialized_category_counts.object()[category] = count;
                total_count += count;
            }
        } else {
            for (const auto& [category, count] : category_counts)
                serialized_category_counts.object()[category] = count;
            if (const auto count = category_counts.find(category_filter); count != category_counts.end())
                total_count = count->second;
        }
        for (const auto& [category, count] : category_counts)
            span.attribute("recode.search.category." + category + ".matched_count", count);
        span.attribute("recode.search.watchpoint_source_available", !missing_source);
        span.attribute("recode.search.scan_complete", !missing_source);
        span.attribute("recode.search.generated_global_cache.scan_count",
                       static_cast<std::int64_t>(generated_global_cache_scan_count));
        span.attribute("recode.search.generated_global_cache.match_count",
                       static_cast<std::int64_t>(generated_global_cache_match_count));
        span.attribute("recode.search.generated_global_cache.timestamp_batch_count",
                       static_cast<std::int64_t>(generated_global_timestamp_batch_count));
        if (missing_source)
            span.result("missing_source");
        return object({{"requestId", request_id},
                       {"results", std::move(results)},
                       {"isComplete", true},
                       {"totalCount", total_count},
                       {"categoryCounts", std::move(serialized_category_counts)}});
    }

    /// Rejects deletion of immutable native analysis facts.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue search_delete(const JsonValue& params) {
        const auto id = required_string(params, "id");
        const auto kind = required_string(params, "kind");
        if (kind == "bookmarks") {
            if (context_.remove_bookmark) {
                if (!context_.remove_bookmark(id))
                    throw RpcError{-32602, "Unknown bookmark"};
                return object({{"deletedId", id}});
            }
            const auto iterator = std::ranges::find(context_.bookmarks, id,
                                                    [](const auto& bookmark) { return bookmark.at("id").string(); });
            if (iterator == context_.bookmarks.end())
                throw RpcError{-32602, "Unknown bookmark"};
            context_.bookmarks.erase(iterator);
            return object({{"deletedId", id}});
        }
        if (kind == "breakpoints") {
            const auto iterator = std::ranges::find(
                context_.breakpoints, id, [](const auto& breakpoint) { return breakpoint.at("id").string(); });
            if (iterator == context_.breakpoints.end()) {
                constexpr std::string_view prefix{"watchpoint."};
                const auto separator = id.rfind('.');
                if (!id.starts_with(prefix) || separator == std::string::npos || separator <= prefix.size())
                    throw RpcError{-32602, "Unknown breakpoint"};
                const auto session_id = id.substr(prefix.size(), separator - prefix.size());
                std::uint64_t watchpoint_id{};
                const auto id_text = std::string_view{id}.substr(separator + 1U);
                const auto [end, error] =
                    std::from_chars(id_text.data(), id_text.data() + id_text.size(), watchpoint_id);
                if (error != std::errc{} || end != id_text.data() + id_text.size())
                    throw RpcError{-32602, "Unknown breakpoint"};
                context_.remove_watchpoint(session_id, watchpoint_id);
                return object({{"deletedId", id}});
            }
            const auto address = iterator->at("address").string();
            context_.breakpoints.erase(iterator);
            context_.synchronize_listing_address(address, false);
            return object({{"deletedId", id}});
        }
        throw RpcError{-32001, "Native analysis entities cannot be deleted through this runtime"};
    }

    /// Returns exact generated source ranges for one stable entity and marks declaration locations.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue symbol_references(const JsonValue& params) const {
        telemetry::Span span{"rpc.symbol.references", telemetry::current_operation_id(), telemetry::SpanKind::server,
                             "search"};
        const auto symbol_id = required_string(params, "symbolId");
        if (!context_.query) {
            span.result("no_project");
            throw RpcError{-32001, "No project is open"};
        }
        // Function references can be resolved from the target's reverse-reference index. Avoid building type/global
        // catalogs or walking every function and generated artifact for this common CodeLens operation.
        const auto function_lookup = context_.query->function_by_identity(symbol_id);
        if (!function_lookup)
            throw RpcError{-32001, "Unable to resolve function identity: " + function_lookup.error().message};
        if (*function_lookup) {
            const auto& target_function = **function_lookup;
            const auto root = std::filesystem::path(context_.project_root) / "recode";
            JsonValue::Array references;
            std::set<std::tuple<std::string, std::int64_t, std::int64_t, std::int64_t, std::int64_t>> seen_ranges;
            std::set<std::string, std::less<>> visited_function_ids;
            std::size_t incoming_reference_count{};
            std::size_t caller_function_count{};
            std::size_t function_artifact_count{};
            std::size_t function_header_map_count{};
            telemetry::Span function_documents_span{"rpc.symbol.references.function_documents",
                                                    telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                                    "search"};

            const auto append_function_references = [&](std::string_view document_path, std::string_view kind,
                                                        const JsonValue::Array& entries) {
                for (const auto& entry : entries) {
                    if (entry.at("entityType").string() != "function" ||
                        entry.at("entityId").string() != symbol_id)
                        continue;
                    const auto& range = entry.at("range");
                    const auto name = entry.at("name").string();
                    const auto* edit_target = entry.find("editTarget");
                    const bool prototype = edit_target != nullptr && edit_target->string() == "prototype";
                    if (prototype &&
                        (range.at("startLine").integer() != range.at("endLine").integer() ||
                         range.at("endCharacter").integer() - range.at("startCharacter").integer() !=
                             static_cast<std::int64_t>(name.size())))
                        continue;
                    const auto path = std::string{document_path};
                    const auto key = std::tuple{path, range.at("startLine").integer(),
                                                range.at("startCharacter").integer(),
                                                range.at("endLine").integer(), range.at("endCharacter").integer()};
                    if (!seen_ranges.insert(key).second)
                        continue;
                    references.push_back(object({{"documentPath", path},
                                                 {"range", range},
                                                 {"entityType", "function"},
                                                 {"entityId", symbol_id},
                                                 {"name", name},
                                                 {"isDeclaration", prototype || kind == "function-header"}}));
                }
            };

            const auto process_function = [&](const core::FunctionSnapshot& function) {
                const auto& function_id = function.key.entity.value();
                if (!visited_function_ids.emplace(function_id).second)
                    return;
                ++caller_function_count;
                const bool is_target_function = function_id == symbol_id;
                // Reference browsing is observational. Inspect files already published by the queue; do not enqueue
                // missing caller artifacts or make Go to References block on decompilation. The selected function's
                // declaration is different: its indexed header may be durably published just before the process-local
                // materialized-ID cache is updated, so resolve that one header from its durable artifact/signature.
                if ((!is_target_function &&
                     (!context_.function_source_materialized || !context_.function_source_materialized(function_id))) ||
                    !context_.generated_function_artifact)
                    return;
                const auto artifact = context_.generated_function_artifact(function);
                if (!artifact && !is_target_function)
                    return;
                if (artifact) {
                    ++function_artifact_count;
                    const auto source_path =
                        (root / function_source_relative_path(function, core::GeneratedSourceEntityRole::definition))
                            .generic_string();
                    append_function_references(source_path, "function-source", artifact->entries);
                }

                if (!is_target_function || !context_.generated_function_source_map)
                    return;
                const auto header_path =
                    (root / function_source_relative_path(function, core::GeneratedSourceEntityRole::declaration))
                        .generic_string();
                std::error_code header_status_error;
                if (!std::filesystem::is_regular_file(header_path, header_status_error) || header_status_error)
                    return;
                auto declaration_artifact = artifact;
                if (!declaration_artifact) {
                    if (!function.signature)
                        return;
                    auto signature_artifact = std::make_shared<source::GeneratedFunctionArtifact>();
                    signature_artifact->signature = function.signature;
                    declaration_artifact = std::move(signature_artifact);
                    function_documents_span.attribute("recode.rpc.symbol_references.header_signature_fallback", true);
                }
                const auto header_map =
                    context_.generated_function_source_map(function, header_path, declaration_artifact);
                ++function_header_map_count;
                append_function_references(header_path, "function-header", header_map.at("entries").array());
            };

            process_function(target_function);
            constexpr std::size_t reference_page_size{core::contracts::maximum_listing_query_page_size};
            constexpr std::size_t owner_batch_size{core::contracts::maximum_listing_query_page_size};
            std::size_t reference_offset{};
            std::size_t reference_total{};
            bool first_page{true};
            while (first_page || reference_offset < reference_total) {
                first_page = false;
                const auto page = context_.query->references_to_page_checked(
                    target_function.key.entry, reference_offset, reference_page_size);
                if (!page)
                    throw RpcError{-32001, "Unable to read function references: " + page.error().message};
                reference_total = page->total_count;
                incoming_reference_count += page->references.size();
                if (page->references.empty())
                    break;

                // Keep only one bounded address page and one bounded owner page live at a time. Distinct source
                // addresses avoid resolving several operand references from the same instruction repeatedly.
                std::vector<core::Address> source_addresses;
                source_addresses.reserve(page->references.size());
                std::set<std::pair<std::string, std::uint64_t>> unique_addresses;
                for (const auto& reference : page->references) {
                    if (reference.source.space != target_function.key.entry.space)
                        continue;
                    if (unique_addresses.emplace(reference.source.space.name(), reference.source.offset).second)
                        source_addresses.push_back(reference.source);
                }
                for (std::size_t address_offset{}; address_offset < source_addresses.size();
                     address_offset += owner_batch_size) {
                    const auto batch_count = std::min(owner_batch_size, source_addresses.size() - address_offset);
                    const auto owners = context_.query->function_candidates_containing_batch(
                        std::span<const core::Address>{source_addresses}.subspan(address_offset, batch_count));
                    if (!owners)
                        throw RpcError{-32001, "Unable to resolve function reference owners: " + owners.error().message};
                    for (const auto& owner : *owners)
                        process_function(owner.function);
                }
                reference_offset += page->references.size();
            }

            function_documents_span.attribute("recode.rpc.symbol_references.function_count",
                                              static_cast<std::int64_t>(caller_function_count));
            function_documents_span.attribute("recode.rpc.symbol_references.function_artifact_count",
                                              static_cast<std::int64_t>(function_artifact_count));
            function_documents_span.attribute("recode.rpc.symbol_references.function_header_map_count",
                                              static_cast<std::int64_t>(function_header_map_count));
            function_documents_span.attribute("recode.rpc.symbol_references.incoming_reference_count",
                                              static_cast<std::int64_t>(incoming_reference_count));
            function_documents_span.result("indexed_function_candidates");
            span.attribute("recode.rpc.symbol_references.reference_count", static_cast<std::int64_t>(references.size()));
            span.attribute("recode.rpc.symbol_references.function_target_count", std::int64_t{1});
            span.result("ok");
            return references;
        }
        const auto indexed_symbol = context_.query->symbol_by_identity(symbol_id);
        const bool indexed_global = indexed_symbol &&
                                    (indexed_symbol->kind == core::SymbolKind::data ||
                                     indexed_symbol->kind == core::SymbolKind::label);
        const bool generated_global = context_.is_generated_global_symbol(symbol_id);
        if (indexed_global || generated_global) {
            // A global reference query needs its assigned declaration and any already materialized function bodies.
            // The generic ownership index is consulted
            // only for files that actually contain declarations relevant to the requested identity below.
            telemetry::Span function_documents_span{"rpc.symbol.references.function_documents",
                                                    telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                                    "search"};
            function_documents_span.attribute("recode.rpc.symbol_references.function_count",
                                              static_cast<std::int64_t>(context_.functions.size()));
            std::size_t function_artifact_count{};
            std::size_t incoming_reference_count{};
            std::size_t indexed_reference_count{};
            std::size_t caller_function_count{};
            JsonValue::Array references;
            std::set<std::tuple<std::string, std::int64_t, std::int64_t, std::int64_t, std::int64_t>> seen_ranges;
            std::set<std::string, std::less<>> visited_function_ids;
            const auto [relative_path, global_map] =
                context_.generated_global_reference_map(symbol_id, context_.query);
            const auto global_path = (std::filesystem::path{context_.project_root} / "recode" / relative_path)
                                         .generic_string();
            const auto append_global_entries = [&](std::string_view document_path, const JsonValue::Array& entries,
                                                   bool declaration) {
                for (const auto& entry : entries) {
                    const auto* edit_target = entry.find("editTarget");
                    if (entry.at("entityType").string() != "global" ||
                        entry.at("entityId").string() != symbol_id ||
                        (declaration && (edit_target == nullptr || edit_target->string() != "name")) ||
                        (!declaration && edit_target != nullptr && edit_target->string() != "name" &&
                         edit_target->string() != "reference"))
                        continue;
                    const auto& range = entry.at("range");
                    const auto path = std::string{document_path};
                    const auto key = std::tuple{path, range.at("startLine").integer(),
                                                range.at("startCharacter").integer(),
                                                range.at("endLine").integer(), range.at("endCharacter").integer()};
                    if (!seen_ranges.insert(key).second)
                        continue;
                    references.push_back(object({{"documentPath", path},
                                                 {"range", range},
                                                 {"entityType", "global"},
                                                 {"entityId", symbol_id},
                                                 {"name", entry.at("name")},
                                                 {"isDeclaration", declaration}}));
                }
            };
            append_global_entries(global_path, global_map.at("entries").array(), true);

            // Keep the already-loaded bounded working set as a cheap cache of candidate functions, then use the
            // indexed reverse-reference projection to discover callers anywhere in a large project. Restricting the
            // search to context_.functions alone silently misses uses outside the first loaded function page.
            const auto process_function = [&](const core::FunctionSnapshot& function) {
                const auto& function_id = function.key.entity.value();
                if (!visited_function_ids.emplace(function_id).second)
                    return;
                ++caller_function_count;
                if (!context_.function_source_materialized || !context_.function_source_materialized(function_id) ||
                    !context_.generated_function_artifact)
                    return;
                const auto artifact = context_.generated_function_artifact(function);
                if (!artifact)
                    return;
                ++function_artifact_count;
                const auto source_path =
                    (std::filesystem::path{context_.project_root} / "recode" /
                     function_source_relative_path(function, core::GeneratedSourceEntityRole::definition))
                        .generic_string();
                const auto reference_count_before = references.size();
                append_global_entries(source_path, artifact->entries, false);
                incoming_reference_count += references.size() - reference_count_before;
            };
            for (const auto& function : context_.functions)
                process_function(function);

            std::optional<core::Address> global_address;
            if (indexed_symbol && indexed_symbol->address)
                global_address = indexed_symbol->address;
            if (!global_address && context_.generated_global_symbols) {
                const auto globals = context_.generated_global_symbols();
                if (globals) {
                    const auto found = globals->symbols.find(std::string{symbol_id});
                    if (found != globals->symbols.end())
                        global_address = core::Address{core::AddressSpaceId{found->second.space},
                                                       found->second.address};
                }
            }
            if (global_address) {
                constexpr std::size_t reference_page_size{core::contracts::maximum_listing_query_page_size};
                constexpr std::size_t owner_batch_size{core::contracts::maximum_listing_query_page_size};
                std::size_t reference_offset{};
                std::size_t reference_total{};
                bool first_page{true};
                while (first_page || reference_offset < reference_total) {
                    first_page = false;
                    const auto page =
                        context_.query->references_to_page_checked(*global_address, reference_offset,
                                                                   reference_page_size);
                    if (!page)
                        throw RpcError{-32001, "Unable to read global references: " + page.error().message};
                    reference_total = page->total_count;
                    indexed_reference_count += page->references.size();
                    if (page->references.empty())
                        break;

                    std::vector<core::Address> source_addresses;
                    source_addresses.reserve(page->references.size());
                    std::set<std::pair<std::string, std::uint64_t>> unique_addresses;
                    for (const auto& reference : page->references) {
                        if (unique_addresses.emplace(reference.source.space.name(), reference.source.offset).second)
                            source_addresses.push_back(reference.source);
                    }
                    for (std::size_t address_offset{}; address_offset < source_addresses.size();
                         address_offset += owner_batch_size) {
                        const auto batch_count = std::min(owner_batch_size, source_addresses.size() - address_offset);
                        const auto owners = context_.query->function_candidates_containing_batch(
                            std::span<const core::Address>{source_addresses}.subspan(address_offset, batch_count));
                        if (!owners)
                            throw RpcError{-32001,
                                           "Unable to resolve global reference owners: " + owners.error().message};
                        for (const auto& owner : *owners)
                            process_function(owner.function);
                    }
                    reference_offset += page->references.size();
                }
            }
            function_documents_span.attribute("recode.rpc.symbol_references.function_artifact_count",
                                              static_cast<std::int64_t>(function_artifact_count));
            function_documents_span.attribute("recode.rpc.symbol_references.caller_function_count",
                                              static_cast<std::int64_t>(caller_function_count));
            function_documents_span.attribute("recode.rpc.symbol_references.indexed_reference_count",
                                              static_cast<std::int64_t>(indexed_reference_count));
            function_documents_span.attribute("recode.rpc.symbol_references.function_header_map_count",
                                              std::int64_t{0});
            function_documents_span.attribute("recode.rpc.symbol_references.incoming_reference_count",
                                              static_cast<std::int64_t>(incoming_reference_count));
            function_documents_span.result(global_address ? "indexed_global_candidates" : "bounded_global_candidates");
            span.attribute("recode.rpc.symbol_references.reference_count", static_cast<std::int64_t>(references.size()));
            span.attribute("recode.rpc.symbol_references.type_count", std::int64_t{0});
            span.attribute("recode.rpc.symbol_references.generated_header_count", std::int64_t{0});
            span.attribute("recode.rpc.symbol_references.function_count",
                           static_cast<std::int64_t>(context_.functions.size()));
            span.result("indexed_global_identity");
            return references;
        }
        // Stable IDs may belong to canonical type children or generated locals, not only indexed code symbols.
        auto known_symbol = context_.query->symbol_by_identity(symbol_id).has_value();
        const auto data_types = context_.query->data_types();
        const auto find_type = [&data_types](std::string_view id) -> const core::DataTypeDescriptor* {
            const auto found = std::lower_bound(
                data_types.begin(), data_types.end(), id,
                [](const core::DataTypeDescriptor& type, std::string_view target) { return type.id < target; });
            return found != data_types.end() && found->id == id ? &*found : nullptr;
        };
        const auto contains_identity = [symbol_id](const core::DataTypeDescriptor& type) {
            return type.id == symbol_id ||
                   std::ranges::any_of(type.fields, [&](const auto& field) { return field.id == symbol_id; }) ||
                   std::ranges::any_of(type.enum_values, [&](const auto& value) { return value.id == symbol_id; }) ||
                   (type.function_signature && std::ranges::any_of(type.function_signature->parameters,
                                                                    [&](const auto& parameter) {
                                                                        return parameter.id == symbol_id;
                                                                    }));
        };
        known_symbol = known_symbol || find_type(symbol_id) != nullptr;
        if (!known_symbol)
            known_symbol = std::ranges::any_of(data_types, contains_identity);
        for (const auto& function : context_.functions) {
            if (known_symbol)
                break;
            known_symbol = function.key.entity.value() == symbol_id ||
                           std::ranges::any_of(function.variables,
                                               [&](const auto& variable) { return variable.id.value() == symbol_id; });
            if (!known_symbol && function.signature)
                for (std::size_t index = 0; index < function.signature->parameters.size(); ++index)
                    if (function.key.entity.value() + ".parameter." + std::to_string(index) == symbol_id) {
                        known_symbol = true;
                        break;
                    }
        }
        // Address-derived globals are discovered from decompiler markup, not the canonical symbol index.
        known_symbol = known_symbol || context_.is_generated_global_symbol(symbol_id);
        if (!known_symbol) {
            span.result("unknown_symbol");
            throw RpcError{-32602, "Unknown symbol"};
        }
        span.attribute("recode.rpc.symbol_references.type_count", static_cast<std::int64_t>(data_types.size()));

        const auto root = std::filesystem::path(context_.project_root) / "recode";
        span.attribute("recode.rpc.symbol_references.function_count",
                       static_cast<std::int64_t>(context_.functions.size()));
        // Type maps contain declarations and incoming type references. Restrict map construction to bindings whose
        // descriptors can actually mention the requested identity; otherwise one lookup renders every type header.
        const auto resolves_to_symbol = [&](std::string_view type_id) {
            auto* referenced_type = find_type(type_id);
            for (std::size_t depth = 0; referenced_type != nullptr && depth < data_types.size(); ++depth) {
                if (referenced_type->kind != core::DataTypeKind::pointer &&
                    referenced_type->kind != core::DataTypeKind::array)
                    return referenced_type->id == symbol_id;
                referenced_type = find_type(referenced_type->element_type);
            }
            return false;
        };
        std::set<std::string, std::less<>> candidate_type_ids;
        std::set<std::string, std::less<>> declaration_type_ids;
        for (const auto& type : data_types) {
            if (type.id == symbol_id || contains_identity(type)) {
                candidate_type_ids.insert(type.id);
                declaration_type_ids.insert(type.id);
            }
            bool references_symbol = false;
            if (type.kind == core::DataTypeKind::typedef_type)
                references_symbol = resolves_to_symbol(type.element_type);
            if (!references_symbol && type.function_signature) {
                references_symbol = resolves_to_symbol(type.function_signature->return_type) ||
                                    std::ranges::any_of(type.function_signature->parameters, [&](const auto& parameter) {
                                        return resolves_to_symbol(parameter.type_id);
                                    });
            }
            if (!references_symbol)
                references_symbol = std::ranges::any_of(type.fields, [&](const auto& field) {
                    return resolves_to_symbol(field.type_id);
                });
            if (references_symbol)
                candidate_type_ids.insert(type.id);
        }
        std::set<std::string, std::less<>> candidate_type_paths;
        std::set<std::string, std::less<>> type_declaration_paths;
        std::vector<core::GeneratedSourceFileMember> candidate_members;
        candidate_members.reserve(candidate_type_ids.size());
        for (const auto& type_id : candidate_type_ids)
            candidate_members.push_back({core::GeneratedSourceEntityKind::data_type, type_id,
                                         core::GeneratedSourceEntityRole::declaration});
        constexpr auto generated_file_owner_batch_size =
            core::contracts::maximum_generated_source_member_owner_batch_size;
        for (std::size_t offset{}; offset < candidate_members.size(); offset += generated_file_owner_batch_size) {
            const auto count = std::min(generated_file_owner_batch_size, candidate_members.size() - offset);
            const auto owners = context_.query->generated_source_member_owners(
                std::span<const core::GeneratedSourceFileMember>{candidate_members}.subspan(offset, count));
            if (!owners)
                throw RpcError{-32001, "Unable to resolve generated type source files: " + owners.error().message};
            for (const auto& owner : *owners) {
                const auto path = (root / owner.relative_path).generic_string();
                candidate_type_paths.insert(path);
                if (declaration_type_ids.contains(owner.member.entity_id))
                    type_declaration_paths.insert(path);
            }
        }
        span.attribute("recode.rpc.symbol_references.generated_file_candidate_count",
                       static_cast<std::int64_t>(candidate_type_paths.size()));
        JsonValue::Array references;
        std::set<std::tuple<std::string, std::int64_t, std::int64_t, std::int64_t, std::int64_t>> seen_ranges;
        // Processes one map at a time so references do not duplicate every function's complete source map in memory.
        const auto append_document_references = [&](std::string_view document_path, std::string_view kind,
                                                    const JsonValue::Array& entries) {
            std::optional<std::tuple<std::int64_t, std::int64_t, std::int64_t, std::int64_t>>
                first_variable_declaration;
            // Generated C++ declares locals and parameters before their uses, so the earliest exact mapped token is
            // the declaration when no dedicated edit-target marker exists.
            for (const auto& entry : entries) {
                const auto entity_type = entry.at("entityType").string();
                if (entry.at("entityId").string() != symbol_id ||
                    (entity_type != "local" && entity_type != "parameter"))
                    continue;
                const auto& range = entry.at("range");
                const auto candidate = std::tuple{range.at("startLine").integer(), range.at("startCharacter").integer(),
                                                  range.at("endLine").integer(), range.at("endCharacter").integer()};
                if (!first_variable_declaration || candidate < *first_variable_declaration)
                    first_variable_declaration = candidate;
            }
            for (const auto& entry : entries) {
                const auto entity_type = entry.at("entityType").string();
                const auto entity_id = entry.at("entityId").string();
                const auto* edit_target = entry.find("editTarget");
                bool matches_entity = entity_id == symbol_id;
                bool matches_referenced_type = false;
                auto reference_entity_type = entity_type;
                auto reference_name = entry.at("name").string();
                const bool type_token = entity_type == "type" || (kind == "global-header" && edit_target != nullptr &&
                                                                  edit_target->string() == "type");
                if (type_token && (edit_target == nullptr || edit_target->string() == "type")) {
                    const auto* mapped_type_id = entry.find("typeId");
                    const auto referenced_type_id =
                        edit_target != nullptr && mapped_type_id != nullptr ? mapped_type_id->string() : entity_id;
                    const auto* referenced_type = find_type(referenced_type_id);
                    std::set<std::string> visited_type_ids;
                    while (referenced_type &&
                           (referenced_type->kind == core::DataTypeKind::pointer ||
                            referenced_type->kind == core::DataTypeKind::array) &&
                           visited_type_ids.insert(referenced_type->id).second) {
                        referenced_type = find_type(referenced_type->element_type);
                    }
                    if (referenced_type && referenced_type->id == symbol_id) {
                        matches_referenced_type = true;
                        reference_entity_type = "type";
                        reference_name = referenced_type->name;
                    }
                }
                // A global's declared type shares its stable global ID but is not a reference to the variable.
                if (kind == "global-header" && entity_type == "global" && matches_entity && edit_target != nullptr &&
                    edit_target->string() == "type")
                    matches_entity = false;
                if (!matches_entity && !matches_referenced_type)
                    continue;
                const auto& range = entry.at("range");
                // Function source maps contain both the exact function name and a larger fallback edit range.
                if (edit_target != nullptr && edit_target->string() == "prototype" &&
                    (range.at("startLine").integer() != range.at("endLine").integer() ||
                     range.at("endCharacter").integer() - range.at("startCharacter").integer() !=
                         static_cast<std::int64_t>(reference_name.size())))
                    continue;
                const bool is_declaration =
                    (edit_target != nullptr && edit_target->string() == "prototype") ||
                    (kind == "function-header" && entity_type == "parameter") ||
                    (kind == "global-header" && edit_target != nullptr && edit_target->string() == "name") ||
                    (kind == "generated-header" && type_declaration_paths.contains(document_path) &&
                     (edit_target == nullptr || edit_target->string() == "name")) ||
                    ((entity_type == "local" || entity_type == "parameter") && first_variable_declaration &&
                     *first_variable_declaration ==
                         std::tuple{range.at("startLine").integer(), range.at("startCharacter").integer(),
                                    range.at("endLine").integer(), range.at("endCharacter").integer()});
                const auto path = std::string{document_path};
                const auto key = std::tuple{path, range.at("startLine").integer(), range.at("startCharacter").integer(),
                                            range.at("endLine").integer(), range.at("endCharacter").integer()};
                if (!seen_ranges.insert(key).second)
                    continue;
                references.push_back(object({{"documentPath", path},
                                             {"range", range},
                                             {"entityType", reference_entity_type},
                                             {"entityId", symbol_id},
                                             {"name", reference_name},
                                             {"isDeclaration", is_declaration}}));
            }
        };

        const auto global_path = (root / "globals" / "default.h").generic_string();
        const auto global_map = context_.source_map(global_path);
        append_document_references(global_path, "global-header", global_map.at("entries").array());
        for (const auto& path : candidate_type_paths) {
            const auto map = context_.source_map(path);
            append_document_references(path, "generated-header", map.at("entries").array());
        }
        const auto function_header_may_reference_symbol = [&](const core::FunctionSnapshot& function,
                                                               const GeneratedArtifactHandle& artifact) {
            const auto& function_id = function.key.entity.value();
            if (function_id == symbol_id || symbol_id.starts_with(function_id + ".parameter."))
                return true;
            const auto& signature = artifact->signature ? artifact->signature : function.signature;
            if (!signature) {
                const auto* target_type = find_type(symbol_id);
                const auto declaration_end = artifact->source.find('{');
                if (target_type == nullptr || declaration_end == std::string::npos)
                    return false;
                const auto declaration = std::string_view{artifact->source}.substr(0, declaration_end);
                return TypeRendering::find_identifier(declaration, TypeRendering::source_name(*target_type)).has_value();
            }
            if (resolves_to_symbol(signature->return_type.value()))
                return true;
            for (std::size_t index{}; index < signature->parameters.size(); ++index) {
                const auto& parameter = signature->parameters[index];
                if (symbol_id == function_id + ".parameter." + std::to_string(index) ||
                    resolves_to_symbol(parameter.type.value()))
                    return true;
            }
            return false;
        };
        telemetry::Span function_documents_span{"rpc.symbol.references.function_documents",
                                                telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                                "search"};
        function_documents_span.attribute("recode.rpc.symbol_references.function_count",
                                          static_cast<std::int64_t>(context_.functions.size()));
        std::size_t function_artifact_count{};
        std::size_t function_header_map_count{};
        for (const auto& function : context_.functions) {
            // Reference browsing must stay observational: opening the reference list cannot enqueue the project's
            // unmaterialized functions for decompilation or wait for their generated source.
            if (!context_.function_source_materialized(function.key.entity.value()))
                continue;
            const auto source_path =
                (root / function_source_relative_path(function, core::GeneratedSourceEntityRole::definition))
                    .generic_string();
            const auto header_path =
                (root / function_source_relative_path(function, core::GeneratedSourceEntityRole::declaration))
                    .generic_string();
            const auto artifact = context_.generated_function_artifact(function);
            if (!artifact)
                continue;
            ++function_artifact_count;
            // Function bodies can reference globals and locals outside the function's own signature.
            append_document_references(source_path, "function-source", artifact->entries);
            if (function_header_may_reference_symbol(function, artifact)) {
                // Reuse the pinned artifact: rendering the declaration must not load and deserialize it again.
                const auto header_map = context_.generated_function_source_map(function, header_path, artifact);
                ++function_header_map_count;
                append_document_references(header_path, "function-header", header_map.at("entries").array());
            }
        }
        function_documents_span.attribute("recode.rpc.symbol_references.function_artifact_count",
                                          static_cast<std::int64_t>(function_artifact_count));
        function_documents_span.attribute("recode.rpc.symbol_references.function_header_map_count",
                                          static_cast<std::int64_t>(function_header_map_count));
        function_documents_span.result("completed");
        span.attribute("recode.rpc.symbol_references.reference_count", static_cast<std::int64_t>(references.size()));
        span.result("ok");
        return references;
    }

    /// Returns direct dependency IDs from native basic-block successors.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue function_dependencies(const JsonValue& params) const {
        const auto& function = context_.find_function(required_string(params, "functionId"));
        JsonValue::Array dependencies;
        for (const auto& block : function.blocks)
            for (const auto& successor : block.successors)
                dependencies.push_back(successor.value());
        return dependencies;
    }

private:
    /// Resolves the indexed owning file for one materialized function role before applying the default path policy.
    [[nodiscard]] std::filesystem::path function_source_relative_path(
        const core::FunctionSnapshot& function, core::GeneratedSourceEntityRole role) const {
        const auto extension = role == core::GeneratedSourceEntityRole::declaration ? ".h" : ".cpp";
        if (context_.query) {
            const auto owner = context_.query->generated_source_file_for_member(
                core::GeneratedSourceEntityKind::function, function.key.entity.value(), role);
            if (!owner)
                throw RpcError{-32001, "Unable to resolve function source ownership for references: " +
                                           owner.error().message};
            if (owner->has_value()) return std::filesystem::path{owner->value().relative_path};
        }
        return GeneratedSourceRepository::function_source_relative_path(function, extension,
                                                                          context_.functions.size());
    }

    /// Query callbacks used by function, symbol, and source search methods.
    SearchRpcContext context_;

    /// Reads a required non-empty string member and preserves invalid-parameter diagnostics.
    /// @param value JSON value to encode, validate, or store.
    /// @param key Key identifying the attribute, header, or map entry to access.
    [[nodiscard]] static std::string required_string(const JsonValue& value, std::string_view key) {
        const auto* member = value.find(key);
        if (member == nullptr || !member->is_string() || member->string().empty())
            throw RpcError{-32602, "Missing or invalid parameter: " + std::string(key)};
        return member->string();
    }

    /// Lowercases ASCII search text deterministically for stable matching and ordering.
    /// @param value Search text to normalize to lowercase.
    [[nodiscard]] static std::string lower(std::string value) {
        std::ranges::transform(value, value.begin(),
                               [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
        return value;
    }
};

} // namespace recode::runtime::rpc::service
