// Module purpose: This module reads revision-pinned current-entity indices from SQLite and resolves only the selected
// authoritative events needed to construct typed project-query pages. It keeps query callers independent from SQL
// and avoids cloning every projected function, symbol, region, and type into each immutable read snapshot.
export module recode.runtime.storage.sqlite_entity_query;

import std;
import recode.core;
import recode.core.contracts.event_store;
import recode.core.contracts.project_query;
import recode.runtime.storage.sqlite_connection;
import recode.observability.telemetry;

export namespace recode::runtime::storage {

namespace core = recode::core;
namespace contracts = recode::core::contracts;
namespace telemetry = recode::observability::telemetry;

namespace sqlite_entity_query_detail {

/// Describes the two useful interpretations of a qualified search prefix.
/// @param namespace_path Exact namespace before the final name fragment.
/// @param name_fragment Partial or complete entity name following the final separator.
/// @param namespace_prefix The complete query when it may itself name a namespace containing matching entities.
struct QualifiedNameQuery final {
    /// Exact current namespace path before the final qualified-name segment.
    std::string_view namespace_path;
    /// Partial entity name following the final `::`, empty for a trailing namespace separator.
    std::string_view name_fragment;
    /// Current query text interpreted as a namespace prefix, excluding a trailing `::` when present.
    std::string_view namespace_prefix;
};

/// Prefix bounds for one current namespace path and all of its descendants.
struct NamespaceSubtreeSearch final {
    /// Exact current path included in the subtree.
    std::string exact_path;
    /// Lexicographic lower bound after the exact path.
    std::string lower_bound;
    /// Exclusive lexicographic upper bound for descendant paths.
    std::string upper_bound;
};

/// Builds the same UTF-8 lexicographic path range used by the namespace catalog's subtree index.
[[nodiscard]] inline NamespaceSubtreeSearch namespace_subtree_search(std::string_view current_path) {
    NamespaceSubtreeSearch result;
    result.exact_path = current_path;
    result.lower_bound = result.exact_path + "::";
    result.upper_bound = result.lower_bound;
    result.upper_bound.append("\xF4\x8F\xBF\xBF");
    return result;
}

/// Splits a qualified C++ name query while preserving a possible namespace-prefix interpretation.
/// @param query User-entered text to split.
/// @return Namespace path, name fragment, and optional whole-query namespace prefix; empty for unqualified text.
[[nodiscard]] inline std::optional<QualifiedNameQuery> parse_qualified_name_query(std::string_view query) {
    const auto separator = query.rfind("::");
    if (separator == std::string_view::npos || separator == 0U)
        return std::nullopt;
    const bool trailing_separator = separator + 2U == query.size();
    return QualifiedNameQuery{query.substr(0U, separator),
                              trailing_separator ? std::string_view{} : query.substr(separator + 2U),
                              trailing_separator ? query.substr(0U, separator) : query};
}

/// Builds a safe FTS5 trigram conjunction from ASCII identifier runs in a type-search query.
/// Punctuation separates indexed runs; the exact LIKE predicate verifies the complete substring.
[[nodiscard]] inline std::optional<std::string> fts_trigram_conjunction(std::string_view query) {
    if (query.size() < 3U)
        return std::nullopt;
    std::set<std::string_view, std::less<>> terms;
    for (std::size_t offset{}; offset + 3U <= query.size(); ++offset) {
        const auto term = query.substr(offset, 3U);
        if (std::ranges::all_of(term, [](unsigned char value) {
                return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') ||
                       (value >= '0' && value <= '9') || value == '_';
            }))
            terms.emplace(term);
    }
    if (terms.empty())
        return std::nullopt;
    std::string result;
    result.reserve(terms.size() * 8U);
    for (const auto term : terms) {
        if (!result.empty())
            result.append(" AND ");
        result.push_back('"');
        result.append(term);
        result.push_back('"');
    }
    return result;
}

} // namespace sqlite_entity_query_detail

/// Carries a bounded SQL-selected page of authoritative entity events at one immutable project revision.
struct SqliteEntityEventPage final {
    /// Collection family whose current entity events were selected.
    contracts::ProjectModelEnumerationKind kind{contracts::ProjectModelEnumerationKind::functions};
    /// Zero-based row offset in the deterministic SQLite index order.
    std::size_t offset{};
    /// Number of current entities in the selected family at the pinned revision.
    std::size_t total_count{};
    /// Fully verified authoritative event envelopes for the selected current entities.
    std::vector<core::events::EventEnvelope> events;
};

/// Carries a bounded keyset-selected page of authoritative address-ordered entity events.
struct SqliteEntityEventCursorPage final {
    /// Current row family represented by the page.
    contracts::ProjectModelAddressPageKind kind{contracts::ProjectModelAddressPageKind::function_entries};
    /// Exclusive continuation key for the last verified current entity.
    std::optional<contracts::ProjectModelAddressCursor> next_cursor;
    /// True when the indexed query found a row beyond the returned page.
    bool has_more{};
    /// Authoritative current events for only the returned rows.
    std::vector<core::events::EventEnvelope> events;
};

/// Holds selected DataObject start addresses captured from one address-index range scan.
struct SqliteDataObjectAddressPage final {
    /// At most the requested number of distinct selected root addresses, in ascending order.
    std::vector<core::Address> addresses;
    /// Exclusive continuation address for the last returned root.
    std::optional<core::Address> next_cursor;
    /// True when the indexed query found another root after this page.
    bool has_more{};
};

/// Carries one bounded globally ordered function page selected by the current entry index.
struct SqliteEntityFunctionCursorPage final {
    /// Exclusive continuation key for the last verified function.
    std::optional<contracts::ProjectModelFunctionCursor> next_cursor;
    /// True when the indexed query found a row beyond the returned page.
    bool has_more{};
    /// Authoritative current function events for only the returned rows.
    std::vector<core::events::EventEnvelope> events;
};

/// Identifies one bounded SQL-selected type or field result before its parent event is hydrated.
struct SqliteTypeTextSearchMatch final {
    /// Stable identity of the selected type or field result.
    std::string entity_id;
    /// Stable identity of the parent type event used to materialize this result.
    std::string type_id;
    /// Global Search category that groups and pages this result.
    std::string category;
    /// Current generated source path resolved from the shared file-membership index.
    std::string relative_path;
    /// Latest parent-type event timestamp used for stable result ordering.
    std::uint64_t last_modified_at{};
};

/// Holds SQL category totals, bounded type/field matches, and their unique verified parent events.
struct SqliteTypeTextSearchPage final {
    /// Exact match counts by Global Search result group, independent of page selection.
    std::map<std::string, std::size_t> category_counts;
    /// Selected type or field matches after category and keyset paging.
    std::vector<SqliteTypeTextSearchMatch> matches;
    /// Unique authoritative type events needed to hydrate the selected parent descriptors.
    std::vector<core::events::EventEnvelope> type_events;
};

/// Holds the exact category counts and bounded current-symbol rows selected by one SQLite search.
struct SqliteSymbolTextSearchPage final {
    /// Matching totals by the visible Global Search bucket.
    std::map<std::string, std::size_t> category_counts;
    /// Projected symbol values needed to render only the selected search rows.
    std::vector<contracts::ProjectModelSymbolTextSearchMatch> rows;
};

/// Serves indexed current-entity pages from one SQLite read transaction and hydrates selected rows from the event log.
/// The connection must already be pinned to the same committed projection revision as the owning query snapshot.
class SqliteEntityQuery final {
public:
    /// Opens a provider over one transaction-pinned database connection.
    /// @param connection Read-only SQLite connection whose transaction owns the exact projection revision.
    /// @param event_store Authoritative event reader used to hydrate selected current entity rows.
    /// @param project Project identity whose current rows and history are queried.
    /// @param revision Projection revision represented by the connection.
    SqliteEntityQuery(std::shared_ptr<SqliteConnection> connection,
                      std::shared_ptr<core::contracts::IEventStore> event_store,
                      core::ProjectId project, core::Revision revision)
        : connection_(std::move(connection)), event_store_(std::move(event_store)), project_(std::move(project)),
          revision_(revision) {}

