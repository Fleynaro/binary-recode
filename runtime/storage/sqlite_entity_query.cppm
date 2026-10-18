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

    /// Returns one deterministic page of current function, instruction, symbol, region, type, or type-file events.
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
            if (kind == contracts::ProjectModelEnumerationKind::data_type_files) {
                auto effective = effective_type_file_event(std::move(event));
                if (!effective) {
                    span.fail(effective.error(), "resolve_type_file_members");
                    return std::unexpected(effective.error());
                }
                result.events.push_back(std::move(*effective));
            } else {
                result.events.push_back(std::move(event));
            }
        }
        span.attribute("recode.storage.sqlite.page.total_rows", static_cast<std::int64_t>(total));
        span.attribute("recode.storage.sqlite.page.returned_rows", static_cast<std::int64_t>(result.events.size()));
        span.result("indexed_page_loaded");
        return result;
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
            offset > static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max())) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Indexed project name-search request is outside its supported bounds");
            span.fail(error, "validate_name_search");
            return std::unexpected(error);
        }

        std::string_view count_sql;
        std::string_view page_sql;
        std::string_view aggregate_kind;
        std::string_view event_type;
        switch (search.kind) {
            case contracts::ProjectModelNameSearchKind::functions:
                count_sql = "SELECT COUNT(*) FROM function_current_by_name WHERE project_id=? AND name=? AND namespace=?;";
                page_sql = "SELECT event_id,entity_id FROM function_current_by_name WHERE project_id=? AND name=? "
                           "AND namespace=? ORDER BY entity_id LIMIT ? OFFSET ?;";
                aggregate_kind = "function";
                event_type = "FunctionStateChanged";
                break;
            case contracts::ProjectModelNameSearchKind::symbols:
                count_sql = "SELECT COUNT(*) FROM symbols s JOIN current_entity_events c ON "
                            "c.project_id=? AND c.aggregate_kind='symbol' AND c.entity_id=s.entity_id "
                            "WHERE s.name=? AND s.namespace=?;";
                page_sql = "SELECT c.event_id,s.entity_id FROM symbols s JOIN current_entity_events c ON "
                           "c.project_id=? AND c.aggregate_kind='symbol' AND c.entity_id=s.entity_id "
                           "WHERE s.name=? AND s.namespace=? ORDER BY s.entity_id LIMIT ? OFFSET ?;";
                aggregate_kind = "symbol";
                event_type = "SymbolStateChanged";
                break;
            default: {
                const auto error = core::Error::make(core::DiagnosticCode::unsupported,
                                                     "SQLite does not support this project-model name-search family");
                span.fail(error, "select_name_search");
                return std::unexpected(error);
            }
        }
        const std::vector<std::string> values{project_.value(), search.name, search.namespace_name};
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
        SqliteEntityEventPage result{
            search.kind == contracts::ProjectModelNameSearchKind::functions
                ? contracts::ProjectModelEnumerationKind::functions
                : contracts::ProjectModelEnumerationKind::symbols,
            offset, total, {}};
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
            (request.cursor_last_modified_at.has_value() != !request.cursor_entity_id.empty())) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Indexed function text search is outside its supported bounds");
            span.fail(error, "validate_function_text_search");
            return std::unexpected(error);
        }

        std::string pattern{"%"};
        pattern.reserve(request.query.size() + 2U);
        for (const auto character : request.query) {
            // LIKE wildcard characters are user text here, so quote them before adding substring wildcards.
            if (character == '%' || character == '_' || character == '\\')
                pattern.push_back('\\');
            pattern.push_back(character);
        }
        pattern.push_back('%');
        // FTS only narrows candidates, so keep wildcard characters active there; the exact SQL predicate below
        // applies the escaped literal and removes any false-positive candidates.
        const auto fts_pattern = "%" + request.query + "%";
        const bool query_all = request.query.empty();
        const bool use_trigram_index = request.query.size() >= 3U && request.query.find("::") == std::string::npos;
        // Empty queries can walk the recency index directly; qualified-name searches need one SQL predicate because
        // the event-history text projection stores namespace and basename as separate fields.
        const std::string from = query_all
                                     ? " FROM current_entity_events c "
                                     : use_trigram_index
                                           ? " FROM event_history_fts_v2 f JOIN function_current_by_name n ON "
                                             "n.project_id=f.project_id AND n.event_id=f.event_id JOIN current_entity_events c "
                                             "ON c.project_id=n.project_id AND c.aggregate_kind='function' AND "
                                             "c.entity_id=n.entity_id AND c.event_id=n.event_id "
                                           : " FROM function_current_by_name n JOIN current_entity_events c ON "
                                             "c.project_id=n.project_id AND c.aggregate_kind='function' AND "
                                             "c.entity_id=n.entity_id AND c.event_id=n.event_id ";
        std::string predicate = query_all ? " WHERE c.project_id=? AND c.aggregate_kind='function'"
                                          : " WHERE n.project_id=?";
        if (!query_all) {
            predicate += " AND (CASE WHEN n.name='' THEN n.entity_id ELSE n.name END LIKE ? ESCAPE '\\' "
                         "OR (CASE WHEN n.namespace='' THEN CASE WHEN n.name='' THEN n.entity_id ELSE n.name END "
                         "ELSE n.namespace||'::'||CASE WHEN n.name='' THEN n.entity_id ELSE n.name END END) "
                         "LIKE ? ESCAPE '\\')";
            if (use_trigram_index)
                predicate += " AND (f.search_text LIKE ? OR n.name='')";
        }
        const auto make_values = [&]() {
            std::vector<std::string> values{project_.value()};
            if (!query_all) {
                values.push_back(pattern);
                values.push_back(pattern);
                if (use_trigram_index)
                    values.push_back(fts_pattern);
            }
            return values;
        };
        const auto count_sql = "SELECT COUNT(*)" + from + predicate + ";";
        const auto count_rows = connection_->query_text_rows_without_span(count_sql, make_values());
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
        auto page_sql = "SELECT c.event_id," + std::string{selected_entity_id} + from + predicate;
        auto page_values = make_values();
        const auto ordered_entity_id = query_all ? std::string_view{"c.entity_id"} : std::string_view{"n.entity_id"};
        if (request.cursor_last_modified_at) {
            page_sql += " AND (c.created_key<? OR (c.created_key=? AND " + std::string{ordered_entity_id} + ">?))";
            const auto timestamp = padded_decimal(*request.cursor_last_modified_at);
            page_values.push_back(timestamp);
            page_values.push_back(timestamp);
            page_values.push_back(request.cursor_entity_id);
        }
        page_sql += " ORDER BY c.created_key DESC," + std::string{ordered_entity_id} + " ASC LIMIT ?;";
        page_values.push_back(std::to_string(request.limit));
        const auto rows = connection_->query_text_rows_without_span(page_sql, page_values);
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
        const auto selected = read_verified_events(*rows, "function", "FunctionStateChanged");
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

    /// Returns one current entity event by stable identity for symbol, region, type, or generated type-file facts.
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

    /// Finds exact body-range candidates for one address before their authoritative bodies are checked by the model decoder.
    /// @param address Address whose containing function is requested.
    /// @return At most 4,096 stable-identity-ordered candidate events, or a resource/integrity diagnostic.
    [[nodiscard]] core::Result<std::vector<core::events::EventEnvelope>>
    functions_containing(core::Address address) const {
        const auto rows = connection_->query_text_rows(
            "SELECT DISTINCT event_id,entity_id FROM function_current_by_range WHERE project_id=? AND space=? "
            "AND start_key<=? AND end_key>=? ORDER BY entity_id LIMIT 4097;",
            std::array<std::string, 4>{project_.value(), address.space.name(), padded_decimal(address.offset),
                                       padded_decimal(address.offset)});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() > 4096U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Function containment query exceeds its 4,096-candidate safety limit"));
        return read_verified_events(*rows, "function", "FunctionStateChanged");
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

private:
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
        static_cast<std::size_t>(contracts::ProjectModelEnumerationKind::data_type_files) + 1U};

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
            case Kind::data_type_files:
                return EntityIdentity{"type_file", "TypeFileStateChanged"};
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
            case Kind::data_type_files:
                return PageQuery{
                    "SELECT COUNT(*) FROM current_entity_events WHERE project_id=? AND aggregate_kind='type_file';",
                    "SELECT event_id,entity_id FROM current_entity_events WHERE project_id=? "
                    "AND aggregate_kind='type_file' ORDER BY entity_id LIMIT ? OFFSET ?;",
                    "type_file", "TypeFileStateChanged"};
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
        std::vector<core::EventId> event_ids;
        event_ids.reserve(rows.size());
        for (const auto& row : rows) {
            if (row.size() != 2U || row[0].empty() || row[1].empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "SQLite current-entity index contains a malformed event reference"));
            event_ids.emplace_back(row[0]);
        }

        auto events = event_store_->read_events(project_, event_ids);
        if (!events)
            return std::unexpected(events.error());
        if (events->size() != rows.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Authoritative event batch returned an incomplete page for the selected index rows"));
        for (std::size_t index = 0U; index < events->size(); ++index) {
            const auto& event = (*events)[index];
            if (event.event_id != event_ids[index] || event.aggregate_kind != aggregate_kind ||
                event.aggregate_id != rows[index][1] || event.event_type != event_type ||
                event.global_sequence > revision_.value)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "SQLite current-entity index does not match its pinned authoritative event"));
        }
        return events;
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

    /// Applies durable type-removal membership effects to one selected type-file snapshot event.
    /// @param event Latest authoritative TypeFileStateChanged envelope selected by the current-entity index.
    /// @return Event copy with current ordered type members, or an index/payload integrity diagnostic.
    [[nodiscard]] core::Result<core::events::EventEnvelope>
    effective_type_file_event(core::events::EventEnvelope event) const {
        const auto fields = core::events::decode_fields(event.payload);
        const auto file_id = fields.find("id");
        const auto count_field = fields.find("type_count");
        if (event.event_type != "TypeFileStateChanged" || file_id == fields.end() ||
            file_id->second != event.aggregate_id || count_field == fields.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Current type-file event has malformed identity or member count"));
        std::size_t original_count{};
        const auto [count_end, count_error] = std::from_chars(
            count_field->second.data(), count_field->second.data() + count_field->second.size(), original_count);
        if (count_error != std::errc{} || count_end != count_field->second.data() + count_field->second.size() ||
            original_count > fields.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Current type-file event contains an invalid member count"));

        const std::vector<std::string> values{project_.value(), file_id->second};
        const auto rows = connection_->query_text_rows_without_span(
            "SELECT ordinal,type_id FROM current_type_file_members WHERE project_id=? AND file_id=? "
            "ORDER BY ordinal;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        std::map<std::string, std::string> effective_fields = fields;
        for (auto current = effective_fields.begin(); current != effective_fields.end();) {
            if (current->first.starts_with("type."))
                current = effective_fields.erase(current);
            else
                ++current;
        }
        std::size_t effective_index{};
        std::size_t previous_ordinal{};
        bool has_previous{};
        for (const auto& row : *rows) {
            if (row.size() != 2U || row[1].empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Current type-file membership index contains a malformed row"));
            std::size_t ordinal{};
            const auto [ordinal_end, ordinal_error] = std::from_chars(
                row[0].data(), row[0].data() + row[0].size(), ordinal);
            if (ordinal_error != std::errc{} || ordinal_end != row[0].data() + row[0].size() ||
                ordinal >= original_count || (has_previous && ordinal <= previous_ordinal))
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Current type-file membership order is invalid"));
            const auto original_member = fields.find("type." + std::to_string(ordinal));
            if (original_member == fields.end() || original_member->second != row[1])
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Current type-file membership index disagrees with its authoritative event"));
            effective_fields.emplace("type." + std::to_string(effective_index++), row[1]);
            previous_ordinal = ordinal;
            has_previous = true;
        }
        effective_fields["type_count"] = std::to_string(effective_index);
        event.payload = core::events::encode_fields(effective_fields);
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
    /// Serializes the first count read so many concurrent page consumers still issue one count query per collection.
    mutable std::mutex page_count_mutex_;
    /// Immutable collection totals scoped to the pinned project/revision connection and bounded to known families.
    mutable std::array<std::optional<std::size_t>, project_model_collection_count> page_counts_;
};

} // namespace recode::runtime::storage