    /// Resolves one current namespace path by its stable identity through the catalog primary key.
    [[nodiscard]] core::Result<std::optional<std::string>>
    namespace_path_by_id(const core::NamespaceId& namespace_id) const {
        if (!connection_ || namespace_id.empty() || namespace_id.value().size() > 256U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Namespace path lookup requires a valid namespace ID"));
        const auto rows = connection_->query_text_rows_without_span(
            "SELECT current_path FROM project_namespaces WHERE project_id=? AND namespace_id=?;",
            std::array<std::string, 2U>{project_.value(), namespace_id.value()});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<std::string>{};
        if (rows->size() != 1U || rows->front().size() != 1U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Namespace catalog returned an invalid identity row"));
        return std::optional<std::string>{rows->front().front()};
    }

    /// Resolves an exact current namespace spelling through the catalog's unique path index.
    [[nodiscard]] core::Result<std::optional<core::NamespaceId>>
    namespace_id_by_current_path(std::string_view current_path) const {
        if (!connection_ || current_path.empty() || current_path.size() > 4096U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Namespace ID lookup requires a valid current path"));
        const auto rows = connection_->query_text_rows_without_span(
            "SELECT namespace_id FROM project_namespaces WHERE project_id=? AND current_path=?;",
            std::array<std::string, 2U>{project_.value(), std::string{current_path}});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<core::NamespaceId>{};
        if (rows->size() != 1U || rows->front().size() != 1U || rows->front().front().empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Namespace current-path index returned an invalid identity row"));
        return std::optional<core::NamespaceId>{core::NamespaceId{rows->front().front()}};
    }

    /// Reads stable identities for one current namespace and its descendants through the path index.
    [[nodiscard]] core::Result<std::vector<core::NamespaceId>>
    namespace_ids_in_current_subtree(std::string_view current_path, std::size_t limit) const {
        constexpr std::size_t maximum_namespace_subtree{4096U};
        if (!connection_ || current_path.empty() || current_path.size() > 4096U || limit == 0U ||
            limit > maximum_namespace_subtree)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Namespace subtree lookup is outside its supported bounds"));
        std::string lower_bound{current_path};
        lower_bound.append("::");
        std::string upper_bound = lower_bound;
        upper_bound.append("\xF4\x8F\xBF\xBF");
        const auto rows = connection_->query_text_rows_without_span(
            "SELECT namespace_id FROM project_namespaces INDEXED BY project_namespaces_by_current_path "
            "WHERE project_id=? AND (current_path=? OR (current_path>=? AND current_path<?)) "
            "ORDER BY current_path LIMIT ?;",
            std::array<std::string, 5U>{project_.value(), std::string{current_path}, lower_bound, upper_bound,
                                        std::to_string(limit + 1U)});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() > limit)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Namespace rename exceeds the bounded 4096-identity subtree limit"));
        std::vector<core::NamespaceId> identities;
        identities.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 1U || row.front().empty() || row.front().size() > 256U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Namespace subtree query returned an invalid identity"));
            identities.emplace_back(row.front());
        }
        return identities;
    }

    /// Reads current paths for only the requested namespace IDs using bounded indexed chunks.
    [[nodiscard]] core::Result<std::vector<core::NamespacePathMapping>>
    namespace_paths_by_identity(std::span<const core::NamespaceId> namespace_ids) const {
        constexpr std::size_t maximum_ids{4096U};
        constexpr std::size_t chunk_size{400U};
        if (!connection_ || namespace_ids.size() > maximum_ids)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Namespace identity batch exceeds its 4096-ID bound"));
        std::vector<std::string> ids;
        ids.reserve(namespace_ids.size());
        std::unordered_set<std::string> seen;
        for (const auto& id : namespace_ids) {
            if (id.empty() || id.value().size() > 256U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Namespace identity batch contains an invalid ID"));
            if (seen.insert(id.value()).second)
                ids.push_back(id.value());
        }
        std::vector<core::NamespacePathMapping> result;
        result.reserve(ids.size());
        for (std::size_t offset{}; offset < ids.size(); offset += chunk_size) {
            const auto count = std::min(chunk_size, ids.size() - offset);
            std::string sql{"SELECT namespace_id,original_path,current_path FROM project_namespaces "
                            "WHERE project_id=? AND namespace_id IN ("};
            std::vector<std::string> parameters{project_.value()};
            parameters.reserve(count + 1U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql.push_back('?');
                parameters.push_back(ids[offset + index]);
            }
            sql += ") ORDER BY namespace_id;";
            const auto rows = connection_->query_text_rows_without_span(sql, parameters);
            if (!rows)
                return std::unexpected(rows.error());
            for (const auto& row : *rows) {
                if (row.size() != 3U || row[0].empty() || row[1].empty() || row[2].empty())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                             "Namespace catalog contains an invalid path row"));
                result.push_back({row[1], row[2], core::NamespaceId{row[0]}});
            }
        }
        return result;
    }

    /// Resolves exact current paths for a bounded source-map or import request in indexed chunks.
    [[nodiscard]] core::Result<std::vector<core::NamespacePathMapping>>
    namespace_ids_by_current_paths(std::span<const std::string> current_paths) const {
        constexpr std::size_t maximum_paths{50'000U};
        constexpr std::size_t chunk_size{400U};
        if (!connection_ || current_paths.size() > maximum_paths)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Namespace path batch exceeds its 50,000-path bound"));
        std::vector<std::string> paths;
        paths.reserve(current_paths.size());
        std::unordered_set<std::string> seen;
        for (const auto& path : current_paths) {
            if (path.empty() || path.size() > 4096U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Namespace path batch contains an invalid path"));
            if (seen.insert(path).second)
                paths.push_back(path);
        }
        std::vector<core::NamespacePathMapping> result;
        result.reserve(paths.size());
        for (std::size_t offset{}; offset < paths.size(); offset += chunk_size) {
            const auto count = std::min(chunk_size, paths.size() - offset);
            std::string sql{"SELECT namespace_id,original_path,current_path FROM project_namespaces "
                            "WHERE project_id=? AND current_path IN ("};
            std::vector<std::string> parameters{project_.value()};
            parameters.reserve(count + 1U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql.push_back('?');
                parameters.push_back(paths[offset + index]);
            }
            sql += ") ORDER BY current_path;";
            const auto rows = connection_->query_text_rows_without_span(sql, parameters);
            if (!rows)
                return std::unexpected(rows.error());
            for (const auto& row : *rows) {
                if (row.size() != 3U || row[0].empty() || row[1].empty() || row[2].empty())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                             "Namespace catalog contains an invalid current path row"));
                result.push_back({row[1], row[2], core::NamespaceId{row[0]}});
            }
        }
        return result;
    }

    /// Resolves source-safe namespace aliases through the projection's dedicated indexed path key.
    [[nodiscard]] core::Result<std::vector<core::NamespacePathMapping>>
    namespace_ids_by_source_paths(std::span<const std::string> source_paths) const {
        constexpr std::size_t maximum_paths{50'000U};
        constexpr std::size_t chunk_size{400U};
        if (!connection_ || source_paths.size() > maximum_paths)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source namespace path batch exceeds its 50,000-path bound"));
        std::vector<std::string> paths;
        paths.reserve(source_paths.size());
        std::unordered_set<std::string> seen;
        for (const auto& path : source_paths) {
            if (path.empty() || path.size() > 4096U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument, "Source namespace path batch contains an invalid path"));
            if (seen.insert(path).second)
                paths.push_back(path);
        }
        std::vector<core::NamespacePathMapping> result;
        result.reserve(paths.size());
        for (std::size_t offset{}; offset < paths.size(); offset += chunk_size) {
            const auto count = std::min(chunk_size, paths.size() - offset);
            std::string sql{"SELECT namespace_id,original_path,current_path FROM project_namespaces INDEXED BY "
                            "project_namespaces_by_source_path WHERE project_id=? AND source_path IN ("};
            std::vector<std::string> parameters{project_.value()};
            parameters.reserve(count + 1U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql.push_back('?');
                parameters.push_back(paths[offset + index]);
            }
            sql += ") ORDER BY source_path,namespace_id;";
            const auto rows = connection_->query_text_rows_without_span(sql, parameters);
            if (!rows)
                return std::unexpected(rows.error());
            for (const auto& row : *rows) {
                if (row.size() != 3U || row[0].empty() || row[1].empty() || row[2].empty())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Source namespace alias index returned an invalid identity row"));
                result.push_back({row[1], row[2], core::NamespaceId{row[0]}});
            }
        }
        return result;
    }

    /// Returns the checkpoint watermark for symbols or types from this exact pinned SQLite view.
    /// @param family Direct model family whose last changed event sequence is requested.
    /// @return Stable unsigned watermark read by checkpoint primary key.
    [[nodiscard]] core::Result<std::uint64_t>
    family_revision(contracts::ProjectModelFamily family) const {
        if (!connection_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project family watermark requires a pinned SQLite reader"));
        std::scoped_lock lock{family_revision_mutex_};
        if (!family_revisions_) {
            const std::vector<std::string> parameters{project_.value(), project_.value()};
            const auto rows = connection_->query_text_rows_without_span(
                "SELECT COALESCE((SELECT symbol_revision_key FROM projection_checkpoint WHERE project_id=?),"
                "'00000000000000000000'),COALESCE((SELECT type_revision_key FROM projection_checkpoint "
                "WHERE project_id=?),'00000000000000000000');",
                parameters);
            if (!rows)
                return std::unexpected(rows.error());
            if (rows->size() != 1U || rows->front().size() != 2U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "SQLite project checkpoint has no valid family-revision row"));
            std::uint64_t symbols{};
            std::uint64_t types{};
            const auto parse = [](const std::string& text, std::uint64_t& result) {
                const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), result);
                return error == std::errc{} && end == text.data() + text.size();
            };
            if (!parse(rows->front()[0], symbols) || !parse(rows->front()[1], types))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "SQLite project checkpoint contains a malformed family-revision key"));
            family_revisions_ = std::pair{symbols, types};
        }
        return family == contracts::ProjectModelFamily::symbols ? family_revisions_->first
                                                                 : family_revisions_->second;
    }

    /// Returns one deterministic page of current function, instruction, symbol, region, type, or generated-file events.
    /// @param kind Collection family whose current entity rows are requested.
    /// @param offset Zero-based row position in the family order.
    /// @param limit Number of events requested, capped by the project-query contract.
    /// @return Stable total and hydrated event envelopes, or an argument, integrity, or storage error.
    [[nodiscard]] core::Result<SqliteEntityEventPage>
    page(contracts::ProjectModelEnumerationKind kind, std::size_t offset, std::size_t limit) const {
        telemetry::Span span{"storage.sqlite_entity_query.page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.project.model_enumeration.kind", static_cast<std::int64_t>(kind));
        span.attribute("recode.storage.sqlite.page.offset", static_cast<std::int64_t>(offset));
        span.attribute("recode.storage.sqlite.page.limit", static_cast<std::int64_t>(limit));
        if (!connection_ || !event_store_) {
            const auto error = core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Indexed project queries require a pinned SQLite reader and authoritative event store");
            span.fail(error, "validate_provider");
            return std::unexpected(error);
        }
        if (limit == 0U || limit > contracts::maximum_project_model_enumeration_page_size ||
            offset > static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max())) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Indexed project query page is outside its supported bounds");
            span.fail(error, "validate_page");
            return std::unexpected(error);
        }
        if (kind == contracts::ProjectModelEnumerationKind::data_objects) {
            if (offset != 0U) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Data-object page offset exceeds the empty active collection");
                span.fail(error, "validate_empty_data_object_page");
                return std::unexpected(error);
            }
            span.attribute("recode.storage.sqlite.page.total_rows", std::int64_t{0});
            span.attribute("recode.storage.sqlite.page.returned_rows", std::int64_t{0});
            span.result("empty_collection");
            return SqliteEntityEventPage{kind, offset, 0U, {}};
        }

        const auto query = page_query(kind);
        if (!query) {
            span.fail(query.error(), "select_page_query");
            return std::unexpected(query.error());
        }
        const auto current_count = cached_count(kind, query->count_sql);
        if (!current_count) {
            span.fail(current_count.error(), "count_current_rows");
            return std::unexpected(current_count.error());
        }
        const auto total = *current_count;
        if (offset > total) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Indexed project query offset exceeds its pinned row count");
            span.fail(error, "validate_offset");
            return std::unexpected(error);
        }

        const std::vector<std::string> page_parameters{project_.value(), std::to_string(limit),
                                                       std::to_string(offset)};
        const auto rows = connection_->query_text_rows_without_span(query->page_sql, page_parameters);
        if (!rows) {
            span.fail(rows.error(), "read_current_rows");
            return std::unexpected(rows.error());
        }
        const auto expected_count = std::min(limit, total - offset);
        if (rows->size() != expected_count) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Indexed project query page is incomplete for its pinned count");
            span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(rows->size()));
            span.fail(error, "validate_page_coverage");
            return std::unexpected(error);
        }

        SqliteEntityEventPage result{kind, offset, total, {}};
        const auto selected = read_verified_events(*rows, query->aggregate_kind, query->event_type);
        if (!selected) {
            span.fail(selected.error(), "hydrate_current_events");
            return std::unexpected(selected.error());
        }
        result.events.reserve(selected->size());
        for (auto& event : *selected) {
            result.events.push_back(std::move(event));
        }
        span.attribute("recode.storage.sqlite.page.total_rows", static_cast<std::int64_t>(total));
        span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(result.events.size()));
        span.result("indexed_page_loaded");
        return result;
    }

    /// Reads one classification-indexed symbol page without hydrating unrelated project symbols.
    /// @param kind Project symbol kind to match.
    /// @param source Project symbol source to match.
    /// @param offset Zero-based stable-identity offset.
    /// @param limit Maximum rows returned, capped by the common query page size.
    /// @return Exact matching total and verified symbol events for the requested page.
    [[nodiscard]] core::Result<SqliteEntityEventPage>
    symbol_classification_page(core::SymbolKind kind, core::SymbolSource source, std::size_t offset,
                               std::size_t limit) const {
        telemetry::Span span{"storage.sqlite_entity_query.symbol_classification_page",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.project.symbol.kind", std::string{core::events::symbol_kind_key(kind)});
        span.attribute("recode.project.symbol.source", std::string{core::events::symbol_source_key(source)});
        span.attribute("recode.storage.sqlite.page.offset", static_cast<std::int64_t>(offset));
        span.attribute("recode.storage.sqlite.page.limit", static_cast<std::int64_t>(limit));
        if (!connection_ || !event_store_ || limit == 0U ||
            limit > contracts::maximum_project_model_symbol_classification_page_size ||
            offset > static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max())) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Symbol classification page is outside its supported bounds");
            span.fail(error, "validate_classification_page");
            return std::unexpected(error);
        }

        const std::vector<std::string> filter_values{
            project_.value(), std::string{core::events::symbol_kind_key(kind)},
            std::string{core::events::symbol_source_key(source)}};
        const auto count = connection_->scalar_u64(
            "SELECT COUNT(*) FROM symbols AS s INDEXED BY symbols_by_classification "
            "JOIN current_entity_events AS current ON current.project_id=? AND "
            "current.aggregate_kind='symbol' AND current.entity_id=s.entity_id "
            "WHERE s.kind=? AND s.source=?;",
            filter_values);
        if (!count) {
            span.fail(count.error(), "count_classification_rows");
            return std::unexpected(count.error());
        }
        if (*count > std::numeric_limits<std::size_t>::max()) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Symbol classification count exceeds the host size range");
            span.fail(error, "validate_classification_count");
            return std::unexpected(error);
        }
        const auto total = static_cast<std::size_t>(*count);
        if (offset > total) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Symbol classification offset exceeds its pinned row count");
            span.fail(error, "validate_classification_offset");
            return std::unexpected(error);
        }
        std::string sql{
            "SELECT current.event_id,s.entity_id FROM symbols AS s INDEXED BY symbols_by_classification "
            "JOIN current_entity_events AS current ON current.project_id=? AND "
            "current.aggregate_kind='symbol' AND current.entity_id=s.entity_id "
            "WHERE s.kind=? AND s.source=? ORDER BY s.entity_id LIMIT ? OFFSET ?;"};
        auto page_values = filter_values;
        page_values.push_back(std::to_string(limit));
        page_values.push_back(std::to_string(offset));
        const auto rows = connection_->query_text_rows_without_span(sql, page_values);
        if (!rows) {
            span.fail(rows.error(), "read_classification_rows");
            return std::unexpected(rows.error());
        }
        const auto expected = std::min(limit, total - offset);
        if (rows->size() != expected) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Symbol classification page is incomplete for its pinned count");
            span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(rows->size()));
            span.fail(error, "validate_classification_coverage");
            return std::unexpected(error);
        }
        auto events = read_verified_events(*rows, "symbol", "SymbolStateChanged");
        if (!events) {
            span.fail(events.error(), "hydrate_classification_events");
            return std::unexpected(events.error());
        }
        span.attribute("recode.storage.sqlite.page.total_rows", static_cast<std::int64_t>(total));
        span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(events->size()));
        span.result("indexed_symbol_classification_page_loaded");
        return SqliteEntityEventPage{contracts::ProjectModelEnumerationKind::symbols, offset, total,
                                     std::move(*events)};
    }

    /// Reads symbols overlapping a bounded address-range set through the composite address index.
    /// @param ranges At most the shared per-statement range count in one address space per individual range.
    /// @return Verified current symbol events deduplicated by stable entity identity.
    [[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>>
    symbols_of_kind_in_address_ranges(core::SymbolKind kind, std::span<const core::AddressRange> ranges,
                                      bool decompiler_named_data_only = false) const {
        telemetry::Span span{"storage.sqlite_entity_query.symbols_in_address_ranges",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.project.symbol.kind", std::string{core::events::symbol_kind_key(kind)});
        span.attribute("recode.project.symbol.range_count", static_cast<std::int64_t>(ranges.size()));
        span.attribute("recode.project.symbol.decompiler_named_data_only", decompiler_named_data_only);
        constexpr std::size_t maximum_results{16'384U};
        if (!connection_ || !event_store_ || ranges.empty() ||
            ranges.size() > contracts::maximum_project_model_symbol_address_ranges ||
            std::ranges::any_of(ranges, [](const core::AddressRange& range) {
                return range.start.space.empty() || range.start.space != range.end.space ||
                       range.start.offset > range.end.offset;
            })) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Symbol address-range query is outside its supported bounds");
            span.fail(error, "validate_symbol_ranges");
            return std::unexpected(error);
        }

        std::string sql{"WITH requested(ordinal,space,start_address,end_address) AS MATERIALIZED (VALUES "};
        std::vector<std::string> parameters;
        parameters.reserve(ranges.size() * 3U + 2U);
        for (std::size_t index{}; index < ranges.size(); ++index) {
            if (index != 0U)
                sql.push_back(',');
            sql += '(' + std::to_string(index) + ",?,?,?)";
            parameters.push_back(ranges[index].start.space.name());
            parameters.push_back(std::to_string(ranges[index].start.offset));
            parameters.push_back(std::to_string(ranges[index].end.offset));
        }
        sql += ") SELECT current.event_id,s.entity_id FROM requested "
               "JOIN symbols AS s INDEXED BY symbols_by_kind_address ON s.space=requested.space "
               "AND s.kind=? AND s.address BETWEEN requested.start_address AND requested.end_address ";
        if (decompiler_named_data_only)
            sql += "AND s.name<>'' AND NOT (s.source='default_name' AND substr(s.name,1,4)='DAT_' "
                   "AND length(s.name)>4 AND length(ltrim(substr(s.name,5),"
                   "'0123456789abcdefABCDEF'))=0) ";
        sql += "JOIN current_entity_events AS current ON current.project_id=? AND "
               "current.aggregate_kind='symbol' AND current.entity_id=s.entity_id "
               "GROUP BY current.event_id,s.entity_id ORDER BY MIN(s.space),MIN(s.address),s.entity_id LIMIT ?;";
        parameters.push_back(std::string{core::events::symbol_kind_key(kind)});
        parameters.push_back(project_.value());
        parameters.push_back(std::to_string(maximum_results + 1U));
        const auto rows = connection_->query_text_rows_without_span(sql, parameters);
        if (!rows) {
            span.fail(rows.error(), "select_address_symbols");
            return std::unexpected(rows.error());
        }
        if (rows->size() > maximum_results) {
            const auto error = core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "One function references more than 16,384 distinct project symbols; split the requested metadata ranges");
            span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(maximum_results));
            span.fail(error, "validate_address_symbol_bound");
            return std::unexpected(error);
        }
        auto events = read_verified_events(*rows, "symbol", "SymbolStateChanged");
        if (!events) {
            span.fail(events.error(), "hydrate_address_symbols");
            return std::unexpected(events.error());
        }
        span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(events->size()));
        span.result(events->empty() ? "no_address_symbols" : "indexed_address_symbols_loaded");
        return events;
    }

    /// Finds the closest preceding symbol that has a current generated C++ global definition.
    /// One indexed pass over the requested address envelope replaces one correlated predecessor search per
    /// target. The returned candidate page and selected owner set are bounded; symbols outside that envelope
    /// are not read.
    [[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>>
    nearest_generated_global_symbols_at_or_before(std::span<const core::Address> targets) const {
        constexpr std::size_t maximum_targets{16'384U};
        constexpr std::size_t maximum_candidate_page_size{8'192U};
        constexpr std::size_t maximum_owner_identity_page_size{8'192U};
        telemetry::Span span{"storage.sqlite_entity_query.nearest_generated_global_symbols_at_or_before",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.storage.sqlite.nearest_generated_global.target_count",
                       static_cast<std::int64_t>(targets.size()));
        if (!connection_ || !event_store_ || targets.size() > maximum_targets ||
            std::ranges::any_of(targets, [](const core::Address& target) { return target.space.empty(); })) {
            const auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Nearest generated-global query exceeds its 16384-address bound or contains an invalid address");
            span.fail(error, "validate_request");
            return std::unexpected(error);
        }
        if (targets.empty()) {
            span.result("empty");
            return std::vector<core::events::EventEnvelope>{};
        }

        std::vector<core::Address> unique_targets{targets.begin(), targets.end()};
        std::ranges::sort(unique_targets, [](const core::Address& left, const core::Address& right) {
            if (left.space.name() != right.space.name())
                return left.space.name() < right.space.name();
            return left.offset < right.offset;
        });
        unique_targets.erase(std::unique(unique_targets.begin(), unique_targets.end()), unique_targets.end());
        span.attribute("recode.storage.sqlite.nearest_generated_global.unique_target_count",
                       static_cast<std::int64_t>(unique_targets.size()));

        std::vector<std::string> selected_entity_ids;
        selected_entity_ids.reserve(std::min(unique_targets.size(), maximum_targets));
        std::unordered_set<std::string> seen_entity_ids;
        seen_entity_ids.reserve(std::min(unique_targets.size(), maximum_targets));
        const auto select_owner_group = [&](const std::vector<std::string>& owner_ids) {
            for (const auto& id : owner_ids) {
                if (!seen_entity_ids.emplace(id).second)
                    continue;
                if (selected_entity_ids.size() == maximum_targets)
                    return false;
                selected_entity_ids.push_back(id);
            }
            return true;
        };

        std::size_t address_space_count{};
        std::size_t base_query_count{};
        std::size_t candidate_query_count{};
        std::size_t generated_owner_candidate_rows{};
        std::size_t selected_target_intervals{};
        const auto query_started_at = std::chrono::steady_clock::now();
        for (std::size_t space_begin{}; space_begin < unique_targets.size();) {
            std::size_t space_end = space_begin + 1U;
            const auto space_name = unique_targets[space_begin].space.name();
            while (space_end < unique_targets.size() && unique_targets[space_end].space.name() == space_name)
                ++space_end;
            ++address_space_count;

            const auto first_target = unique_targets[space_begin].offset;
            const auto last_target = unique_targets[space_end - 1U].offset;
            std::vector<std::string> active_owner_ids;
            {
                const std::string sql{
                    "SELECT s.entity_id FROM symbols AS s INDEXED BY symbols_by_kind_address "
                    "JOIN current_generated_source_members AS owner INDEXED BY "
                    "current_generated_source_members_by_entity ON owner.project_id=? "
                    "AND owner.entity_kind='global' AND owner.entity_id=s.entity_id AND owner.role='definition' "
                    "JOIN generated_source_files AS file ON file.project_id=owner.project_id "
                    "AND file.file_id=owner.file_id AND file.kind='implementation' "
                    "WHERE s.space=? AND s.kind='data' AND s.address=(SELECT MAX(candidate.address) "
                    "FROM symbols AS candidate INDEXED BY symbols_by_kind_address "
                    "WHERE candidate.space=s.space AND candidate.kind='data' AND candidate.address<=? "
                    "AND EXISTS (SELECT 1 FROM current_generated_source_members AS member INDEXED BY "
                    "current_generated_source_members_by_entity JOIN generated_source_files AS candidate_file "
                    "ON candidate_file.project_id=member.project_id AND candidate_file.file_id=member.file_id "
                    "WHERE member.project_id=? AND member.entity_kind='global' "
                    "AND member.entity_id=candidate.entity_id AND member.role='definition' "
                    "AND candidate_file.kind='implementation'))"
                    " LIMIT ?;"
                };
                const std::array parameters{project_.value(), std::string{space_name},
                                            std::to_string(first_target), project_.value(),
                                            std::to_string(maximum_targets + 1U)};
                const auto rows = connection_->query_text_rows_without_span(sql, parameters);
                if (!rows) {
                    span.fail(rows.error(), "select_nearest_generated_global_base");
                    return std::unexpected(rows.error());
                }
                ++base_query_count;
                if (rows->size() > maximum_targets) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Nearest generated-global lookup exceeds its 16,384-owner result bound");
                    span.fail(error, "validate_nearest_generated_global_base_bound");
                    return std::unexpected(error);
                }
                active_owner_ids.reserve(rows->size());
                for (const auto& row : *rows) {
                    if (row.size() != 1U || row.front().empty()) {
                        const auto error = core::Error::make(
                            core::DiagnosticCode::projection_failure,
                            "Nearest generated-global base query returned a malformed symbol identity");
                        span.fail(error, "validate_nearest_generated_global_base");
                        return std::unexpected(error);
                    }
                    active_owner_ids.push_back(row.front());
                }
                std::ranges::sort(active_owner_ids);
                active_owner_ids.erase(std::unique(active_owner_ids.begin(), active_owner_ids.end()),
                                       active_owner_ids.end());
            }

            std::size_t target_cursor = space_begin;
            const auto select_targets_before = [&](std::uint64_t exclusive_address) {
                const auto first_selected = target_cursor;
                while (target_cursor < space_end && unique_targets[target_cursor].offset < exclusive_address)
                    ++target_cursor;
                if (target_cursor == first_selected)
                    return true;
                ++selected_target_intervals;
                return select_owner_group(active_owner_ids);
            };
            std::uint64_t pending_address{};
            std::vector<std::string> pending_owner_ids;
            std::string last_entity_id;
            std::uint64_t last_candidate_address{};
            bool has_pending_owner_group{};
            bool has_cursor{};
            while (true) {
                std::string sql{
                    "SELECT s.address,s.entity_id FROM symbols AS s INDEXED BY symbols_by_kind_address "
                    "WHERE s.space=? AND s.kind='data' AND s.address>? AND s.address<=? AND EXISTS ("
                    "SELECT 1 FROM current_generated_source_members AS member INDEXED BY "
                    "current_generated_source_members_by_entity JOIN generated_source_files AS file "
                    "ON file.project_id=member.project_id AND file.file_id=member.file_id "
                    "WHERE member.project_id=? AND member.entity_kind='global' "
                    "AND member.entity_id=s.entity_id AND member.role='definition' "
                    "AND file.kind='implementation')"
                };
                std::vector<std::string> parameters{std::string{space_name}, std::to_string(first_target),
                                                    std::to_string(last_target), project_.value()};
                if (has_cursor) {
                    sql += " AND (s.address>? OR (s.address=? AND s.entity_id>?))";
                    parameters.push_back(std::to_string(last_candidate_address));
                    parameters.push_back(std::to_string(last_candidate_address));
                    parameters.push_back(last_entity_id);
                }
                sql += " ORDER BY s.address,s.entity_id LIMIT ?;";
                parameters.push_back(std::to_string(maximum_candidate_page_size));
                const auto rows = connection_->query_text_rows_without_span(sql, parameters);
                if (!rows) {
                    span.fail(rows.error(), "select_nearest_generated_global_candidates");
                    return std::unexpected(rows.error());
                }
                ++candidate_query_count;
                generated_owner_candidate_rows += rows->size();
                for (const auto& row : *rows) {
                    if (row.size() != 2U || row[1].empty()) {
                        const auto error = core::Error::make(
                            core::DiagnosticCode::projection_failure,
                            "Nearest generated-global candidate query returned a malformed row");
                        span.fail(error, "validate_nearest_generated_global_candidate");
                        return std::unexpected(error);
                    }
                    std::uint64_t candidate_address{};
                    const auto [address_end, address_error] =
                        std::from_chars(row[0].data(), row[0].data() + row[0].size(), candidate_address);
                    if (address_error != std::errc{} || address_end != row[0].data() + row[0].size()) {
                        const auto error = core::Error::make(
                            core::DiagnosticCode::projection_failure,
                            "Nearest generated-global candidate query returned an invalid address");
                        span.fail(error, "parse_nearest_generated_global_candidate");
                        return std::unexpected(error);
                    }
                    if (!has_pending_owner_group || candidate_address != pending_address) {
                        if (has_pending_owner_group) {
                            if (!select_targets_before(pending_address)) {
                                const auto error = core::Error::make(
                                    core::DiagnosticCode::resource_unavailable,
                                    "Nearest generated-global lookup exceeds its 16,384-owner result bound");
                                span.fail(error, "validate_nearest_generated_global_result_bound");
                                return std::unexpected(error);
                            }
                            active_owner_ids = std::move(pending_owner_ids);
                        }
                        pending_address = candidate_address;
                        pending_owner_ids.clear();
                        has_pending_owner_group = true;
                    }
                    if (pending_owner_ids.size() == maximum_targets) {
                        const auto error = core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "A nearest generated-global address group exceeds its 16,384-owner bound");
                        span.fail(error, "validate_nearest_generated_global_group_bound");
                        return std::unexpected(error);
                    }
                    pending_owner_ids.push_back(row[1]);
                    last_candidate_address = candidate_address;
                    last_entity_id = row[1];
                }
                if (rows->size() < maximum_candidate_page_size)
                    break;
                has_cursor = true;
            }
            if (has_pending_owner_group) {
                if (!select_targets_before(pending_address)) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Nearest generated-global lookup exceeds its 16,384-owner result bound");
                    span.fail(error, "validate_nearest_generated_global_result_bound");
                    return std::unexpected(error);
                }
                active_owner_ids = std::move(pending_owner_ids);
            }
            if (target_cursor < space_end) {
                target_cursor = space_end;
                ++selected_target_intervals;
                if (!select_owner_group(active_owner_ids)) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Nearest generated-global lookup exceeds its 16,384-owner result bound");
                    span.fail(error, "validate_nearest_generated_global_result_bound");
                    return std::unexpected(error);
                }
            }
            space_begin = space_end;
        }
        span.attribute("recode.storage.sqlite.nearest_generated_global.address_space_count",
                       static_cast<std::int64_t>(address_space_count));
        span.attribute("recode.storage.sqlite.nearest_generated_global.base_query_count",
                       static_cast<std::int64_t>(base_query_count));
        span.attribute("recode.storage.sqlite.nearest_generated_global.candidate_page_query_count",
                       static_cast<std::int64_t>(candidate_query_count));
        span.attribute("recode.storage.sqlite.nearest_generated_global.generated_owner_candidate_rows",
                       static_cast<std::int64_t>(generated_owner_candidate_rows));
        span.attribute("recode.storage.sqlite.nearest_generated_global.selected_target_intervals",
                       static_cast<std::int64_t>(selected_target_intervals));
        span.attribute("recode.storage.sqlite.nearest_generated_global.selected_owner_count",
                       static_cast<std::int64_t>(selected_entity_ids.size()));
        span.attribute("recode.storage.sqlite.nearest_generated_global.query_count",
                       static_cast<std::int64_t>(base_query_count + candidate_query_count));
        span.attribute("recode.storage.sqlite.nearest_generated_global.query_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                            query_started_at)
                           .count());

        std::vector<std::vector<std::string>> selected_rows;
        selected_rows.reserve(selected_entity_ids.size());
        const auto variable_limit = connection_->variable_limit();
        const auto identity_batch_size =
            std::min(maximum_owner_identity_page_size, variable_limit > 1U ? variable_limit - 1U : 0U);
        if (!selected_entity_ids.empty() && identity_batch_size == 0U) {
            const auto error = core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "SQLite variable limit is too small to hydrate nearest generated-global owners");
            span.fail(error, "validate_sqlite_identity_batch");
            return std::unexpected(error);
        }
        std::size_t identity_query_count{};
        for (std::size_t offset{}; offset < selected_entity_ids.size(); offset += identity_batch_size) {
            const auto count = std::min(identity_batch_size, selected_entity_ids.size() - offset);
            std::string sql{"WITH requested(entity_id) AS (VALUES "};
            std::vector<std::string> parameters;
            parameters.reserve(count + 1U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql += "(?)";
                parameters.push_back(selected_entity_ids[offset + index]);
            }
            sql += ") SELECT current.event_id,requested.entity_id FROM requested "
                   "JOIN current_entity_events AS current INDEXED BY current_entity_events_identity "
                   "ON current.project_id=? AND current.aggregate_kind='symbol' "
                   "AND current.entity_id=requested.entity_id ORDER BY requested.entity_id;";
            parameters.push_back(project_.value());
            const auto rows = connection_->query_text_rows_without_span(sql, parameters);
            if (!rows) {
                span.fail(rows.error(), "select_nearest_generated_global_events");
                return std::unexpected(rows.error());
            }
            ++identity_query_count;
            if (rows->size() != count) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "A current generated-global owner is missing its symbol event identity");
                span.fail(error, "validate_nearest_generated_global_event_count");
                return std::unexpected(error);
            }
            for (const auto& row : *rows) {
                if (row.size() != 2U || row[0].empty() || row[1].empty()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Nearest generated-global event query returned a malformed identity row");
                    span.fail(error, "validate_nearest_generated_global_event");
                    return std::unexpected(error);
                }
                selected_rows.push_back(row);
            }
        }
        span.attribute("recode.storage.sqlite.nearest_generated_global.identity_query_count",
                       static_cast<std::int64_t>(identity_query_count));
        span.attribute("recode.storage.sqlite.nearest_generated_global.returned_rows",
                       static_cast<std::int64_t>(selected_rows.size()));
        const auto hydrate_started_at = std::chrono::steady_clock::now();
        auto events = read_verified_events(selected_rows, "symbol", "SymbolStateChanged");
        span.attribute("recode.storage.sqlite.nearest_generated_global.hydrate_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                            hydrate_started_at)
                           .count());
        if (!events) {
            span.fail(events.error(), "hydrate_nearest_generated_global_symbols");
            return std::unexpected(events.error());
        }
        span.result(events->empty() ? "no_address_owners" : "indexed_address_owners_loaded");
        return events;
    }

    /// Returns one address-ordered page of direct instruction events, function entries, or address-backed symbols.
    /// @param request Bounded row family, inclusive address interval, offset, and limit.
    /// @return Exact total and verified current events for the selected page.
    [[nodiscard]] core::Result<SqliteEntityEventPage>
    address_page(const contracts::ProjectModelAddressPageRequest& request) const {
        telemetry::Span span{"storage.sqlite_entity_query.address_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.project.model_address_page.kind", static_cast<std::int64_t>(request.kind));
        span.attribute("recode.storage.sqlite.page.offset", static_cast<std::int64_t>(request.offset));
        span.attribute("recode.storage.sqlite.page.limit", static_cast<std::int64_t>(request.limit));
        if (!connection_ || !event_store_ || request.range.start.space != request.range.end.space ||
            request.range.start.offset > request.range.end.offset || request.limit == 0U ||
            request.limit > contracts::maximum_project_model_enumeration_page_size ||
            request.offset > static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max())) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Indexed project address query is outside its supported bounds");
            span.fail(error, "validate_request");
            return std::unexpected(error);
        }

        std::string_view count_sql;
        std::string_view page_sql;
        std::string_view aggregate_kind;
        std::string_view event_type;
        std::vector<std::string> count_parameters;
        const auto project = project_.value();
        const auto& space = request.range.start.space.name();
        if (request.kind == contracts::ProjectModelAddressPageKind::instruction_events) {
            count_sql = "SELECT COUNT(*) FROM instruction_current_by_address WHERE project_id=? AND space=? "
                        "AND address_key BETWEEN ? AND ?;";
            page_sql = "SELECT event_id,entity_id FROM instruction_current_by_address WHERE project_id=? AND space=? "
                       "AND address_key BETWEEN ? AND ? ORDER BY address_key,entity_id LIMIT ? OFFSET ?;";
            aggregate_kind = "instruction";
            event_type = "ListingStateChanged";
            count_parameters = {project, space, padded_decimal(request.range.start.offset),
                                padded_decimal(request.range.end.offset)};
        } else if (request.kind == contracts::ProjectModelAddressPageKind::function_entries) {
            count_sql = "SELECT COUNT(*) FROM function_current_by_entry WHERE project_id=? AND space=? "
                        "AND entry_key BETWEEN ? AND ?;";
            page_sql = "SELECT event_id,entity_id FROM function_current_by_entry WHERE project_id=? AND space=? "
                       "AND entry_key BETWEEN ? AND ? ORDER BY entry_key,entity_id LIMIT ? OFFSET ?;";
            aggregate_kind = "function";
            event_type = "FunctionStateChanged";
            count_parameters = {project, space, padded_decimal(request.range.start.offset),
                                padded_decimal(request.range.end.offset)};
        } else if (request.kind == contracts::ProjectModelAddressPageKind::symbols) {
            count_sql = "SELECT COUNT(*) FROM symbols s JOIN current_entity_events c ON c.project_id=? AND "
                        "c.aggregate_kind='symbol' AND c.entity_id=s.entity_id WHERE s.space=? AND "
                        "s.address BETWEEN ? AND ?;";
            page_sql = "SELECT c.event_id,s.entity_id FROM symbols s JOIN current_entity_events c ON "
                       "c.project_id=? AND c.aggregate_kind='symbol' AND c.entity_id=s.entity_id WHERE s.space=? "
                       "AND s.address BETWEEN ? AND ? ORDER BY s.address,s.entity_id LIMIT ? OFFSET ?;";
            aggregate_kind = "symbol";
            event_type = "SymbolStateChanged";
            count_parameters = {project, space, std::to_string(request.range.start.offset),
                                std::to_string(request.range.end.offset)};
        } else {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Indexed project address query has an unknown row family");
            span.fail(error, "validate_kind");
            return std::unexpected(error);
        }

        const auto selected_count = connection_->scalar_u64(count_sql, count_parameters);
        if (!selected_count) {
            span.fail(selected_count.error(), "count_address_rows");
            return std::unexpected(selected_count.error());
        }
        if (*selected_count > std::numeric_limits<std::size_t>::max()) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Indexed project address query count exceeds the host size range");
            span.fail(error, "validate_total_count");
            return std::unexpected(error);
        }
        const auto total = static_cast<std::size_t>(*selected_count);
        if (request.offset > total) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Indexed project address query offset exceeds its pinned row count");
            span.fail(error, "validate_offset");
            return std::unexpected(error);
        }
        auto page_parameters = std::move(count_parameters);
        page_parameters.push_back(std::to_string(request.limit));
        page_parameters.push_back(std::to_string(request.offset));
        const auto rows = connection_->query_text_rows_without_span(page_sql, page_parameters);
        if (!rows) {
            span.fail(rows.error(), "read_address_rows");
            return std::unexpected(rows.error());
        }
        const auto expected_count = std::min(request.limit, total - request.offset);
        if (rows->size() != expected_count) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Indexed project address page is incomplete for its pinned count");
            span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(rows->size()));
            span.fail(error, "validate_page_coverage");
            return std::unexpected(error);
        }
        auto events = read_verified_events(*rows, aggregate_kind, event_type);
        if (!events) {
            span.fail(events.error(), "hydrate_address_events");
            return std::unexpected(events.error());
        }
        const auto kind = request.kind == contracts::ProjectModelAddressPageKind::instruction_events
                              ? contracts::ProjectModelEnumerationKind::instructions
                          : request.kind == contracts::ProjectModelAddressPageKind::function_entries
                              ? contracts::ProjectModelEnumerationKind::functions
                              : contracts::ProjectModelEnumerationKind::symbols;
        span.attribute("recode.storage.sqlite.page.total_rows", static_cast<std::int64_t>(total));
        span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(events->size()));
        span.result(events->empty() ? "empty" : "address_page_loaded");
        return SqliteEntityEventPage{kind, request.offset, total, std::move(*events)};
    }

    /// Reads a bounded address-ordered entity page through a composite keyset index without counting later rows.
    /// @param request Row family, starting address or exclusive continuation row, and maximum row count.
    /// @return Verified events and a bounded continuation fact, or an argument, integrity, or storage error.
    [[nodiscard]] core::Result<SqliteEntityEventCursorPage>
    address_cursor_page(const contracts::ProjectModelAddressCursorPageRequest& request) const {
        telemetry::Span span{"storage.sqlite_entity_query.address_cursor_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.project.model_address_page.kind", static_cast<std::int64_t>(request.kind));
        span.attribute("recode.storage.sqlite.page.limit", static_cast<std::int64_t>(request.limit));
        const bool valid_anchor = request.start_address.has_value() != request.cursor.has_value();
        if (!connection_ || !event_store_ || !valid_anchor || request.limit == 0U ||
            request.limit > contracts::maximum_project_model_enumeration_page_size ||
            (request.start_address && request.start_address->space.empty()) ||
            (request.cursor && (request.cursor->address.space.empty() || request.cursor->entity_id.empty() ||
                                request.cursor->entity_id.size() > 4096U))) {
            const auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Indexed project address cursor request is outside its supported bounds");
            span.fail(error, "validate_request");
            return std::unexpected(error);
        }

        std::string_view page_sql;
        std::string_view aggregate_kind;
        std::string_view event_type;
        std::vector<std::string> parameters;
        const auto project = project_.value();
        const auto& address = request.start_address ? *request.start_address : request.cursor->address;
        const auto& space = address.space.name();
        const bool is_start = request.start_address.has_value();
        if (request.kind == contracts::ProjectModelAddressPageKind::instruction_events) {
            page_sql = is_start
                           ? "SELECT event_id,entity_id,address_key FROM instruction_current_by_address WHERE project_id=? "
                             "AND space=? AND address_key>=? ORDER BY address_key,entity_id LIMIT ?;"
                           : "SELECT event_id,entity_id,address_key FROM instruction_current_by_address WHERE project_id=? "
                             "AND space=? AND (address_key,entity_id)>(?,?) ORDER BY address_key,entity_id LIMIT ?;";
            aggregate_kind = "instruction";
            event_type = "ListingStateChanged";
            parameters = {project, space, padded_decimal(address.offset)};
        } else if (request.kind == contracts::ProjectModelAddressPageKind::function_entries) {
            page_sql = is_start
                           ? "SELECT event_id,entity_id,entry_key FROM function_current_by_entry WHERE project_id=? AND space=? "
                             "AND entry_key>=? ORDER BY entry_key,entity_id LIMIT ?;"
                           : "SELECT event_id,entity_id,entry_key FROM function_current_by_entry WHERE project_id=? AND space=? "
                             "AND (entry_key,entity_id)>(?,?) ORDER BY entry_key,entity_id LIMIT ?;";
            aggregate_kind = "function";
            event_type = "FunctionStateChanged";
            parameters = {project, space, padded_decimal(address.offset)};
        } else if (request.kind == contracts::ProjectModelAddressPageKind::symbols) {
            page_sql = is_start
                           ? "SELECT c.event_id,s.entity_id,s.address FROM symbols s JOIN current_entity_events c ON "
                             "c.project_id=? AND c.aggregate_kind='symbol' AND c.entity_id=s.entity_id WHERE "
                             "s.space=? AND s.address>=? ORDER BY s.address,s.entity_id LIMIT ?;"
                           : "SELECT c.event_id,s.entity_id,s.address FROM symbols s JOIN current_entity_events c ON "
                             "c.project_id=? AND c.aggregate_kind='symbol' AND c.entity_id=s.entity_id WHERE "
                             "s.space=? AND (s.address,s.entity_id)>(?,?) ORDER BY s.address,s.entity_id LIMIT ?;";
            aggregate_kind = "symbol";
            event_type = "SymbolStateChanged";
            parameters = {project, space, std::to_string(address.offset)};
        } else {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Indexed project address cursor has an unknown row family");
            span.fail(error, "validate_kind");
            return std::unexpected(error);
        }
        if (!is_start)
            parameters.push_back(request.cursor->entity_id);
        parameters.push_back(std::to_string(request.limit + 1U));

        const auto selected = connection_->query_text_rows_without_span(page_sql, parameters);
        if (!selected) {
            span.fail(selected.error(), "read_address_cursor_rows");
            return std::unexpected(selected.error());
        }
        const auto has_more = selected->size() > request.limit;
        const auto selected_count = std::min(request.limit, selected->size());
        std::vector<std::vector<std::string>> selected_references;
        selected_references.reserve(selected_count);
        for (std::size_t index = 0U; index < selected_count; ++index)
            selected_references.push_back({(*selected)[index][0], (*selected)[index][1]});

        auto events = read_verified_events(selected_references, aggregate_kind, event_type);
        if (!events) {
            span.fail(events.error(), "hydrate_address_cursor_events");
            return std::unexpected(events.error());
        }
        std::optional<contracts::ProjectModelAddressCursor> next_cursor;
        if (!events->empty()) {
            const auto& last = selected_references.back();
            const auto& last_index_row = selected->at(selected_count - 1U);
            if (last.size() < 2U || last_index_row.size() < 3U) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Indexed address cursor returned a malformed row");
                span.fail(error, "validate_address_cursor_row");
                return std::unexpected(error);
            }
            std::uint64_t offset{};
            if (request.kind == contracts::ProjectModelAddressPageKind::symbols) {
                const auto& value = last_index_row[2];
                const auto parsed = std::from_chars(value.data(), value.data() + value.size(), offset);
                if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size()) {
                    const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Indexed symbol cursor address is not an unsigned integer");
                    span.fail(error, "parse_symbol_cursor_address");
                    return std::unexpected(error);
                }
            } else {
                const auto& key = last_index_row[2];
                const auto first_nonzero = key.find_first_not_of('0');
                const auto decimal = first_nonzero == std::string::npos ? std::string_view{"0"}
                                                                        : std::string_view{key}.substr(first_nonzero);
                const auto parsed = std::from_chars(decimal.data(), decimal.data() + decimal.size(), offset);
                if (parsed.ec != std::errc{} || parsed.ptr != decimal.data() + decimal.size()) {
                    const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Indexed address cursor key is not an unsigned decimal");
                    span.fail(error, "parse_address_cursor_key");
                    return std::unexpected(error);
                }
            }
            next_cursor = contracts::ProjectModelAddressCursor{
                core::Address{core::AddressSpaceId{space}, offset}, last[1]};
        }
        span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(events->size()));
        span.attribute("recode.storage.sqlite.page.has_more", has_more);
        span.result(events->empty() ? "empty" : has_more ? "cursor_page_returned_more" : "cursor_page_reached_end");
        return SqliteEntityEventCursorPage{request.kind, std::move(next_cursor), has_more, std::move(*events)};
    }

    /// Reads a bounded global function page by the `(project, space, entry, entity)` SQLite index.
    /// @param request Exclusive global function cursor and maximum page size.
    /// @return Verified function events and the last indexed key, or an argument, integrity, or storage error.
    [[nodiscard]] core::Result<SqliteEntityFunctionCursorPage>
    function_cursor_page(const contracts::ProjectModelFunctionCursorPageRequest& request) const {
        telemetry::Span span{"storage.sqlite_entity_query.function_cursor_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.storage.sqlite.page.limit", static_cast<std::int64_t>(request.limit));
        span.attribute("recode.storage.sqlite.index", "function_current_by_entry");
        if (!connection_ || !event_store_ || request.limit == 0U ||
            request.limit > contracts::maximum_project_model_enumeration_page_size ||
            (request.cursor && (request.cursor->address_space.empty() || request.cursor->function_id.empty() ||
                                request.cursor->function_id.size() > 4096U))) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Indexed global function cursor request is outside its supported bounds");
            span.fail(error, "validate_function_cursor");
            return std::unexpected(error);
        }

        const auto sql = request.cursor
                             ? "SELECT event_id,entity_id,space,entry_key FROM function_current_by_entry "
                               "WHERE project_id=? AND (space,entry_key,entity_id)>(?,?,?) "
                               "ORDER BY space,entry_key,entity_id LIMIT ?;"
                             : "SELECT event_id,entity_id,space,entry_key FROM function_current_by_entry "
                               "WHERE project_id=? ORDER BY space,entry_key,entity_id LIMIT ?;";
        std::vector<std::string> parameters{project_.value()};
        if (request.cursor) {
            parameters.push_back(request.cursor->address_space);
            parameters.push_back(padded_decimal(request.cursor->entry_offset));
            parameters.push_back(request.cursor->function_id);
        }
        parameters.push_back(std::to_string(request.limit + 1U));
        const auto selected = connection_->query_text_rows_without_span(sql, parameters);
        if (!selected) {
            span.fail(selected.error(), "read_function_cursor_rows");
            return std::unexpected(selected.error());
        }
        const auto has_more = selected->size() > request.limit;
        const auto selected_count = std::min(request.limit, selected->size());
        std::vector<std::vector<std::string>> references;
        references.reserve(selected_count);
        std::optional<contracts::ProjectModelFunctionCursor> next_cursor;
        for (std::size_t index{}; index < selected_count; ++index) {
            const auto& row = selected->at(index);
            if (row.size() != 4U || row[0].empty() || row[1].empty() || row[2].empty() || row[3].empty()) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Global function cursor returned a malformed indexed row");
                span.fail(error, "validate_function_cursor_row");
                return std::unexpected(error);
            }
            references.push_back({row[0], row[1]});
            if (index + 1U == selected_count) {
                std::uint64_t offset{};
                const auto first_nonzero = row[3].find_first_not_of('0');
                const auto decimal = first_nonzero == std::string::npos ? std::string_view{"0"}
                                                                        : std::string_view{row[3]}.substr(first_nonzero);
                const auto [end, parse_error] =
                    std::from_chars(decimal.data(), decimal.data() + decimal.size(), offset);
                if (parse_error != std::errc{} || end != decimal.data() + decimal.size()) {
                    const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Global function cursor has an invalid entry key");
                    span.fail(error, "parse_function_cursor_entry");
                    return std::unexpected(error);
                }
                next_cursor = contracts::ProjectModelFunctionCursor{row[2], offset, row[1]};
            }
        }
        auto events = read_verified_events(references, "function", "FunctionStateChanged");
        if (!events) {
            span.fail(events.error(), "hydrate_function_cursor_events");
            return std::unexpected(events.error());
        }
        span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(events->size()));
        span.attribute("recode.storage.sqlite.page.has_more", has_more);
        span.result(events->empty() ? "empty" : has_more ? "function_cursor_more" : "function_cursor_end");
        return SqliteEntityFunctionCursorPage{std::move(next_cursor), has_more, std::move(*events)};
    }

    /// Reads all direct instruction events in global address order with one bounded composite-index cursor page.
    /// @param request Global exclusive address cursor and maximum row count.
    /// @return Verified instruction events and the last address key, or an integrity/storage diagnostic.
    [[nodiscard]] core::Result<SqliteEntityEventCursorPage>
    instruction_cursor_page(const contracts::ProjectModelInstructionCursorPageRequest& request) const {
        telemetry::Span span{"storage.sqlite_entity_query.instruction_cursor_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.storage.sqlite.page.limit", static_cast<std::int64_t>(request.limit));
        if (!connection_ || !event_store_ || request.limit == 0U ||
            request.limit > contracts::maximum_project_model_enumeration_page_size ||
            (request.cursor && (request.cursor->address.space.empty() || request.cursor->entity_id.empty() ||
                                request.cursor->entity_id.size() > 4096U))) {
            const auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Indexed global instruction cursor request is outside its supported bounds");
            span.fail(error, "validate_instruction_cursor");
            return std::unexpected(error);
        }

        const auto sql = request.cursor
                             ? "SELECT event_id,entity_id,space,address_key FROM instruction_current_by_address "
                               "WHERE project_id=? AND (space,address_key)>(?,?) "
                               "ORDER BY space,address_key LIMIT ?;"
                             : "SELECT event_id,entity_id,space,address_key FROM instruction_current_by_address "
                               "WHERE project_id=? ORDER BY space,address_key LIMIT ?;";
        std::vector<std::string> parameters{project_.value()};
        if (request.cursor) {
            parameters.push_back(request.cursor->address.space.name());
            parameters.push_back(padded_decimal(request.cursor->address.offset));
        }
        parameters.push_back(std::to_string(request.limit + 1U));
        const auto selected = connection_->query_text_rows_without_span(sql, parameters);
        if (!selected) {
            span.fail(selected.error(), "read_instruction_cursor_rows");
            return std::unexpected(selected.error());
        }
        const auto has_more = selected->size() > request.limit;
        const auto selected_count = std::min(request.limit, selected->size());
        std::vector<std::vector<std::string>> references;
        references.reserve(selected_count);
        std::optional<contracts::ProjectModelAddressCursor> next_cursor;
        for (std::size_t index{}; index < selected_count; ++index) {
            const auto& row = selected->at(index);
            if (row.size() != 4U || row[0].empty() || row[1].empty() || row[2].empty() || row[3].empty()) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Global instruction cursor returned a malformed indexed row");
                span.fail(error, "validate_instruction_cursor_row");
                return std::unexpected(error);
            }
            references.push_back({row[0], row[1]});
            if (index + 1U == selected_count) {
                std::uint64_t offset{};
                const auto first_nonzero = row[3].find_first_not_of('0');
                const auto decimal = first_nonzero == std::string::npos ? std::string_view{"0"}
                                                                        : std::string_view{row[3]}.substr(first_nonzero);
                const auto [end, parse_error] =
                    std::from_chars(decimal.data(), decimal.data() + decimal.size(), offset);
                if (parse_error != std::errc{} || end != decimal.data() + decimal.size()) {
                    const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Global instruction cursor has an invalid address key");
                    span.fail(error, "parse_instruction_cursor_address");
                    return std::unexpected(error);
                }
                next_cursor = contracts::ProjectModelAddressCursor{
                    core::Address{core::AddressSpaceId{row[2]}, offset}, row[1]};
            }
        }
        auto events = read_verified_events(references, "instruction", "ListingStateChanged");
        if (!events) {
            span.fail(events.error(), "hydrate_instruction_cursor_events");
            return std::unexpected(events.error());
        }
        span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(events->size()));
        span.attribute("recode.storage.sqlite.page.has_more", has_more);
        span.result(events->empty() ? "empty" : has_more ? "global_instruction_cursor_more" : "global_instruction_cursor_end");
        return SqliteEntityEventCursorPage{contracts::ProjectModelAddressPageKind::instruction_events,
                                           std::move(next_cursor), has_more, std::move(*events)};
    }

    /// Reads one exact-name page from the function or symbol composite index without scanning unrelated entities.
    /// @param search Exact case-sensitive entity name and namespace request.
    /// @param offset Zero-based position in stable entity-ID order.
    /// @param limit Maximum event count copied into the page.
    /// @return Stable total and verified event envelopes, or an argument, integrity, or storage diagnostic.
    [[nodiscard]] core::Result<SqliteEntityEventPage>
    named_search_page(const contracts::ProjectModelNameSearch& search, std::size_t offset,
                      std::size_t limit) const {
        telemetry::Span span{"storage.sqlite_entity_query.name_search", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.project.model_name_search.kind", static_cast<std::int64_t>(search.kind));
        span.attribute("recode.storage.sqlite.page.offset", static_cast<std::int64_t>(offset));
        span.attribute("recode.storage.sqlite.page.limit", static_cast<std::int64_t>(limit));
        if (!connection_ || !event_store_ || search.name.empty() || search.name.size() > 4096U ||
            search.namespace_name.size() > 4096U || limit == 0U ||
            limit > contracts::maximum_project_model_enumeration_page_size ||
            (search.all_namespaces && !search.namespace_name.empty()) ||
            offset > static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max())) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Indexed project name-search request is outside its supported bounds");
            span.fail(error, "validate_name_search");
            return std::unexpected(error);
        }

        std::string count_sql;
        std::string page_sql;
        std::string_view aggregate_kind;
        std::string_view event_type;
        std::string function_namespace_id;
        std::string symbol_namespace_id;
        const auto enumeration_kind = search.kind == contracts::ProjectModelNameSearchKind::functions
                                          ? contracts::ProjectModelEnumerationKind::functions
                                          : contracts::ProjectModelEnumerationKind::symbols;
        switch (search.kind) {
            case contracts::ProjectModelNameSearchKind::functions:
                if (!search.all_namespaces && !search.namespace_name.empty()) {
                    const auto namespace_id = namespace_id_by_current_path(search.namespace_name);
                    if (!namespace_id)
                        return std::unexpected(namespace_id.error());
                    if (!*namespace_id) {
                        if (offset != 0U)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::invalid_argument,
                                "Project-model name-search offset exceeds its match count"));
                        return SqliteEntityEventPage{enumeration_kind, offset, 0U, {}};
                    }
                    function_namespace_id = (**namespace_id).value();
                }
                if (search.all_namespaces) {
                    count_sql = "SELECT COUNT(*) FROM function_current_by_name INDEXED BY "
                                "function_current_by_name_namespace WHERE project_id=? AND name=?;";
                    page_sql = "SELECT event_id,entity_id FROM function_current_by_name INDEXED BY "
                               "function_current_by_name_namespace WHERE project_id=? AND name=? "
                               "ORDER BY entity_id LIMIT ? OFFSET ?;";
                } else {
                    count_sql = "SELECT COUNT(*) FROM function_current_by_name INDEXED BY "
                                "function_current_by_name_namespace WHERE project_id=? AND name=? "
                                "AND namespace_id=?;";
                    page_sql = "SELECT event_id,entity_id FROM function_current_by_name INDEXED BY "
                               "function_current_by_name_namespace WHERE project_id=? AND name=? "
                               "AND namespace_id=? ORDER BY entity_id LIMIT ? OFFSET ?;";
                }
                aggregate_kind = "function";
                event_type = "FunctionStateChanged";
                break;
            case contracts::ProjectModelNameSearchKind::symbols:
            case contracts::ProjectModelNameSearchKind::global_symbols: {
                if (!search.all_namespaces && !search.namespace_name.empty()) {
                    const auto namespace_id = namespace_id_by_current_path(search.namespace_name);
                    if (!namespace_id)
                        return std::unexpected(namespace_id.error());
                    if (!*namespace_id) {
                        if (offset != 0U)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::invalid_argument,
                                "Project-model name-search offset exceeds its match count"));
                        return SqliteEntityEventPage{enumeration_kind, offset, 0U, {}};
                    }
                    symbol_namespace_id = (**namespace_id).value();
                }
                const std::string scoped_predicate = search.all_namespaces ? "" : " AND s.namespace_id=?";
                const std::string global_predicate = search.kind == contracts::ProjectModelNameSearchKind::global_symbols
                    ? " AND (s.kind='data' OR s.source='pdb' OR s.entity_id LIKE 'pdb-%') AND s.address IS NOT NULL"
                    : "";
                count_sql = "SELECT COUNT(*) FROM symbols AS s INDEXED BY symbols_by_current_name "
                            "JOIN current_entity_events c ON "
                            "c.project_id=? AND c.aggregate_kind='symbol' AND c.entity_id=s.entity_id "
                            "WHERE s.name=?" + scoped_predicate + global_predicate + ";";
                page_sql = "SELECT c.event_id,s.entity_id FROM symbols AS s INDEXED BY symbols_by_current_name "
                           "JOIN current_entity_events c ON "
                           "c.project_id=? AND c.aggregate_kind='symbol' AND c.entity_id=s.entity_id "
                           "WHERE s.name=?" + scoped_predicate + global_predicate +
                           " ORDER BY s.entity_id LIMIT ? OFFSET ?;";
                aggregate_kind = "symbol";
                event_type = "SymbolStateChanged";
                break;
            }
            default: {
                const auto error = core::Error::make(core::DiagnosticCode::unsupported,
                                                     "SQLite does not support this project-model name-search family");
                span.fail(error, "select_name_search");
                return std::unexpected(error);
            }
        }
        std::vector<std::string> values{project_.value(), search.name};
        if (!search.all_namespaces)
            values.push_back(search.kind == contracts::ProjectModelNameSearchKind::functions
                                 ? function_namespace_id
                                 : symbol_namespace_id);
        const auto count_rows = connection_->query_text_rows_without_span(count_sql, values);
        if (!count_rows) {
            span.fail(count_rows.error(), "count_name_search_matches");
            return std::unexpected(count_rows.error());
        }
        if (count_rows->size() != 1U || count_rows->front().size() != 1U) {
            const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "SQLite name-search count returned an unexpected row shape");
            span.fail(error, "validate_name_search_count");
            return std::unexpected(error);
        }
        std::size_t total{};
        const auto& count_text = count_rows->front().front();
        const auto [count_end, count_error] = std::from_chars(count_text.data(), count_text.data() + count_text.size(), total);
        if (count_error != std::errc{} || count_end != count_text.data() + count_text.size() || offset > total) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "SQLite name-search count or requested offset is invalid");
            span.fail(error, "validate_name_search_offset");
            return std::unexpected(error);
        }
        auto page_values = values;
        page_values.push_back(std::to_string(limit));
        page_values.push_back(std::to_string(offset));
        const auto rows = connection_->query_text_rows_without_span(page_sql, page_values);
        if (!rows) {
            span.fail(rows.error(), "read_name_search_page");
            return std::unexpected(rows.error());
        }
        const auto expected_count = std::min(limit, total - offset);
        if (rows->size() != expected_count) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "SQLite name-search page is incomplete for its pinned match count");
            span.fail(error, "validate_name_search_coverage");
            return std::unexpected(error);
        }
        SqliteEntityEventPage result{enumeration_kind, offset, total, {}};
        const auto selected = read_verified_events(*rows, aggregate_kind, event_type);
        if (!selected) {
            span.fail(selected.error(), "hydrate_name_search_matches");
            return std::unexpected(selected.error());
        }
        result.events = std::move(*selected);
        span.attribute("recode.storage.sqlite.page.total_rows", static_cast<std::int64_t>(total));
        span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(result.events.size()));
        span.result("indexed_name_search_loaded");
        return result;
    }

    /// Searches current function names in SQLite and hydrates only the bounded page selected by its indexes.
    /// @param request Literal substring, optional stable keyset cursor, and page-size limit.
    /// @return Total matches and newest-first verified function events, or an argument, index, or storage diagnostic.
    [[nodiscard]] core::Result<SqliteEntityEventPage>
    function_text_search_page(const contracts::ProjectModelFunctionTextSearchRequest& request) const {
        telemetry::Span span{"storage.sqlite_entity_query.function_text_search", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.search.query_length", static_cast<std::int64_t>(request.query.size()));
        span.attribute("recode.storage.sqlite.page.limit", static_cast<std::int64_t>(request.limit));
        if (!connection_ || !event_store_ || request.query.size() > 4096U || request.limit == 0U ||
            request.limit > contracts::maximum_project_model_enumeration_page_size ||
            (request.cursor_last_modified_at.has_value() != !request.cursor_entity_id.empty()) ||
            (request.category_filter != "" && request.category_filter != "all" &&
             request.category_filter != "internal" && request.category_filter != "import" &&
             request.category_filter != "export" && request.category_filter != "undefined")) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Indexed function text search is outside its supported bounds");
            span.fail(error, "validate_function_text_search");
            return std::unexpected(error);
        }

        const auto qualified_query = sqlite_entity_query_detail::parse_qualified_name_query(request.query);
        const bool qualified_name_fragment = qualified_query.has_value() &&
                                             !qualified_query->name_fragment.empty();
        std::string function_name_query = request.query;
        std::optional<sqlite_entity_query_detail::NamespaceSubtreeSearch> function_prefix_namespace;
        if (qualified_query) {
            function_prefix_namespace =
                sqlite_entity_query_detail::namespace_subtree_search(qualified_query->namespace_prefix);
            function_name_query = std::string{qualified_query->name_fragment};
        }

        std::string pattern{"%"};
        pattern.reserve(function_name_query.size() + 2U);
        for (const auto character : function_name_query) {
            // LIKE wildcard characters are user text here, so quote them before adding substring wildcards.
            if (character == '%' || character == '_' || character == '\\')
                pattern.push_back('\\');
            pattern.push_back(character);
        }
        pattern.push_back('%');
        // FTS only narrows common ASCII identifier candidates; the exact SQL predicate below preserves literal
        // substring semantics and removes false positives from nonadjacent trigram matches.
        const auto fts_match = sqlite_entity_query_detail::fts_trigram_conjunction(function_name_query);
        const bool query_all = request.query.empty();
        const bool use_trigram_index = !query_all && fts_match.has_value();
        // PE export identity is carried by the export-table symbol ID. Ordinary function labels at the same entry
        // address do not make a function exported; using them here would classify nearly every analyzed function as
        // an export and leave Internal empty. Ghidra's Address.EXT_FROM_ADDRESS also represents the executable's
        // entry point, so GZF references count as PE exports only when Ghidra's PE loader's Ordinal_* export label
        // exists at the same address.
        const auto external_reference_kind =
            std::to_string(std::to_underlying(core::ReferenceKind::external_reference));
        const std::string export_predicate =
            "EXISTS (SELECT 1 FROM functions exported_snapshot WHERE exported_snapshot.entity_id=n.entity_id AND "
            "(EXISTS (SELECT 1 FROM symbols exported_symbol WHERE exported_symbol.space=exported_snapshot.space AND "
            "exported_symbol.address=exported_snapshot.entry_address AND exported_symbol.entity_id LIKE 'export-%' "
            "AND exported_symbol.kind='function') OR EXISTS (SELECT 1 FROM references_projection export_reference "
            "INDEXED BY references_projection_export_entry_target JOIN reference_address_spaces export_space ON "
            "export_space.space_id=export_reference.target_space_id WHERE export_reference.entry_point=1 AND "
            "export_reference.target_address=CAST(exported_snapshot.entry_address AS TEXT) AND "
            "export_space.name=exported_snapshot.space AND export_reference.kind='" + external_reference_kind + "' AND "
            "EXISTS (SELECT 1 FROM symbols export_ordinal WHERE export_ordinal.space=exported_snapshot.space AND "
            "export_ordinal.address=exported_snapshot.entry_address AND export_ordinal.kind IN ('label','function') "
            "AND substr(export_ordinal.name,1,8)='Ordinal_'))))";
        std::string external_predicate = request.exclude_external ? " AND n.external=0" : "";
        if (request.category_filter == "internal")
            external_predicate += " AND n.external=0 AND n.is_undefined=0 AND NOT " + export_predicate;
        else if (request.category_filter == "import")
            external_predicate += " AND n.external=1";
        else if (request.category_filter == "export")
            external_predicate += " AND n.external=0 AND n.is_undefined=0 AND " + export_predicate;
        else if (request.category_filter == "undefined")
            external_predicate += " AND n.is_undefined=1";
        const std::string qualified_direct_predicate = !qualified_query
            ? std::string{}
            : !qualified_name_fragment
                  ? " AND 0"
                  : " AND n.namespace_id<>'' AND n.namespace_id IN (SELECT namespace_id FROM direct_namespace_ids) AND "
                    "(CASE WHEN n.name='' THEN n.entity_id ELSE n.name END LIKE ? ESCAPE '\\')";
        const std::string exact_name_predicate = qualified_query
            ? " AND (" +
                  (qualified_name_fragment
                       ? std::string{"(n.namespace_id<>'' AND n.namespace_id IN (SELECT namespace_id FROM "
                                     "direct_namespace_ids) AND "
                                     "(CASE WHEN n.name='' THEN n.entity_id ELSE n.name END LIKE ? ESCAPE '\\')) OR "}
                       : std::string{}) +
                  "(n.namespace_id<>'' AND n.namespace_id IN (SELECT namespace_id FROM matching_namespace_ids)))"
            : " AND (CASE WHEN n.name='' THEN n.entity_id ELSE n.name END LIKE ? ESCAPE '\\' "
              "OR (CASE WHEN n.namespace='' THEN CASE WHEN n.name='' THEN n.entity_id ELSE n.name END "
              "ELSE n.namespace||'::'||CASE WHEN n.name='' THEN n.entity_id ELSE n.name END END) "
              "LIKE ? ESCAPE '\\')";
        const std::string direct_name_predicate = qualified_query ? qualified_direct_predicate : exact_name_predicate;
        const auto namespace_subtree_cte = [&]() {
            if (!function_prefix_namespace)
                return std::string{};
            return std::string{"WITH direct_namespace_ids(namespace_id) AS NOT MATERIALIZED ("
                               "SELECT namespace_id FROM project_namespaces INDEXED BY "
                               "project_namespaces_by_search_path WHERE project_id=? AND "
                               "current_path COLLATE NOCASE=?), "
                               "matching_namespace_ids(namespace_id) AS NOT MATERIALIZED ("
                               "SELECT namespace_id FROM project_namespaces INDEXED BY "
                               "project_namespaces_by_search_path WHERE project_id=? AND "
                               "(current_path COLLATE NOCASE=? OR (current_path COLLATE NOCASE>=? AND "
                               "current_path COLLATE NOCASE<?))) "};
        };
        const auto namespace_subtree_values = [&]() {
            if (!function_prefix_namespace)
                return std::vector<std::string>{};
            return std::vector<std::string>{project_.value(), std::string{qualified_query->namespace_path},
                                            project_.value(), function_prefix_namespace->exact_path,
                                            function_prefix_namespace->lower_bound,
                                            function_prefix_namespace->upper_bound};
        };
        const auto make_values = [&]() {
            auto values = namespace_subtree_values();
            values.push_back(project_.value());
            if (!query_all) {
                if (qualified_query) {
                    if (qualified_name_fragment)
                        values.push_back(pattern);
                } else {
                    values.push_back(pattern);
                    values.push_back(pattern);
                }
            }
            return values;
        };
        const auto function_matches_cte = [&]() {
            const std::string named_from =
                " FROM event_history_fts_v2 f JOIN function_current_by_name n ON "
                "n.project_id=f.project_id AND n.event_id=f.event_id JOIN current_entity_events c ON "
                "c.project_id=n.project_id AND c.aggregate_kind='function' AND c.entity_id=n.entity_id AND "
                "c.event_id=n.event_id ";
            const std::string unnamed_from =
                " FROM function_current_by_name n JOIN current_entity_events c ON "
                "c.project_id=n.project_id AND c.aggregate_kind='function' AND c.entity_id=n.entity_id AND "
                "c.event_id=n.event_id ";
            std::string cte = namespace_subtree_cte();
            cte += (function_prefix_namespace ? ", " : "WITH ");
            cte += "function_matches(event_id,entity_id,created_key) AS ("
                "SELECT c.event_id,n.entity_id,c.created_key" + named_from + "WHERE n.project_id=? AND "
                "n.name<>''" + external_predicate + direct_name_predicate + " AND event_history_fts_v2 MATCH ? UNION "
                "SELECT c.event_id,n.entity_id,c.created_key" + unnamed_from + "WHERE n.project_id=? AND "
                "n.name=''" + external_predicate + direct_name_predicate;
            if (qualified_query && function_prefix_namespace) {
                // A query can end at a namespace name, so include the indexed functions declared inside that namespace.
                const std::string prefix_from =
                    " FROM matching_namespace_ids qualified_namespace "
                    "CROSS JOIN function_current_by_name n INDEXED BY function_current_by_namespace_name "
                    "JOIN current_entity_events c ON c.project_id=n.project_id AND "
                    "c.aggregate_kind='function' AND c.entity_id=n.entity_id AND c.event_id=n.event_id ";
                cte += " UNION SELECT c.event_id,n.entity_id,c.created_key" + prefix_from +
                       "WHERE n.project_id=? AND n.namespace_id<>''" + external_predicate + " AND "
                       "n.namespace_id=qualified_namespace.namespace_id";
            }
            cte += ")";
            cte.push_back(' ');
            return cte;
        };
        const auto function_matches_values = [&]() {
            auto values = namespace_subtree_values();
            const auto append_direct_values = [&] {
                if (qualified_query) {
                    if (qualified_name_fragment)
                        values.push_back(pattern);
                } else {
                    values.push_back(pattern);
                    values.push_back(pattern);
                }
            };
            values.push_back(project_.value());
            append_direct_values();
            values.push_back(*fts_match);
            values.push_back(project_.value());
            append_direct_values();
            if (qualified_query && function_prefix_namespace) {
                values.push_back(project_.value());
            }
            return values;
        };
        // Non-trigram qualified fallbacks stay bounded to namespace IDs through the namespace-first index.
        const std::string from = query_all
                                 ? " FROM current_entity_events c JOIN function_current_by_name n ON "
                                   "n.project_id=c.project_id AND n.entity_id=c.entity_id "
                                     : use_trigram_index
                                           ? " FROM event_history_fts_v2 f JOIN function_current_by_name n ON "
                                             "n.project_id=f.project_id AND n.event_id=f.event_id JOIN current_entity_events c "
                                             "ON c.project_id=n.project_id AND c.aggregate_kind='function' AND "
                                             "c.entity_id=n.entity_id AND c.event_id=n.event_id "
                                           : qualified_query
                                           ? " FROM function_current_by_name n INDEXED BY function_current_by_namespace_name "
                                             "JOIN current_entity_events c ON "
                                             "c.project_id=n.project_id AND c.aggregate_kind='function' AND "
                                             "c.entity_id=n.entity_id AND c.event_id=n.event_id "
                                           : " FROM function_current_by_name n JOIN current_entity_events c ON "
                                             "c.project_id=n.project_id AND c.aggregate_kind='function' AND "
                                             "c.entity_id=n.entity_id AND c.event_id=n.event_id ";
        std::string predicate = query_all ? " WHERE c.project_id=? AND c.aggregate_kind='function'" + external_predicate
                                          : " WHERE n.project_id=?";
        if (!query_all) {
            predicate += exact_name_predicate;
            predicate += external_predicate;
        }
        const auto count_sql = use_trigram_index
                                   ? function_matches_cte() + "SELECT COUNT(*) FROM function_matches;"
                                   : namespace_subtree_cte() + "SELECT COUNT(*)" + from + predicate + ";";
        const auto count_rows = [&]() {
            telemetry::Span count_span{"storage.sqlite_entity_query.function_text_search.count",
                                       telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
            count_span.attribute("recode.search.function_search.strategy",
                                 use_trigram_index ? "trigram_named_and_unnamed" : "current_name_index");
            auto rows = connection_->query_text_rows_without_span(
                count_sql, use_trigram_index ? function_matches_values() : make_values());
            if (!rows)
                count_span.fail(rows.error(), "count_function_text_matches");
            else
                count_span.result("counted");
            return rows;
        }();
        if (!count_rows) {
            span.fail(count_rows.error(), "count_function_text_matches");
            return std::unexpected(count_rows.error());
        }
        if (count_rows->size() != 1U || count_rows->front().size() != 1U) {
            const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "SQLite function text-search count returned an unexpected row shape");
            span.fail(error, "validate_function_text_match_count");
            return std::unexpected(error);
        }
        std::size_t total{};
        const auto& count_text = count_rows->front().front();
        const auto [count_end, count_error] =
            std::from_chars(count_text.data(), count_text.data() + count_text.size(), total);
        if (count_error != std::errc{} || count_end != count_text.data() + count_text.size()) {
            const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "SQLite function text-search count is malformed");
            span.fail(error, "parse_function_text_match_count");
            return std::unexpected(error);
        }

        const auto selected_entity_id = query_all ? std::string_view{"c.entity_id"} : std::string_view{"n.entity_id"};
        auto page_sql = use_trigram_index
                            ? function_matches_cte() + "SELECT event_id,entity_id FROM function_matches"
                            : namespace_subtree_cte() + "SELECT c.event_id," + std::string{selected_entity_id} +
                                  from + predicate;
        auto page_values = use_trigram_index ? function_matches_values() : make_values();
        const auto ordered_entity_id = query_all ? std::string_view{"c.entity_id"} : std::string_view{"n.entity_id"};
        if (request.cursor_last_modified_at) {
            page_sql += use_trigram_index
                            ? " WHERE (created_key<? OR (created_key=? AND entity_id>?))"
                            : " AND (c.created_key<? OR (c.created_key=? AND " + std::string{ordered_entity_id} + ">?))";
            const auto timestamp = padded_decimal(*request.cursor_last_modified_at);
            page_values.push_back(timestamp);
            page_values.push_back(timestamp);
            page_values.push_back(request.cursor_entity_id);
        }
        page_sql += use_trigram_index ? " ORDER BY created_key DESC,entity_id ASC LIMIT ?;"
                                      : " ORDER BY c.created_key DESC," + std::string{ordered_entity_id} +
                                            " ASC LIMIT ?;";
        page_values.push_back(std::to_string(request.limit));
        const auto rows = [&]() {
            telemetry::Span page_span{"storage.sqlite_entity_query.function_text_search.page",
                                      telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
            page_span.attribute("recode.search.function_search.strategy",
                                use_trigram_index ? "trigram_named_and_unnamed" : "current_name_index");
            auto selected_rows = connection_->query_text_rows_without_span(page_sql, page_values);
            if (!selected_rows)
                page_span.fail(selected_rows.error(), "read_function_text_search_page");
            else {
                page_span.attribute("recode.storage.sqlite.page.returned_rows",
                                    static_cast<std::int64_t>(selected_rows->size()));
                page_span.result("read");
            }
            return selected_rows;
        }();
        if (!rows) {
            span.fail(rows.error(), "read_function_text_search_page");
            return std::unexpected(rows.error());
        }
        if (rows->size() > request.limit) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "SQLite function text-search page exceeded its requested limit");
            span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(rows->size()));
            span.fail(error, "validate_function_text_search_page");
            return std::unexpected(error);
        }
        const auto selected = [&]() {
            telemetry::Span hydrate_span{"storage.sqlite_entity_query.function_text_search.hydrate",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
            auto hydrated = read_verified_events(*rows, "function", "FunctionStateChanged");
            if (!hydrated)
                hydrate_span.fail(hydrated.error(), "hydrate_function_text_search_page");
            else {
                hydrate_span.attribute("recode.storage.sqlite.page.hydrated_rows",
                                       static_cast<std::int64_t>(hydrated->size()));
                hydrate_span.result("verified");
            }
            return hydrated;
        }();
        if (!selected) {
            span.fail(selected.error(), "hydrate_function_text_search_page");
            return std::unexpected(selected.error());
        }
        SqliteEntityEventPage result{contracts::ProjectModelEnumerationKind::functions, 0U, total,
                                     std::move(*selected)};
        span.attribute("recode.storage.sqlite.page.total_rows", static_cast<std::int64_t>(total));
        span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(result.events.size()));
        span.result("indexed_function_text_search_loaded");
        return result;
    }

    /// Searches indexed symbol text and copies only the visible rows from the pinned SQLite revision.
    /// @param request Search text, visible filter/category, optional keyset cursor, and per-group limit.
    /// @return Exact visible category totals and bounded symbol display rows, or a validation/storage diagnostic.
    [[nodiscard]] core::Result<SqliteSymbolTextSearchPage>
    symbol_text_search_page(const contracts::ProjectModelSymbolTextSearchRequest& request) const {
        telemetry::Span span{"storage.sqlite_entity_query.symbol_text_search", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.search.query_length", static_cast<std::int64_t>(request.query.size()));
        span.attribute("recode.search.filter", request.filter);
        span.attribute("recode.storage.sqlite.page.limit", static_cast<std::int64_t>(request.limit));
        if (!connection_ || request.query.size() > 4096U || request.limit == 0U ||
            request.limit > contracts::maximum_project_model_enumeration_page_size ||
            (request.filter != "all" && request.filter != "functions" && request.filter != "globals") ||
            (request.cursor_last_modified_at.has_value() != !request.cursor_entity_id.empty()) ||
            (request.cursor_last_modified_at && request.page_category.empty())) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Indexed symbol text search is outside its supported bounds");
            span.fail(error, "validate_symbol_text_search");
            return std::unexpected(error);
        }

        const auto qualified_query = sqlite_entity_query_detail::parse_qualified_name_query(request.query);
        const bool is_qualified_query = qualified_query.has_value();
        const auto name_fragment = qualified_query ? qualified_query->name_fragment : std::string_view{request.query};
        std::optional<sqlite_entity_query_detail::NamespaceSubtreeSearch> prefix_namespace;
        if (qualified_query) {
            prefix_namespace = sqlite_entity_query_detail::namespace_subtree_search(qualified_query->namespace_prefix);
        }

        std::string exact_pattern{"%"};
        exact_pattern.reserve(name_fragment.size() + 2U);
        for (const auto character : name_fragment) {
            // SQL wildcard characters remain literal user text in the final predicate.
            if (character == '%' || character == '_' || character == '\\')
                exact_pattern.push_back('\\');
            exact_pattern.push_back(character);
        }
        exact_pattern.push_back('%');
        const auto fts_pattern = "%" + std::string{name_fragment} + "%";
        // FTS5 trigram matching needs at least three characters; shorter text still stays inside SQLite.
        const bool use_trigram_index = !is_qualified_query && request.query.size() >= 3U;
        const bool use_qualified_name_trigram = is_qualified_query && name_fragment.size() >= 3U;
        std::string qualified_candidate_cte;
        std::vector<std::string> qualified_candidate_values;
        if (is_qualified_query) {
            const auto prefix = sqlite_entity_query_detail::namespace_subtree_search(qualified_query->namespace_prefix);
            qualified_candidate_cte =
                "WITH direct_namespace_ids(namespace_id) AS NOT MATERIALIZED ("
                "SELECT namespace_id FROM project_namespaces INDEXED BY project_namespaces_by_search_path "
                "WHERE project_id=? AND current_path COLLATE NOCASE=?), "
                "matching_namespace_ids(namespace_id) AS NOT MATERIALIZED ("
                "SELECT namespace_id FROM project_namespaces INDEXED BY project_namespaces_by_search_path "
                "WHERE project_id=? AND (current_path COLLATE NOCASE=? OR "
                "(current_path COLLATE NOCASE>=? AND current_path COLLATE NOCASE<?))), "
                "matching_symbols(rowid) AS MATERIALIZED (";
            qualified_candidate_values = {project_.value(), std::string{qualified_query->namespace_path},
                                          project_.value(), prefix.exact_path, prefix.lower_bound, prefix.upper_bound};
            std::string candidate_selects;
            if (!name_fragment.empty()) {
                if (use_qualified_name_trigram) {
                    candidate_selects =
                        "SELECT s.rowid FROM symbol_search_fts f CROSS JOIN symbols s ON s.rowid=f.rowid "
                        "WHERE f.name LIKE ? AND s.name LIKE ? ESCAPE '\\' AND s.namespace_id<>'' "
                        "AND s.namespace_id IN (SELECT namespace_id FROM direct_namespace_ids)";
                    qualified_candidate_values.insert(qualified_candidate_values.end(),
                                                      {fts_pattern, exact_pattern});
                } else {
                    candidate_selects =
                        "SELECT s.rowid FROM symbols s INDEXED BY symbols_by_namespace_name "
                        "WHERE s.namespace_id<>'' AND s.namespace_id IN (SELECT namespace_id FROM "
                        "direct_namespace_ids) AND s.name LIKE ? ESCAPE '\\'";
                    qualified_candidate_values.insert(qualified_candidate_values.end(),
                                                      {exact_pattern});
                }
            }
            if (prefix_namespace) {
                if (!candidate_selects.empty())
                    candidate_selects += " UNION ";
                candidate_selects +=
                    "SELECT s.rowid FROM matching_namespace_ids qualified_namespace "
                    "CROSS JOIN symbols s INDEXED BY symbols_by_namespace_name "
                    "WHERE s.namespace_id<>'' AND s.namespace_id=qualified_namespace.namespace_id";
            }
            if (candidate_selects.empty())
                candidate_selects = "SELECT s.rowid FROM symbols s WHERE 0";
            qualified_candidate_cte += candidate_selects + ") ";
        }
        // Preserve the current classifier, including PDB provenance for rows with a weak kind discriminator.
        const std::string global_predicate =
            "(s.kind='data' OR s.source='pdb' OR s.entity_id LIKE 'pdb-%')";
        const std::string import_predicate = "(s.kind='external' OR s.entity_id LIKE 'import-%')";
        const std::string category_expression = "CASE WHEN " + global_predicate +
                                                " THEN 'global' WHEN " + import_predicate +
                                                " THEN 'import' ELSE 'export' END";
        const std::string bucket_expression = request.filter == "all"
                                                  ? "CASE WHEN " + global_predicate +
                                                        " THEN 'globals' ELSE 'functions' END"
                                              : request.filter == "functions" ? category_expression
                                                                                : "'globals'";
        const std::string indexed_from =
            " FROM symbol_search_fts f CROSS JOIN symbols s ON s.rowid=f.rowid "
            "CROSS JOIN current_entity_events c ON c.project_id=? AND c.aggregate_kind='symbol' "
            "AND c.entity_id=s.entity_id ";
        const std::string direct_from =
            " FROM symbols s JOIN current_entity_events c ON c.project_id=? AND c.aggregate_kind='symbol' "
            "AND c.entity_id=s.entity_id ";
        const std::string qualified_from =
            " FROM matching_symbols candidate CROSS JOIN symbols s ON s.rowid=candidate.rowid "
            "JOIN current_entity_events c ON c.project_id=? AND c.aggregate_kind='symbol' "
            "AND c.entity_id=s.entity_id ";
        const std::string from = is_qualified_query ? qualified_from : use_trigram_index ? indexed_from : direct_from;
        // Resolve import display rows to their concrete external FunctionSnapshot when one exists. The correlated
        // lookup uses the qualified-name/external index and returns at most one function for this bounded symbol row.
        const std::string page_from = from +
            "LEFT JOIN function_current_by_name imported_function ON imported_function.project_id=c.project_id AND "
            "imported_function.entity_id=(SELECT MIN(candidate_function.entity_id) "
            "FROM function_current_by_name candidate_function INDEXED BY function_current_by_namespace_name "
            "WHERE candidate_function.project_id=c.project_id AND "
            "candidate_function.namespace_id=s.namespace_id AND candidate_function.name=s.name AND "
            "candidate_function.external=1) "
            "LEFT JOIN functions imported_snapshot ON imported_snapshot.entity_id=imported_function.entity_id ";
        // `symbols` and its FTS index are current-state projections. Exact category totals do not need one lookup
        // into current_entity_events per symbol; keep that join only on bounded result pages that need timestamps.
        const std::string count_indexed_from = " FROM symbol_search_fts f CROSS JOIN symbols s ON s.rowid=f.rowid ";
        const std::string count_direct_from = " FROM symbols s ";
        const std::string qualified_count_from =
            " FROM matching_symbols candidate CROSS JOIN symbols s ON s.rowid=candidate.rowid ";
        const std::string count_from = is_qualified_query ? qualified_count_from
                                             : use_trigram_index ? count_indexed_from : count_direct_from;
        std::string match_predicate;
        if (!is_qualified_query && !request.query.empty()) {
            if (!use_trigram_index)
                match_predicate = " AND ((" + global_predicate +
                                  " AND s.global_search_text LIKE ? ESCAPE '\\') OR (NOT " + global_predicate +
                                  " AND s.name LIKE ? ESCAPE '\\'))";
        }
        std::string eligible_predicate;
        if (request.filter == "functions")
            eligible_predicate = " AND NOT " + global_predicate;
        else if (request.filter == "globals")
            eligible_predicate = " AND " + global_predicate +
                                 " AND s.address IS NOT NULL AND CAST(s.address AS TEXT)<>''";
        else
            eligible_predicate = " AND (NOT " + global_predicate + " OR "
                                 "(s.address IS NOT NULL AND CAST(s.address AS TEXT)<>''))";
        const auto base_values = [&]() {
            if (is_qualified_query)
                return qualified_candidate_values;
            std::vector<std::string> values{project_.value()};
            if (!request.query.empty()) {
                if (use_trigram_index) {
                    values.push_back(fts_pattern);
                    values.push_back(exact_pattern);
                    values.push_back(fts_pattern);
                    values.push_back(exact_pattern);
                } else {
                    values.push_back(exact_pattern);
                    values.push_back(exact_pattern);
                }
            }
            return values;
        };
        const std::string count_identity =
            "CASE WHEN " + global_predicate +
            " THEN COALESCE(s.space,'')||':'||CAST(s.address AS TEXT) ELSE s.entity_id END";
        SqliteSymbolTextSearchPage result;
        const auto merge_count_rows = [&result](const std::vector<std::vector<std::string>>& rows)
            -> core::Result<void> {
            for (const auto& row : rows) {
                if (row.size() != 2U || row[0].empty())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "SQLite symbol-search count returned an unexpected row shape"));
                std::size_t count{};
                const auto [end, parse_error] = std::from_chars(row[1].data(), row[1].data() + row[1].size(), count);
                if (parse_error != std::errc{} || end != row[1].data() + row[1].size())
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::event_corrupt, "SQLite symbol-search count is malformed"));
                result.category_counts.insert_or_assign(row[0], count);
            }
            return {};
        };
        const auto run_count_query = [&](const std::string& sql, const std::vector<std::string>& values,
                                         std::string_view strategy) -> core::Result<void> {
            telemetry::Span count_span{"storage.sqlite_entity_query.symbol_text_search.count",
                                       telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
            count_span.attribute("recode.search.symbol_search.strategy", strategy);
            const auto rows = connection_->query_text_rows_without_span(sql, values);
            if (!rows) {
                count_span.fail(rows.error(), "count_symbol_text_matches");
                return std::unexpected(rows.error());
            }
            if (const auto merged = merge_count_rows(*rows); !merged) {
                count_span.fail(merged.error(), "validate_symbol_text_match_count");
                return merged;
            }
            count_span.attribute("recode.storage.sqlite.page.category_count_rows",
                                 static_cast<std::int64_t>(rows->size()));
            count_span.result("counted");
            return {};
        };
        if (use_trigram_index) {
            const std::vector<std::string> function_search_values{fts_pattern, exact_pattern};
            const std::vector<std::string> global_search_values{fts_pattern, exact_pattern};
            if (request.filter != "globals") {
                const std::string function_bucket = request.filter == "all" ? "'functions'" : category_expression;
                std::string function_count_sql =
                    "SELECT " + function_bucket + ",COUNT(DISTINCT s.entity_id)" + count_indexed_from +
                    "WHERE f.name LIKE ? AND s.name LIKE ? ESCAPE '\\' AND NOT " + global_predicate;
                if (request.filter == "functions")
                    function_count_sql += " GROUP BY " + category_expression;
                function_count_sql.push_back(';');
                if (const auto counted = run_count_query(function_count_sql, function_search_values,
                                                         "trigram_function_names");
                    !counted) {
                    span.fail(counted.error(), "count_symbol_function_matches");
                    return std::unexpected(counted.error());
                }
            }
            if (request.filter != "functions") {
                const std::string global_count_sql =
                    "SELECT 'globals',COUNT(DISTINCT " + count_identity + ")" + count_indexed_from +
                    "WHERE f.global_text LIKE ? AND s.global_search_text LIKE ? ESCAPE '\\' AND " +
                    global_predicate + " AND s.address IS NOT NULL AND CAST(s.address AS TEXT)<>'';";
                if (const auto counted = run_count_query(global_count_sql, global_search_values,
                                                         "trigram_global_symbols");
                    !counted) {
                    span.fail(counted.error(), "count_symbol_global_matches");
                    return std::unexpected(counted.error());
                }
            }
            span.attribute("recode.search.symbol_search.strategy", "trigram_partitioned_index");
        } else if (request.query.empty()) {
            // The all-symbols default page needs exact totals, but a CASE + COUNT(DISTINCT) forces SQLite to build
            // one temp B-tree across the complete symbol table. Function identities are unique in `symbols`; global
            // display identities are unique addresses, so count those two projection families independently.
            if (request.filter != "globals") {
                const std::string function_bucket = request.filter == "all" ? "'functions'" : category_expression;
                std::string function_count_sql = "SELECT " + function_bucket + ",COUNT(*) FROM symbols s WHERE NOT " +
                                                 global_predicate;
                if (request.filter == "functions")
                    function_count_sql += " GROUP BY " + category_expression;
                function_count_sql.push_back(';');
                if (const auto counted = run_count_query(function_count_sql, {}, "current_symbol_projection");
                    !counted) {
                    span.fail(counted.error(), "count_symbol_function_matches");
                    return std::unexpected(counted.error());
                }
            }
            if (request.filter != "functions") {
                const std::string global_count_sql =
                    "SELECT 'globals',COUNT(*) FROM (SELECT " + count_identity + " AS identity FROM symbols s "
                    "WHERE " + global_predicate + " AND s.address IS NOT NULL AND CAST(s.address AS TEXT)<>'' "
                    "GROUP BY identity);";
                if (const auto counted = run_count_query(global_count_sql, {}, "current_global_address_projection");
                    !counted) {
                    span.fail(counted.error(), "count_symbol_global_matches");
                    return std::unexpected(counted.error());
                }
            }
        } else {
            const std::string count_sql =
                "SELECT " + bucket_expression + ",COUNT(DISTINCT " + count_identity + ")" + count_from + "WHERE 1=1" +
                match_predicate + eligible_predicate + " GROUP BY " + bucket_expression + ";";
            auto count_values = base_values();
            if (!is_qualified_query)
                count_values.erase(count_values.begin());
            const auto complete_count_sql = is_qualified_query ? qualified_candidate_cte + count_sql : count_sql;
            if (const auto counted = run_count_query(complete_count_sql, count_values,
                                                     is_qualified_query ? "qualified_namespace_index"
                                                                        : "current_symbol_projection");
                !counted) {
                span.fail(counted.error(), "count_symbol_text_matches");
                return std::unexpected(counted.error());
            }
            span.attribute("recode.search.symbol_search.strategy", "current_symbol_projection");
        }

        std::vector<std::pair<std::string, std::string>> page_groups;
        const auto add_page_group = [&](std::string group, std::string category_predicate) {
            if (!request.page_category.empty() && group != request.page_category)
                return;
            if (request.filter == "functions" && request.category_filter != "all" &&
                request.category_filter != "internal" && request.category_filter != group)
                return;
            if (request.filter == "functions" && request.category_filter == "internal")
                return;
            page_groups.emplace_back(std::move(group), std::move(category_predicate));
        };
        if (request.filter == "all") {
            add_page_group("functions", "NOT " + global_predicate);
            add_page_group("globals", global_predicate + " AND s.address IS NOT NULL AND CAST(s.address AS TEXT)<>''");
        } else if (request.filter == "functions") {
            add_page_group("import", "NOT " + global_predicate + " AND " + import_predicate);
            add_page_group("export", "NOT " + global_predicate + " AND NOT " + import_predicate);
        } else {
            add_page_group("globals", global_predicate + " AND s.address IS NOT NULL AND CAST(s.address AS TEXT)<>''");
        }

        for (const auto& [group, category_predicate] : page_groups) {
            const auto global_group = group == "globals";
            auto values = is_qualified_query ? base_values()
                          : use_trigram_index ? std::vector<std::string>{project_.value(), fts_pattern, exact_pattern}
                                               : base_values();
            if (is_qualified_query)
                values.push_back(project_.value());
            std::string page_sql = "SELECT s.entity_id,s.name,s.namespace,s.namespace_id,s.comment,s.space,"
                                   "CAST(s.address AS TEXT)," + category_expression + ",c.created_key,"
                                   "COALESCE(imported_function.entity_id,''),COALESCE(imported_snapshot.space,''),"
                                   "COALESCE(CAST(imported_snapshot.entry_address AS TEXT),'')" + page_from;
            if (use_trigram_index) {
                page_sql += global_group ? "WHERE f.global_text LIKE ? AND s.global_search_text LIKE ? ESCAPE '\\'"
                                : "WHERE f.name LIKE ? AND s.name LIKE ? ESCAPE '\\'";
                page_sql += eligible_predicate + " AND " + category_predicate;
            } else {
                page_sql += "WHERE 1=1" + match_predicate + eligible_predicate + " AND " + category_predicate;
            }
            if (request.cursor_last_modified_at) {
                // Current-event timestamps are zero-padded decimal keys, so lexical comparison preserves numeric order.
                page_sql += " AND (c.created_key<? OR (c.created_key=? AND s.entity_id>?))";
                const auto timestamp = padded_decimal(*request.cursor_last_modified_at);
                values.push_back(timestamp);
                values.push_back(timestamp);
                values.push_back(request.cursor_entity_id);
            }
            page_sql += " ORDER BY c.created_key DESC,s.entity_id ASC LIMIT CAST(? AS INTEGER);";
            values.push_back(std::to_string(request.limit));
            if (is_qualified_query)
                page_sql = qualified_candidate_cte + page_sql;
            const auto rows = connection_->query_text_rows_without_span(page_sql, values);
            if (!rows) {
                span.fail(rows.error(), "read_symbol_text_search_page");
                return std::unexpected(rows.error());
            }
            if (rows->size() > request.limit) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "SQLite symbol-search page exceeded its per-group row bound");
                span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(rows->size()));
                span.fail(error, "validate_symbol_text_search_page");
                return std::unexpected(error);
            }
            for (const auto& row : *rows) {
                if (row.size() != 12U || row[0].empty() || row[7].empty() || row[8].empty()) {
                    const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "SQLite symbol-search page contains an incomplete result row");
                    span.fail(error, "validate_symbol_text_search_row");
                    return std::unexpected(error);
                }
                std::uint64_t timestamp{};
                const auto [end, parse_error] =
                    std::from_chars(row[8].data(), row[8].data() + row[8].size(), timestamp);
                if (parse_error != std::errc{} || end != row[8].data() + row[8].size()) {
                    const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "SQLite symbol-search row has an invalid event timestamp");
                    span.fail(error, "parse_symbol_text_search_timestamp");
                    return std::unexpected(error);
                }
                std::optional<core::Address> address;
                if (!row[6].empty()) {
                    if (row[5].empty()) {
                        const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "SQLite symbol-search address has no address space");
                        span.fail(error, "validate_symbol_text_search_address");
                        return std::unexpected(error);
                    }
                    std::uint64_t offset{};
                    const auto [address_end, address_error] =
                        std::from_chars(row[6].data(), row[6].data() + row[6].size(), offset);
                    if (address_error != std::errc{} || address_end != row[6].data() + row[6].size()) {
                        const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "SQLite symbol-search row has an invalid address");
                        span.fail(error, "parse_symbol_text_search_address");
                        return std::unexpected(error);
                    }
                    address.emplace(core::Address{core::AddressSpaceId{row[5]}, offset});
                }
                std::optional<std::string> function_entity_id;
                std::optional<core::Address> function_address;
                if (!row[9].empty()) {
                    if (row[10].empty() || row[11].empty()) {
                        const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "SQLite import function result has no entry address");
                        span.fail(error, "validate_symbol_import_function");
                        return std::unexpected(error);
                    }
                    std::uint64_t function_offset{};
                    const auto [function_end, function_error] =
                        std::from_chars(row[11].data(), row[11].data() + row[11].size(), function_offset);
                    if (function_error != std::errc{} || function_end != row[11].data() + row[11].size()) {
                        const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "SQLite import function entry address is malformed");
                        span.fail(error, "parse_symbol_import_function_address");
                        return std::unexpected(error);
                    }
                    function_entity_id = row[9];
                    function_address.emplace(core::Address{core::AddressSpaceId{row[10]}, function_offset});
                }
                // Older projection checkpoints may still carry the pre-canonical SQL spelling. Normalize the
                // selected row at the query boundary; this stays bounded by the requested page and avoids a
                // project-wide migration on the interactive open path.
                result.rows.push_back({row[0], core::source_symbol_identifier(row[1]), row[2], row[3], row[4],
                                       std::move(address), row[7], std::move(function_entity_id),
                                       std::move(function_address), group, timestamp});
            }
        }

        std::size_t total_matches{};
        for (const auto& [category, count] : result.category_counts) {
            static_cast<void>(category);
            total_matches += count;
        }
        span.attribute("recode.storage.sqlite.page.total_rows", static_cast<std::int64_t>(total_matches));
        span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(result.rows.size()));
        span.result("indexed_symbol_text_search_loaded");
        return result;
    }

    /// Searches current type and field documents in SQLite and hydrates only the parent types on the result pages.
    /// @param request Literal search text, category/group selection, optional keyset cursor, and page limit.
    /// @return Exact category totals and bounded matches with unique verified type events, or a query diagnostic.
    [[nodiscard]] core::Result<SqliteTypeTextSearchPage>
    type_text_search_page(const contracts::ProjectModelTypeTextSearchRequest& request) const {
        telemetry::Span span{"storage.sqlite_entity_query.type_text_search", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.search.query_length", static_cast<std::int64_t>(request.query.size()));
        span.attribute("recode.storage.sqlite.page.limit", static_cast<std::int64_t>(request.limit));
        span.attribute("recode.storage.sqlite.type_search.count_only_selected_category",
                       request.count_only_selected_category);
        span.attribute("recode.storage.sqlite.type_search.type_candidates_only", request.type_candidates_only);
        if (!connection_ || !event_store_ || request.query.size() > 4096U || request.limit == 0U ||
            request.limit > contracts::maximum_project_model_enumeration_page_size ||
            (request.filter != "all" && request.filter != "types" && request.filter != "fields") ||
            (request.cursor_last_modified_at.has_value() != !request.cursor_entity_id.empty()) ||
            (request.cursor_last_modified_at && request.page_category.empty()) ||
            (request.count_only_selected_category &&
             (request.filter != "types" || request.category_filter.empty() || request.category_filter == "all" ||
              request.page_category != request.category_filter)) ||
            (request.filter != "types" && request.category_filter != "all") ||
            (request.type_candidates_only &&
             (request.filter != "types" || request.category_filter != "all" || request.query.empty() ||
              !request.page_category.empty() || request.cursor_last_modified_at ||
              !request.cursor_entity_id.empty()))) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Indexed type text search is outside its supported bounds");
            span.fail(error, "validate_type_text_search");
            return std::unexpected(error);
        }

        if (request.query.empty()) {
            span.attribute("recode.storage.sqlite.type_search.strategy", "ordered_page_and_category_counts");
            const std::vector<std::string> project_value{project_.value()};
            const auto count_rows = connection_->query_text_rows_without_span(
                "SELECT category,document_count FROM data_type_search_category_counts "
                "WHERE project_id=? AND document_count>0 ORDER BY category;",
                project_value);
            if (!count_rows) {
                span.fail(count_rows.error(), "read_type_text_search_category_counts");
                return std::unexpected(count_rows.error());
            }
            if (count_rows->size() > 16U) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "SQLite type-search category summary exceeded its bounded category count");
                span.fail(error, "validate_type_text_search_category_count");
                return std::unexpected(error);
            }

            SqliteTypeTextSearchPage result;
            std::vector<std::pair<std::string, std::size_t>> categories;
            categories.reserve(count_rows->size());
            std::size_t total_matches{};
            std::size_t type_count{};
            std::size_t field_count{};
            for (const auto& row : *count_rows) {
                if (row.size() != 2U || row[0].empty()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "SQLite type-search category summary returned an unexpected row shape");
                    span.fail(error, "validate_type_text_search_category_summary");
                    return std::unexpected(error);
                }
                std::size_t count{};
                const auto [end, parse_error] =
                    std::from_chars(row[1].data(), row[1].data() + row[1].size(), count);
                if (parse_error != std::errc{} || end != row[1].data() + row[1].size() || count == 0U) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "SQLite type-search category summary contains a malformed count");
                    span.fail(error, "parse_type_text_search_category_summary");
                    return std::unexpected(error);
                }
                categories.emplace_back(row[0], count);
                total_matches += count;
                if (row[0] == "field")
                    field_count += count;
                else
                    type_count += count;
                if (request.filter == "types")
                    result.category_counts.emplace(row[0], count);
            }
            if (request.filter == "fields") {
                if (field_count != 0U)
                    result.category_counts.emplace("fields", field_count);
            } else if (request.filter == "all") {
                if (type_count != 0U)
                    result.category_counts.emplace("types", type_count);
                if (field_count != 0U)
                    result.category_counts.emplace("fields", field_count);
            }
            total_matches = 0U;
            for (const auto& [group, count] : result.category_counts) {
                static_cast<void>(group);
                total_matches += count;
            }

            std::string bounded_categories_sql;
            std::vector<std::string> page_values;
            const auto cursor_key = request.cursor_last_modified_at
                                        ? std::optional<std::string>{padded_decimal(*request.cursor_last_modified_at)}
                                        : std::nullopt;
            for (const auto& [category, count] : categories) {
                static_cast<void>(count);
                if (request.filter == "fields" && category != "field")
                    continue;
                if (request.filter == "types" && !request.category_filter.empty() &&
                    request.category_filter != "all" &&
                    category != request.category_filter)
                    continue;
                const std::string result_group = request.filter == "types"
                                                     ? category
                                                     : category == "field" ? "fields" : "types";
                if (!request.page_category.empty() && result_group != request.page_category)
                    continue;

                if (!bounded_categories_sql.empty())
                    bounded_categories_sql += " UNION ALL ";
                bounded_categories_sql +=
                    "SELECT * FROM (SELECT p.result_id,p.type_id,p.category,p.created_key "
                    "FROM data_type_search_page_documents p WHERE p.project_id=? AND p.category=?";
                page_values.push_back(project_.value());
                page_values.push_back(category);
                if (cursor_key) {
                    bounded_categories_sql +=
                        " AND (p.created_key<? OR (p.created_key=? AND p.result_id>?))";
                    page_values.push_back(*cursor_key);
                    page_values.push_back(*cursor_key);
                    page_values.push_back(request.cursor_entity_id);
                }
                bounded_categories_sql +=
                    " ORDER BY p.created_key DESC,p.result_id ASC LIMIT CAST(? AS INTEGER))";
                page_values.push_back(std::to_string(request.limit));
            }

            if (!bounded_categories_sql.empty()) {
                const std::string page_sql =
                    "WITH bounded AS (" + bounded_categories_sql + "), ranked AS ("
                    "SELECT p.result_id,p.type_id,p.category,p.created_key," +
                    (request.filter == "types" ? "p.category" :
                     "CASE WHEN p.category='field' THEN 'fields' ELSE 'types' END") +
                    " AS result_group,ROW_NUMBER() OVER(PARTITION BY " +
                    (request.filter == "types" ? "p.category" :
                     "CASE WHEN p.category='field' THEN 'fields' ELSE 'types' END") +
                    " ORDER BY p.created_key DESC,p.result_id ASC) AS page_number FROM bounded p) "
                    "SELECT d.event_id,p.type_id,p.result_id,p.category,"
                    "COALESCE((SELECT file.relative_path FROM current_generated_source_members member "
                    "JOIN generated_source_files file ON file.project_id=member.project_id "
                    "AND file.file_id=member.file_id "
                    "WHERE member.project_id=d.project_id AND member.entity_kind='type' AND member.role='declaration' "
                    "AND member.entity_id=p.type_id "
                    "ORDER BY file.relative_path DESC LIMIT 1),"
                    "'types/'||CASE WHEN p.category='field' THEN d.parent_name ELSE d.name END||'.h'),"
                    "p.created_key FROM ranked p JOIN data_type_search_documents d ON "
                    "d.project_id=? AND d.result_id=p.result_id AND d.type_id=p.type_id "
                    "JOIN current_entity_events current ON current.project_id=d.project_id AND "
                    "current.aggregate_kind='type' AND current.entity_id=p.type_id AND "
                    "current.event_id=d.event_id WHERE p.page_number<=CAST(? AS INTEGER) "
                    "ORDER BY p.result_group,p.page_number;";
                page_values.push_back(project_.value());
                page_values.push_back(std::to_string(request.limit));
                const auto rows = connection_->query_text_rows_without_span(page_sql, page_values);
                if (!rows) {
                    span.fail(rows.error(), "read_ordered_type_text_search_page");
                    return std::unexpected(rows.error());
                }
                const auto maximum_page_rows = request.limit * std::max<std::size_t>(1U, result.category_counts.size());
                if (rows->size() > maximum_page_rows) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "SQLite ordered type-search page exceeded its category-derived row bound");
                    span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(rows->size()));
                    span.fail(error, "validate_ordered_type_text_search_page");
                    return std::unexpected(error);
                }

                std::vector<std::vector<std::string>> type_event_rows;
                std::unordered_set<std::string> selected_type_ids;
                type_event_rows.reserve(rows->size());
                result.matches.reserve(rows->size());
                for (const auto& row : *rows) {
                    if (row.size() != 6U || row[0].empty() || row[1].empty() || row[2].empty() ||
                        row[3].empty() || row[4].empty() || row[5].empty()) {
                        const auto error = core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "SQLite ordered type-search page contains an incomplete result row");
                        span.fail(error, "validate_ordered_type_text_search_row");
                        return std::unexpected(error);
                    }
                    std::uint64_t timestamp{};
                    const auto [end, parse_error] =
                        std::from_chars(row[5].data(), row[5].data() + row[5].size(), timestamp);
                    if (parse_error != std::errc{} || end != row[5].data() + row[5].size()) {
                        const auto error = core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "SQLite ordered type-search row has an invalid event timestamp");
                        span.fail(error, "parse_ordered_type_text_search_timestamp");
                        return std::unexpected(error);
                    }
                    result.matches.push_back({row[2], row[1], row[3], row[4], timestamp});
                    if (selected_type_ids.emplace(row[1]).second)
                        type_event_rows.push_back({row[0], row[1]});
                }
                auto selected_events = read_verified_events(type_event_rows, "type", "TypeStateChanged");
                if (!selected_events) {
                    span.fail(selected_events.error(), "hydrate_ordered_type_text_search_page");
                    return std::unexpected(selected_events.error());
                }
                result.type_events = std::move(*selected_events);
            }
            span.attribute("recode.storage.sqlite.page.total_rows", static_cast<std::int64_t>(total_matches));
            span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(result.matches.size()));
            span.attribute("recode.storage.sqlite.type_search.parent_event_count",
                           static_cast<std::int64_t>(result.type_events.size()));
            span.result("ordered_page_and_category_counts");
            return result;
        }

        const auto qualified_query = sqlite_entity_query_detail::parse_qualified_name_query(request.query);
        const bool is_qualified_query = qualified_query.has_value();
        const auto name_fragment = qualified_query ? qualified_query->name_fragment : std::string_view{request.query};
        std::optional<sqlite_entity_query_detail::NamespaceSubtreeSearch> prefix_namespace;
        if (qualified_query) {
            prefix_namespace = sqlite_entity_query_detail::namespace_subtree_search(qualified_query->namespace_prefix);
        }

        std::string exact_pattern{"%"};
        exact_pattern.reserve(name_fragment.size() + 2U);
        std::string prefix_pattern;
        prefix_pattern.reserve(name_fragment.size() + 1U);
        for (const auto character : name_fragment) {
            // Escape SQL LIKE metacharacters so a user-entered percent or underscore remains literal search text.
            if (character == '%' || character == '_' || character == '\\')
                exact_pattern.push_back('\\');
            exact_pattern.push_back(character);
            if (character == '%' || character == '_' || character == '\\')
                prefix_pattern.push_back('\\');
            prefix_pattern.push_back(character);
        }
        exact_pattern.push_back('%');
        prefix_pattern.push_back('%');
        const auto fts_pattern = "%" + std::string{name_fragment} + "%";
        const auto fts_match = sqlite_entity_query_detail::fts_trigram_conjunction(name_fragment);
        std::string qualified_type_candidate_cte;
        std::vector<std::string> qualified_type_candidate_values;
        if (is_qualified_query) {
            qualified_type_candidate_cte =
                "WITH direct_namespace_ids(namespace_id) AS NOT MATERIALIZED ("
                "SELECT namespace_id FROM project_namespaces INDEXED BY project_namespaces_by_search_path "
                "WHERE project_id=? AND current_path COLLATE NOCASE=?), "
                "matching_namespace_ids(namespace_id) AS NOT MATERIALIZED ("
                "SELECT namespace_id FROM project_namespaces INDEXED BY project_namespaces_by_search_path "
                "WHERE project_id=? AND (current_path COLLATE NOCASE=? OR "
                "(current_path COLLATE NOCASE>=? AND current_path COLLATE NOCASE<?))), ";
            qualified_type_candidate_values = {
                project_.value(), std::string{qualified_query->namespace_path}, project_.value(),
                prefix_namespace->exact_path, prefix_namespace->lower_bound, prefix_namespace->upper_bound};
            std::string matched_type_selects;
            if (!name_fragment.empty()) {
                if (fts_match) {
                    matched_type_selects =
                        "SELECT d.result_id FROM data_type_search_fts f "
                        "CROSS JOIN data_type_search_documents d ON d.rowid=f.rowid "
                        "WHERE data_type_search_fts MATCH ? AND d.project_id=? AND d.category<>'field' "
                        "AND d.namespace_id IN (SELECT namespace_id FROM direct_namespace_ids) "
                        "AND d.name LIKE ? ESCAPE '\\'";
                    qualified_type_candidate_values.insert(
                        qualified_type_candidate_values.end(),
                        {*fts_match, project_.value(), exact_pattern});
                } else {
                    matched_type_selects =
                        "SELECT d.result_id FROM data_type_search_documents d "
                        "INDEXED BY data_type_search_by_namespace_id "
                        "WHERE d.project_id=? AND d.namespace_id IN (SELECT namespace_id FROM direct_namespace_ids) "
                        "AND d.category<>'field' "
                        "AND d.name LIKE ? ESCAPE '\\'";
                    qualified_type_candidate_values.insert(qualified_type_candidate_values.end(),
                                                           {project_.value(), exact_pattern});
                }
            }
            if (prefix_namespace) {
                if (!matched_type_selects.empty())
                    matched_type_selects += " UNION ";
                matched_type_selects +=
                    "SELECT d.result_id FROM matching_namespace_ids qualified_namespace "
                    "CROSS JOIN data_type_search_documents d "
                    "INDEXED BY data_type_search_by_namespace_id "
                    "WHERE d.project_id=? AND d.namespace_id=qualified_namespace.namespace_id "
                    "AND d.category<>'field'";
                qualified_type_candidate_values.push_back(project_.value());
            }
            if (matched_type_selects.empty())
                matched_type_selects = "SELECT '' AS type_id WHERE 0";

            qualified_type_candidate_cte += "matching_type_ids(type_id) AS MATERIALIZED (" + matched_type_selects +
                                           "), matching_search_rows(rowid) AS MATERIALIZED (";
            if (request.type_candidates_only) {
                qualified_type_candidate_cte +=
                    "SELECT d.rowid FROM data_type_search_documents d WHERE d.project_id=? "
                    "AND d.category<>'field' AND d.result_id IN (SELECT type_id FROM matching_type_ids)) ";
                qualified_type_candidate_values.push_back(project_.value());
            } else {
                qualified_type_candidate_cte +=
                    "SELECT d.rowid FROM data_type_search_documents d WHERE d.project_id=? "
                    "AND d.category<>'field' AND d.result_id IN (SELECT type_id FROM matching_type_ids) UNION "
                    "SELECT d.rowid FROM data_type_search_documents d INDEXED BY data_type_search_by_type "
                    "WHERE d.project_id=? AND d.category='field' AND "
                    "d.type_id IN (SELECT type_id FROM matching_type_ids) UNION "
                    "SELECT d.rowid FROM data_type_search_documents d INDEXED BY data_type_search_by_field_type "
                    "WHERE d.project_id=? AND d.category='field' AND "
                    "d.field_type_id IN (SELECT type_id FROM matching_type_ids)) ";
                qualified_type_candidate_values.push_back(project_.value());
                qualified_type_candidate_values.push_back(project_.value());
                qualified_type_candidate_values.push_back(project_.value());
            }
        }
        bool use_indexed_candidates{};
        if (fts_match && !is_qualified_query) {
            if (request.type_candidates_only) {
                use_indexed_candidates = true;
            } else {
                const auto field_type_index = connection_->scalar_u64(
                    "SELECT EXISTS(SELECT 1 FROM sqlite_schema WHERE type='index' "
                    "AND name='data_type_search_by_field_type');",
                    {});
                if (!field_type_index) {
                    span.fail(field_type_index.error(), "inspect_type_field_search_index");
                    return std::unexpected(field_type_index.error());
                }
                use_indexed_candidates = *field_type_index != 0U;
            }
        }
        const bool use_prefix_candidates =
            !is_qualified_query && !fts_match && request.query.size() <= 2U &&
            std::ranges::all_of(request.query, [](unsigned char value) {
                return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') ||
                       (value >= '0' && value <= '9') || value == '_';
            });
        span.attribute("recode.storage.sqlite.type_search.strategy",
                       is_qualified_query ? "qualified_namespace_and_name_indexes"
                       : use_indexed_candidates ? "materialized_trigram_candidates"
                       : use_prefix_candidates ? "materialized_name_prefix_candidates"
                                                : "project_document_scan");
        const std::string result_group = request.filter == "types"
                                             ? "d.category"
                                             : "CASE WHEN d.category='field' THEN 'fields' ELSE 'types' END";
        const std::string relative_path =
            "COALESCE((SELECT file.relative_path FROM current_generated_source_members member "
            "JOIN generated_source_files file ON file.project_id=member.project_id AND file.file_id=member.file_id "
            "WHERE member.project_id=d.project_id AND member.entity_kind='type' AND member.role='declaration' "
            "AND member.entity_id=d.type_id "
            "ORDER BY file.relative_path DESC LIMIT 1),"
            "'types/'||CASE WHEN d.category='field' THEN d.parent_name ELSE d.name END||'.h')";
        // Keep the compact file table and FTS-selected type IDs outside the larger membership/document tables.
        // Field documents already index their parent type name/path in FTS. Keep exact text, current-path, referenced
        // type-name, and path-fallback matches as separate candidate sources so broad counts avoid correlated
        // per-document path/type probes.
        const std::string candidate_cte = is_qualified_query
            ? qualified_type_candidate_cte
            : use_indexed_candidates
            ? (request.type_candidates_only
                   ? std::string{"WITH matching_search_rows AS MATERIALIZED ("
                                "SELECT f.rowid FROM data_type_search_fts f "
                                "CROSS JOIN data_type_search_documents d ON d.rowid=f.rowid "
                                "WHERE data_type_search_fts MATCH ? AND d.project_id=? AND d.category<>'field')"}
                   : std::string{"WITH matching_type_ids AS MATERIALIZED ("
              "SELECT d.result_id AS type_id,(d.name LIKE ? ESCAPE '\\') AS name_matches,"
              "(('types/'||d.name||'.h') LIKE ? ESCAPE '\\') AS fallback_path_matches,"
              "NOT EXISTS(SELECT 1 FROM current_generated_source_members member WHERE "
              "member.project_id=d.project_id AND member.entity_kind='type' AND member.role='declaration' "
              "AND member.entity_id=d.type_id) AS missing_declaration "
              "FROM data_type_search_fts f "
              "CROSS JOIN data_type_search_documents d ON d.rowid=f.rowid "
              "WHERE data_type_search_fts MATCH ? AND d.project_id=? AND d.category<>'field'), "
              "matching_search_rows AS MATERIALIZED ("
              "SELECT f.rowid FROM data_type_search_fts f "
              "CROSS JOIN data_type_search_documents d ON d.rowid=f.rowid "
              "WHERE data_type_search_fts MATCH ? AND d.project_id=? AND d.search_text LIKE ? ESCAPE '\\' UNION "
              "SELECT d.rowid FROM generated_source_files file "
              "CROSS JOIN current_generated_source_members member INDEXED BY current_generated_source_members_by_file "
              "ON member.project_id=file.project_id AND member.file_id=file.file_id AND member.entity_kind='type' "
              "AND member.role='declaration' "
              "JOIN data_type_search_documents d ON d.project_id=member.project_id AND d.type_id=member.entity_id "
              "WHERE file.project_id=? AND file.relative_path LIKE ? ESCAPE '\\' UNION "
              "SELECT d.rowid FROM matching_type_ids target "
              "CROSS JOIN data_type_search_documents d INDEXED BY data_type_search_by_field_type "
              "WHERE d.project_id=? AND d.category='field' AND d.field_type_id=target.type_id "
              "AND target.name_matches UNION "
              "SELECT d.rowid FROM matching_type_ids target "
              "CROSS JOIN data_type_search_documents d INDEXED BY data_type_search_by_type "
              "WHERE d.project_id=? AND d.category='field' AND d.type_id=target.type_id "
              "AND target.fallback_path_matches AND target.missing_declaration)"})
            : use_prefix_candidates
                  ? "WITH matching_search_rows AS MATERIALIZED ("
                    "SELECT d.rowid FROM data_type_search_documents d "
                    "INDEXED BY data_type_search_by_name_prefix "
                    "WHERE d.project_id=? AND d.name LIKE ? ESCAPE '\\' "
                    + (request.type_candidates_only ? std::string{"AND d.category<>'field' "} : std::string{}) +
                    "UNION SELECT d.rowid FROM data_type_search_documents d "
                    "INDEXED BY data_type_search_by_namespace_prefix "
                    "WHERE d.project_id=? AND d.category<>'field' AND d.namespace LIKE ? ESCAPE '\\')"
                  : std::string{};
        std::string document_predicate = " WHERE d.project_id=?";
        if (request.filter == "fields")
            document_predicate += " AND d.category='field'";
        if (request.type_candidates_only)
            document_predicate += " AND d.category<>'field'";
        if (!is_qualified_query && !request.query.empty()) {
            if (use_indexed_candidates && !request.type_candidates_only) {
                // The materialized FTS/path/type candidate CTE already contains exact text-search matches.
            } else if (use_indexed_candidates)
                document_predicate += " AND (d.search_text LIKE ? ESCAPE '\\' OR ";
            else if (use_prefix_candidates)
                document_predicate += " AND (d.name LIKE ? ESCAPE '\\' OR "
                                      "(d.category<>'field' AND d.namespace LIKE ? ESCAPE '\\'))";
            else
                document_predicate += " AND ((search.search_text LIKE ? AND d.search_text LIKE ? ESCAPE '\\') OR ";
            if (!use_prefix_candidates && !(use_indexed_candidates && !request.type_candidates_only))
                document_predicate += relative_path + " LIKE ? ESCAPE '\\' OR (d.field_type_id<>'' AND EXISTS("
                                      "SELECT 1 FROM data_types target WHERE target.entity_id=d.field_type_id "
                                      "AND target.name LIKE ? ESCAPE '\\')))";
        }
        // Search documents are transactionally maintained with their current type event. Counts can read this
        // canonical document projection directly; the current-event join is needed only to order/hydrate the page.
        const std::string predicate = document_predicate;
        const auto search_parameters = [&]() {
            if (is_qualified_query) {
                auto values = qualified_type_candidate_values;
                values.push_back(project_.value());
                return values;
            }
            std::vector<std::string> values;
            if (use_indexed_candidates) {
                if (request.type_candidates_only)
                    values = {*fts_match, project_.value()};
                else
                    values = {exact_pattern, exact_pattern, *fts_match, project_.value(), *fts_match,
                              project_.value(), exact_pattern, project_.value(), exact_pattern, project_.value(),
                              project_.value()};
            } else if (use_prefix_candidates) {
                values = {project_.value(), prefix_pattern, project_.value(), prefix_pattern};
            }
            values.push_back(project_.value());
            if (!request.query.empty()) {
                if (!use_indexed_candidates && !use_prefix_candidates)
                    values.push_back(fts_pattern);
                if (use_prefix_candidates) {
                    values.push_back(prefix_pattern);
                    values.push_back(prefix_pattern);
                } else if (!use_indexed_candidates || request.type_candidates_only) {
                    values.push_back(exact_pattern);
                    values.push_back(exact_pattern);
                    values.push_back(exact_pattern);
                }
            }
            return values;
        };
        // Search longer identifier queries through FTS and one- or two-character names through prefix B-trees.
        // Free-form queries retain substring matching; empty queries use the maintained project/category index.
        // CROSS JOIN is an intentional SQLite join-order barrier: candidate row IDs drive rowid lookups instead of
        // letting the planner scan the project/category index and test membership afterward.
        const bool materialized_candidates = is_qualified_query || use_indexed_candidates || use_prefix_candidates;
        const std::string source = materialized_candidates
            ? " FROM matching_search_rows candidate "
              "CROSS JOIN data_type_search_documents d ON d.rowid=candidate.rowid "
              "JOIN current_entity_events current ON current.project_id=d.project_id AND "
              "current.aggregate_kind='type' AND current.entity_id=d.type_id AND current.event_id=d.event_id "
            : " FROM data_type_search_documents d JOIN current_entity_events current ON "
              "current.project_id=d.project_id AND current.aggregate_kind='type' AND "
              "current.entity_id=d.type_id AND current.event_id=d.event_id " +
                  (request.query.empty()
                       ? std::string{}
                       : "JOIN data_type_search_fts search ON search.rowid=d.rowid ");
        const std::string count_source = materialized_candidates
            ? " FROM matching_search_rows candidate "
              "CROSS JOIN data_type_search_documents d ON d.rowid=candidate.rowid "
            : " FROM data_type_search_documents d " +
                  (request.query.empty() ? std::string{} : "JOIN data_type_search_fts search ON search.rowid=d.rowid ");

        auto count_predicate = predicate;
        auto count_parameters = search_parameters();
        if (request.count_only_selected_category) {
            count_predicate += " AND d.category=?";
            count_parameters.push_back(request.category_filter);
        }
        const auto count_rows = [&]() {
            telemetry::Span count_span{"storage.sqlite_entity_query.type_text_search.count",
                                       telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
            count_span.attribute("recode.storage.sqlite.type_search.strategy",
                                 is_qualified_query ? "qualified_namespace_and_name_indexes"
                                 : use_indexed_candidates ? "materialized_trigram_candidates"
                                 : use_prefix_candidates ? "materialized_name_prefix_candidates"
                                                         : "project_document_scan");
            auto counted_rows = connection_->query_text_rows_without_span(
                (materialized_candidates ? candidate_cte + " " : std::string{}) + "SELECT " + result_group +
                    ",d.category,COUNT(*)" + count_source + count_predicate + " GROUP BY " + result_group +
                    ",d.category ORDER BY d.category;",
                count_parameters);
            if (!counted_rows)
                count_span.fail(counted_rows.error(), "count_type_text_matches");
            else {
                count_span.attribute("recode.storage.sqlite.type_search.category_rows",
                                     static_cast<std::int64_t>(counted_rows->size()));
                count_span.result("counted");
            }
            return counted_rows;
        }();
        if (!count_rows) {
            span.fail(count_rows.error(), "count_type_text_matches");
            auto error = count_rows.error();
            error.message = "Type text-search count query failed: " + error.message;
            return std::unexpected(std::move(error));
        }
        if (count_rows->size() > 16U) {
            const auto error = core::Error::make(
                core::DiagnosticCode::projection_failure,
                "SQLite type-search count exceeded its bounded document category count");
            span.fail(error, "validate_type_text_search_category_count");
            return std::unexpected(error);
        }
        SqliteTypeTextSearchPage result;
        std::vector<std::pair<std::string, std::size_t>> matching_category_counts;
        matching_category_counts.reserve(count_rows->size());
        for (const auto& row : *count_rows) {
            if (row.size() != 3U || row[0].empty() || row[1].empty()) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "SQLite type-search count returned an unexpected row shape");
                span.fail(error, "validate_type_text_match_count");
                return std::unexpected(error);
            }
            std::size_t count{};
            const auto [end, parse_error] = std::from_chars(row[2].data(), row[2].data() + row[2].size(), count);
            if (parse_error != std::errc{} || end != row[2].data() + row[2].size()) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "SQLite type-search count is malformed");
                span.fail(error, "parse_type_text_match_count");
                return std::unexpected(error);
            }
            result.category_counts[row[0]] += count;
            matching_category_counts.emplace_back(row[1], count);
        }

        std::string page_predicate = predicate + " AND (?='' OR " + result_group + "=?)";
        page_predicate += " AND (?='all' OR d.category=?)";
        if (request.cursor_last_modified_at)
            page_predicate += " AND (current.created_key<? OR (current.created_key=? AND d.result_id>?))";
        const auto page_group = request.type_candidates_only ? std::string_view{"'type-picker'"}
                                                              : std::string_view{result_group};
        std::size_t total_match_count{};
        for (const auto& [group, count] : result.category_counts) {
            static_cast<void>(group);
            total_match_count += count;
        }
        constexpr std::size_t minimum_ordered_page_candidate_count{256U};
        const auto ordered_page_threshold = std::max(minimum_ordered_page_candidate_count, request.limit * 8U);
        const bool use_ordered_category_page =
            use_indexed_candidates && !request.type_candidates_only && total_match_count >= ordered_page_threshold;
        span.attribute("recode.storage.sqlite.type_search.page_strategy",
                       use_ordered_category_page ? "recent_category_index_top_k"
                                                 : "ranked_text_candidates");

        std::string page_sql;
        std::vector<std::string> page_values;
        if (use_ordered_category_page) {
            // The text-search count supplies the exact per-document-category cardinality. Drive each nonempty
            // category from its recent-order index and retain at most one bounded page per category, then rank only
            // that bounded union into the user-visible result groups.
            std::string bounded_categories_sql;
            for (const auto& [category, count] : matching_category_counts) {
                if (count == 0U)
                    continue;
                const auto category_group = request.filter == "types"
                                                ? std::string_view{category}
                                                : category == "field" ? std::string_view{"fields"}
                                                                       : std::string_view{"types"};
                if ((!request.page_category.empty() && request.page_category != category_group) ||
                    (request.filter == "types" && request.category_filter != "all" &&
                     request.category_filter != category))
                    continue;

                if (!bounded_categories_sql.empty())
                    bounded_categories_sql += " UNION ALL ";
                bounded_categories_sql +=
                    "SELECT * FROM (SELECT current.event_id,d.project_id,d.type_id,d.result_id,d.category,d.name,"
                    "d.parent_name,p.created_key," + std::string{page_group} + " AS result_group "
                    "FROM data_type_search_page_documents p INDEXED BY data_type_search_page_by_recent "
                    "JOIN data_type_search_documents d ON d.project_id=p.project_id AND d.result_id=p.result_id "
                    "AND d.type_id=p.type_id JOIN current_entity_events current ON current.project_id=d.project_id "
                    "AND current.aggregate_kind='type' AND current.entity_id=d.type_id AND current.event_id=d.event_id "
                    "WHERE p.project_id=? AND p.category=? AND " + page_predicate.substr(7U) + " AND "
                    "(d.search_text LIKE ? ESCAPE '\\' OR " + relative_path +
                    " LIKE ? ESCAPE '\\' OR (d.field_type_id<>'' AND EXISTS(SELECT 1 FROM data_types target "
                    "WHERE target.entity_id=d.field_type_id AND target.name LIKE ? ESCAPE '\\'))) "
                    " ORDER BY p.created_key DESC,p.result_id ASC LIMIT CAST(? AS INTEGER))";

                page_values.push_back(project_.value());
                page_values.push_back(category);
                page_values.push_back(project_.value());
                page_values.push_back(request.page_category);
                page_values.push_back(request.page_category);
                const bool category_filter_applies = request.filter == "types";
                page_values.push_back(category_filter_applies ? request.category_filter : std::string{"all"});
                page_values.push_back(category_filter_applies ? request.category_filter : std::string{"all"});
                if (request.cursor_last_modified_at) {
                    const auto timestamp = padded_decimal(*request.cursor_last_modified_at);
                    page_values.push_back(timestamp);
                    page_values.push_back(timestamp);
                    page_values.push_back(request.cursor_entity_id);
                }
                page_values.push_back(exact_pattern);
                page_values.push_back(exact_pattern);
                page_values.push_back(exact_pattern);
                page_values.push_back(std::to_string(request.limit));
            }

            if (bounded_categories_sql.empty()) {
                page_sql = "SELECT '' AS event_id,'' AS type_id,'' AS result_id,'' AS category,'' AS relative_path,"
                           "'0' AS created_key WHERE 0;";
            } else {
                page_sql =
                    "WITH bounded AS (" + bounded_categories_sql + "), ranked AS ("
                    "SELECT event_id,project_id,type_id,result_id,category,name,parent_name,created_key,result_group,"
                    "ROW_NUMBER() OVER(PARTITION BY result_group ORDER BY created_key DESC,result_id ASC) AS page_number "
                    "FROM bounded) SELECT event_id,type_id,result_id,category,"
                    "COALESCE((SELECT file.relative_path FROM current_generated_source_members member "
                    "JOIN generated_source_files file ON file.project_id=member.project_id "
                    "AND file.file_id=member.file_id WHERE member.project_id=ranked.project_id "
                    "AND member.entity_kind='type' AND member.role='declaration' "
                    "AND member.entity_id=ranked.type_id ORDER BY file.relative_path DESC LIMIT 1),"
                    "'types/'||CASE WHEN ranked.category='field' THEN ranked.parent_name ELSE ranked.name END||'.h') "
                    "AS relative_path,created_key FROM ranked WHERE page_number<=CAST(? AS INTEGER) "
                    "ORDER BY result_group,page_number;";
                page_values.push_back(std::to_string(request.limit));
            }
        } else {
            page_sql =
                (materialized_candidates ? candidate_cte + ", matching AS (" : "WITH matching AS (") +
                "SELECT current.event_id,d.project_id,d.type_id,d.result_id,d.category,d.name,d.parent_name,"
                "current.created_key," + std::string{page_group} + " AS result_group" + source + page_predicate +
                "), ranked AS (SELECT event_id,project_id,type_id,result_id,category,name,parent_name,created_key,result_group,"
                "ROW_NUMBER() OVER(PARTITION BY result_group ORDER BY created_key DESC,result_id ASC) AS page_number "
                "FROM matching) SELECT event_id,type_id,result_id,category,"
                "COALESCE((SELECT file.relative_path FROM current_generated_source_members member "
                "JOIN generated_source_files file ON file.project_id=member.project_id AND file.file_id=member.file_id "
                "WHERE member.project_id=ranked.project_id AND member.entity_kind='type' AND member.role='declaration' "
                "AND member.entity_id=ranked.type_id "
                "ORDER BY file.relative_path DESC LIMIT 1),"
                "'types/'||CASE WHEN ranked.category='field' THEN ranked.parent_name ELSE ranked.name END||'.h') "
                "AS relative_path,created_key FROM ranked "
                // Query parameters are bound as text; explicitly cast the limit because a window-expression value has no
                // column affinity to coerce the parameter, otherwise SQLite may compare integer page numbers as types.
                "WHERE page_number<=CAST(? AS INTEGER) ORDER BY result_group,page_number;";
            page_values = search_parameters();
            page_values.push_back(request.page_category);
            page_values.push_back(request.page_category);
            const bool category_filter_applies = request.filter == "types";
            page_values.push_back(category_filter_applies ? request.category_filter : std::string{"all"});
            page_values.push_back(category_filter_applies ? request.category_filter : std::string{"all"});
            if (request.cursor_last_modified_at) {
                const auto timestamp = padded_decimal(*request.cursor_last_modified_at);
                page_values.push_back(timestamp);
                page_values.push_back(timestamp);
                page_values.push_back(request.cursor_entity_id);
            }
            page_values.push_back(std::to_string(request.limit));
        }
        const auto rows = [&]() {
            telemetry::Span page_span{"storage.sqlite_entity_query.type_text_search.page",
                                      telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
            page_span.attribute("recode.storage.sqlite.type_search.strategy",
                                is_qualified_query ? "qualified_namespace_and_name_indexes"
                                : use_indexed_candidates ? "materialized_trigram_candidates"
                                : use_prefix_candidates ? "materialized_name_prefix_candidates"
                                                        : "project_document_scan");
            auto selected_rows = connection_->query_text_rows_without_span(page_sql, page_values);
            if (!selected_rows)
                page_span.fail(selected_rows.error(), "read_type_text_search_page");
            else {
                page_span.attribute("recode.storage.sqlite.page.returned_rows",
                                    static_cast<std::int64_t>(selected_rows->size()));
                page_span.result("read");
            }
            return selected_rows;
        }();
        if (!rows) {
            span.fail(rows.error(), "read_type_text_search_page");
            auto error = rows.error();
            error.message = "Type text-search page query failed: " + error.message;
            return std::unexpected(std::move(error));
        }
        const auto maximum_page_rows = request.type_candidates_only
                                           ? request.limit
                                           : request.limit * std::max<std::size_t>(1U, result.category_counts.size());
        if (rows->size() > maximum_page_rows) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "SQLite type-search page exceeded its category-derived row bound " +
                                                     std::to_string(maximum_page_rows) + " (received " +
                                                     std::to_string(rows->size()) + " rows for " +
                                                     std::to_string(result.category_counts.size()) + " groups)");
            span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(rows->size()));
            span.fail(error, "validate_type_text_search_page");
            return std::unexpected(error);
        }

        std::vector<std::vector<std::string>> type_event_rows;
        std::unordered_set<std::string> selected_type_ids;
        type_event_rows.reserve(rows->size());
        result.matches.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 6U || row[0].empty() || row[1].empty() || row[2].empty() || row[3].empty() ||
                row[4].empty()) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "SQLite type-search page contains an incomplete result row");
                span.fail(error, "validate_type_text_search_row");
                return std::unexpected(error);
            }
            std::uint64_t timestamp{};
            const auto [end, parse_error] =
                std::from_chars(row[5].data(), row[5].data() + row[5].size(), timestamp);
            if (parse_error != std::errc{} || end != row[5].data() + row[5].size()) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "SQLite type-search row has an invalid event timestamp");
                span.fail(error, "parse_type_text_search_timestamp");
                return std::unexpected(error);
            }
            result.matches.push_back({row[2], row[1], row[3], row[4], timestamp});
            if (selected_type_ids.emplace(row[1]).second)
                type_event_rows.push_back({row[0], row[1]});
        }
        auto selected_events = [&]() {
            telemetry::Span hydrate_span{"storage.sqlite_entity_query.type_text_search.hydrate",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
            auto hydrated = read_verified_events(type_event_rows, "type", "TypeStateChanged");
            if (!hydrated)
                hydrate_span.fail(hydrated.error(), "hydrate_type_text_search_page");
            else {
                hydrate_span.attribute("recode.storage.sqlite.type_search.parent_event_count",
                                       static_cast<std::int64_t>(hydrated->size()));
                hydrate_span.result("verified");
            }
            return hydrated;
        }();
        if (!selected_events) {
            span.fail(selected_events.error(), "hydrate_type_text_search_page");
            return std::unexpected(selected_events.error());
        }
        result.type_events = std::move(*selected_events);
        std::size_t total_matches{};
        for (const auto& [category, count] : result.category_counts) {
            static_cast<void>(category);
            total_matches += count;
        }
        span.attribute("recode.storage.sqlite.page.total_rows", static_cast<std::int64_t>(total_matches));
        span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(result.matches.size()));
        span.attribute("recode.storage.sqlite.type_search.parent_event_count",
                       static_cast<std::int64_t>(result.type_events.size()));
        span.result("indexed_type_text_search_loaded");
        return result;
    }

    /// Selects string search counts and a bounded recent page from the string FTS index.
    /// @param request Literal query, optional last-modified/entity cursor, and maximum row count.
    /// @return Exact count and bounded address/display rows, or an argument, storage, or integrity error.
    [[nodiscard]] core::Result<contracts::ProjectModelStringTextSearchPage>
    string_text_search_page(const contracts::ProjectModelStringTextSearchRequest& request) const {
        telemetry::Span span{"storage.sqlite_entity_query.string_text_search", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.search.query_length", static_cast<std::int64_t>(request.query.size()));
        span.attribute("recode.storage.sqlite.page.limit", static_cast<std::int64_t>(request.limit));
        if (!connection_ || request.query.size() > 4096U || request.limit == 0U ||
            request.limit > contracts::maximum_project_model_enumeration_page_size ||
            (request.cursor_last_modified_at.has_value() != !request.cursor_entity_id.empty())) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Indexed string text search is outside its supported bounds");
            span.fail(error, "validate_string_text_search");
            return std::unexpected(error);
        }

        std::string exact_pattern{"%"};
        exact_pattern.reserve(request.query.size() + 2U);
        for (const auto character : request.query) {
            // Escaping keeps user-entered percent, underscore, and backslash bytes literal in the exact SQL check.
            if (character == '%' || character == '_' || character == '\\')
                exact_pattern.push_back('\\');
            exact_pattern.push_back(character);
        }
        exact_pattern.push_back('%');
        const bool use_trigram_index = request.query.size() >= 3U;
        // Empty and very short searches remain SQL-only; longer substrings use the external-content FTS5 index.
        const std::string from =
            " FROM data_objects d JOIN current_entity_events current ON current.project_id=? "
            "AND current.aggregate_kind='data_object' AND current.entity_id=d.entity_id " +
            (request.query.empty() || !use_trigram_index
                 ? std::string{}
                 : "JOIN data_object_string_search_fts search ON search.rowid=d.rowid ");
        std::string predicate =
            " WHERE d.string_value=1 AND COALESCE(NULLIF(d.display,''),d.value)<>''";
        if (!request.query.empty()) {
            if (use_trigram_index)
                predicate += " AND ((search.display LIKE ? OR search.value LIKE ?) AND ";
            else
                predicate += " AND (";
            predicate += "(d.display LIKE ? ESCAPE '\\' OR d.value LIKE ? ESCAPE '\\'))";
        }
        const auto search_parameters = [&]() {
            std::vector<std::string> values{project_.value()};
            if (!request.query.empty()) {
                const auto fts_pattern = "%" + request.query + "%";
                if (use_trigram_index) {
                    values.push_back(fts_pattern);
                    values.push_back(fts_pattern);
                }
                values.push_back(exact_pattern);
                values.push_back(exact_pattern);
            }
            return values;
        };
        const auto count_rows = connection_->query_text_rows_without_span(
            "SELECT COUNT(*)" + from + predicate + ";", search_parameters());
        if (!count_rows) {
            span.fail(count_rows.error(), "count_string_text_matches");
            return std::unexpected(count_rows.error());
        }
        if (count_rows->size() != 1U || count_rows->front().size() != 1U) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "SQLite string-search count returned an unexpected row shape");
            span.fail(error, "validate_string_text_match_count");
            return std::unexpected(error);
        }
        std::size_t total_count{};
        const auto& count_text = count_rows->front().front();
        const auto [count_end, count_error] =
            std::from_chars(count_text.data(), count_text.data() + count_text.size(), total_count);
        if (count_error != std::errc{} || count_end != count_text.data() + count_text.size()) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "SQLite string-search count is malformed");
            span.fail(error, "parse_string_text_match_count");
            return std::unexpected(error);
        }

        std::string page_predicate = predicate;
        auto page_values = search_parameters();
        if (request.cursor_last_modified_at) {
            // Padded decimal timestamp keys retain numeric newest-first ordering under SQLite text comparison.
            page_predicate += " AND (current.created_key<? OR (current.created_key=? AND d.entity_id>?))";
            const auto timestamp = padded_decimal(*request.cursor_last_modified_at);
            page_values.push_back(timestamp);
            page_values.push_back(timestamp);
            page_values.push_back(request.cursor_entity_id);
        }
        page_values.push_back(std::to_string(request.limit));
        const auto rows = connection_->query_text_rows_without_span(
            "SELECT d.entity_id,substr(COALESCE(NULLIF(d.display,''),d.value),1,512),d.space,d.start_address,"
            "current.created_key" + from + page_predicate +
                " ORDER BY current.created_key DESC,d.entity_id ASC LIMIT CAST(? AS INTEGER);",
            page_values);
        if (!rows) {
            span.fail(rows.error(), "read_string_text_search_page");
            return std::unexpected(rows.error());
        }
        if (rows->size() > request.limit) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "SQLite string-search page exceeded its row bound");
            span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(rows->size()));
            span.fail(error, "validate_string_text_search_page");
            return std::unexpected(error);
        }

        contracts::ProjectModelStringTextSearchPage result;
        result.total_count = total_count;
        result.matches.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 5U || row[0].empty() || row[1].empty() || row[2].empty() || row[3].empty() ||
                row[4].empty()) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "SQLite string-search page contains an incomplete result row");
                span.fail(error, "validate_string_text_search_row");
                return std::unexpected(error);
            }
            std::uint64_t address{};
            const auto [address_end, address_error] = std::from_chars(row[3].data(), row[3].data() + row[3].size(),
                                                                      address);
            if (address_error != std::errc{} || address_end != row[3].data() + row[3].size()) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "SQLite string-search row has an invalid start address");
                span.fail(error, "parse_string_text_search_address");
                return std::unexpected(error);
            }
            std::uint64_t timestamp{};
            const auto [timestamp_end, timestamp_error] =
                std::from_chars(row[4].data(), row[4].data() + row[4].size(), timestamp);
            if (timestamp_error != std::errc{} || timestamp_end != row[4].data() + row[4].size()) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "SQLite string-search row has an invalid event timestamp");
                span.fail(error, "parse_string_text_search_timestamp");
                return std::unexpected(error);
            }
            result.matches.push_back({row[0], row[1], row[2], address, timestamp});
        }
        span.attribute("recode.storage.sqlite.page.total_rows", static_cast<std::int64_t>(total_count));
        span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(result.matches.size()));
        span.result("indexed_string_text_search_loaded");
        return result;
    }

    /// Selects current namespaces using the indexed full path or final component, then resolves only one bounded page.
    /// @param request Prefix text, optional stable namespace cursor, and a page limit within the shared bound.
    /// @return Exact matching count and current stable identities, or a validation/storage diagnostic.
    /// @throws No exception; SQLite and row-integrity failures are returned as diagnostics.
    [[nodiscard]] core::Result<contracts::ProjectModelNamespaceTextSearchPage>
    namespace_text_search_page(const contracts::ProjectModelNamespaceTextSearchRequest& request) const {
        telemetry::Span span{"storage.sqlite_entity_query.namespace_text_search", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.search.query_length", static_cast<std::int64_t>(request.query.size()));
        span.attribute("recode.storage.sqlite.page.limit", static_cast<std::int64_t>(request.limit));
        if (!connection_ || request.query.size() > 4096U || request.limit == 0U ||
            request.limit > contracts::maximum_project_model_enumeration_page_size ||
            request.cursor_namespace_id.size() > 256U) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Indexed namespace text search is outside its supported bounds");
            span.fail(error, "validate_namespace_text_search");
            return std::unexpected(error);
        }
        if (request.query.empty()) {
            span.attribute("recode.storage.sqlite.page.total_rows", std::int64_t{0});
            span.attribute("recode.storage.sqlite.page.returned_rows", std::int64_t{0});
            span.result("empty_namespace_text_search");
            return contracts::ProjectModelNamespaceTextSearchPage{};
        }

        const bool qualified_prefix = request.query.find("::") != std::string::npos;
        const std::string_view search_column = qualified_prefix ? "current_path" : "leaf_name";
        const std::string_view search_index = qualified_prefix ? "project_namespaces_by_search_path"
                                                               : "project_namespaces_by_leaf_name";
        std::string upper_bound = request.query;
        upper_bound.append("\xF4\x8F\xBF\xBF");
        std::string cursor_leaf;
        std::string cursor_path;
        if (!request.cursor_namespace_id.empty()) {
            const auto cursor_rows = connection_->query_text_rows_without_span(
                "SELECT leaf_name,current_path FROM project_namespaces WHERE project_id=? AND namespace_id=?;",
                std::array<std::string, 2U>{project_.value(), request.cursor_namespace_id});
            if (!cursor_rows) {
                span.fail(cursor_rows.error(), "resolve_namespace_text_search_cursor");
                return std::unexpected(cursor_rows.error());
            }
            if (cursor_rows->size() != 1U || cursor_rows->front().size() != 2U ||
                cursor_rows->front()[0].empty() || cursor_rows->front()[1].empty()) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Namespace text-search cursor no longer identifies a current path");
                span.fail(error, "validate_namespace_text_search_cursor");
                return std::unexpected(error);
            }
            cursor_leaf = cursor_rows->front()[0];
            cursor_path = cursor_rows->front()[1];
        }

        const auto count_rows = connection_->query_text_rows_without_span(
            "SELECT COUNT(*) FROM project_namespaces INDEXED BY " + std::string{search_index} +
                " WHERE project_id=? AND " + std::string{search_column} + " COLLATE NOCASE>=? AND " +
                std::string{search_column} + " COLLATE NOCASE<?;",
            std::array<std::string, 3U>{project_.value(), request.query, upper_bound});
        if (!count_rows) {
            span.fail(count_rows.error(), "count_namespace_text_matches");
            return std::unexpected(count_rows.error());
        }
        if (count_rows->size() != 1U || count_rows->front().size() != 1U) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "SQLite namespace-search count returned an unexpected row shape");
            span.fail(error, "validate_namespace_text_match_count");
            return std::unexpected(error);
        }
        std::size_t total_count{};
        const auto& count_text = count_rows->front().front();
        const auto [count_end, count_error] =
            std::from_chars(count_text.data(), count_text.data() + count_text.size(), total_count);
        if (count_error != std::errc{} || count_end != count_text.data() + count_text.size()) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "SQLite namespace-search count is malformed");
            span.fail(error, "parse_namespace_text_match_count");
            return std::unexpected(error);
        }

        std::string page_predicate = " WHERE project_id=? AND " + std::string{search_column} +
                                     " COLLATE NOCASE>=? AND " + std::string{search_column} + " COLLATE NOCASE<?";
        std::vector<std::string> page_values{project_.value(), request.query, upper_bound};
        if (!request.cursor_namespace_id.empty()) {
            if (qualified_prefix) {
                page_predicate +=
                    " AND (current_path COLLATE NOCASE>? OR (current_path COLLATE NOCASE=? AND namespace_id>?))";
                page_values.push_back(cursor_path);
                page_values.push_back(cursor_path);
                page_values.push_back(request.cursor_namespace_id);
            } else {
                page_predicate +=
                    " AND (leaf_name COLLATE NOCASE>? OR (leaf_name COLLATE NOCASE=? AND "
                    "(current_path COLLATE NOCASE>? OR (current_path COLLATE NOCASE=? AND namespace_id>?))))";
                page_values.push_back(cursor_leaf);
                page_values.push_back(cursor_leaf);
                page_values.push_back(cursor_path);
                page_values.push_back(cursor_path);
                page_values.push_back(request.cursor_namespace_id);
            }
        }
        page_values.push_back(std::to_string(request.limit));
        const auto order_by = qualified_prefix
                                  ? " ORDER BY current_path COLLATE NOCASE,namespace_id"
                                  : " ORDER BY leaf_name COLLATE NOCASE,current_path COLLATE NOCASE,namespace_id";
        const auto rows = connection_->query_text_rows_without_span(
            "SELECT namespace_id,current_path FROM project_namespaces INDEXED BY " + std::string{search_index} +
                page_predicate + order_by + " LIMIT CAST(? AS INTEGER);",
            page_values);
        if (!rows) {
            span.fail(rows.error(), "read_namespace_text_search_page");
            return std::unexpected(rows.error());
        }
        if (rows->size() > request.limit) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "SQLite namespace-search page exceeded its row bound");
            span.fail(error, "validate_namespace_text_search_page");
            return std::unexpected(error);
        }

        contracts::ProjectModelNamespaceTextSearchPage result;
        result.total_count = total_count;
        result.rows.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 2U || row[0].empty() || row[0].size() > 256U || row[1].empty() || row[1].size() > 4096U) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "SQLite namespace-search page contains an invalid path row");
                span.fail(error, "validate_namespace_text_search_row");
                return std::unexpected(error);
            }
            result.rows.push_back({core::NamespaceId{row[0]}, row[1]});
        }
        span.attribute("recode.storage.sqlite.page.total_rows", static_cast<std::int64_t>(total_count));
        span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(result.rows.size()));
        span.attribute("recode.search.namespace.prefix_kind", qualified_prefix ? "qualified_path" : "leaf_name");
        span.result("indexed_namespace_text_search_loaded");
        return result;
    }

    /// Resolves and verifies one complete generated-source file by stable ID.
    /// @param id Exact managed file identity selected by a placement operation.
    /// @return The current file and member snapshot, no value when absent, or an index/history diagnostic.
    [[nodiscard]] core::Result<std::optional<core::GeneratedSourceFile>>
    generated_source_file_by_id(std::string_view id) const {
        telemetry::Span span{"storage.sqlite_entity_query.generated_source_file_by_id",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        if (!connection_ || !event_store_ || id.empty() || id.size() > 4096U) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Generated-source file identity is outside its supported bounds");
            span.fail(error, "validate_generated_source_file_id");
            return std::unexpected(error);
        }
        const auto rows = connection_->query_text_rows_without_span(
            "SELECT event_id,file_id FROM generated_source_files WHERE project_id=? AND file_id=? LIMIT 2;",
            std::array<std::string, 2>{project_.value(), std::string{id}});
        if (!rows) {
            span.fail(rows.error(), "read_generated_source_file_id");
            return std::unexpected(rows.error());
        }
        if (rows->empty())
            return std::optional<core::GeneratedSourceFile>{};
        if (rows->size() != 1U || rows->front().size() != 2U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Generated-source file ID index returned an ambiguous row"));
        auto event = read_verified_event(rows->front()[0], rows->front()[1], "generated_source_file",
                                         "GeneratedSourceFileStateChanged");
        if (!event)
            return std::unexpected(event.error());
        auto file = decode_generated_source_file_event(*event);
        if (!file)
            return std::unexpected(file.error());
        if (file->id != id)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Generated-source file event does not match its selected ID"));
        span.result("generated_source_file_loaded");
        return std::optional<core::GeneratedSourceFile>{std::move(*file)};
    }

    /// Resolves a bounded set of generated-source files with set-oriented file, event, and membership reads.
    [[nodiscard]] core::Result<std::vector<core::GeneratedSourceFile>>
    generated_source_files_by_identity(std::span<const std::string> ids) const {
        constexpr auto maximum_files = contracts::maximum_generated_source_file_identity_batch_size;
        constexpr std::size_t maximum_members{50'000U};
        if (!connection_ || ids.size() > maximum_files)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Generated-source file batch exceeds its supported bounds"));
        if (ids.empty())
            return std::vector<core::GeneratedSourceFile>{};
        std::set<std::string, std::less<>> unique_ids;
        std::string sql{"SELECT event_id,file_id FROM generated_source_files WHERE project_id=? AND file_id IN ("};
        std::vector<std::string> parameters{project_.value()};
        parameters.reserve(ids.size() + 1U);
        for (std::size_t index{}; index < ids.size(); ++index) {
            const auto& id = ids[index];
            if (id.empty() || id.size() > 4096U || !unique_ids.emplace(id).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Generated-source file batch contains an invalid or duplicate identity"));
            if (index != 0U)
                sql.push_back(',');
            sql.push_back('?');
            parameters.push_back(id);
        }
        sql += ") ORDER BY file_id;";
        const auto rows = connection_->query_text_rows_without_span(sql, parameters);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() > ids.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Generated-source file batch exceeded its request bound"));
        auto events = read_verified_events(*rows, "generated_source_file", "GeneratedSourceFileStateChanged");
        if (!events)
            return std::unexpected(events.error());
        std::map<std::string, core::GeneratedSourceFile, std::less<>> files_by_id;
        for (std::size_t index{}; index < events->size(); ++index) {
            auto file = core::events::decode_generated_source_file_fields(
                core::events::decode_fields((*events)[index].payload));
            if (!file)
                return std::unexpected(file.error());
            if (file->id != (*rows)[index][1] || (*events)[index].aggregate_id != file->id)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Generated-source batch event does not match its indexed file identity"));
            file->members.clear();
            files_by_id.emplace(file->id, std::move(*file));
        }
        std::string members_sql{
            "SELECT file_id,entity_kind,entity_id,role FROM current_generated_source_members WHERE project_id=? AND file_id IN ("};
        std::vector<std::string> member_parameters{project_.value()};
        member_parameters.reserve(ids.size() + 1U);
        for (std::size_t index{}; index < ids.size(); ++index) {
            if (index != 0U)
                members_sql.push_back(',');
            members_sql.push_back('?');
            member_parameters.push_back(ids[index]);
        }
        members_sql += ") ORDER BY file_id,ordinal,entity_kind,entity_id,role LIMIT 50001;";
        const auto member_rows = connection_->query_text_rows_without_span(members_sql, member_parameters);
        if (!member_rows)
            return std::unexpected(member_rows.error());
        if (member_rows->size() > maximum_members)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Generated-source file batch exceeds the 50000-member hydration bound"));
        for (const auto& row : *member_rows) {
            if (row.size() != 4U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Generated-source member batch contains a malformed row"));
            const auto file = files_by_id.find(row[0]);
            const auto kind = core::generated_source_entity_kind_from_name(row[1]);
            const auto role = core::generated_source_entity_role_from_name(row[3]);
            if (file == files_by_id.end() || !kind || !role || row[2].empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Generated-source member batch contains an invalid identity"));
            file->second.members.push_back({*kind, row[2], *role});
        }
        std::vector<core::GeneratedSourceFile> result;
        result.reserve(files_by_id.size());
        for (auto& [id, file] : files_by_id) {
            static_cast<void>(id);
            if (const auto invalid = core::validate_generated_source_file(file))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt, *invalid));
            result.push_back(std::move(file));
        }
        return result;
    }

    /// Resolves one complete generated-source file by its exact path index.
    /// @param relative_path Normalized project-relative header or implementation path.
    /// @return The current file and member snapshot, no value when absent, or an index/history diagnostic.
    [[nodiscard]] core::Result<std::optional<core::GeneratedSourceFile>>
    generated_source_file_by_path(std::string_view relative_path) const {
        if (!connection_ || relative_path.empty() || relative_path.size() > 4096U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Generated-source path is outside its supported bounds"));
        const auto rows = connection_->query_text_rows_without_span(
            "SELECT event_id,file_id FROM generated_source_files WHERE project_id=? AND relative_path=? LIMIT 2;",
            std::array<std::string, 2>{project_.value(), std::string{relative_path}});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<core::GeneratedSourceFile>{};
        if (rows->size() != 1U || rows->front().size() != 2U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Generated-source path index returned an ambiguous row"));
        auto event = read_verified_event(rows->front()[0], rows->front()[1], "generated_source_file",
                                         "GeneratedSourceFileStateChanged");
        if (!event)
            return std::unexpected(event.error());
        auto file = decode_generated_source_file_event(*event);
        if (!file)
            return std::unexpected(file.error());
        if (file->relative_path != relative_path)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Generated-source path index returned a different path"));
        return std::optional<core::GeneratedSourceFile>{std::move(*file)};
    }

    /// Resolves up to 250 generated-source paths through one unique path-index query without member hydration.
    [[nodiscard]] core::Result<std::vector<contracts::GeneratedSourceFileSummary>>
    generated_source_file_summaries_by_path(std::span<const std::string> relative_paths) const {
        constexpr auto maximum_paths = contracts::maximum_generated_source_file_path_lookup_count;
        if (!connection_ || relative_paths.size() > maximum_paths)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Generated-source path batch exceeds its supported bounds"));
        if (relative_paths.empty())
            return std::vector<contracts::GeneratedSourceFileSummary>{};
        std::set<std::string, std::less<>> unique_paths;
        std::string sql{
            "SELECT file_id,relative_path,kind,group_by_namespace FROM generated_source_files WHERE project_id=? AND relative_path IN ("};
        std::vector<std::string> parameters{project_.value()};
        parameters.reserve(relative_paths.size() + 1U);
        for (std::size_t index{}; index < relative_paths.size(); ++index) {
            const auto& path = relative_paths[index];
            if (path.empty() || path.size() > 4096U || !unique_paths.emplace(path).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Generated-source path batch contains an invalid or duplicate path"));
            if (index != 0U)
                sql.push_back(',');
            sql.push_back('?');
            parameters.push_back(path);
        }
        sql += ") ORDER BY relative_path;";
        const auto rows = connection_->query_text_rows_without_span(sql, parameters);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() > relative_paths.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Generated-source path batch exceeded its request bound"));
        std::vector<contracts::GeneratedSourceFileSummary> summaries;
        summaries.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 4U || row[0].empty() || row[1].empty() || !unique_paths.contains(row[1]) ||
                (row[2] != "header" && row[2] != "implementation"))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Generated-source path index does not match its selected event"));
            int group_by_namespace{};
            const auto [end, error] =
                std::from_chars(row[3].data(), row[3].data() + row[3].size(), group_by_namespace);
            if (error != std::errc{} || end != row[3].data() + row[3].size() ||
                (group_by_namespace != 0 && group_by_namespace != 1))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Generated-source summary has an invalid namespace-grouping flag"));
            summaries.push_back({row[0], row[1],
                                 row[2] == "header" ? core::GeneratedSourceFileKind::header
                                                     : core::GeneratedSourceFileKind::implementation,
                                 group_by_namespace != 0});
        }
        return summaries;
    }

    /// Resolves one file from the unique entity-role membership index.
    /// @param entity_kind Analysis entity family whose source role is requested.
    /// @param entity_id Stable analysis entity identity.
    /// @param role Declaration or definition role within the generated file.
    /// @return Owning file, no value when the entity uses its implicit default location, or a diagnostic.
    [[nodiscard]] core::Result<std::optional<core::GeneratedSourceFile>>
    generated_source_file_for_member(core::GeneratedSourceEntityKind entity_kind, std::string_view entity_id,
                                     core::GeneratedSourceEntityRole role) const {
        if (!connection_ || entity_id.empty() || entity_id.size() > 4096U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Generated-source member identity is outside its supported bounds"));
        const auto rows = connection_->query_text_rows_without_span(
            "SELECT file.file_id,file.event_id FROM current_generated_source_members member "
            "JOIN generated_source_files file ON file.project_id=member.project_id AND file.file_id=member.file_id "
            "WHERE member.project_id=? AND member.entity_kind=? AND member.entity_id=? AND member.role=? LIMIT 2;",
            std::array<std::string, 4>{project_.value(),
                                       std::string{core::generated_source_entity_kind_name(entity_kind)},
                                       std::string{entity_id},
                                       std::string{core::generated_source_entity_role_name(role)}});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<core::GeneratedSourceFile>{};
        if (rows->size() != 1U || rows->front().size() != 2U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Generated-source member index returned an ambiguous owner"));
        auto event = read_verified_event(rows->front()[1], rows->front()[0], "generated_source_file",
                                         "GeneratedSourceFileStateChanged");
        if (!event)
            return std::unexpected(event.error());
        auto file = decode_generated_source_file_event(*event);
        if (!file)
            return std::unexpected(file.error());
        const auto member = std::ranges::find(file->members, core::GeneratedSourceFileMember{entity_kind,
                                                                                            std::string{entity_id}, role});
        if (member == file->members.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Generated-source owner index points to a file without the member"));
        return std::optional<core::GeneratedSourceFile>{std::move(*file)};
    }

    /// Resolves at most 250 entity-role owners with one indexed row-value lookup.
    [[nodiscard]] core::Result<std::vector<contracts::GeneratedSourceMemberOwner>>
    generated_source_member_owners(std::span<const core::GeneratedSourceFileMember> members) const {
        if (!connection_ || members.size() > contracts::maximum_generated_source_member_owner_batch_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Generated-source owner batch exceeds its supported bounds"));
        std::set<core::GeneratedSourceFileMember> unique;
        std::string sql{
            "SELECT member.entity_kind,member.entity_id,member.role,member.file_id,file.relative_path "
            "FROM current_generated_source_members member "
            "JOIN generated_source_files file ON file.project_id=member.project_id AND file.file_id=member.file_id "
            "WHERE member.project_id=?"};
        std::vector<std::string> parameters{project_.value()};
        if (!members.empty()) {
            sql += " AND (member.entity_kind,member.entity_id,member.role) IN (";
            parameters.reserve(1U + members.size() * 3U);
            for (std::size_t index = 0U; index < members.size(); ++index) {
                const auto& member = members[index];
                if (member.entity_id.empty() || member.entity_id.size() > 4096U || !unique.emplace(member).second)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "Generated-source owner batch contains an invalid or duplicate entity role"));
                if (index != 0U)
                    sql += ",";
                sql += "(?,?,?)";
                parameters.push_back(std::string{core::generated_source_entity_kind_name(member.entity_kind)});
                parameters.push_back(member.entity_id);
                parameters.push_back(std::string{core::generated_source_entity_role_name(member.role)});
            }
            sql += ")";
        }
        sql += " ORDER BY member.entity_kind,member.entity_id,member.role;";
        const auto rows = connection_->query_text_rows_without_span(sql, parameters);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() > members.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Generated-source owner query exceeded its bounded request"));
        std::vector<contracts::GeneratedSourceMemberOwner> result;
        result.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 5U || row[3].empty() || row[4].empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Generated-source owner query returned a malformed row"));
            const auto kind = core::generated_source_entity_kind_from_name(row[0]);
            const auto role = core::generated_source_entity_role_from_name(row[2]);
            if (!kind || !role || row[1].empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Generated-source owner query returned an invalid identity"));
            result.push_back({core::GeneratedSourceFileMember{*kind, row[1], *role}, row[3], row[4]});
        }
        return result;
    }

    /// Returns a bounded prefix-search page for existing generated source paths.
    /// @param request Validated prefix, exclusive cursor, role filter, and page size.
    /// @return At most `limit` summary rows and a continuation cursor, or a bounded-query diagnostic.
    [[nodiscard]] core::Result<contracts::GeneratedSourceFilePage>
    generated_source_file_page(const contracts::GeneratedSourceFilePageRequest& request) const {
        constexpr std::size_t maximum_limit = 100U;
        if (!connection_ || request.limit == 0U || request.limit > maximum_limit ||
            request.path_prefix.size() > 4096U || (request.after_path && request.after_path->size() > 4096U))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Generated-source file page is outside its supported bounds"));
        std::string sql{"SELECT file_id,relative_path,kind FROM ("};
        std::vector<std::string> parameters;
        const auto append_path_filter = [&](std::string_view path_column) {
            if (!request.path_prefix.empty()) {
                sql += " AND " + std::string{path_column} + ">=? AND " + std::string{path_column} +
                       "<(? || char(1114111))";
                parameters.push_back(request.path_prefix);
                parameters.push_back(request.path_prefix);
            }
            if (request.after_path) {
                sql += " AND " + std::string{path_column} + ">?";
                parameters.push_back(*request.after_path);
            }
        };
        sql += "SELECT file_id,relative_path,kind FROM generated_source_files WHERE project_id=?";
        parameters.push_back(project_.value());
        append_path_filter("relative_path");
        if (request.kind) {
            sql += " AND kind=?";
            parameters.push_back(*request.kind == core::GeneratedSourceFileKind::header ? "header" : "implementation");
        }
        sql += ") ORDER BY relative_path LIMIT ?;";
        parameters.push_back(std::to_string(request.limit + 1U));
        const auto rows = connection_->query_text_rows_without_span(sql, parameters);
        if (!rows)
            return std::unexpected(rows.error());
        contracts::GeneratedSourceFilePage page;
        page.has_more = rows->size() > request.limit;
        const auto count = std::min(rows->size(), request.limit);
        page.files.reserve(count);
        for (std::size_t index = 0U; index < count; ++index) {
            const auto& row = (*rows)[index];
            if (row.size() != 3U || row[0].empty() || row[1].empty() ||
                (row[2] != "header" && row[2] != "implementation"))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Generated-source file search returned a malformed row"));
            page.files.push_back({row[0], row[1], row[2] == "header" ? core::GeneratedSourceFileKind::header
                                                                      : core::GeneratedSourceFileKind::implementation});
        }
        if (page.has_more && !page.files.empty())
            page.next_after_path = page.files.back().relative_path;
        return page;
    }

    /// Returns one current entity event by stable identity for symbol, region, type, or generated-file facts.
    /// @param kind Collection whose entity identity is selected.
    /// @param entity_id Stable current identity in the selected collection.
    /// @return The verified event, no value if absent, or an index/history diagnostic.
    [[nodiscard]] core::Result<std::optional<core::events::EventEnvelope>>
    entity_event(contracts::ProjectModelEnumerationKind kind, std::string_view entity_id) const {
        const auto identity = entity_identity(kind);
        if (!identity)
            return std::unexpected(identity.error());
        const auto rows = connection_->query_text_rows(
            "SELECT event_id,entity_id FROM current_entity_events WHERE project_id=? AND aggregate_kind=? "
            "AND entity_id=?;",
            std::array<std::string, 3>{project_.value(), std::string{identity->aggregate_kind},
                                       std::string{entity_id}});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<core::events::EventEnvelope>{};
        if (rows->size() != 1U || rows->front().size() != 2U || rows->front()[1] != entity_id)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Current entity identity index returned an ambiguous row"));
        auto event = read_verified_event(rows->front()[0], rows->front()[1], identity->aggregate_kind,
                                         identity->event_type);
        if (!event)
            return std::unexpected(event.error());
        return std::optional<core::events::EventEnvelope>{std::move(*event)};
    }

    /// Reads only scalar sizes for selected current type IDs, avoiding one authoritative event read per global.
    /// @param type_ids Distinct or repeated canonical type identities used by the current query.
    /// @return Existing sizes in first-input order, or an argument, integrity, or SQLite diagnostic.
    [[nodiscard]] core::Result<std::vector<contracts::ProjectModelDataTypeSize>>
    data_type_sizes(std::span<const std::string> type_ids) const {
        telemetry::Span span{"storage.sqlite_entity_query.data_type_sizes", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.storage.sqlite.type_size.input_count", static_cast<std::int64_t>(type_ids.size()));
        if (!connection_ || type_ids.size() > contracts::maximum_project_model_type_size_lookup_count) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Data-type size lookup exceeds its supported bounds");
            span.fail(error, "validate_type_size_lookup");
            return std::unexpected(error);
        }

        std::vector<std::string> unique_type_ids;
        unique_type_ids.reserve(type_ids.size());
        std::unordered_set<std::string> seen_type_ids;
        for (const auto& type_id : type_ids) {
            if (type_id.empty() || type_id.size() > 4096U) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Data-type size lookup contains an invalid type identity");
                span.fail(error, "validate_type_size_identity");
                return std::unexpected(error);
            }
            if (seen_type_ids.emplace(type_id).second)
                unique_type_ids.push_back(type_id);
        }
        std::vector<contracts::ProjectModelDataTypeSize> result;
        result.reserve(unique_type_ids.size());
        if (unique_type_ids.empty()) {
            span.attribute("recode.storage.sqlite.type_size.result_count", std::int64_t{0});
            span.result("no_type_sizes_requested");
            return result;
        }

        // Keep each requested-ID CTE below SQLite's older 999-variable limit and avoid loading full type payloads.
        constexpr std::size_t parameter_chunk_size{400U};
        std::size_t query_count{};
        for (std::size_t offset{}; offset < unique_type_ids.size(); offset += parameter_chunk_size) {
            const auto count = std::min(parameter_chunk_size, unique_type_ids.size() - offset);
            std::string sql{"WITH requested(ordinal,type_id) AS (VALUES "};
            std::vector<std::string> parameters;
            parameters.reserve(count + 1U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql += ',';
                sql += '(' + std::to_string(index) + ",?)";
                parameters.push_back(unique_type_ids[offset + index]);
            }
            // Keep the bounded request IDs outermost. SQLite may reorder ordinary joins to scan every current type
            // event before checking this small batch; CROSS JOIN preserves indexed point lookups for both tables.
            sql += ") SELECT requested.type_id,CAST(data_types.size AS TEXT) FROM requested "
                   "CROSS JOIN data_types CROSS JOIN current_entity_events current "
                   "WHERE data_types.entity_id=requested.type_id AND current.project_id=? "
                   "AND current.aggregate_kind='type' AND current.entity_id=data_types.entity_id "
                   "ORDER BY requested.ordinal;";
            parameters.push_back(project_.value());
            const auto rows = connection_->query_text_rows_without_span(sql, parameters);
            ++query_count;
            if (!rows) {
                span.fail(rows.error(), "read_type_sizes");
                return std::unexpected(rows.error());
            }
            for (const auto& row : *rows) {
                if (row.size() != 2U || row[0].empty() || row[1].empty()) {
                    const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Data-type size index returned a malformed row");
                    span.fail(error, "validate_type_size_row");
                    return std::unexpected(error);
                }
                std::uint64_t size{};
                const auto [end, parse_error] = std::from_chars(row[1].data(), row[1].data() + row[1].size(), size);
                if (parse_error != std::errc{} || end != row[1].data() + row[1].size()) {
                    const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Data-type size index contains an invalid size");
                    span.fail(error, "parse_type_size");
                    return std::unexpected(error);
                }
                result.push_back({row[0], size});
            }
        }
        span.attribute("recode.storage.sqlite.type_size.query_count", static_cast<std::int64_t>(query_count));
        span.attribute("recode.storage.sqlite.type_size.result_count", static_cast<std::int64_t>(result.size()));
        span.result("indexed_type_sizes_loaded");
        return result;
    }

    /// Reads only stable IDs and names for a bounded set of type identities from the current SQLite projection.
    /// @param type_ids Canonical type IDs selected by one generated file's member list.
    /// @return Existing IDs and names in request order, or an argument/storage diagnostic.
    [[nodiscard]] core::Result<std::vector<contracts::ProjectModelDataTypeName>>
    data_type_names(std::span<const std::string> type_ids) const {
        telemetry::Span span{"storage.sqlite_entity_query.data_type_names", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.storage.sqlite.type_name.input_count", static_cast<std::int64_t>(type_ids.size()));
        if (!connection_ || type_ids.size() > contracts::maximum_project_model_type_name_lookup_count) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Data-type name lookup exceeds its supported bounds");
            span.fail(error, "validate_type_name_lookup");
            return std::unexpected(error);
        }

        std::vector<std::string> unique_type_ids;
        unique_type_ids.reserve(type_ids.size());
        std::unordered_set<std::string> seen_type_ids;
        for (const auto& type_id : type_ids) {
            if (type_id.empty() || type_id.size() > 4096U) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Data-type name lookup contains an invalid identity");
                span.fail(error, "validate_type_name_identity");
                return std::unexpected(error);
            }
            if (seen_type_ids.emplace(type_id).second)
                unique_type_ids.push_back(type_id);
        }
        std::vector<contracts::ProjectModelDataTypeName> result;
        result.reserve(unique_type_ids.size());
        if (unique_type_ids.empty()) {
            span.attribute("recode.storage.sqlite.type_name.result_count", std::int64_t{0});
            span.result("no_type_names_requested");
            return result;
        }

        // The requested-file IDs stay outermost so SQLite performs one primary-key projection lookup per ID.
        // Chunk the VALUES list below SQLite's older 999-variable limit and verify each row is still current.
        constexpr std::size_t parameter_chunk_size{400U};
        std::size_t query_count{};
        for (std::size_t offset{}; offset < unique_type_ids.size(); offset += parameter_chunk_size) {
            const auto count = std::min(parameter_chunk_size, unique_type_ids.size() - offset);
            std::string sql{"WITH requested(ordinal,type_id) AS (VALUES "};
            std::vector<std::string> parameters;
            parameters.reserve(count + 1U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql += '(' + std::to_string(index) + ",?)";
                parameters.push_back(unique_type_ids[offset + index]);
            }
            sql += ") SELECT requested.type_id,data_types.name,COALESCE(type_search.namespace,''),data_types.kind "
                   "FROM requested "
                   "CROSS JOIN data_types CROSS JOIN current_entity_events current "
                   "LEFT JOIN data_type_search_documents type_search ON type_search.project_id=? "
                   "AND type_search.type_id=requested.type_id AND type_search.event_id=current.event_id "
                   "AND type_search.category<>'field' "
                   "WHERE data_types.entity_id=requested.type_id AND current.project_id=? "
                   "AND current.aggregate_kind='type' AND current.entity_id=data_types.entity_id "
                   "ORDER BY requested.ordinal;";
            parameters.push_back(project_.value());
            parameters.push_back(project_.value());
            const auto rows = connection_->query_text_rows_without_span(sql, parameters);
            ++query_count;
            if (!rows) {
                span.fail(rows.error(), "read_type_names");
                return std::unexpected(rows.error());
            }
            for (const auto& row : *rows) {
                if (row.size() != 4U || row[0].empty() || row[3].empty()) {
                    const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Data-type name index returned a malformed row");
                    span.fail(error, "validate_type_name_row");
                    return std::unexpected(error);
                }
                result.push_back({row[0], row[1], row[2], row[3]});
            }
        }
        span.attribute("recode.storage.sqlite.type_name.query_count", static_cast<std::int64_t>(query_count));
        span.attribute("recode.storage.sqlite.type_name.result_count", static_cast<std::int64_t>(result.size()));
        span.result("indexed_type_names_loaded");
        return result;
    }

    /// Selects a bounded page of current type/function owners from the reverse type-reference index.
    /// Element, structure-field, and signature references share one indexed owner/type edge table.
    [[nodiscard]] core::Result<std::vector<contracts::ProjectModelTypeReferenceOwner>>
    type_reference_owners(std::string_view type_id, std::string_view owner_kind,
                          std::string_view after_owner_id, std::size_t limit) const {
        telemetry::Span span{"storage.sqlite_entity_query.type_reference_owners", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.storage.sqlite.type_reference.owner_kind", owner_kind);
        span.attribute("recode.storage.sqlite.type_reference.limit", static_cast<std::int64_t>(limit));
        if (!connection_ || type_id.empty() || type_id.size() > 4096U || after_owner_id.size() > 4096U ||
            (owner_kind != "type" && owner_kind != "function") || limit == 0U || limit > 1001U) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Type-reference owner lookup is outside its supported bounds");
            span.fail(error, "validate_type_reference_lookup");
            return std::unexpected(error);
        }

        std::string sql;
        std::vector<std::string> parameters;
        if (owner_kind == "function") {
            sql = "SELECT edge.owner_id FROM current_type_references edge "
                  "INDEXED BY current_type_references_by_target "
                  "JOIN current_entity_events current ON current.project_id=edge.project_id "
                  "AND current.aggregate_kind='function' AND current.entity_id=edge.owner_id "
                  "WHERE edge.project_id=? AND edge.type_id=? AND edge.owner_kind='function' "
                  "AND edge.owner_id>? ORDER BY edge.owner_id LIMIT ?;";
            parameters = {project_.value(), std::string{type_id}, std::string{after_owner_id},
                          std::to_string(limit)};
        } else {
            sql = "SELECT edge.owner_id FROM current_type_references edge "
                  "INDEXED BY current_type_references_by_target "
                  "JOIN current_entity_events current ON current.project_id=? "
                  "AND current.aggregate_kind='type' AND current.entity_id=edge.owner_id "
                  "WHERE edge.project_id=? AND edge.type_id=? AND edge.owner_kind='type' AND edge.owner_id<>? "
                  "AND edge.owner_id>? ORDER BY edge.owner_id LIMIT ?;";
            parameters = {project_.value(), project_.value(), std::string{type_id}, std::string{type_id},
                          std::string{after_owner_id}, std::to_string(limit)};
        }

        const auto rows = connection_->query_text_rows_without_span(sql, parameters);
        if (!rows) {
            span.fail(rows.error(), "select_type_reference_owners");
            return std::unexpected(rows.error());
        }
        std::vector<contracts::ProjectModelTypeReferenceOwner> owners;
        owners.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 1U || row.front().empty()) {
                const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Type-reference owner index returned a malformed row");
                span.fail(error, "validate_type_reference_owner");
                return std::unexpected(error);
            }
            owners.push_back({std::string{owner_kind}, row.front()});
        }
        span.attribute("recode.storage.sqlite.type_reference.result_count",
                       static_cast<std::int64_t>(owners.size()));
        span.result("indexed_type_reference_owners_loaded");
        return owners;
    }

    /// Resolves selected exact type-name owners from the current indexed type-name documents.
    /// @param names Source name and namespace pairs selected by one generated header's bounded descriptor closure.
    /// @return Existing current owners in first-input order, without reading their authoritative event payloads.
    [[nodiscard]] core::Result<std::vector<contracts::ProjectModelDataTypeNameOwner>>
    data_type_name_owners(std::span<const contracts::ProjectModelDataTypeNameOwnerCandidate> names) const {
        telemetry::Span span{"storage.sqlite_entity_query.data_type_name_owners", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.storage.sqlite.type_name_owner.input_count", static_cast<std::int64_t>(names.size()));
        if (!connection_ || names.size() > contracts::maximum_project_model_type_name_owner_lookup_count) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Type name-owner lookup exceeds its supported bounds");
            span.fail(error, "validate_type_name_owner_lookup");
            return std::unexpected(error);
        }

        std::vector<contracts::ProjectModelDataTypeNameOwnerCandidate> unique_names;
        unique_names.reserve(names.size());
        std::set<std::pair<std::string, std::string>> seen_names;
        for (const auto& name : names) {
            if (name.name.empty() || name.name.size() > 4096U || name.namespace_name.size() > 4096U) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Type name-owner lookup contains an invalid name");
                span.fail(error, "validate_type_name_owner");
                return std::unexpected(error);
            }
            if (seen_names.emplace(name.namespace_name, name.name).second)
                unique_names.push_back(name);
        }

        const auto variable_limit = connection_->variable_limit();
        const auto parameter_chunk_size = std::max<std::size_t>(
            1U, std::min<std::size_t>(8'192U, variable_limit > 1U ? (variable_limit - 1U) / 3U : 1U));
        std::vector<contracts::ProjectModelDataTypeNameOwner> result;
        result.reserve(unique_names.size());
        std::size_t query_count{};
        for (std::size_t offset{}; offset < unique_names.size(); offset += parameter_chunk_size) {
            const auto count = std::min(parameter_chunk_size, unique_names.size() - offset);
            std::string sql{"WITH requested(ordinal,namespace_name,name) AS (VALUES "};
            std::vector<std::string> parameters;
            parameters.reserve(count * 3U + 1U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql += '(' + std::to_string(index) + ",?,?)";
                parameters.push_back(unique_names[offset + index].namespace_name);
                parameters.push_back(unique_names[offset + index].name);
            }
            sql += ") SELECT requested.ordinal,requested.name,requested.namespace_name,("
                   "SELECT d.type_id FROM data_type_search_documents d INDEXED BY data_type_search_by_name "
                   "JOIN current_entity_events current ON current.project_id=d.project_id "
                   "AND current.aggregate_kind='type' AND current.entity_id=d.type_id AND current.event_id=d.event_id "
                   "WHERE d.project_id=? AND d.namespace=requested.namespace_name AND d.name=requested.name "
                   "AND d.category<>'field' ORDER BY d.type_id LIMIT 1) FROM requested ORDER BY requested.ordinal;";
            parameters.push_back(project_.value());
            const auto rows = connection_->query_text_rows_without_span(sql, parameters);
            ++query_count;
            if (!rows) {
                span.fail(rows.error(), "read_type_name_owners");
                return std::unexpected(rows.error());
            }
            for (const auto& row : *rows) {
                if (row.size() != 4U || row[1].empty()) {
                    const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Type name-owner index returned a malformed row");
                    span.fail(error, "validate_type_name_owner_row");
                    return std::unexpected(error);
                }
                if (!row[3].empty())
                    result.push_back({row[1], row[2], row[3]});
            }
        }
        span.attribute("recode.storage.sqlite.type_name_owner.query_count", static_cast<std::int64_t>(query_count));
        span.attribute("recode.storage.sqlite.type_name_owner.result_count", static_cast<std::int64_t>(result.size()));
        span.result("indexed_type_name_owners_loaded");
        return result;
    }

    /// Reads only stable IDs and names for a bounded set of current symbols from indexed SQLite rows.
    /// @param symbol_ids IDs selected from one generated file's ordered global membership.
    /// @return Existing IDs and names in request order, or an argument/storage diagnostic.
    [[nodiscard]] core::Result<std::vector<contracts::ProjectModelSymbolName>>
    symbol_names(std::span<const std::string> symbol_ids) const {
        telemetry::Span span{"storage.sqlite_entity_query.symbol_names", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.storage.sqlite.symbol_name.input_count", static_cast<std::int64_t>(symbol_ids.size()));
        if (!connection_ || symbol_ids.size() > contracts::maximum_project_model_symbol_name_lookup_count) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Symbol name lookup exceeds its supported bounds");
            span.fail(error, "validate_symbol_name_lookup");
            return std::unexpected(error);
        }

        std::vector<std::string> unique_symbol_ids;
        unique_symbol_ids.reserve(symbol_ids.size());
        std::unordered_set<std::string> seen_symbol_ids;
        for (const auto& symbol_id : symbol_ids) {
            if (symbol_id.empty() || symbol_id.size() > 4096U) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Symbol name lookup contains an invalid identity");
                span.fail(error, "validate_symbol_name_identity");
                return std::unexpected(error);
            }
            if (seen_symbol_ids.emplace(symbol_id).second)
                unique_symbol_ids.push_back(symbol_id);
        }
        std::vector<contracts::ProjectModelSymbolName> result;
        result.reserve(unique_symbol_ids.size());
        if (unique_symbol_ids.empty()) {
            span.attribute("recode.storage.sqlite.symbol_name.result_count", std::int64_t{0});
            span.result("no_symbol_names_requested");
            return result;
        }

        // The requested-file IDs stay outermost so SQLite probes the symbol primary key and current-event index.
        // Keep the VALUES list below SQLite's older 999-variable limit; every row remains tied to this snapshot.
        constexpr std::size_t parameter_chunk_size{400U};
        std::size_t query_count{};
        for (std::size_t offset{}; offset < unique_symbol_ids.size(); offset += parameter_chunk_size) {
            const auto count = std::min(parameter_chunk_size, unique_symbol_ids.size() - offset);
            std::string sql{"WITH requested(ordinal,symbol_id) AS (VALUES "};
            std::vector<std::string> parameters;
            parameters.reserve(count + 1U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql += '(' + std::to_string(index) + ",?)";
                parameters.push_back(unique_symbol_ids[offset + index]);
            }
            sql += ") SELECT requested.symbol_id,symbols.name FROM requested "
                   "CROSS JOIN symbols CROSS JOIN current_entity_events current "
                   "WHERE symbols.entity_id=requested.symbol_id AND current.project_id=? "
                   "AND current.aggregate_kind='symbol' AND current.entity_id=symbols.entity_id "
                   "ORDER BY requested.ordinal;";
            parameters.push_back(project_.value());
            const auto rows = connection_->query_text_rows_without_span(sql, parameters);
            ++query_count;
            if (!rows) {
                span.fail(rows.error(), "read_symbol_names");
                return std::unexpected(rows.error());
            }
            for (const auto& row : *rows) {
                if (row.size() != 2U || row[0].empty()) {
                    const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Symbol name index returned a malformed row");
                    span.fail(error, "validate_symbol_name_row");
                    return std::unexpected(error);
                }
                result.push_back({row[0], row[1]});
            }
        }
        span.attribute("recode.storage.sqlite.symbol_name.query_count", static_cast<std::int64_t>(query_count));
        span.attribute("recode.storage.sqlite.symbol_name.result_count", static_cast<std::int64_t>(result.size()));
        span.result("indexed_symbol_names_loaded");
        return result;
    }

    /// Resolves only indexed current data symbols associated with bounded source-name collision candidates.
    /// @param candidates Source-safe bases and exact legacy spellings selected by one commit chunk.
    /// @return Matching current symbols, including legacy rows that predate persisted collision metadata.
    [[nodiscard]] core::Result<std::vector<contracts::ProjectModelSymbolCollisionMember>>
    symbol_collision_members(std::span<const contracts::ProjectModelSymbolCollisionCandidate> candidates) const {
        telemetry::Span span{"storage.sqlite_entity_query.symbol_collision_members",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.storage.sqlite.symbol_collision.candidate_count",
                       static_cast<std::int64_t>(candidates.size()));
        if (!connection_ || candidates.size() > contracts::maximum_project_model_symbol_collision_candidate_count) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Symbol collision lookup exceeds its supported bounds");
            span.fail(error, "validate_symbol_collision_lookup");
            return std::unexpected(error);
        }

        std::vector<contracts::ProjectModelSymbolCollisionCandidate> unique_candidates;
        unique_candidates.reserve(candidates.size());
        std::set<std::pair<std::string, std::string>> seen_candidates;
        for (const auto& candidate : candidates) {
            if (candidate.source_name_base.empty() || candidate.source_name_base.size() > 4096U ||
                candidate.source_name.empty() || candidate.source_name.size() > 4096U) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Symbol collision lookup contains an invalid source name");
                span.fail(error, "validate_symbol_collision_candidate");
                return std::unexpected(error);
            }
            if (seen_candidates.emplace(candidate.source_name_base, candidate.source_name).second)
                unique_candidates.push_back(candidate);
        }

        const auto variable_limit = connection_->variable_limit();
        const auto candidate_chunk_size =
            std::max<std::size_t>(1U, std::min<std::size_t>(8'000U, variable_limit > 5U
                                                                         ? (variable_limit - 5U) / 2U
                                                                         : 1U));
        std::vector<contracts::ProjectModelSymbolCollisionMember> result;
        std::unordered_set<std::string> seen_members;
        std::size_t query_count{};
        for (std::size_t offset{}; offset < unique_candidates.size(); offset += candidate_chunk_size) {
            const auto count = std::min(candidate_chunk_size, unique_candidates.size() - offset);
            std::string sql{"WITH requested(source_name_base,source_name) AS (VALUES "};
            std::vector<std::string> parameters;
            parameters.reserve(count * 2U + 1U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql += "(?,?)";
                parameters.push_back(unique_candidates[offset + index].source_name_base);
                parameters.push_back(unique_candidates[offset + index].source_name);
            }
            // Keep each candidate as the outer loop. SQLite otherwise chooses the current-symbol-event index first,
            // walking every current symbol before probing the requested name in the collision/name indexes.
            sql += ") "
                   "SELECT requested.source_name_base,scoped.namespace,s.entity_id,s.name,"
                   "s.source_name,s.source_name_base,CAST(s.source_name_suffix AS TEXT),s.space,"
                   "CAST(s.address AS TEXT) "
                   "FROM requested CROSS JOIN global_symbol_names s CROSS JOIN symbols scoped "
                   "CROSS JOIN current_entity_events current "
                   "WHERE s.source_name_base=requested.source_name_base AND scoped.entity_id=s.entity_id "
                   "AND current.project_id=? AND current.aggregate_kind='symbol' AND current.entity_id=s.entity_id "
                   "AND s.source_name_base<>'' "
                   "UNION ALL "
                   "SELECT requested.source_name_base,s.namespace,s.entity_id,s.name,s.name,s.source_name_base,'0',"
                   "COALESCE(s.space,''),COALESCE(CAST(s.address AS TEXT),'') "
                   "FROM requested CROSS JOIN symbols s CROSS JOIN current_entity_events current "
                   "WHERE s.name=requested.source_name AND current.project_id=? "
                   "AND current.aggregate_kind='symbol' AND current.entity_id=s.entity_id "
                   "AND s.source_name_base='' AND s.kind='data' AND s.address IS NOT NULL "
                   "UNION ALL "
                   "SELECT requested.source_name_base,s.namespace,s.entity_id,s.name,s.name,'','0',"
                   "COALESCE(s.space,''),COALESCE(CAST(s.address AS TEXT),'') "
                   "FROM requested CROSS JOIN symbols s CROSS JOIN current_entity_events current "
                   "WHERE s.name=requested.source_name_base AND current.project_id=? "
                   "AND current.aggregate_kind='symbol' AND current.entity_id=s.entity_id "
                   "AND s.source_name_base='' AND s.kind='data' AND s.address IS NOT NULL "
                   "UNION ALL "
                   "SELECT requested.source_name_base,s.namespace,s.entity_id,s.name,s.name,'','0',"
                   "COALESCE(s.space,''),COALESCE(CAST(s.address AS TEXT),'') "
                   "FROM requested CROSS JOIN symbols s CROSS JOIN current_entity_events current "
                   "WHERE s.name='$'||requested.source_name_base AND current.project_id=? "
                   "AND current.aggregate_kind='symbol' AND current.entity_id=s.entity_id "
                   "AND s.source_name_base='' AND s.kind='data' AND s.address IS NOT NULL "
                   "ORDER BY 1,2,3 LIMIT ?;";
            parameters.push_back(project_.value());
            parameters.push_back(project_.value());
            parameters.push_back(project_.value());
            parameters.push_back(project_.value());
            parameters.push_back(std::to_string(
                contracts::maximum_project_model_symbol_collision_member_count - result.size() + 1U));
            const auto rows = connection_->query_text_rows_without_span(sql, parameters);
            ++query_count;
            if (!rows) {
                span.fail(rows.error(), "read_symbol_collision_members");
                return std::unexpected(rows.error());
            }
            for (const auto& row : *rows) {
                if (row.size() != 9U || row[0].empty() || row[2].empty() || row[3].empty() ||
                    row[4].empty() || row[6].empty() || row[7].empty() || row[8].empty()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Symbol collision index returned a malformed row");
                    span.fail(error, "validate_symbol_collision_member");
                    return std::unexpected(error);
                }
                if (!seen_members.emplace(row[2]).second)
                    continue;
                if (result.size() >= contracts::maximum_project_model_symbol_collision_member_count) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "One symbol-name collision group exceeds the bounded repair size",
                        "Split the migration or analysis publication into smaller operations.");
                    span.fail(error, "bound_symbol_collision_members");
                    return std::unexpected(error);
                }
                std::uint32_t suffix{};
                const auto [end, parse_error] =
                    std::from_chars(row[6].data(), row[6].data() + row[6].size(), suffix);
                if (parse_error != std::errc{} || end != row[6].data() + row[6].size()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Symbol collision index contains an invalid suffix");
                    span.fail(error, "parse_symbol_collision_suffix");
                    return std::unexpected(error);
                }
                result.push_back({row[0], row[1], row[2], row[3], row[4], row[5], suffix, row[7], row[8]});
            }
        }
        std::ranges::sort(result, [](const auto& left, const auto& right) {
            return std::tie(left.namespace_name, left.source_name_base, left.symbol_id) <
                   std::tie(right.namespace_name, right.source_name_base, right.symbol_id);
        });
        span.attribute("recode.storage.sqlite.symbol_collision.query_count", static_cast<std::int64_t>(query_count));
        span.attribute("recode.storage.sqlite.symbol_collision.member_count",
                       static_cast<std::int64_t>(result.size()));
        span.result("indexed_symbol_collision_members_loaded");
        return result;
    }

    /// Resolves exact current symbol-name owners through the existing (name, namespace, identity) index.
    /// @param names Candidate namespace/name pairs that one bounded commit may assign.
    /// @return Existing owners in deterministic namespace, name, and identity order.
    [[nodiscard]] core::Result<std::vector<contracts::ProjectModelSymbolNameOwner>>
    symbol_name_owners(std::span<const contracts::ProjectModelSymbolNameOwnerCandidate> names) const {
        telemetry::Span span{"storage.sqlite_entity_query.symbol_name_owners", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.storage.sqlite.symbol_name_owner.input_count",
                       static_cast<std::int64_t>(names.size()));
        if (!connection_ || names.size() > contracts::maximum_project_model_symbol_name_owner_lookup_count) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Symbol name-owner lookup exceeds its supported bounds");
            span.fail(error, "validate_symbol_name_owner_lookup");
            return std::unexpected(error);
        }
        std::vector<contracts::ProjectModelSymbolNameOwnerCandidate> unique_names;
        unique_names.reserve(names.size());
        std::set<std::pair<std::string, std::string>> seen_names;
        for (const auto& name : names) {
            if (name.name.empty() || name.name.size() > 4096U || name.namespace_name.size() > 4096U) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Symbol name-owner lookup contains an invalid name");
                span.fail(error, "validate_symbol_name_owner");
                return std::unexpected(error);
            }
            if (seen_names.emplace(name.namespace_name, name.name).second)
                unique_names.push_back(name);
        }
        const auto variable_limit = connection_->variable_limit();
        const auto name_chunk_size =
            std::max<std::size_t>(1U, std::min<std::size_t>(8'000U, variable_limit > 4U
                                                                          ? (variable_limit - 4U) / 2U
                                                                          : 1U));
        std::vector<contracts::ProjectModelSymbolNameOwner> result;
        std::size_t query_count{};
        for (std::size_t offset{}; offset < unique_names.size(); offset += name_chunk_size) {
            const auto count = std::min(name_chunk_size, unique_names.size() - offset);
            std::string sql{"WITH requested(namespace_name,name) AS (VALUES "};
            std::vector<std::string> parameters;
            parameters.reserve(count * 2U + 4U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql += "(?,?)";
                parameters.push_back(unique_names[offset + index].namespace_name);
                parameters.push_back(unique_names[offset + index].name);
            }
            sql += ") SELECT requested.name,requested.namespace_name,s.entity_id FROM requested "
                   "JOIN global_symbol_names g ON g.name=requested.name "
                   "JOIN symbols s ON s.entity_id=g.entity_id AND s.name=requested.name "
                   "AND s.namespace=requested.namespace_name "
                   "JOIN current_entity_events current ON current.project_id=? AND current.aggregate_kind='symbol' "
                   "AND current.entity_id=s.entity_id "
                   "UNION ALL "
                   "SELECT requested.name,requested.namespace_name,s.entity_id FROM requested "
                   "JOIN symbols s ON s.name=requested.name AND s.namespace=requested.namespace_name "
                   "JOIN current_entity_events current ON current.project_id=? AND current.aggregate_kind='symbol' "
                   "AND current.entity_id=s.entity_id "
                   "WHERE s.source_name_base='' AND s.kind='data' AND s.address IS NOT NULL "
                   "UNION ALL "
                   "SELECT requested.name,requested.namespace_name,s.entity_id FROM requested "
                   "JOIN symbols s ON s.name='$'||requested.name AND s.namespace=requested.namespace_name "
                   "JOIN current_entity_events current ON current.project_id=? AND current.aggregate_kind='symbol' "
                   "AND current.entity_id=s.entity_id "
                   "WHERE s.source_name_base='' AND s.kind='data' AND s.address IS NOT NULL "
                   "ORDER BY 1,2 LIMIT ?;";
            parameters.push_back(project_.value());
            parameters.push_back(project_.value());
            parameters.push_back(project_.value());
            parameters.push_back(std::to_string(
                contracts::maximum_project_model_symbol_collision_member_count - result.size() + 1U));
            const auto rows = connection_->query_text_rows_without_span(sql, parameters);
            ++query_count;
            if (!rows) {
                span.fail(rows.error(), "read_symbol_name_owners");
                return std::unexpected(rows.error());
            }
            for (const auto& row : *rows) {
                if (row.size() != 3U || row[0].empty() || row[2].empty()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Symbol name-owner index returned a malformed row");
                    span.fail(error, "validate_symbol_name_owner_row");
                    return std::unexpected(error);
                }
                result.push_back({row[0], row[1], row[2]});
                if (result.size() > contracts::maximum_project_model_symbol_collision_member_count) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "The exact symbol-name owner set exceeds the supported bounded size");
                    span.fail(error, "bound_symbol_name_owners");
                    return std::unexpected(error);
                }
            }
        }
        span.attribute("recode.storage.sqlite.symbol_name_owner.query_count",
                       static_cast<std::int64_t>(query_count));
        span.attribute("recode.storage.sqlite.symbol_name_owner.result_count",
                       static_cast<std::int64_t>(result.size()));
        span.result("indexed_symbol_name_owners_loaded");
        return result;
    }

    /// Resolves exact scoped owners across current functions, data types, and address-backed global symbols.
    /// Candidate rows are supplied in bounded batches; each family uses its existing namespace/name index.
    [[nodiscard]] core::Result<std::vector<contracts::ProjectModelEntityNameOwner>>
    project_entity_name_owners(
        std::span<const contracts::ProjectModelEntityNameOwnerCandidate> names) const {
        telemetry::Span span{"storage.sqlite_entity_query.project_entity_name_owners", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.storage.sqlite.entity_name_owner.input_count",
                       static_cast<std::int64_t>(names.size()));
        if (!connection_ || !event_store_ ||
            names.size() > contracts::maximum_project_model_entity_name_owner_lookup_count) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Scoped entity-name lookup exceeds its supported bounds");
            span.fail(error, "validate_entity_name_lookup");
            return std::unexpected(error);
        }

        std::vector<contracts::ProjectModelEntityNameOwnerCandidate> unique_names;
        unique_names.reserve(names.size());
        std::set<std::pair<std::string, std::string>> seen;
        for (const auto& candidate : names) {
            if (candidate.name.empty() || candidate.name.size() > 4096U ||
                candidate.namespace_id.value().size() > 256U) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Scoped entity-name lookup contains an invalid candidate");
                span.fail(error, "validate_entity_name_candidate");
                return std::unexpected(error);
            }
            if (seen.emplace(candidate.namespace_id.value(), candidate.name).second)
                unique_names.push_back(candidate);
        }

        constexpr std::size_t candidate_chunk_size{400U};
        constexpr std::size_t maximum_owner_rows{16'384U};
        std::vector<contracts::ProjectModelEntityNameOwner> result;
        std::size_t query_count{};
        for (std::size_t offset{}; offset < unique_names.size(); offset += candidate_chunk_size) {
            const auto count = std::min(candidate_chunk_size, unique_names.size() - offset);
            std::string sql{"WITH requested(request_index,name,namespace_id) AS (VALUES "};
            std::vector<std::string> parameters;
            parameters.reserve(count * 2U + 3U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql += '(' + std::to_string(index) + ",?,?)";
                parameters.push_back(unique_names[offset + index].name);
                parameters.push_back(unique_names[offset + index].namespace_id.value());
            }
            sql += ") "
                   "SELECT requested.request_index,'function',requested.name,requested.namespace_id,f.entity_id,'','0' "
                   "FROM requested JOIN function_current_by_name f INDEXED BY function_current_by_name_namespace "
                   "ON f.project_id=? AND f.name=requested.name AND f.namespace_id=requested.namespace_id "
                   "UNION ALL "
                   "SELECT DISTINCT requested.request_index,'data_type',requested.name,requested.namespace_id,d.type_id,'','0' "
                   "FROM requested JOIN data_type_search_documents d INDEXED BY data_type_search_by_namespace_id "
                   "ON d.project_id=? AND d.namespace_id=requested.namespace_id AND d.name=requested.name "
                   "JOIN current_entity_events current ON current.project_id=d.project_id "
                   "AND current.aggregate_kind='type' AND current.entity_id=d.type_id AND current.event_id=d.event_id "
                   "WHERE d.category<>'field' "
                   "UNION ALL "
                   "SELECT requested.request_index,'global_symbol',requested.name,requested.namespace_id,s.entity_id,"
                   "s.source_name_base,CAST(s.source_name_suffix AS TEXT) "
                   "FROM requested JOIN symbols s INDEXED BY symbols_by_current_name "
                   "ON s.name=requested.name AND s.namespace_id=requested.namespace_id "
                   "JOIN current_entity_events current ON current.project_id=? AND current.aggregate_kind='symbol' "
                   "AND current.entity_id=s.entity_id "
                   "WHERE s.kind='data' AND s.address IS NOT NULL "
                   "ORDER BY 1,2,5 LIMIT ?;";
            parameters.push_back(project_.value());
            parameters.push_back(project_.value());
            parameters.push_back(project_.value());
            parameters.push_back(std::to_string(maximum_owner_rows - std::min(maximum_owner_rows, result.size()) + 1U));
            const auto rows = connection_->query_text_rows_without_span(sql, parameters);
            ++query_count;
            if (!rows) {
                span.fail(rows.error(), "read_scoped_entity_name_owners");
                return std::unexpected(rows.error());
            }
            for (const auto& row : *rows) {
                if (row.size() != 7U || row[0].empty() || row[2].empty() || row[4].empty() || row[6].empty()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Scoped entity-name index returned a malformed row");
                    span.fail(error, "validate_scoped_entity_name_owner_row");
                    return std::unexpected(error);
                }
                std::size_t request_index{};
                const auto [end, parse_error] =
                    std::from_chars(row[0].data(), row[0].data() + row[0].size(), request_index);
                if (parse_error != std::errc{} || end != row[0].data() + row[0].size() || request_index >= count) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Scoped entity-name index returned an invalid candidate");
                    span.fail(error, "validate_scoped_entity_name_candidate_index");
                    return std::unexpected(error);
                }
                std::uint32_t source_name_suffix{};
                const auto [suffix_end, suffix_error] =
                    std::from_chars(row[6].data(), row[6].data() + row[6].size(), source_name_suffix);
                if (suffix_error != std::errc{} || suffix_end != row[6].data() + row[6].size()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Scoped entity-name index returned an invalid suffix");
                    span.fail(error, "validate_scoped_entity_name_owner_suffix");
                    return std::unexpected(error);
                }
                const auto kind = row[1] == "function" ? contracts::ProjectModelEntityNameKind::function
                                  : row[1] == "data_type" ? contracts::ProjectModelEntityNameKind::data_type
                                                          : contracts::ProjectModelEntityNameKind::global_symbol;
                result.push_back({row[2], core::NamespaceId{row[3]}, kind, row[4], row[5], source_name_suffix});
                if (result.size() > maximum_owner_rows) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "The scoped entity-name owner set exceeds its supported bounded size");
                    span.fail(error, "bound_scoped_entity_name_owners");
                    return std::unexpected(error);
                }
            }
        }
        span.attribute("recode.storage.sqlite.entity_name_owner.query_count",
                       static_cast<std::int64_t>(query_count));
        span.attribute("recode.storage.sqlite.entity_name_owner.result_count",
                       static_cast<std::int64_t>(result.size()));
        span.result("indexed_scoped_entity_name_owners_loaded");
        return result;
    }

    /// Reads selected current symbol events by stable identity through the pinned current-entity index.
    /// @param symbol_ids IDs selected from generated-source memberships that are missing from a bounded cache.
    /// @return Verified current symbol events in first-input order, omitting deleted identities.
    [[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>>
    symbols_by_identity(std::span<const std::string> symbol_ids) const {
        telemetry::Span span{"storage.sqlite_entity_query.symbols_by_identity", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.storage.sqlite.symbol_descriptor.input_count",
                       static_cast<std::int64_t>(symbol_ids.size()));
        if (!connection_ || !event_store_ ||
            symbol_ids.size() > contracts::maximum_project_model_symbol_descriptor_lookup_count) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Symbol descriptor lookup exceeds its supported bounds");
            span.fail(error, "validate_symbol_descriptor_lookup");
            return std::unexpected(error);
        }

        std::vector<std::string> unique_symbol_ids;
        unique_symbol_ids.reserve(symbol_ids.size());
        std::unordered_set<std::string> seen_symbol_ids;
        for (const auto& symbol_id : symbol_ids) {
            if (symbol_id.empty() || symbol_id.size() > 4096U) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Symbol descriptor lookup contains an invalid identity");
                span.fail(error, "validate_symbol_descriptor_identity");
                return std::unexpected(error);
            }
            if (seen_symbol_ids.emplace(symbol_id).second)
                unique_symbol_ids.push_back(symbol_id);
        }
        std::vector<core::events::EventEnvelope> result;
        result.reserve(unique_symbol_ids.size());
        if (unique_symbol_ids.empty()) {
            span.attribute("recode.storage.sqlite.symbol_descriptor.result_count", std::int64_t{0});
            span.result("no_symbol_descriptors_requested");
            return result;
        }

        // The request values are the outer side of each bounded join, so each identity probes the current-event
        // primary key instead of walking the project-wide symbol table. Each query uses at most 401 bind values.
        constexpr std::size_t parameter_chunk_size{400U};
        std::size_t query_count{};
        for (std::size_t offset{}; offset < unique_symbol_ids.size(); offset += parameter_chunk_size) {
            const auto count = std::min(parameter_chunk_size, unique_symbol_ids.size() - offset);
            std::string sql{"WITH requested(ordinal,symbol_id) AS (VALUES "};
            std::vector<std::string> parameters;
            parameters.reserve(count + 1U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql += '(' + std::to_string(index) + ",?)";
                parameters.push_back(unique_symbol_ids[offset + index]);
            }
            sql += ") SELECT current.event_id,current.entity_id FROM requested "
                   "JOIN current_entity_events current ON current.project_id=? "
                   "AND current.aggregate_kind='symbol' AND current.entity_id=requested.symbol_id "
                   "ORDER BY requested.ordinal;";
            parameters.push_back(project_.value());
            const auto rows = connection_->query_text_rows_without_span(sql, parameters);
            ++query_count;
            if (!rows) {
                span.fail(rows.error(), "select_symbol_descriptor_events");
                return std::unexpected(rows.error());
            }
            auto events = read_verified_events(*rows, "symbol", "SymbolStateChanged");
            if (!events) {
                span.fail(events.error(), "hydrate_symbol_descriptor_events");
                return std::unexpected(events.error());
            }
            result.insert(result.end(), std::make_move_iterator(events->begin()),
                          std::make_move_iterator(events->end()));
        }
        span.attribute("recode.storage.sqlite.symbol_descriptor.query_count", static_cast<std::int64_t>(query_count));
        span.attribute("recode.storage.sqlite.symbol_descriptor.result_count", static_cast<std::int64_t>(result.size()));
        span.result("indexed_symbol_descriptors_loaded");
        return result;
    }

    /// Reads selected current type events in bounded SQL and event-store batches.
    /// @param type_ids Canonical type identities selected by one caller-side dependency traversal.
    /// @return Verified type events in first-input order, omitting types removed from the pinned revision.
    [[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>>
    data_types_by_identity(std::span<const std::string> type_ids) const {
        telemetry::Span span{"storage.sqlite_entity_query.data_types_by_identity", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.storage.sqlite.type_descriptor.input_count", static_cast<std::int64_t>(type_ids.size()));
        if (!connection_ || !event_store_ ||
            type_ids.size() > contracts::maximum_project_model_type_descriptor_lookup_count) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Data-type descriptor lookup exceeds its supported bounds");
            span.fail(error, "validate_type_descriptor_lookup");
            return std::unexpected(error);
        }

        std::vector<std::string> unique_type_ids;
        unique_type_ids.reserve(type_ids.size());
        std::unordered_set<std::string> seen_type_ids;
        for (const auto& type_id : type_ids) {
            if (type_id.empty() || type_id.size() > 4096U) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Data-type descriptor lookup contains an invalid identity");
                span.fail(error, "validate_type_descriptor_identity");
                return std::unexpected(error);
            }
            if (seen_type_ids.emplace(type_id).second)
                unique_type_ids.push_back(type_id);
        }
        std::vector<core::events::EventEnvelope> result;
        result.reserve(unique_type_ids.size());
        if (unique_type_ids.empty()) {
            span.result("no_type_descriptors_requested");
            return result;
        }

        // Keep SQL bind counts well below SQLite's older 999-parameter limit. Each selected event set is hydrated
        // through one authoritative event-store read instead of one data_type()/event read per identity.
        constexpr std::size_t parameter_chunk_size{400U};
        std::size_t query_count{};
        for (std::size_t offset{}; offset < unique_type_ids.size(); offset += parameter_chunk_size) {
            const auto count = std::min(parameter_chunk_size, unique_type_ids.size() - offset);
            std::string sql{"WITH requested(ordinal,type_id) AS (VALUES "};
            std::vector<std::string> parameters;
            parameters.reserve(count + 1U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql += '(' + std::to_string(index) + ",?)";
                parameters.push_back(unique_type_ids[offset + index]);
            }
            sql += ") SELECT current.event_id,current.entity_id FROM requested "
                   "JOIN current_entity_events current ON current.project_id=? "
                   "AND current.aggregate_kind='type' AND current.entity_id=requested.type_id "
                   "ORDER BY requested.ordinal;";
            parameters.push_back(project_.value());
            const auto rows = connection_->query_text_rows_without_span(sql, parameters);
            ++query_count;
            if (!rows) {
                span.fail(rows.error(), "select_type_descriptor_events");
                return std::unexpected(rows.error());
            }
            auto events = read_verified_events(*rows, "type", "TypeStateChanged");
            if (!events) {
                span.fail(events.error(), "hydrate_type_descriptor_events");
                return std::unexpected(events.error());
            }
            result.insert(result.end(), std::make_move_iterator(events->begin()),
                          std::make_move_iterator(events->end()));
        }
        span.attribute("recode.storage.sqlite.type_descriptor.query_count", static_cast<std::int64_t>(query_count));
        span.attribute("recode.storage.sqlite.type_descriptor.result_count", static_cast<std::int64_t>(result.size()));
        span.result("indexed_type_descriptors_loaded");
        return result;
    }

    /// Resolves one current type through the exact-name index without scanning the type catalog.
    /// @param name_space Exact namespace, empty for project-global types.
    /// @param name Exact unqualified type name.
    /// @return The first stable-ID match, no value when absent, or an index/history diagnostic.
    [[nodiscard]] core::Result<std::optional<core::events::EventEnvelope>>
    data_type_by_name(std::string_view name_space, std::string_view name) const {
        telemetry::Span span{"storage.sqlite_entity_query.data_type_by_name", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        if (!connection_ || !event_store_ || name.empty() || name.size() > 4096U || name_space.size() > 4096U) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Exact data-type name lookup is outside its supported bounds");
            span.fail(error, "validate_type_name");
            return std::unexpected(error);
        }
        std::string query_namespace{ name_space };
        if (!name_space.empty()) {
            const auto namespace_id_rows = connection_->query_text_rows_without_span(
                "SELECT namespace_id FROM project_namespaces WHERE project_id=? AND current_path=?;",
                std::array<std::string, 2U>{project_.value(), std::string{name_space}});
            if (!namespace_id_rows) {
                span.fail(namespace_id_rows.error(), "resolve_current_namespace_id");
                return std::unexpected(namespace_id_rows.error());
            }
            if (namespace_id_rows->empty()) {
                span.result("namespace_not_found");
                return std::optional<core::events::EventEnvelope>{};
            }
            if (namespace_id_rows->size() != 1U || namespace_id_rows->front().size() != 1U ||
                namespace_id_rows->front().front().empty()) {
                const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Current namespace path returned an invalid identity");
                span.fail(error, "validate_current_namespace_id");
                return std::unexpected(error);
            }
            query_namespace = namespace_id_rows->front().front();
        }
        const auto rows = connection_->query_text_rows_without_span(
            "SELECT d.event_id,d.type_id FROM data_type_search_documents d "
            "INDEXED BY data_type_search_by_namespace_id "
            "JOIN current_entity_events current ON current.project_id=d.project_id "
            "AND current.aggregate_kind='type' AND current.entity_id=d.type_id AND current.event_id=d.event_id "
            "WHERE d.project_id=? AND d.category<>'field' AND d.namespace_id=? AND d.name=? "
            "ORDER BY d.type_id LIMIT 1;",
            std::array<std::string, 3>{project_.value(), std::move(query_namespace), std::string{name}});
        if (!rows) {
            span.fail(rows.error(), "select_type_by_name");
            return std::unexpected(rows.error());
        }
        if (rows->empty()) {
            span.result("type_name_not_found");
            return std::optional<core::events::EventEnvelope>{};
        }
        if (rows->size() != 1U || rows->front().size() != 2U || rows->front()[0].empty() ||
            rows->front()[1].empty()) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Exact type-name index returned an invalid row");
            span.fail(error, "validate_type_name_row");
            return std::unexpected(error);
        }
        auto event = read_verified_event(rows->front()[0], rows->front()[1], "type", "TypeStateChanged");
        if (!event) {
            span.fail(event.error(), "read_type_by_name");
            return std::unexpected(event.error());
        }
        span.result("indexed_type_name_loaded");
        return std::optional<core::events::EventEnvelope>{std::move(*event)};
    }

    /// Resolves an unqualified type name only when one current non-field type owns that exact spelling.
    /// @param name Exact source type name without a namespace.
    /// @return The unique verified event, no value when absent or ambiguous, or an index/history diagnostic.
    [[nodiscard]] core::Result<std::optional<core::events::EventEnvelope>>
    data_type_by_unqualified_name(std::string_view name) const {
        telemetry::Span span{"storage.sqlite_entity_query.data_type_by_unqualified_name",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        if (!connection_ || !event_store_ || name.empty() || name.size() > 4096U) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Unqualified data-type name is outside its supported bounds");
            span.fail(error, "validate_unqualified_type_name");
            return std::unexpected(error);
        }
        const auto rows = connection_->query_text_rows_without_span(
            "SELECT d.event_id,d.type_id FROM data_type_search_documents d "
            "INDEXED BY data_type_search_by_unqualified_name "
            "JOIN current_entity_events current ON current.project_id=d.project_id "
            "AND current.aggregate_kind='type' AND current.entity_id=d.type_id AND current.event_id=d.event_id "
            "WHERE d.project_id=? AND d.category<>'field' AND d.name=? "
            "GROUP BY d.type_id ORDER BY d.type_id LIMIT 2;",
            std::array<std::string, 2>{project_.value(), std::string{name}});
        if (!rows) {
            span.fail(rows.error(), "select_unqualified_type_name");
            return std::unexpected(rows.error());
        }
        span.attribute("recode.storage.sqlite.type_name.candidate_count",
                       static_cast<std::int64_t>(rows->size()));
        if (rows->empty()) {
            span.result("unqualified_type_name_not_found");
            return std::optional<core::events::EventEnvelope>{};
        }
        if (rows->size() > 1U) {
            span.result("ambiguous_unqualified_type_name");
            return std::optional<core::events::EventEnvelope>{};
        }
        if (rows->front().size() != 2U || rows->front()[0].empty() || rows->front()[1].empty()) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Unqualified type-name index returned a malformed row");
            span.fail(error, "validate_unqualified_type_name_row");
            return std::unexpected(error);
        }
        auto event = read_verified_event(rows->front()[0], rows->front()[1], "type", "TypeStateChanged");
        if (!event) {
            span.fail(event.error(), "read_unqualified_type_name");
            return std::unexpected(event.error());
        }
        span.result("unique_unqualified_type_name_loaded");
        return std::optional<core::events::EventEnvelope>{std::move(*event)};
    }

    /// Reads the largest projected data-type size from its covering SQLite index.
    /// @return Maximum declared size or one when the type catalog is empty.
    [[nodiscard]] core::Result<std::uint64_t> maximum_data_type_size() const {
        telemetry::Span span{"storage.sqlite_entity_query.maximum_data_type_size", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        if (!connection_) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Maximum type-size lookup requires a pinned SQLite reader");
            span.fail(error, "validate_provider");
            return std::unexpected(error);
        }
        const auto rows = connection_->query_text_rows_without_span(
            "SELECT size FROM data_types INDEXED BY data_types_by_size ORDER BY size DESC LIMIT 1;", {});
        if (!rows) {
            span.fail(rows.error(), "read_maximum_type_size");
            return std::unexpected(rows.error());
        }
        if (rows->empty()) {
            span.result("empty_type_catalog");
            return std::uint64_t{1U};
        }
        if (rows->size() != 1U || rows->front().size() != 1U) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Maximum type-size query returned an invalid row");
            span.fail(error, "validate_maximum_type_size");
            return std::unexpected(error);
        }
        std::uint64_t value{};
        const auto& text = rows->front().front();
        const auto [end, parse_error] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (parse_error != std::errc{} || end != text.data() + text.size()) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Maximum type-size query returned malformed numeric data");
            span.fail(error, "parse_maximum_type_size");
            return std::unexpected(error);
        }
        span.attribute("recode.storage.sqlite.type.maximum_size", static_cast<std::int64_t>(value));
        span.result("indexed_maximum_type_size_loaded");
        return value;
    }

    /// Resolves selected data-object roots at exact Listing addresses through the range index.
    /// @param addresses Distinct canonical addresses from a single image and address-space page.
    /// @param include_untyped Whether roots without a present type fact should also be returned.
    /// @return Unique verified current root events, or an argument, SQLite, or history diagnostic.
    [[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>>
    data_objects_starting_at(std::span<const core::Address> addresses, bool include_untyped) const {
        telemetry::Span span{"storage.sqlite_entity_query.data_objects_starting_at",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.storage.sqlite.page.requested_addresses",
                       static_cast<std::int64_t>(addresses.size()));
        span.attribute("recode.storage.sqlite.page.include_untyped", static_cast<std::int64_t>(include_untyped));
        if (!connection_ || !event_store_ || addresses.size() > contracts::maximum_listing_query_page_size) {
            const auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Data-object root lookup requires a reader and no more than one bounded Listing page");
            span.fail(error, "validate_address_batch");
            return std::unexpected(error);
        }
        std::vector<core::Address> requested_addresses(addresses.begin(), addresses.end());
        std::ranges::sort(requested_addresses);
        requested_addresses.erase(std::unique(requested_addresses.begin(), requested_addresses.end()),
                                  requested_addresses.end());
        if (requested_addresses.empty()) {
            span.result("empty_address_batch");
            return std::vector<core::events::EventEnvelope>{};
        }

        // Keep the bounded request values and range-indexed data objects outermost. CROSS JOIN also prevents SQLite
        // from starting at current_entity_events, which otherwise scans every current data object per address.
        std::string sql{"WITH requested(ordinal,space,start_key) AS (VALUES "};
        std::vector<std::string> parameters;
        parameters.reserve(requested_addresses.size() * 2U + 3U);
        for (std::size_t index{}; index < requested_addresses.size(); ++index) {
            if (index != 0U)
                sql += ',';
            sql += '(' + std::to_string(index) + ",?,?)";
            parameters.push_back(requested_addresses[index].space.name());
            parameters.push_back(padded_decimal(requested_addresses[index].offset));
        }
        sql += "), matches AS (SELECT requested.ordinal,current.event_id,d.entity_id,"
               // Explicit project/user interpretations outrank analyzer defaults even when analysis committed later.
               "ROW_NUMBER() OVER(PARTITION BY requested.ordinal "
               "ORDER BY CASE WHEN d.provenance='legacy-analysis' OR d.provenance LIKE 'legacy-analysis:%' "
               "THEN 1 ELSE 0 END ASC,"
               "current.sequence_key DESC,d.entity_id) "
               "AS selected_row "
               "FROM requested CROSS JOIN data_objects d CROSS JOIN current_entity_events current "
               "WHERE d.space=requested.space AND d.start_key=requested.start_key ";
        if (!include_untyped) {
            // Typed-only callers retain their prior scope; Listing opts in to imported strings and unknown data roots.
            sql += "AND d.type_state=? ";
            parameters.push_back(std::to_string(std::to_underlying(core::FactState::present)));
        }
        sql += "AND d.selection=? AND current.project_id=? AND current.aggregate_kind='data_object' "
               "AND current.entity_id=d.entity_id) "
               "SELECT event_id,entity_id FROM matches WHERE selected_row=1 ORDER BY entity_id;";
        parameters.push_back(std::to_string(std::to_underlying(core::CandidateSelectionState::selected)));
        parameters.push_back(project_.value());
        const auto rows = connection_->query_text_rows_without_span(sql, parameters);
        if (!rows) {
            span.fail(rows.error(), "select_root_rows");
            return std::unexpected(rows.error());
        }
        if (rows->size() > requested_addresses.size()) {
            const auto error = core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Data-object root lookup returned more objects than requested Listing addresses");
            span.fail(error, "validate_address_result_count");
            return std::unexpected(error);
        }
        auto events = read_verified_events(*rows, "data_object", "DataObjectStateChanged");
        if (!events) {
            span.fail(events.error(), "hydrate_root_rows");
            return std::unexpected(events.error());
        }
        span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(events->size()));
        span.result("root_rows_loaded");
        return events;
    }

    /// Reads distinct selected DataObject root addresses from the selected-start SQLite index.
    /// The caller hydrates this bounded address page through `data_objects_starting_at`, preserving Listing's exact
    /// candidate precedence while keeping the range walk independent of unrelated data objects.
    [[nodiscard]] core::Result<SqliteDataObjectAddressPage>
    data_object_start_addresses_page(core::AddressRange range, std::optional<core::Address> after_start,
                                     std::size_t limit) const {
        telemetry::Span span{"storage.sqlite_entity_query.data_object_start_addresses_page",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.storage.sqlite.page.limit", static_cast<std::int64_t>(limit));
        if (!connection_ || !event_store_ || range.start.space.empty() || range.start.space != range.end.space ||
            range.start.offset > range.end.offset || limit == 0U ||
            limit > contracts::maximum_project_model_enumeration_page_size ||
            (after_start && (after_start->space != range.start.space || after_start->offset < range.start.offset ||
                             after_start->offset > range.end.offset))) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Data-object range cursor request is outside its supported bounds");
            span.fail(error, "validate_request");
            return std::unexpected(error);
        }

        std::string sql{
            "SELECT DISTINCT start_key FROM data_objects INDEXED BY data_objects_selected_by_start "
            "WHERE space=? AND selection=1 AND start_key BETWEEN ? AND ?"};
        std::vector<std::string> parameters{range.start.space.name(), padded_decimal(range.start.offset),
                                            padded_decimal(range.end.offset)};
        if (after_start) {
            sql += " AND start_key>?";
            parameters.push_back(padded_decimal(after_start->offset));
        }
        sql += " ORDER BY start_key LIMIT ?;";
        parameters.push_back(std::to_string(limit + 1U));
        const auto rows = connection_->query_text_rows_without_span(sql, parameters);
        if (!rows) {
            span.fail(rows.error(), "read_address_rows");
            return std::unexpected(rows.error());
        }

        SqliteDataObjectAddressPage page;
        page.has_more = rows->size() > limit;
        const auto selected_count = std::min(limit, rows->size());
        page.addresses.reserve(selected_count);
        for (std::size_t index{}; index < selected_count; ++index) {
            if ((*rows)[index].size() != 1U) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Data-object address index returned a malformed cursor row");
                span.fail(error, "validate_address_row");
                return std::unexpected(error);
            }
            const auto& key = (*rows)[index][0];
            std::uint64_t offset{};
            const auto parsed = std::from_chars(key.data(), key.data() + key.size(), offset);
            if (parsed.ec != std::errc{} || parsed.ptr != key.data() + key.size()) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Data-object address index contains a malformed address key");
                span.fail(error, "parse_address_key");
                return std::unexpected(error);
            }
            page.addresses.emplace_back(range.start.space, offset);
        }
        if (!page.addresses.empty())
            page.next_cursor = page.addresses.back();
        span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(page.addresses.size()));
        span.attribute("recode.storage.sqlite.page.has_more", page.has_more);
        span.result(page.addresses.empty() ? "empty" : page.has_more ? "cursor_page_returned_more"
                                                                      : "cursor_page_reached_end");
        return page;
    }

    /// Resolves selected data objects that cover a bounded batch of addresses through the predecessor index.
    /// @param addresses Distinct or repeated canonical addresses from one Listing page.
    /// @return Unique verified selected object events covering requested addresses.
    [[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>>
    data_objects_covering_addresses(std::span<const core::Address> addresses) const {
        telemetry::Span span{"storage.sqlite_entity_query.data_objects_covering_addresses",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.storage.sqlite.page.requested_addresses", static_cast<std::int64_t>(addresses.size()));
        if (!connection_ || !event_store_ || addresses.size() > contracts::maximum_listing_query_page_size ||
            std::ranges::any_of(addresses, [](const core::Address& address) { return address.space.empty(); })) {
            const auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Covering data-object lookup requires a reader and no more than one bounded Listing page");
            span.fail(error, "validate_address_batch");
            return std::unexpected(error);
        }
        std::vector<core::Address> requested_addresses(addresses.begin(), addresses.end());
        std::ranges::sort(requested_addresses);
        requested_addresses.erase(std::unique(requested_addresses.begin(), requested_addresses.end()),
                                  requested_addresses.end());
        if (requested_addresses.empty()) {
            span.result("empty_address_batch");
            return std::vector<core::events::EventEnvelope>{};
        }
        span.attribute("recode.storage.sqlite.page.unique_addresses",
                       static_cast<std::int64_t>(requested_addresses.size()));

        // Materialize the bounded candidate set and keep it outermost. Without this join order SQLite can start from
        // every data-object event in the project and rescan all requested addresses for each row.
        std::string sql{"WITH requested(ordinal,space,start_key) AS (VALUES "};
        std::vector<std::string> parameters;
        parameters.reserve(requested_addresses.size() * 2U + 2U);
        for (std::size_t index{}; index < requested_addresses.size(); ++index) {
            if (index != 0U)
                sql.push_back(',');
            sql += '(' + std::to_string(index) + ",?,?)";
            parameters.push_back(requested_addresses[index].space.name());
            parameters.push_back(padded_decimal(requested_addresses[index].offset));
        }
        sql += "), candidates AS MATERIALIZED (SELECT requested.ordinal,requested.start_key,"
               "(SELECT predecessor.entity_id FROM data_objects AS predecessor "
               "INDEXED BY data_objects_selected_by_start WHERE predecessor.space=requested.space "
               "AND predecessor.selection=1 AND predecessor.start_key<=requested.start_key "
               "ORDER BY predecessor.start_key DESC,predecessor.end_key DESC,predecessor.entity_id LIMIT 1) "
               "AS entity_id FROM requested) "
               "SELECT current.event_id,d.entity_id FROM candidates "
               "CROSS JOIN data_objects AS d "
               "CROSS JOIN current_entity_events AS current INDEXED BY current_entity_events_identity "
               "WHERE d.entity_id=candidates.entity_id AND current.project_id=? "
               "AND current.aggregate_kind='data_object' AND current.entity_id=d.entity_id "
               "AND d.end_key>=candidates.start_key "
               "GROUP BY current.event_id,d.entity_id ORDER BY d.entity_id;";
        parameters.push_back(project_.value());
        const auto query_started = std::chrono::steady_clock::now();
        const auto rows = connection_->query_text_rows_without_span(sql, parameters);
        span.attribute("recode.storage.sqlite.page.query_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                             query_started)
                           .count());
        if (!rows) {
            span.fail(rows.error(), "select_covering_roots");
            return std::unexpected(rows.error());
        }
        if (rows->size() > requested_addresses.size()) {
            const auto error = core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Covering data-object lookup returned more objects than requested addresses");
            span.fail(error, "validate_address_result_count");
            return std::unexpected(error);
        }
        span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(rows->size()));
        const auto event_hydration_started = std::chrono::steady_clock::now();
        auto events = read_verified_events(*rows, "data_object", "DataObjectStateChanged");
        span.attribute("recode.storage.sqlite.page.event_hydration_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                             event_hydration_started)
                           .count());
        if (!events) {
            span.fail(events.error(), "hydrate_covering_roots");
            return std::unexpected(events.error());
        }
        span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(events->size()));
        span.result(events->empty() ? "no_covering_roots" : "covering_roots_loaded");
        return events;
    }

    /// Finds the nearest selected data-object root before a Listing boundary through its partial start index.
    /// @param address First mapped Listing address in the bounded page.
    /// @return The nearest preceding selected object when its inclusive range covers the address.
    [[nodiscard]] core::Result<std::optional<core::events::EventEnvelope>>
    data_object_covering_before(core::Address address) const {
        telemetry::Span span{"storage.sqlite_entity_query.data_object_covering_before",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.storage.sqlite.address_space", address.space.name());
        span.attribute("recode.storage.sqlite.address_offset", std::to_string(address.offset));
        if (!connection_ || !event_store_) {
            const auto error = core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Data-object boundary lookup requires a SQLite reader and authoritative event store");
            span.fail(error, "validate_reader");
            return std::unexpected(error);
        }

        // The selected-only partial index finds one predecessor in O(log D), independent of unrelated project rows.
        // The exact-address batch handles roots that start within the page; this lookup only supplies page coverage.
        const auto rows = connection_->query_text_rows_without_span(
            "SELECT d.entity_id,current.event_id,d.end_key FROM data_objects AS d "
            "INDEXED BY data_objects_selected_by_start CROSS JOIN current_entity_events AS current "
            "INDEXED BY current_entity_events_identity WHERE d.space=? AND d.selection=1 AND d.start_key<? "
            "AND current.project_id=? AND current.aggregate_kind='data_object' AND current.entity_id=d.entity_id "
            "ORDER BY d.start_key DESC,d.end_key DESC,d.entity_id LIMIT 1;",
            std::array<std::string, 3>{address.space.name(), padded_decimal(address.offset), project_.value()});
        if (!rows) {
            span.fail(rows.error(), "select_preceding_root");
            return std::unexpected(rows.error());
        }
        if (rows->empty()) {
            span.result("no_preceding_root");
            return std::optional<core::events::EventEnvelope>{};
        }
        if (rows->size() != 1U || rows->front().size() != 3U) {
            const auto error = core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Data-object boundary lookup returned a malformed predecessor row");
            span.fail(error, "validate_preceding_root_row");
            return std::unexpected(error);
        }
        if (rows->front()[2] < padded_decimal(address.offset)) {
            span.result("preceding_root_does_not_cover_boundary");
            return std::optional<core::events::EventEnvelope>{};
        }
        auto event = read_verified_event(rows->front()[1], rows->front()[0], "data_object", "DataObjectStateChanged");
        if (!event) {
            span.fail(event.error(), "hydrate_preceding_root");
            return std::unexpected(event.error());
        }
        span.result("preceding_root_covers_boundary");
        return std::optional<core::events::EventEnvelope>{std::move(*event)};
    }

    /// Reads one keyset page of current data objects for an exact producer provenance.
    /// @param provenance Producer token stored in the projected snapshot.
    /// @param after_entity_id Exclusive entity cursor; empty starts at the first row.
    /// @param limit Maximum rows copied into the page.
    /// @return Verified current snapshot events in entity-ID order, or an argument/storage/history error.
    [[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>>
    data_objects_by_provenance_page(std::string_view provenance, std::string_view after_entity_id,
                                    std::size_t limit) const {
        if (!connection_ || !event_store_ || provenance.empty() || limit == 0U ||
            limit > contracts::maximum_project_model_enumeration_page_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Data-object provenance page is outside its supported bounds"));
        const std::vector<std::string> parameters{
            project_.value(), std::string{provenance}, std::string{after_entity_id}, std::to_string(limit)};
        const auto rows = connection_->query_text_rows_without_span(
            "SELECT current.event_id,d.entity_id FROM data_objects AS d "
            "INDEXED BY data_objects_by_provenance_entity "
            "JOIN current_entity_events AS current ON current.project_id=? "
            "AND current.aggregate_kind='data_object' AND current.entity_id=d.entity_id "
            "WHERE d.provenance=? AND d.entity_id>? ORDER BY d.entity_id LIMIT ?;",
            parameters);
        if (!rows)
            return std::unexpected(rows.error());
        auto events = read_verified_events(*rows, "data_object", "DataObjectStateChanged");
        if (!events)
            return std::unexpected(events.error());
        return events;
    }

    /// Reads a bounded producer-provenance prefix through the persistent composite key.
    /// @param provenance_prefix Prefix stored in the data-object projection.
    /// @param after_provenance Exclusive first cursor component; empty starts at the prefix lower bound.
    /// @param after_entity_id Exclusive entity cursor within the provenance component.
    /// @param limit Maximum rows copied into the page.
    /// @return Verified current snapshot events in `(provenance,entity_id)` order, or an argument/storage/history
    /// error.
    [[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>>
    data_objects_with_provenance_prefix_page(std::string_view provenance_prefix, std::string_view after_provenance,
                                             std::string_view after_entity_id, std::size_t limit) const {
        const bool empty_cursor = after_provenance.empty() && after_entity_id.empty();
        const bool valid_cursor =
            empty_cursor ||
            (!after_provenance.empty() && after_provenance.starts_with(provenance_prefix) && !after_entity_id.empty());
        if (!connection_ || !event_store_ || provenance_prefix.empty() || provenance_prefix.size() > 4096U ||
            !valid_cursor || limit == 0U || limit > contracts::maximum_project_model_enumeration_page_size)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Data-object provenance-prefix page is outside its supported bounds"));
        std::string upper_bound{provenance_prefix};
        upper_bound.push_back(static_cast<char>(0x7f));
        const std::vector<std::string> parameters{project_.value(),
                                                  std::string{provenance_prefix},
                                                  upper_bound,
                                                  std::string{after_provenance},
                                                  std::string{after_provenance},
                                                  std::string{after_entity_id},
                                                  std::to_string(limit)};
        const auto rows = connection_->query_text_rows_without_span(
            "SELECT current.event_id,d.entity_id FROM data_objects AS d "
            "INDEXED BY data_objects_by_provenance_entity "
            "JOIN current_entity_events AS current ON current.project_id=? "
            "AND current.aggregate_kind='data_object' AND current.entity_id=d.entity_id "
            "WHERE d.provenance>=? AND d.provenance<? "
            "AND (d.provenance>? OR (d.provenance=? AND d.entity_id>?)) "
            "ORDER BY d.provenance,d.entity_id LIMIT ?;",
            parameters);
        if (!rows)
            return std::unexpected(rows.error());
        auto events = read_verified_events(*rows, "data_object", "DataObjectStateChanged");
        if (!events)
            return std::unexpected(events.error());
        return events;
    }

    /// Reads one keyset page of current symbols whose identities fall under an exact producer prefix.
    /// @param id_prefix Exact symbol identity prefix.
    /// @param after_entity_id Exclusive entity cursor; empty starts at the prefix lower bound.
    /// @param limit Maximum identities copied into the page.
    /// @return Current matching identities in lexicographic order, or an argument/storage error.
    [[nodiscard]] core::Result<std::vector<std::string>>
    symbol_ids_with_prefix_page(std::string_view id_prefix, std::string_view after_entity_id,
                                std::size_t limit) const {
        if (!connection_ || id_prefix.empty() || limit == 0U ||
            limit > contracts::maximum_project_model_enumeration_page_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Symbol identity prefix page is outside its supported bounds"));
        std::string upper_bound{id_prefix};
        upper_bound.push_back(static_cast<char>(0x7f));
        const std::vector<std::string> parameters{
            project_.value(), std::string{id_prefix}, upper_bound, std::string{after_entity_id}, std::to_string(limit)};
        const auto rows = connection_->query_text_rows_without_span(
            "SELECT s.entity_id FROM symbols AS s JOIN current_entity_events AS current "
            "ON current.project_id=? AND current.aggregate_kind='symbol' AND current.entity_id=s.entity_id "
            "WHERE s.entity_id>=? AND s.entity_id<? AND s.entity_id>? ORDER BY s.entity_id LIMIT ?;",
            parameters);
        if (!rows)
            return std::unexpected(rows.error());
        std::vector<std::string> identities;
        identities.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 1U || !row.front().starts_with(id_prefix))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Symbol prefix query returned an invalid identity row"));
            identities.push_back(row.front());
        }
        return identities;
    }

    /// Selects the lowest-ID active function candidate at an exact entry using the 64-bit-safe address index.
    /// @param address Entry address whose current function snapshot is requested.
    /// @return The deterministically selected verified event, no value when absent, or an index/history diagnostic.
    [[nodiscard]] core::Result<std::optional<core::events::EventEnvelope>> function_at(core::Address address) const {
        const auto rows = connection_->query_text_rows(
            "SELECT event_id,entity_id FROM function_current_by_entry WHERE project_id=? AND space=? AND entry_key=? "
            "ORDER BY entity_id LIMIT 1;",
            std::array<std::string, 3>{project_.value(), address.space.name(), padded_decimal(address.offset)});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<core::events::EventEnvelope>{};
        if (rows->size() != 1U || rows->front().size() != 2U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Function entry index returned an ambiguous current identity"));
        auto event = read_verified_event(rows->front()[0], rows->front()[1], "function", "FunctionStateChanged");
        if (!event)
            return std::unexpected(event.error());
        return std::optional<core::events::EventEnvelope>{std::move(*event)};
    }

    /// Resolves compact call-prototype facts for a bounded exact-entry set using one indexed query and event batch.
    /// @param addresses Function entries to resolve; all must share one address space.
    /// @return The lowest-identity candidate per existing entry, in entry order, or a storage diagnostic.
    [[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>>
    function_prototypes_at(std::span<const core::Address> addresses) const {
        telemetry::Span span{"storage.sqlite_entity_query.function_prototypes_at", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.project_query.requested_count", static_cast<std::int64_t>(addresses.size()));
        if (addresses.size() > contracts::maximum_function_prototype_lookup_batch_size) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Function prototype lookup exceeds its 64-entry limit");
            span.fail(error, "validate_batch_size");
            return std::unexpected(error);
        }
        if (addresses.empty()) {
            span.result("empty_batch");
            return std::vector<core::events::EventEnvelope>{};
        }

        const core::AddressSpaceId address_space = addresses.front().space;
        std::vector<std::uint64_t> offsets;
        offsets.reserve(addresses.size());
        for (const core::Address& address : addresses) {
            if (address.space != address_space) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Function prototype lookup requires one address space");
                span.fail(error, "validate_address_space");
                return std::unexpected(error);
            }
            if (std::ranges::find(offsets, address.offset) == offsets.end())
                offsets.push_back(address.offset);
        }
        std::ranges::sort(offsets);

        std::string sql =
            "SELECT selected.event_id,selected.entity_id FROM function_current_by_entry AS selected "
            "JOIN (SELECT entry_key,MIN(entity_id) AS entity_id FROM function_current_by_entry "
            "WHERE project_id=? AND space=? AND entry_key IN (";
        std::vector<std::string> parameters;
        parameters.reserve(offsets.size() * 2U + 4U);
        parameters.push_back(project_.value());
        parameters.push_back(address_space.name());
        for (std::size_t index{}; index < offsets.size(); ++index) {
            if (index != 0U)
                sql.push_back(',');
            sql.push_back('?');
            parameters.push_back(padded_decimal(offsets[index]));
        }
        sql.append(" ) GROUP BY entry_key) AS first_candidate "
                   "ON first_candidate.entry_key=selected.entry_key AND first_candidate.entity_id=selected.entity_id "
                   "WHERE selected.project_id=? AND selected.space=? AND selected.entry_key IN (");
        parameters.push_back(project_.value());
        parameters.push_back(address_space.name());
        for (std::size_t index{}; index < offsets.size(); ++index) {
            if (index != 0U)
                sql.push_back(',');
            sql.push_back('?');
            parameters.push_back(padded_decimal(offsets[index]));
        }
        sql.append(") ORDER BY selected.entry_key;");
        const auto rows = connection_->query_text_rows(sql, parameters);
        if (!rows) {
            span.fail(rows.error(), "select_function_prototypes");
            return std::unexpected(rows.error());
        }
        auto events = read_verified_events(*rows, "function", "FunctionStateChanged");
        if (!events) {
            span.fail(events.error(), "hydrate_function_prototypes");
            return std::unexpected(events.error());
        }
        span.attribute("recode.project_query.unique_count", static_cast<std::int64_t>(offsets.size()));
        span.attribute("recode.project_query.returned_count", static_cast<std::int64_t>(events->size()));
        span.result(events->empty() ? "no_matches" : "loaded_batch");
        return events;
    }

    /// Selects one active function event by the stable-identity index.
    /// @param entity_id Stable project function identity stored by runtime task rows.
    /// @return The verified current event, no value when the function was removed, or an index/history diagnostic.
    [[nodiscard]] core::Result<std::optional<core::events::EventEnvelope>>
    function_by_identity(std::string_view entity_id) const {
        if (entity_id.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Function identity lookup requires a non-empty entity ID"));
        const auto rows = connection_->query_text_rows(
            "SELECT event_id,entity_id FROM current_entity_events WHERE project_id=? AND aggregate_kind='function' "
            "AND entity_id=?;",
            std::array<std::string, 2>{project_.value(), std::string(entity_id)});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<core::events::EventEnvelope>{};
        if (rows->size() != 1U || rows->front().size() != 2U || rows->front()[1] != entity_id)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Function identity index returned an ambiguous current row"));
        auto event = read_verified_event(rows->front()[0], rows->front()[1], "function", "FunctionStateChanged");
        if (!event)
            return std::unexpected(event.error());
        return std::optional<core::events::EventEnvelope>{std::move(*event)};
    }

    /// Selects a bounded function identity set and loads its authoritative events in one batch.
    /// @param entity_ids Stable function identities selected by the caller's bounded page.
    /// @return Matching current function events in stable identity order, or a query/history diagnostic.
    [[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>>
    functions_by_identity(std::span<const std::string> entity_ids) const {
        telemetry::Span span{"storage.sqlite_entity_query.functions_by_identity", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.project_query.requested_count", static_cast<std::int64_t>(entity_ids.size()));
        if (!connection_ || entity_ids.size() > contracts::function_identity_metadata_read_batch_size) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Function identity lookup exceeds its 64-identity batch limit");
            span.fail(error, "validate_identity_batch");
            return std::unexpected(error);
        }
        std::vector<std::string> parameters{project_.value()};
        parameters.reserve(entity_ids.size() + 1U);
        std::unordered_set<std::string> unique_ids;
        unique_ids.reserve(entity_ids.size());
        std::string sql{"SELECT event_id,entity_id FROM current_entity_events WHERE project_id=? "
                        "AND aggregate_kind='function' AND entity_id IN ("};
        for (const auto& entity_id : entity_ids) {
            if (entity_id.empty() || entity_id.size() > 4096U) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Function identity is outside its supported bounds");
                span.fail(error, "validate_function_identity");
                return std::unexpected(error);
            }
            if (!unique_ids.insert(entity_id).second)
                continue;
            if (!parameters.empty() && parameters.size() > 1U)
                sql.push_back(',');
            sql.push_back('?');
            parameters.push_back(entity_id);
        }
        if (unique_ids.empty()) {
            span.result("empty_batch");
            return std::vector<core::events::EventEnvelope>{};
        }
        sql += ") ORDER BY entity_id;";
        const auto rows = connection_->query_text_rows(sql, parameters);
        if (!rows) {
            span.fail(rows.error(), "select_function_rows");
            return std::unexpected(rows.error());
        }
        auto events = read_verified_events(*rows, "function", "FunctionStateChanged");
        if (!events) {
            span.fail(events.error(), "hydrate_function_events");
            return std::unexpected(events.error());
        }
        span.attribute("recode.project_query.returned_count", static_cast<std::int64_t>(events->size()));
        span.result(events->empty() ? "empty" : "loaded_batch");
        return events;
    }

    /// Selects function snapshots for a bounded exact-name set through the current-name index.
    /// @param names Exact case-sensitive function names referenced by one source artifact.
    /// @return Verified function events in stable name/identity order, or a bounded-query diagnostic.
    [[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>>
    functions_by_name(std::span<const std::string> names) const {
        telemetry::Span span{"storage.sqlite_entity_query.functions_by_name", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.project_query.requested_name_count", static_cast<std::int64_t>(names.size()));
        if (!connection_ || names.size() > contracts::maximum_function_name_lookup_batch_size) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Function name lookup exceeds its 64-name limit");
            span.fail(error, "validate_name_batch");
            return std::unexpected(error);
        }
        std::vector<std::string> parameters{project_.value()};
        parameters.reserve(names.size() + 2U);
        std::unordered_set<std::string> unique_names;
        unique_names.reserve(names.size());
        std::string sql{
            "SELECT c.event_id,n.entity_id FROM function_current_by_name n "
            "INDEXED BY function_current_by_name_namespace JOIN current_entity_events c ON "
            "c.project_id=n.project_id AND c.aggregate_kind='function' AND c.entity_id=n.entity_id "
            "WHERE n.project_id=? AND n.name IN ("};
        for (const auto& name : names) {
            if (name.empty() || name.size() > 4096U) {
                const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Function name is outside its supported bounds");
                span.fail(error, "validate_function_name");
                return std::unexpected(error);
            }
            if (!unique_names.insert(name).second)
                continue;
            if (parameters.size() > 1U)
                sql.push_back(',');
            sql.push_back('?');
            parameters.push_back(name);
        }
        if (unique_names.empty()) {
            span.result("empty_batch");
            return std::vector<core::events::EventEnvelope>{};
        }
        sql += ") ORDER BY n.name,n.entity_id LIMIT ?;";
        parameters.push_back(std::to_string(contracts::maximum_function_name_lookup_result_count + 1U));
        const auto rows = connection_->query_text_rows(sql, parameters);
        if (!rows) {
            span.fail(rows.error(), "select_function_names");
            return std::unexpected(rows.error());
        }
        if (rows->size() > contracts::maximum_function_name_lookup_result_count) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Exact function names match more than 512 rows");
            span.fail(error, "validate_name_match_limit");
            return std::unexpected(error);
        }
        auto events = read_verified_events(*rows, "function", "FunctionStateChanged");
        if (!events) {
            span.fail(events.error(), "hydrate_function_names");
            return std::unexpected(events.error());
        }
        span.attribute("recode.project_query.returned_count", static_cast<std::int64_t>(events->size()));
        span.result(events->empty() ? "no_matches" : "loaded_batch");
        return events;
    }

    /// Loads every exact-entry function identity without collapsing distinct active candidates.
    /// @param address Entry address whose active function candidates are requested.
    /// @return Verified events in entity-ID order, or a resource/index/history diagnostic.
    [[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>>
    function_candidates_at(core::Address address) const {
        const auto rows = connection_->query_text_rows(
            "SELECT event_id,entity_id FROM function_current_by_entry WHERE project_id=? AND space=? AND entry_key=? "
            "ORDER BY entity_id LIMIT 4097;",
            std::array<std::string, 3>{project_.value(), address.space.name(), padded_decimal(address.offset)});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() > 4096U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Function entry query exceeds its 4,096-candidate safety limit"));
        return read_verified_events(*rows, "function", "FunctionStateChanged");
    }

    /// Finds exact body-range candidates for one address before their authoritative bodies are checked by the model
    /// decoder.
    /// @param address Address whose containing function is requested.
    /// @return At most 4,096 stable-identity-ordered candidate events, or a resource/integrity diagnostic.
    [[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>>
    functions_containing(core::Address address) const {
        telemetry::Span span{"storage.sqlite_entity_query.functions_containing", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        const auto rows = connection_->query_text_rows(
            "SELECT DISTINCT event_id,entity_id FROM function_current_by_range WHERE project_id=? AND space=? "
            "AND start_key<=? AND end_key>=? ORDER BY entity_id LIMIT 4097;",
            std::array<std::string, 4>{project_.value(), address.space.name(), padded_decimal(address.offset),
                                       padded_decimal(address.offset)});
        if (!rows) {
            span.fail(rows.error(), "select_containment_candidates");
            return std::unexpected(rows.error());
        }
        if (rows->size() > 4096U) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Function containment query exceeds its 4,096-candidate safety limit");
            span.fail(error, "enforce_candidate_limit");
            return std::unexpected(error);
        }
        auto events = read_verified_events(*rows, "function", "FunctionStateChanged");
        if (!events) {
            span.fail(events.error(), "hydrate_containment_candidates");
            return std::unexpected(events.error());
        }
        span.attribute("recode.project_query.returned_count", static_cast<std::int64_t>(events->size()));
        span.result(events->empty() ? "no_candidates" : "candidates_loaded");
        return events;
    }

    /// Resolves the canonical containing function for a bounded address batch with set-oriented indexed SQL.
    /// @param addresses Distinct or repeated addresses in one caller-owned Listing page.
    /// @return At most one `(input index, verified function event)` pair per address.
    [[nodiscard]] core::Result<std::vector<std::pair<std::size_t, core::events::EventEnvelope>>>
    functions_containing_batch(std::span<const core::Address> addresses) const {
        telemetry::Span span{"storage.sqlite_entity_query.functions_containing_batch",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.project_query.requested_count", static_cast<std::int64_t>(addresses.size()));
        if (!connection_ || !event_store_ || addresses.size() > contracts::maximum_listing_query_page_size) {
            const auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Function-owner lookup requires a reader and no more than one bounded Listing page");
            span.fail(error, "validate_address_batch");
            return std::unexpected(error);
        }
        if (addresses.empty()) {
            span.result("empty_address_batch");
            return std::vector<std::pair<std::size_t, core::events::EventEnvelope>>{};
        }

        // SQLite builds configured with the older 999-variable limit cannot bind two values for all 512
        // addresses plus the project key in one statement. Each batch has at most 300 addresses (601 binds).
        constexpr std::size_t address_batch_size{300U};
        std::vector<std::pair<std::size_t, core::events::EventEnvelope>> result;
        result.reserve(addresses.size());
        for (std::size_t offset{}; offset < addresses.size(); offset += address_batch_size) {
            const auto count = std::min(address_batch_size, addresses.size() - offset);
            std::string sql{"WITH requested(ordinal,space,address_key) AS (VALUES "};
            std::vector<std::string> parameters;
            parameters.reserve(count * 2U + 2U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql += '(' + std::to_string(index) + ",?,?)";
                parameters.push_back(addresses[offset + index].space.name());
                parameters.push_back(padded_decimal(addresses[offset + index].offset));
            }
            sql += "), bounds AS MATERIALIZED (SELECT space,MIN(address_key) AS min_key,"
                   "MAX(address_key) AS max_key FROM requested GROUP BY space), "
                   "candidates AS MATERIALIZED (SELECT range.space,range.start_key,range.end_key,range.event_id,"
                   "range.entity_id,entry.entry_key FROM bounds CROSS JOIN function_current_by_range AS range "
                   "INDEXED BY function_current_by_range_address JOIN function_current_by_entry AS entry "
                   "INDEXED BY function_current_by_entry_entity "
                   "ON entry.project_id=range.project_id AND entry.entity_id=range.entity_id "
                   "JOIN current_entity_events AS current ON current.project_id=range.project_id "
                   "AND current.aggregate_kind='function' AND current.entity_id=range.entity_id "
                   "AND current.event_id=range.event_id WHERE range.project_id=? AND range.space=bounds.space "
                   "AND range.start_key<=bounds.max_key AND range.end_key>=bounds.min_key), "
                   "ranked AS (SELECT requested.ordinal,candidates.event_id,candidates.entity_id,"
                   "ROW_NUMBER() OVER(PARTITION BY requested.ordinal ORDER BY candidates.entry_key,"
                   "candidates.entity_id) AS selected_row FROM requested JOIN candidates "
                   "ON candidates.space=requested.space AND candidates.start_key<=requested.address_key "
                   "AND candidates.end_key>=requested.address_key) "
                   "SELECT ordinal,event_id,entity_id FROM ranked WHERE selected_row=1 ORDER BY ordinal;";
            parameters.push_back(project_.value());
            const auto rows = connection_->query_text_rows_without_span(sql, parameters);
            if (!rows) {
                span.fail(rows.error(), "select_containment_owners");
                return std::unexpected(rows.error());
            }
            std::vector<std::vector<std::string>> selected_references;
            selected_references.reserve(rows->size());
            std::vector<std::size_t> selected_ordinals;
            selected_ordinals.reserve(rows->size());
            for (const auto& row : *rows) {
                std::size_t local_ordinal{};
                if (row.size() != 3U || row[1].empty() || row[2].empty()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Function-owner batch query returned a malformed indexed row");
                    span.fail(error, "validate_containment_owner_row");
                    return std::unexpected(error);
                }
                const auto [end, parse_error] =
                    std::from_chars(row[0].data(), row[0].data() + row[0].size(), local_ordinal);
                if (parse_error != std::errc{} || end != row[0].data() + row[0].size() || local_ordinal >= count ||
                    (!selected_ordinals.empty() && local_ordinal <= selected_ordinals.back())) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Function-owner batch query returned unordered or out-of-range address ordinals");
                    span.fail(error, "validate_containment_owner_ordinal");
                    return std::unexpected(error);
                }
                selected_ordinals.push_back(local_ordinal);
                selected_references.push_back({row[1], row[2]});
            }
            const auto events = read_verified_events(selected_references, "function", "FunctionStateChanged");
            if (!events) {
                span.fail(events.error(), "hydrate_containment_owners");
                return std::unexpected(events.error());
            }
            for (std::size_t index{}; index < events->size(); ++index)
                result.emplace_back(offset + selected_ordinals[index], std::move((*events)[index]));
        }
        span.attribute("recode.project_query.returned_count", static_cast<std::int64_t>(result.size()));
        span.result(result.empty() ? "no_owners" : "owners_loaded_in_batch");
        return result;
    }

    /// Returns compact function-owner flags without loading or decoding function events.
    /// @param addresses Distinct or repeated addresses in one caller-owned Listing page.
    /// @return One byte per input address, set when any current function body contains that address.
    [[nodiscard]] core::Result<std::vector<std::uint8_t>>
    function_owner_flags_batch(std::span<const core::Address> addresses) const {
        telemetry::Span span{"storage.sqlite_entity_query.function_owner_flags_batch",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.project_query.requested_count", static_cast<std::int64_t>(addresses.size()));
        if (!connection_ || addresses.size() > contracts::maximum_listing_query_page_size) {
            const auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Function-owner flags require a reader and no more than one bounded Listing page");
            span.fail(error, "validate_address_batch");
            return std::unexpected(error);
        }
        std::vector<std::uint8_t> flags(addresses.size(), 0U);
        if (addresses.empty()) {
            span.result("empty_address_batch");
            return flags;
        }

        // Keep below SQLite's historical 999 bind-parameter limit (two values per address plus project ID).
        constexpr std::size_t address_batch_size{300U};
        for (std::size_t offset{}; offset < addresses.size(); offset += address_batch_size) {
            const auto count = std::min(address_batch_size, addresses.size() - offset);
            std::string sql{"WITH requested(ordinal,space,address_key) AS (VALUES "};
            std::vector<std::string> parameters;
            parameters.reserve(count * 2U + 1U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql += '(' + std::to_string(index) + ",?,?)";
                parameters.push_back(addresses[offset + index].space.name());
                parameters.push_back(padded_decimal(addresses[offset + index].offset));
            }
            sql += "), bounds AS MATERIALIZED (SELECT space,MIN(address_key) AS min_key,"
                   "MAX(address_key) AS max_key FROM requested GROUP BY space), "
                   "candidates AS MATERIALIZED (SELECT range.space,range.start_key,range.end_key "
                   "FROM bounds CROSS JOIN function_current_by_range AS range "
                   "INDEXED BY function_current_by_range_address JOIN current_entity_events AS current "
                   "ON current.project_id=range.project_id AND current.aggregate_kind='function' "
                   "AND current.entity_id=range.entity_id AND current.event_id=range.event_id "
                   "WHERE range.project_id=? AND range.space=bounds.space "
                   "AND range.start_key<=bounds.max_key AND range.end_key>=bounds.min_key) "
                   "SELECT requested.ordinal FROM requested WHERE EXISTS (SELECT 1 FROM candidates "
                   "WHERE candidates.space=requested.space AND candidates.start_key<=requested.address_key "
                   "AND candidates.end_key>=requested.address_key) ORDER BY requested.ordinal;";
            parameters.push_back(project_.value());
            const auto rows = connection_->query_text_rows_without_span(sql, parameters);
            if (!rows) {
                span.fail(rows.error(), "select_owner_flags");
                return std::unexpected(rows.error());
            }
            std::optional<std::size_t> previous_ordinal;
            for (const auto& row : *rows) {
                std::size_t local_ordinal{};
                if (row.size() != 1U || row.front().empty()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Function-owner flag query returned a malformed indexed row");
                    span.fail(error, "validate_owner_flag_row");
                    return std::unexpected(error);
                }
                const auto [end, parse_error] =
                    std::from_chars(row.front().data(), row.front().data() + row.front().size(), local_ordinal);
                if (parse_error != std::errc{} || end != row.front().data() + row.front().size() ||
                    local_ordinal >= count || (previous_ordinal && local_ordinal <= *previous_ordinal)) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Function-owner flag query returned unordered or out-of-range address ordinals");
                    span.fail(error, "validate_owner_flag_ordinal");
                    return std::unexpected(error);
                }
                previous_ordinal = local_ordinal;
                flags[offset + local_ordinal] = 1U;
            }
        }
        const auto owner_count = static_cast<std::int64_t>(std::ranges::count(flags, std::uint8_t{1U}));
        span.attribute("recode.project_query.returned_count", owner_count);
        span.result(owner_count == 0 ? "no_owners" : "owner_flags_loaded");
        return flags;
    }

    /// Returns exact body addresses owned by any currently defined (non-undefined) function.
    /// @param addresses Distinct or repeated addresses in one bounded Listing page.
    /// @return One byte per input, set when at least one current concrete function body contains that address.
    /// @remarks Uses the body-range address index and the current `is_undefined` projection flag; it does not
    ///          hydrate function events or materialize all owners of an address.
    [[nodiscard]] core::Result<std::vector<std::uint8_t>>
    function_non_undefined_owner_flags_batch(std::span<const core::Address> addresses) const {
        telemetry::Span span{"storage.sqlite_entity_query.function_non_undefined_owner_flags_batch",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.project_query.requested_count", static_cast<std::int64_t>(addresses.size()));
        if (!connection_ || addresses.size() > contracts::maximum_listing_query_page_size) {
            const auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Non-undefined function-owner flags require a reader and no more than one bounded Listing page");
            span.fail(error, "validate_address_batch");
            return std::unexpected(error);
        }
        std::vector<std::uint8_t> flags(addresses.size(), 0U);
        if (addresses.empty()) {
            span.result("empty_address_batch");
            return flags;
        }

        // Two address binds per row plus one project bind stays below SQLite's historical 999-variable limit.
        constexpr std::size_t address_batch_size{300U};
        for (std::size_t offset{}; offset < addresses.size(); offset += address_batch_size) {
            const auto count = std::min(address_batch_size, addresses.size() - offset);
            std::string sql{"WITH requested(ordinal,space,address_key) AS (VALUES "};
            std::vector<std::string> parameters;
            parameters.reserve(count * 2U + 1U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql += '(' + std::to_string(index) + ",?,?)";
                parameters.push_back(addresses[offset + index].space.name());
                parameters.push_back(padded_decimal(addresses[offset + index].offset));
            }
            sql += "), bounds AS MATERIALIZED (SELECT space,MIN(address_key) AS min_key,"
                   "MAX(address_key) AS max_key FROM requested GROUP BY space), "
                   "candidates AS MATERIALIZED (SELECT range.space,range.start_key,range.end_key "
                   "FROM bounds CROSS JOIN function_current_by_range AS range "
                   "INDEXED BY function_current_by_range_address JOIN current_entity_events AS current "
                   "ON current.project_id=range.project_id AND current.aggregate_kind='function' "
                   "AND current.entity_id=range.entity_id AND current.event_id=range.event_id "
                   "JOIN function_current_by_name AS name ON name.project_id=range.project_id "
                   "AND name.entity_id=range.entity_id AND name.event_id=range.event_id "
                   "WHERE range.project_id=? AND range.space=bounds.space AND name.is_undefined=0 "
                   "AND range.start_key<=bounds.max_key AND range.end_key>=bounds.min_key) "
                   "SELECT requested.ordinal FROM requested WHERE EXISTS (SELECT 1 FROM candidates "
                   "WHERE candidates.space=requested.space AND candidates.start_key<=requested.address_key "
                   "AND candidates.end_key>=requested.address_key) ORDER BY requested.ordinal;";
            parameters.push_back(project_.value());
            const auto rows = connection_->query_text_rows_without_span(sql, parameters);
            if (!rows) {
                span.fail(rows.error(), "select_non_undefined_owner_flags");
                return std::unexpected(rows.error());
            }
            std::optional<std::size_t> previous_ordinal;
            for (const auto& row : *rows) {
                std::size_t local_ordinal{};
                if (row.size() != 1U || row.front().empty()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Non-undefined function-owner query returned a malformed row");
                    span.fail(error, "validate_non_undefined_owner_row");
                    return std::unexpected(error);
                }
                const auto [end, parse_error] =
                    std::from_chars(row.front().data(), row.front().data() + row.front().size(), local_ordinal);
                if (parse_error != std::errc{} || end != row.front().data() + row.front().size() ||
                    local_ordinal >= count || (previous_ordinal && local_ordinal <= *previous_ordinal)) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Non-undefined function-owner query returned unordered or out-of-range ordinals");
                    span.fail(error, "validate_non_undefined_owner_ordinal");
                    return std::unexpected(error);
                }
                previous_ordinal = local_ordinal;
                flags[offset + local_ordinal] = 1U;
            }
        }
        const auto conflict_count = static_cast<std::int64_t>(std::ranges::count(flags, std::uint8_t{1U}));
        span.attribute("recode.project_query.returned_count", conflict_count);
        span.result(conflict_count == 0 ? "no_concrete_owners" : "concrete_owner_flags_loaded");
        return flags;
    }

    /// Resolves exact function-entry presence through the current function-entry index.
    /// @param addresses Requested addresses; repeated addresses retain distinct result positions.
    /// @return One byte per input address without reading function events or bodies.
    [[nodiscard]] core::Result<std::vector<std::uint8_t>>
    function_entry_flags_batch(std::span<const core::Address> addresses) const {
        telemetry::Span span{"storage.sqlite_entity_query.function_entry_flags_batch",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.project_query.requested_count", static_cast<std::int64_t>(addresses.size()));
        if (!connection_ || addresses.size() > contracts::maximum_function_entry_flags_batch_size) {
            const auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Function-entry flags require a reader and no more than 512 addresses");
            span.fail(error, "validate_address_batch");
            return std::unexpected(error);
        }
        std::vector<std::uint8_t> flags(addresses.size(), 0U);
        if (addresses.empty()) {
            span.result("empty_address_batch");
            return flags;
        }

        // SQLite builds with the historical 999-variable limit can bind two address fields for 300 rows.
        constexpr std::size_t address_batch_size{300U};
        for (std::size_t offset{}; offset < addresses.size(); offset += address_batch_size) {
            const std::size_t count = std::min(address_batch_size, addresses.size() - offset);
            std::string sql{"WITH requested(ordinal,space,entry_key) AS (VALUES "};
            std::vector<std::string> parameters;
            parameters.reserve(count * 2U + 1U);
            for (std::size_t index{}; index < count; ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql += '(' + std::to_string(index) + ",?,?)";
                parameters.push_back(addresses[offset + index].space.name());
                parameters.push_back(padded_decimal(addresses[offset + index].offset));
            }
            sql += ") SELECT DISTINCT requested.ordinal FROM requested JOIN function_current_by_entry AS current "
                   "ON current.project_id=? AND current.space=requested.space "
                   "AND current.entry_key=requested.entry_key ORDER BY requested.ordinal;";
            parameters.push_back(project_.value());
            const auto rows = connection_->query_text_rows_without_span(sql, parameters);
            if (!rows) {
                span.fail(rows.error(), "select_function_entry_flags");
                return std::unexpected(rows.error());
            }
            std::optional<std::size_t> previous_ordinal;
            for (const auto& row : *rows) {
                std::size_t local_ordinal{};
                if (row.size() != 1U || row.front().empty()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Function-entry flag query returned a malformed indexed row");
                    span.fail(error, "validate_function_entry_flag_row");
                    return std::unexpected(error);
                }
                const auto [end, parse_error] =
                    std::from_chars(row.front().data(), row.front().data() + row.front().size(), local_ordinal);
                if (parse_error != std::errc{} || end != row.front().data() + row.front().size() ||
                    local_ordinal >= count || (previous_ordinal && local_ordinal <= *previous_ordinal)) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Function-entry flag query returned unordered or out-of-range address ordinals");
                    span.fail(error, "validate_function_entry_flag_ordinal");
                    return std::unexpected(error);
                }
                previous_ordinal = local_ordinal;
                flags[offset + local_ordinal] = 1U;
            }
        }
        const auto function_count = static_cast<std::int64_t>(std::ranges::count(flags, std::uint8_t{1U}));
        span.attribute("recode.project_query.returned_count", function_count);
        span.result(function_count == 0 ? "no_function_entries" : "function_entry_flags_loaded");
        return flags;
    }

    /// Finds one direct instruction event at an address; chunk publications remain owned by the listing provider.
    /// @param address Exact address whose direct event-backed instruction is requested.
    /// @return The verified direct event, no value when absent, or an integrity/history diagnostic.
    [[nodiscard]] core::Result<std::optional<core::events::EventEnvelope>> instruction_at(core::Address address) const {
        const auto rows = connection_->query_text_rows(
            "SELECT event_id,entity_id FROM instruction_current_by_address WHERE project_id=? AND space=? "
            "AND address_key=?;",
            std::array<std::string, 3>{project_.value(), address.space.name(), padded_decimal(address.offset)});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<core::events::EventEnvelope>{};
        if (rows->size() != 1U || rows->front().size() != 2U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Instruction address index returned an ambiguous current identity"));
        auto event = read_verified_event(rows->front()[0], rows->front()[1], "instruction", "ListingStateChanged");
        if (!event)
            return std::unexpected(event.error());
        return std::optional<core::events::EventEnvelope>{std::move(*event)};
    }

    /// Finds direct instruction events with persisted p-code using the address index and existing instruction rows.
    /// @param body Normalized function-body ranges; only rows inside those ranges are examined.
    /// @return Stable candidate addresses whose current instruction projection has p-code, or a bounded diagnostic.
    [[nodiscard]] core::Result<std::vector<core::Address>>
    instruction_pcode_candidates_in(const core::AddressRangeSet& body) const {
        telemetry::Span span{"storage.sqlite_entity_query.instruction_pcode_candidates",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.projection.revision", static_cast<std::int64_t>(revision_.value));
        span.attribute("recode.storage.sqlite.instruction_pcode_candidate.range_count",
                       static_cast<std::int64_t>(body.ranges().size()));
        constexpr std::size_t maximum_ranges{256U};
        constexpr std::size_t maximum_candidates{16'385U};
        if (!connection_ || !event_store_) {
            const auto error = core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Indexed p-code candidate queries require a pinned SQLite reader and event store");
            span.fail(error, "validate_provider");
            return std::unexpected(error);
        }
        if (body.empty() || body.ranges().size() > maximum_ranges) {
            const auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "P-code candidate query requires a nonempty body with at most 256 ranges");
            span.fail(error, "validate_body_ranges");
            return std::unexpected(error);
        }

        std::string predicate;
        std::vector<std::string> parameters{project_.value()};
        parameters.reserve(1U + body.ranges().size() * 3U + 1U);
        for (const auto& range : body.ranges()) {
            if (range.start.space.empty() || range.end.space != range.start.space ||
                range.start.offset > range.end.offset) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "P-code candidate query contains an invalid function body range");
                span.fail(error, "validate_body_range");
                return std::unexpected(error);
            }
            if (!predicate.empty())
                predicate += " OR ";
            predicate += "(c.space=? AND c.address_key BETWEEN ? AND ?)";
            parameters.push_back(range.start.space.name());
            parameters.push_back(padded_decimal(range.start.offset));
            parameters.push_back(padded_decimal(range.end.offset));
        }
        const std::string sql =
            "SELECT c.space,c.address_key FROM instruction_current_by_address AS c "
            "JOIN instructions AS i ON i.entity_id=c.entity_id WHERE c.project_id=? AND (" + predicate +
            ") AND i.pcode_count>0 ORDER BY c.space,c.address_key LIMIT ?;";
        parameters.push_back(std::to_string(maximum_candidates));
        const auto rows = connection_->query_text_rows_without_span(sql, parameters);
        if (!rows) {
            span.fail(rows.error(), "select_pcode_candidates");
            return std::unexpected(rows.error());
        }

        std::vector<core::Address> result;
        result.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 2U || row[0].empty() || row[1].empty()) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "P-code candidate query returned a malformed indexed address");
                span.fail(error, "validate_candidate_row");
                return std::unexpected(error);
            }
            std::uint64_t offset{};
            const auto [end, parse_error] =
                std::from_chars(row[1].data(), row[1].data() + row[1].size(), offset);
            if (parse_error != std::errc{} || end != row[1].data() + row[1].size()) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "P-code candidate query returned an invalid unsigned address key");
                span.fail(error, "parse_candidate_address");
                return std::unexpected(error);
            }
            result.emplace_back(core::AddressSpaceId{row[0]}, offset);
        }
        span.attribute("recode.storage.sqlite.instruction_pcode_candidate.returned_count",
                       static_cast<std::int64_t>(result.size()));
        span.attribute("recode.storage.sqlite.instruction_pcode_candidate.limit_reached",
                       result.size() == maximum_candidates);
        span.result(result.empty() ? "no_pcode_candidates" : "indexed_candidates_loaded");
        return result;
    }

    /// Reads one address-ordered page of direct ListingStateChanged rows from an exact address-space range.
    /// @param space Address space whose direct listing rows are queried.
    /// @param start Inclusive lowest offset in the range.
    /// @param end Inclusive highest offset in the range.
    /// @param offset Zero-based result position within the matching rows.
    /// @param limit Maximum event count copied into the page.
    /// @return Stable total and bounded events, or an argument, integrity, or storage diagnostic.
    [[nodiscard]] core::Result<SqliteEntityEventPage>
    instruction_range_page(std::string_view space, std::uint64_t start, std::uint64_t end,
                           std::size_t offset, std::size_t limit) const {
        return instruction_ranges_page(
            {core::AddressRange{core::Address{core::AddressSpaceId{std::string{space}}, start},
                                core::Address{core::AddressSpaceId{std::string{space}}, end}}},
            offset, limit);
    }

    /// Reads one bounded page from a normalized union of inclusive address-space ranges.
    /// @param ranges Sorted, nonoverlapping instruction ranges selected by an exact project query.
    /// @param offset Zero-based position in the complete address-ordered union result.
    /// @param limit Maximum event count copied into the page.
    /// @return Stable total and bounded events, or an argument, integrity, or storage diagnostic.
    [[nodiscard]] core::Result<SqliteEntityEventPage>
    instruction_ranges_page(const std::vector<core::AddressRange>& ranges, std::size_t offset,
                            std::size_t limit) const {
        if (ranges.empty() || ranges.size() > contracts::maximum_project_model_partition_rows || limit == 0U ||
            limit > contracts::maximum_project_model_enumeration_page_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Direct instruction query ranges or page are invalid"));
        std::string predicate;
        std::vector<std::string> values{project_.value()};
        for (const auto& range : ranges) {
            if (range.start.space.empty() || range.end.space != range.start.space ||
                range.start.offset > range.end.offset)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Direct instruction query contains an invalid address range"));
            if (!predicate.empty())
                predicate += " OR ";
            predicate += "(space=? AND address_key BETWEEN ? AND ?)";
            values.push_back(range.start.space.name());
            values.push_back(padded_decimal(range.start.offset));
            values.push_back(padded_decimal(range.end.offset));
        }
        const auto count_sql = "SELECT COUNT(*) FROM instruction_current_by_address WHERE project_id=? AND (" +
                               predicate + ");";
        const auto count_rows = connection_->query_text_rows(count_sql, values);
        if (!count_rows)
            return std::unexpected(count_rows.error());
        if (count_rows->size() != 1U || count_rows->front().size() != 1U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Direct instruction count query returned an invalid result"));
        std::size_t total{};
        const auto& count_text = count_rows->front().front();
        const auto [count_end, count_error] = std::from_chars(count_text.data(), count_text.data() + count_text.size(), total);
        if (count_error != std::errc{} || count_end != count_text.data() + count_text.size() || offset > total)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Direct instruction count or offset is invalid"));
        auto page_sql = "SELECT event_id,entity_id FROM instruction_current_by_address WHERE project_id=? AND (" +
                        predicate + ") ORDER BY space,address_key,entity_id LIMIT ? OFFSET ?;";
        values.push_back(std::to_string(limit));
        values.push_back(std::to_string(offset));
        const auto rows = connection_->query_text_rows(page_sql, values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() != std::min(limit, total - offset))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Direct instruction page is incomplete for its pinned row count"));
        SqliteEntityEventPage result{contracts::ProjectModelEnumerationKind::instructions, offset, total, {}};
        const auto selected = read_verified_events(*rows, "instruction", "ListingStateChanged");
        if (!selected)
            return std::unexpected(selected.error());
        result.events = std::move(*selected);
        return result;
    }

    /// Reads the latest authoritative timestamp for an aggregate without consulting a materialized RAM map.
    /// @param entity_id Stable aggregate identity whose timestamp is requested.
    /// @return Unix milliseconds, no value for an unknown aggregate, or a SQL/metadata diagnostic.
    [[nodiscard]] core::Result<std::optional<std::uint64_t>> last_modified_at(std::string_view entity_id) const {
        const std::vector<std::string> values{project_.value(), std::string{entity_id}};
        const auto rows = connection_->query_text_rows(
            "SELECT created_key FROM event_history WHERE project_id=? AND aggregate_id=? "
            "ORDER BY sequence_key DESC LIMIT 1;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<std::uint64_t>{};
        if (rows->size() != 1U || rows->front().size() != 1U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Aggregate timestamp query returned an unexpected row shape"));
        std::uint64_t parsed{};
        const auto& text = rows->front().front();
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), parsed);
        if (error != std::errc{} || end != text.data() + text.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Aggregate timestamp index contains an invalid value"));
        return std::optional<std::uint64_t>{parsed};
    }

    /// Reads latest event timestamps for one bounded identity batch with a single indexed SQLite statement.
    /// @param entity_ids Entity identities in the order expected in the result.
    /// @param aggregate_kind Stable event kind that leads the target-history index.
    /// @return One timestamp per input identity, with zero for identities without durable history.
    [[nodiscard]] core::Result<std::vector<std::uint64_t>>
    last_modified_at_batch(std::span<const std::string> entity_ids, std::string_view aggregate_kind) const {
        telemetry::Span span{"storage.sqlite_entity_query.last_modified_at_batch",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.storage.sqlite.batch.count", static_cast<std::int64_t>(entity_ids.size()));
        if (!connection_ || entity_ids.size() > contracts::maximum_entity_last_modified_batch_size ||
            aggregate_kind.empty() || aggregate_kind.size() > 64U) {
            const auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Entity timestamp batch is outside its supported size or aggregate kind, or has no SQLite reader");
            span.fail(error, "validate_batch");
            return std::unexpected(error);
        }
        span.attribute("recode.storage.sqlite.aggregate_kind", std::string{aggregate_kind});
        if (entity_ids.empty()) {
            span.result("empty");
            return std::vector<std::uint64_t>{};
        }
        std::string sql{"WITH requested(ordinal,entity_id) AS (VALUES "};
        std::vector<std::string> parameters;
        parameters.reserve(entity_ids.size() + 2U);
        for (std::size_t index = 0U; index < entity_ids.size(); ++index) {
            const auto& entity_id = entity_ids[index];
            if (entity_id.empty() || entity_id.size() > 4096U) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Entity timestamp batch contains an identity outside its supported bounds");
                span.fail(error, "validate_identity");
                return std::unexpected(error);
            }
            if (index != 0U)
                sql.push_back(',');
            sql += "(" + std::to_string(index) + ",?)";
            parameters.push_back(entity_id);
        }
        sql += ") SELECT COALESCE((SELECT created_key FROM event_history WHERE project_id=? AND aggregate_kind=? "
                "AND aggregate_id=requested.entity_id ORDER BY sequence_key DESC LIMIT 1),'0') "
                "FROM requested ORDER BY ordinal;";
        parameters.push_back(project_.value());
        parameters.emplace_back(aggregate_kind);
        const auto rows = connection_->query_text_rows(sql, parameters);
        if (!rows) {
            span.fail(rows.error(), "select_timestamps");
            return std::unexpected(rows.error());
        }
        if (rows->size() != entity_ids.size() ||
            std::ranges::any_of(*rows, [](const auto& row) { return row.size() != 1U; })) {
            const auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "Entity timestamp batch returned an invalid result shape");
            span.fail(error, "validate_result");
            return std::unexpected(error);
        }
        std::vector<std::uint64_t> timestamps;
        timestamps.reserve(rows->size());
        for (const auto& row : *rows) {
            std::uint64_t parsed{};
            const auto& text = row.front();
            const auto [end, parse_error] = std::from_chars(text.data(), text.data() + text.size(), parsed);
            if (parse_error != std::errc{} || end != text.data() + text.size()) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Entity timestamp index contains an invalid value in a batch result");
                span.fail(error, "decode_timestamp");
                return std::unexpected(error);
            }
            timestamps.push_back(parsed);
        }
        span.attribute("recode.storage.sqlite.batch.returned_count", static_cast<std::int64_t>(timestamps.size()));
        span.result("timestamps_loaded");
        return timestamps;
    }

private:
    /// Decodes a selected generated-source event and checks the owning file identity against its indexed row.
    /// @param event Verified envelope selected by a current file index.
    /// @return Complete file snapshot or a schema/payload integrity diagnostic.
    [[nodiscard]] core::Result<core::GeneratedSourceFile>
    decode_generated_source_file_event(const core::events::EventEnvelope& event) const {
        if (event.event_type != "GeneratedSourceFileStateChanged" ||
            event.schema_version != core::events::generated_source_file_event_schema_version ||
            event.aggregate_kind != "generated_source_file")
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Generated-source file event identity or schema is unsupported"));
        auto file = core::events::decode_generated_source_file_fields(core::events::decode_fields(event.payload));
        if (!file)
            return std::unexpected(file.error());
        if (file->id != event.aggregate_id)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Generated-source event identity does not match its aggregate"));
        const auto rows = connection_->query_text_rows_without_span(
            "SELECT entity_kind,entity_id,role FROM current_generated_source_members "
            "WHERE project_id=? AND file_id=? ORDER BY ordinal,entity_kind,entity_id,role LIMIT 10001;",
            std::array<std::string, 2>{project_.value(), file->id});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() > 10000U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Generated-source file has more than 10000 members; use a bounded layout page"));
        file->members.clear();
        file->members.reserve(rows->size());
        for (const auto& row : *rows) {
            if (row.size() != 3U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Generated-source member index returned a malformed row"));
            const auto kind = core::generated_source_entity_kind_from_name(row[0]);
            const auto role = core::generated_source_entity_role_from_name(row[2]);
            if (!kind || !role || row[1].empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Generated-source member index contains an invalid identity"));
            file->members.push_back({*kind, row[1], *role});
        }
        if (const auto invalid = core::validate_generated_source_file(*file))
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt, *invalid));
        return file;
    }

    /// Returns the immutable total for one pinned collection while preparing it only once per snapshot.
    /// @param kind Project-model collection family whose row count is cached.
    /// @param count_sql Fixed count query selected for that collection family.
    /// @return Stable collection size, or an index, query, or decoding diagnostic.
    [[nodiscard]] core::Result<std::size_t> cached_count(contracts::ProjectModelEnumerationKind kind,
                                                         std::string_view count_sql) const {
        const auto index = static_cast<std::size_t>(kind);
        if (index >= page_counts_.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "SQLite page count cache does not support this collection"));
        const std::scoped_lock lock{page_count_mutex_};
        if (page_counts_[index])
            return *page_counts_[index];

        // A query snapshot pins its SQLite read transaction, so collection membership and its cached total cannot
        // change while later pages use the same provider. One query avoids rescanning the count index per page.
        const std::vector<std::string> parameters{project_.value()};
        const auto rows = connection_->query_text_rows_without_span(count_sql, parameters);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() != 1U || rows->front().size() != 1U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "SQLite entity count query returned an unexpected row shape"));
        const auto& count_text = rows->front().front();
        std::size_t total{};
        const auto [end, error] = std::from_chars(count_text.data(), count_text.data() + count_text.size(), total);
        if (error != std::errc{} || end != count_text.data() + count_text.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "SQLite entity count is not a valid bounded row count"));
        page_counts_[index] = total;
        return total;
    }

    /// Holds the fixed SQL statements and authoritative envelope category for one page family.
    struct PageQuery final {
        /// Parameterized row-count statement for this current entity family.
        std::string_view count_sql;
        /// Parameterized event-reference page statement for this current entity family.
        std::string_view page_sql;
        /// Expected durable aggregate category used to verify loaded event references.
        std::string_view aggregate_kind;
        /// Expected durable event type used to verify loaded event references.
        std::string_view event_type;
    };

    /// Holds the event identities required to validate one stable-identity collection.
    struct EntityIdentity final {
        /// Aggregate family that owns the selected entity row.
        std::string_view aggregate_kind;
        /// Event family that materializes the current complete snapshot.
        std::string_view event_type;
    };

    /// Number of contiguous project-model enumeration families represented by the bounded page-count cache.
    static constexpr std::size_t project_model_collection_count{
        static_cast<std::size_t>(contracts::ProjectModelEnumerationKind::data_types) + 1U};

    /// Selects durable event categories for entity-keyed collections.
    /// @param kind Project-model collection family whose one row is requested.
    /// @return Aggregate and event type, or an unsupported-family error.
    [[nodiscard]] static core::Result<EntityIdentity>
    entity_identity(contracts::ProjectModelEnumerationKind kind) {
        using Kind = contracts::ProjectModelEnumerationKind;
        switch (kind) {
            case Kind::symbols:
                return EntityIdentity{"symbol", "SymbolStateChanged"};
            case Kind::memory_regions:
                return EntityIdentity{"memory", "MemoryStateChanged"};
            case Kind::data_types:
                return EntityIdentity{"type", "TypeStateChanged"};
            default:
                return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                         "This query family is not keyed by a stable entity ID"));
        }
    }

    /// Selects fixed SQL by enum so no user-controlled table or ordering text enters a query.
    /// @param kind Project-model collection family requested by the caller.
    /// @return Count/page SQL and event identity requirements, or an unsupported-family error.
    [[nodiscard]] static core::Result<PageQuery> page_query(contracts::ProjectModelEnumerationKind kind) {
        using Kind = contracts::ProjectModelEnumerationKind;
        switch (kind) {
            case Kind::functions:
                return PageQuery{
                    "SELECT COUNT(*) FROM function_current_by_entry WHERE project_id=?;",
                    "SELECT event_id,entity_id FROM function_current_by_entry WHERE project_id=? "
                    "ORDER BY space,entry_key,entity_id LIMIT ? OFFSET ?;",
                    "function", "FunctionStateChanged"};
            case Kind::instructions:
                return PageQuery{
                    "SELECT COUNT(*) FROM instruction_current_by_address WHERE project_id=?;",
                    "SELECT event_id,entity_id FROM instruction_current_by_address WHERE project_id=? "
                    "ORDER BY space,address_key,entity_id LIMIT ? OFFSET ?;",
                    "instruction", "ListingStateChanged"};
            case Kind::data_objects:
                return PageQuery{
                    "SELECT COUNT(*) FROM current_entity_events WHERE project_id=? AND aggregate_kind='data_object';",
                    "SELECT event_id,entity_id FROM current_entity_events WHERE project_id=? "
                    "AND aggregate_kind='data_object' ORDER BY entity_id LIMIT ? OFFSET ?;",
                    "data_object", "DataObjectStateChanged"};
            case Kind::symbols:
                return PageQuery{
                    "SELECT COUNT(*) FROM current_entity_events WHERE project_id=? AND aggregate_kind='symbol';",
                    "SELECT event_id,entity_id FROM current_entity_events WHERE project_id=? "
                    "AND aggregate_kind='symbol' ORDER BY entity_id LIMIT ? OFFSET ?;",
                    "symbol", "SymbolStateChanged"};
            case Kind::memory_regions:
                return PageQuery{
                    "SELECT COUNT(*) FROM current_entity_events WHERE project_id=? AND aggregate_kind='memory';",
                    "SELECT event_id,entity_id FROM current_entity_events WHERE project_id=? "
                    "AND aggregate_kind='memory' ORDER BY entity_id LIMIT ? OFFSET ?;",
                    "memory", "MemoryStateChanged"};
            case Kind::data_types:
                return PageQuery{
                    "SELECT COUNT(*) FROM current_entity_events WHERE project_id=? AND aggregate_kind='type';",
                    "SELECT event_id,entity_id FROM current_entity_events WHERE project_id=? "
                    "AND aggregate_kind='type' ORDER BY entity_id LIMIT ? OFFSET ?;",
                    "type", "TypeStateChanged"};
        }
        return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                 "SQLite project query has an unknown enumeration family"));
    }

    /// Loads a bounded page in one event-store operation and verifies every reference against its indexed identity.
    /// @param rows SQLite event-ID/entity-ID pairs selected in deterministic page order.
    /// @param aggregate_kind Expected aggregate family for every selected current row.
    /// @param event_type Expected full-snapshot event type for every selected current row.
    /// @return Verified event envelopes in index order, or a missing-row, stale-index, or history diagnostic.
    [[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>> read_verified_events(
        const std::vector<std::vector<std::string>>& rows, std::string_view aggregate_kind,
        std::string_view event_type) const {
        constexpr std::size_t maximum_batch_size = core::contracts::maximum_event_read_batch_event_count;
        std::vector<core::EventId> event_ids;
        event_ids.reserve(rows.size());
        for (const auto& row : rows) {
            if (row.size() != 2U || row[0].empty() || row[1].empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "SQLite current-entity index contains a malformed event reference"));
            event_ids.emplace_back(row[0]);
        }

        std::vector<core::events::EventEnvelope> verified;
        verified.reserve(rows.size());
        for (std::size_t offset{}; offset < event_ids.size(); offset += maximum_batch_size) {
            const auto count = std::min(maximum_batch_size, event_ids.size() - offset);
            auto events = event_store_->read_events(
                project_, std::span<const core::EventId>{event_ids}.subspan(offset, count));
            if (!events)
                return std::unexpected(events.error());
            if (events->size() != count)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Authoritative event batch returned an incomplete page for the selected index rows"));
            for (std::size_t index = 0U; index < events->size(); ++index) {
                const auto row_index = offset + index;
                const auto& event = (*events)[index];
                if (event.event_id != event_ids[row_index] || event.aggregate_kind != aggregate_kind ||
                    event.aggregate_id != rows[row_index][1] || event.event_type != event_type ||
                    event.global_sequence > revision_.value)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "SQLite current-entity index does not match its pinned authoritative event"));
                verified.push_back(std::move((*events)[index]));
            }
        }
        return verified;
    }

    /// Loads one current event and checks that the selected index row still identifies its expected aggregate.
    /// @param event_id Stable event identity stored beside the current indexed entity row.
    /// @param entity_id Current entity identity stored beside the event reference.
    /// @param aggregate_kind Expected aggregate family for the selected current row.
    /// @param event_type Expected full-snapshot event type for the selected current row.
    /// @return Verified event envelope, or an event-store, stale-index, or corruption error.
    [[nodiscard]] core::Result<core::events::EventEnvelope>
    read_verified_event(std::string_view event_id, std::string_view entity_id, std::string_view aggregate_kind,
                        std::string_view event_type) const {
        auto loaded = event_store_->read_event(project_, core::EventId{std::string{event_id}});
        if (!loaded)
            return std::unexpected(loaded.error());
        if (!*loaded)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "SQLite current-entity index points to a missing event"));
        auto event = std::move(**loaded);
        if (event.aggregate_kind != aggregate_kind || event.aggregate_id != entity_id || event.event_type != event_type ||
            event.global_sequence > revision_.value)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "SQLite current-entity index does not match its pinned event"));
        return event;
    }

    /// Hydrates one shared physical-file event with its current common membership rows.
    /// @param event Latest authoritative generated-source snapshot selected by the common file index.
    /// @return The same generic file event with a complete membership snapshot for reducer decoding.
    [[nodiscard]] core::Result<core::events::EventEnvelope>
    effective_generated_source_file_event(core::events::EventEnvelope event) const {
        auto source_file = decode_generated_source_file_event(event);
        if (!source_file)
            return std::unexpected(source_file.error());
        auto complete_snapshot = core::events::generated_source_file_state_changed(
            event.project, *source_file, event.correlation, true);
        event.payload = std::move(complete_snapshot.payload);
        event.payload_length = event.payload.size();
        return event;
    }

    /// Formats an unsigned address as a lexically ordered key independent of SQLite's signed-integer range.
    /// @param value Address offset to format without narrowing.
    /// @return Fixed-width decimal representation ordered like the unsigned value.
    [[nodiscard]] static std::string padded_decimal(std::uint64_t value) {
        auto result = std::to_string(value);
        result.insert(0U, 20U - result.size(), '0');
        return result;
    }

    /// SQLite reader shared by every operation in this exact query snapshot.
    std::shared_ptr<SqliteConnection> connection_;
    /// Immutable authoritative history reader used only for selected page rows.
    std::shared_ptr<core::contracts::IEventStore> event_store_;
    /// Project whose revision-pinned entities are visible through this provider.
    core::ProjectId project_;
    /// Revision matched to the SQLite transaction and checked on every hydrated event.
    core::Revision revision_;
    /// Serializes and memoizes the two checkpoint values selected by the primary key on first use.
    mutable std::mutex family_revision_mutex_;
    /// Family watermarks from this transaction-pinned projection row, when requested.
    mutable std::optional<std::pair<std::uint64_t, std::uint64_t>> family_revisions_;
    /// Serializes the first count read so many concurrent page consumers still issue one count query per collection.
    mutable std::mutex page_count_mutex_;
    /// Immutable collection totals scoped to the pinned project/revision connection and bounded to known families.
    mutable std::array<std::optional<std::size_t>, project_model_collection_count> page_counts_;
};

} // namespace recode::runtime::storage
