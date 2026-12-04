// Module purpose: This module resolves active listing chunk publications from SQLite and reads only the scope groups
// needed for bounded, revision-pinned instruction queries. Immutable objects retain one instruction per start address
// and support one-pass compatibility materialization without a second project-wide instruction vector.
// High-level RPC, projection-materialization, and decompiler callers own spans; this hot provider avoids one span per
// range page because analyzers and function decompilers issue many such reads within one already traced operation.
export module recode.runtime.storage.sqlite_listing_query;

import std;
import recode.core;
import recode.core.contracts.project_query;
import recode.observability.telemetry;
import recode.runtime.storage.cache_budget;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.objects.store;
import recode.runtime.storage.listing.instruction_chunk;
import recode.runtime.storage.listing.instruction_chunk_publisher;

export namespace recode::runtime::storage {

namespace core = recode::core;
namespace contracts = recode::core::contracts;

/// Maximum exact or look-behind address ranges accepted by the sparse Listing range-batch path.
inline constexpr std::size_t maximum_listing_range_batch_count{512U};
/// Maximum combined address coverage read by one sparse Listing range batch (16 KiB).
inline constexpr std::uint64_t maximum_listing_range_batch_bytes{16ULL * 1024ULL};

namespace sqlite_listing_query_detail {

/// Parses an unsigned decimal SQLite value without accepting signs, empty values, or trailing text.
/// @param value Text copied from one SQLite result column.
/// @param field Stable field name used in the corruption diagnostic.
/// @return Exact unsigned value, or a projection-corruption diagnostic.
[[nodiscard]] core::Result<std::uint64_t> parse_unsigned(std::string_view value, std::string_view field) {
    std::uint64_t parsed{};
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), parsed);
    if (value.empty() || error != std::errc{} || end != value.data() + value.size())
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "SQLite listing manifest has an invalid " + std::string{field}));
    return parsed;
}

/// Produces a fixed-width decimal key whose lexical order matches the full unsigned address order.
/// @param value Unsigned scope start or end recorded by the chunk header.
/// @return Twenty-character key suitable for the SQLite manifest index.
[[nodiscard]] std::string address_sort_key(std::uint64_t value) {
    auto text = std::to_string(value);
    text.insert(text.begin(), 20U - text.size(), '0');
    return text;
}

/// Reads the boundary and flow prefix of a canonical RAM snapshot without decoding unused operand fields.
/// A noncanonical prefix is declined so the caller can use the full snapshot decoder.
[[nodiscard]] std::optional<contracts::ListingInstructionFlowFact>
read_ram_flow_fact(std::string_view payload, std::uint64_t address, std::uint32_t length) {
    // The chunk stores listing_state_payload() verbatim. Space and schema version belong to the event/chunk header,
    // not to this payload, so only the canonical first field can be required here.
    if (!payload.starts_with("address="))
        return std::nullopt;
    std::optional<core::FlowKind> kind;
    std::optional<bool> fallthrough;
    while (!payload.empty()) {
        std::size_t end{};
        // Text fields can contain escaped separators, including a literal semicolon before the flow fields.
        for (;;) {
            end = payload.find_first_of("\\;", end);
            if (end == std::string_view::npos)
                return std::nullopt;
            if (payload[end] == ';')
                break;
            end += 2U;
        }
        const auto field = payload.substr(0U, end);
        payload.remove_prefix(end + 1U);
        const auto number_matches = [](std::string_view text, std::uint64_t expected) {
            std::uint64_t value{};
            const auto [last, error] = std::from_chars(text.data(), text.data() + text.size(), value);
            return error == std::errc{} && last == text.data() + text.size() && value == expected;
        };
        if (field.starts_with("address=")) {
            if (!number_matches(field.substr(8U), address))
                return std::nullopt;
        } else if (field.starts_with("flow_fallthrough=")) {
            const auto value = field.substr(std::string_view{"flow_fallthrough="}.size());
            if (fallthrough.has_value() || (value != "0" && value != "1"))
                return std::nullopt;
            fallthrough = value == "1";
        } else if (field.starts_with("flow_kind=")) {
            const auto text = field.substr(std::string_view{"flow_kind="}.size());
            unsigned value{};
            const auto [last, error] = std::from_chars(text.data(), text.data() + text.size(), value);
            if (kind || error != std::errc{} || last != text.data() + text.size() ||
                value > std::to_underlying(core::FlowKind::return_op))
                return std::nullopt;
            kind = static_cast<core::FlowKind>(value);
        } else if (field.starts_with("length=")) {
            if (length == 0U || !kind || !fallthrough.has_value() || !number_matches(field.substr(7U), length))
                return std::nullopt;
            return contracts::ListingInstructionFlowFact{address, length, *kind, *fallthrough};
        }
    }
    return std::nullopt;
}

/// Creates the stable cancellation diagnostic shared by page and point queries.
/// @return Error explaining that the caller stopped the bounded read before completion.
[[nodiscard]] core::Error cancelled_error() {
    return core::Error::make(core::DiagnosticCode::cancelled, "Lazy listing query was cancelled");
}

/// Decodes one lowercase-or-uppercase hexadecimal string used by the sparse overlay event format.
/// @param value Even-length hexadecimal text from a validated event field.
/// @return Decoded bytes, or an event-corruption diagnostic for an invalid nibble or odd length.
[[nodiscard]] core::Result<std::vector<std::uint8_t>> decode_hex(std::string_view value) {
    if ((value.size() % 2U) != 0U)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Instruction overlay contains an odd-length hexadecimal field"));
    const auto nibble = [](char digit) -> std::optional<std::uint8_t> {
        if (digit >= '0' && digit <= '9')
            return static_cast<std::uint8_t>(digit - '0');
        if (digit >= 'a' && digit <= 'f')
            return static_cast<std::uint8_t>(digit - 'a' + 10);
        if (digit >= 'A' && digit <= 'F')
            return static_cast<std::uint8_t>(digit - 'A' + 10);
        return std::nullopt;
    };
    std::vector<std::uint8_t> bytes;
    bytes.reserve(value.size() / 2U);
    for (std::size_t index = 0U; index < value.size(); index += 2U) {
        const auto high = nibble(value[index]);
        const auto low = nibble(value[index + 1U]);
        if (!high || !low)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Instruction overlay contains a non-hexadecimal byte"));
        bytes.push_back(static_cast<std::uint8_t>((*high << 4U) | *low));
    }
    return bytes;
}

} // namespace sqlite_listing_query_detail

/// One exact count-only Listing address scope selected through the indexed rank table.
struct ListingScopeRank final {
    /// Address-space identity ordered before the numeric scope key.
    std::string address_space;
    /// Aligned inclusive scope start.
    std::uint64_t scope_start{};
    /// Exact local row count in expanded unknown-byte mode.
    std::uint64_t expanded_rows{};
    /// Exact local row count in compact unknown-gap mode.
    std::uint64_t compact_rows{};
    /// Absolute logical position of this scope's first row.
    std::uint64_t prefix_rows{};
};

/// One persisted scope containing active immutable Listing candidates.
struct ListingCandidateScopeRank final {
    /// Address-space identity ordered before the numeric scope key.
    std::string address_space;
    /// Aligned inclusive scope start.
    std::uint64_t scope_start{};
    /// Exact active candidate count after applying instruction overlays.
    std::uint64_t candidate_rows{};
    /// Absolute candidate position of this scope's first record.
    std::uint64_t prefix_rows{};
};

/// One visible Listing address scope selected for a sequential scan without requiring rank backfill completion.
struct ListingStreamScope final {
    /// Address-space identity ordered before the numeric scope key.
    std::string address_space;
    /// Aligned inclusive scope start.
    std::uint64_t scope_start{};
};

/// Address-space and aligned key used to batch-resolve compact Listing rank prefixes.
struct ListingScopeAddress final {
    std::string address_space;
    std::uint64_t scope_start{};
};

/// Minimal canonical address facts used to calculate exact Listing segment positions without hydrating event payloads.
struct ListingScopeAddressRow final {
    enum class Kind : std::uint8_t { instruction, function_entry, symbol };
    Kind kind{Kind::instruction};
    std::uint64_t address{};
    std::uint64_t byte_length{};
    bool imported_external{};
};

/// Reads chunk-backed listing candidates through a project checkpoint-pinned SQLite transaction.
/// It keeps a byte-bounded least-recently-used cache of aligned scope groups; positional page callers receive at most
/// 512 decoded rows, while compatibility materialization visits each active scope once and releases it before moving on.
class SqliteListingQuery final {
public:
    /// Binds an immutable SQLite reader to the object store and project revision it represents.
    /// @param connection Read-only connection whose transaction pins manifest visibility.
    /// @param object_store Project-local immutable object owner for verified listing chunks.
    /// @param project Project identity used to isolate manifest rows.
    /// @param revision Software-model revision expected by this SQLite read view.
    /// @param cache_budget Shared process ledger that bounds retained and in-flight decoded scope memory.
    SqliteListingQuery(std::shared_ptr<SqliteConnection> connection,
                       std::shared_ptr<objects::ObjectStore> object_store, core::ProjectId project,
                       core::Revision revision,
                       std::shared_ptr<CacheBudgetManager> cache_budget = shared_runtime_cache_budget())
        : connection_(std::move(connection)), object_store_(std::move(object_store)), project_(std::move(project)),
          revision_(revision),
          cache_budget_(cache_budget ? std::move(cache_budget) : shared_runtime_cache_budget()) {}

    /// Resolves a bounded set of bookmark identities through the composite project/ID primary-key index.
    /// @param bookmark_ids Candidate stable IDs whose current existence is being checked.
    /// @return Only IDs present in this pinned SQLite snapshot.
    [[nodiscard]] core::Result<std::vector<std::string>>
    existing_bookmark_ids(std::span<const std::string> bookmark_ids) const {
        constexpr std::size_t maximum_ids =
            contracts::maximum_project_model_bookmark_identity_lookup_count;
        if (bookmark_ids.size() > maximum_ids)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Listing bookmark identity batch must not exceed 512 IDs"));
        if (bookmark_ids.empty())
            return std::vector<std::string>{};
        std::set<std::string> unique_ids;
        std::vector<std::string> values;
        values.reserve(bookmark_ids.size() + 1U);
        values.push_back(project_.value());
        for (const auto& id : bookmark_ids) {
            if (id.empty() || id.size() > 4096U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Listing bookmark identity is empty or exceeds the supported length"));
            if (unique_ids.insert(id).second)
                values.push_back(id);
        }
        if (unique_ids.empty())
            return std::vector<std::string>{};
        std::string query = "SELECT bookmark_id FROM listing_bookmarks WHERE project_id=? AND bookmark_id IN (";
        for (std::size_t index{}; index < unique_ids.size(); ++index) {
            if (index != 0U)
                query += ',';
            query += '?';
        }
        query += ");";
        const auto rows = connection_->query_text_rows(query, values);
        if (!rows)
            return std::unexpected(rows.error());
        std::vector<std::string> existing;
        existing.reserve(std::min(rows->size(), unique_ids.size()));
        for (const auto& row : *rows) {
            if (row.size() != 1U || !unique_ids.contains(row.front()))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "SQLite bookmark identity lookup returned an invalid row"));
            existing.push_back(row.front());
        }
        return existing;
    }

    /// Returns the exact Listing document length from the maintained totals row.
    /// @param expand_unknown_bytes Select expanded per-byte rows or compact unknown runs.
    [[nodiscard]] core::Result<std::size_t> view_count(bool expand_unknown_bytes) const {
        std::scoped_lock lock(cache_mutex_);
        if (const auto ready = require_rank_index_ready(); !ready)
            return std::unexpected(ready.error());
        const std::vector<std::string> values{project_.value()};
        const auto rows = connection_->query_text_rows(
            expand_unknown_bytes
                ? "SELECT CAST(expanded_rows AS TEXT) FROM listing_rank_totals WHERE project_id=?;"
                : "SELECT CAST(compact_rows AS TEXT) FROM listing_rank_totals WHERE project_id=?;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() != 1U || rows->front().size() != 1U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "SQLite Listing rank total has an invalid result shape"));
        const auto count = sqlite_listing_query_detail::parse_unsigned(rows->front().front(), "Listing row total");
        if (!count || *count > std::numeric_limits<std::size_t>::max())
            return std::unexpected(!count ? count.error() : core::Error::make(
                core::DiagnosticCode::resource_unavailable, "Listing row total exceeds the addressable page range"));
        return static_cast<std::size_t>(*count);
    }

    /// Resolves one absolute Listing position by descending the bounded SQLite rank hierarchy.
    /// @param position Zero-based logical row offset.
    /// @param expand_unknown_bytes Select the same expanded/compact row layout used by the caller.
    /// @return The containing scope or an empty optional when the position is outside the Listing.
    [[nodiscard]] core::Result<std::optional<ListingScopeRank>>
    view_scope_at_position(std::size_t position, bool expand_unknown_bytes) const {
        std::scoped_lock lock(cache_mutex_);
        if (const auto ready = require_rank_index_ready(); !ready)
            return std::unexpected(ready.error());
        if (position > static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "Listing position exceeds SQLite's signed integer range"));
        const std::vector<std::string> values{project_.value(), expand_unknown_bytes ? "1" : "0",
                                              std::to_string(position)};
        const auto rows = connection_->query_text_rows(
            "WITH params(project_id,expanded,position) AS (VALUES(?,?,?)),"
            "giga_rank AS (SELECT g.project_id,g.space,g.gigablock_index,g.expanded_rows,g.compact_rows,"
            "COALESCE(SUM(CASE WHEN p.expanded='1' THEN g.expanded_rows ELSE g.compact_rows END) OVER ("
            "ORDER BY g.space COLLATE BINARY,g.gigablock_index ROWS BETWEEN UNBOUNDED PRECEDING AND 1 PRECEDING),0) "
            "AS global_prefix FROM listing_rank_gigablocks g JOIN params p ON p.project_id=g.project_id),"
            "selected_giga AS (SELECT g.*,CAST(p.position AS INTEGER)-g.global_prefix AS local_position FROM giga_rank g "
            "CROSS JOIN params p WHERE CAST(p.position AS INTEGER)>=g.global_prefix AND CAST(p.position AS INTEGER)<"
            "g.global_prefix+CASE WHEN p.expanded='1' THEN g.expanded_rows ELSE g.compact_rows END LIMIT 1),"
            "mega_rank AS (SELECT m.project_id,m.space,m.megablock_index,m.expanded_rows,m.compact_rows,"
            "g.global_prefix,g.local_position,COALESCE(SUM(CASE WHEN p.expanded='1' THEN m.expanded_rows ELSE "
            "m.compact_rows END) OVER (PARTITION BY m.space,g.gigablock_index ORDER BY m.megablock_index "
            "ROWS BETWEEN UNBOUNDED PRECEDING AND 1 PRECEDING),0) AS local_prefix "
            "FROM selected_giga g JOIN listing_rank_megablocks m ON m.project_id=g.project_id AND m.space=g.space "
            "AND m.megablock_index>=g.gigablock_index*1024 AND m.megablock_index<(g.gigablock_index+1)*1024 "
            "CROSS JOIN params p),"
            "selected_mega AS (SELECT m.project_id,m.space,m.megablock_index,m.global_prefix+m.local_prefix AS prefix_before,"
            "m.local_position-m.local_prefix AS child_position FROM mega_rank m CROSS JOIN params p "
            "WHERE m.local_position>=m.local_prefix AND m.local_position<m.local_prefix+"
            "CASE WHEN p.expanded='1' THEN m.expanded_rows ELSE m.compact_rows END LIMIT 1),"
            "super_rank AS (SELECT s.project_id,s.space,s.megablock_index,s.superblock_index,s.expanded_rows,s.compact_rows,"
            "m.prefix_before,m.child_position AS local_position,COALESCE(SUM(CASE WHEN p.expanded='1' THEN s.expanded_rows ELSE "
            "s.compact_rows END) OVER (PARTITION BY s.space,s.megablock_index ORDER BY s.superblock_index "
            "ROWS BETWEEN UNBOUNDED PRECEDING AND 1 PRECEDING),0) AS local_prefix "
            "FROM selected_mega m JOIN listing_rank_superblocks s ON s.project_id=m.project_id AND s.space=m.space "
            "AND s.megablock_index=m.megablock_index CROSS JOIN params p),"
            "selected_super AS (SELECT s.project_id,s.space,s.superblock_index,s.prefix_before+s.local_prefix AS prefix_before,"
            "s.local_position-s.local_prefix AS child_position FROM super_rank s CROSS JOIN params p "
            "WHERE s.local_position>=s.local_prefix AND s.local_position<s.local_prefix+"
            "CASE WHEN p.expanded='1' THEN s.expanded_rows ELSE s.compact_rows END LIMIT 1),"
            "block_rank AS (SELECT b.project_id,b.space,b.superblock_index,b.block_index,b.expanded_rows,b.compact_rows,"
            "s.prefix_before,s.child_position AS local_position,COALESCE(SUM(CASE WHEN p.expanded='1' THEN b.expanded_rows ELSE "
            "b.compact_rows END) OVER (PARTITION BY b.space,b.superblock_index ORDER BY b.block_index "
            "ROWS BETWEEN UNBOUNDED PRECEDING AND 1 PRECEDING),0) AS local_prefix "
            "FROM selected_super s JOIN listing_rank_blocks b ON b.project_id=s.project_id AND b.space=s.space "
            "AND b.superblock_index=s.superblock_index CROSS JOIN params p),"
            "selected_block AS (SELECT b.project_id,b.space,b.block_index,b.prefix_before+b.local_prefix AS prefix_before,"
            "b.local_position-b.local_prefix AS child_position FROM block_rank b CROSS JOIN params p "
            "WHERE b.local_position>=b.local_prefix AND b.local_position<b.local_prefix+"
            "CASE WHEN p.expanded='1' THEN b.expanded_rows ELSE b.compact_rows END LIMIT 1),"
            "scope_rank AS (SELECT c.space,c.scope_start,c.expanded_rows,c.compact_rows,b.prefix_before,b.child_position,"
            "COALESCE(SUM(CASE WHEN p.expanded='1' THEN c.expanded_rows ELSE c.compact_rows END) OVER ("
            "ORDER BY c.scope_start_key ROWS BETWEEN UNBOUNDED PRECEDING AND 1 PRECEDING),0) AS local_prefix "
            "FROM selected_block b JOIN listing_scope_row_counts c ON c.project_id=b.project_id AND c.space=b.space "
            "AND c.scope_start_key>=printf('%020d',b.block_index*16777216) AND "
            "(b.block_index>=549755813887 OR c.scope_start_key<printf('%020d',(b.block_index+1)*16777216)) "
            "CROSS JOIN params p) "
            "SELECT space,scope_start,CAST(expanded_rows AS TEXT),CAST(compact_rows AS TEXT),"
            "CAST(prefix_before+local_prefix AS TEXT) FROM scope_rank CROSS JOIN params p WHERE "
            "child_position>=local_prefix AND child_position<local_prefix+"
            "CASE WHEN p.expanded='1' THEN expanded_rows ELSE compact_rows END LIMIT 1;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<ListingScopeRank>{};
        const auto& row = rows->front();
        if (rows->size() != 1U || row.size() != 5U || row[0].empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "SQLite Listing rank scope has an invalid result shape"));
        const auto start = sqlite_listing_query_detail::parse_unsigned(row[1], "Listing scope start");
        const auto expanded_rows = sqlite_listing_query_detail::parse_unsigned(row[2], "expanded Listing scope rows");
        const auto compact_rows = sqlite_listing_query_detail::parse_unsigned(row[3], "compact Listing scope rows");
        const auto prefix = sqlite_listing_query_detail::parse_unsigned(row[4], "Listing scope prefix rows");
        if (!start || !expanded_rows || !compact_rows || !prefix)
            return std::unexpected(!start ? start.error()
                                          : !expanded_rows ? expanded_rows.error()
                                                           : !compact_rows ? compact_rows.error() : prefix.error());
        return std::optional<ListingScopeRank>{
            ListingScopeRank{row[0], *start, *expanded_rows, *compact_rows, *prefix}};
    }

    /// Selects the next nonempty scope by address without reading preceding candidate metadata.
    /// @param address_space Last scope's address space.
    /// @param scope_start Last scope's aligned start.
    /// @return Next indexed count row or an empty optional at the end of the Listing.
    [[nodiscard]] core::Result<std::optional<ListingScopeRank>>
    next_view_scope(std::string_view address_space, std::uint64_t scope_start) const {
        std::scoped_lock lock(cache_mutex_);
        if (const auto ready = require_rank_index_ready(); !ready)
            return std::unexpected(ready.error());
        const std::vector<std::string> values{project_.value(), std::string{address_space},
                                              std::string{address_space},
                                              sqlite_listing_query_detail::address_sort_key(scope_start)};
        const auto rows = connection_->query_text_rows(
            "SELECT space,scope_start,expanded_rows,compact_rows FROM listing_scope_row_counts WHERE project_id=? AND "
            "(space COLLATE BINARY>? OR (space=? AND scope_start_key>?)) "
            "ORDER BY space COLLATE BINARY,scope_start_key COLLATE BINARY LIMIT 1;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<ListingScopeRank>{};
        const auto& row = rows->front();
        if (rows->size() != 1U || row.size() != 4U || row[0].empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Next SQLite Listing rank scope is malformed"));
        const auto start = sqlite_listing_query_detail::parse_unsigned(row[1], "next Listing scope start");
        const auto expanded_rows = sqlite_listing_query_detail::parse_unsigned(row[2], "expanded Listing scope rows");
        const auto compact_rows = sqlite_listing_query_detail::parse_unsigned(row[3], "compact Listing scope rows");
        if (!start || !expanded_rows || !compact_rows)
            return std::unexpected(!start ? start.error() : !expanded_rows ? expanded_rows.error() : compact_rows.error());
        return std::optional<ListingScopeRank>{ListingScopeRank{row[0], *start, *expanded_rows, *compact_rows, 0U}};
    }

    /// Reports whether the selected scope has any active immutable chunk publication.
    /// This distinguishes a legacy direct-instruction scope from a chunk scope whose overlays removed every row.
    [[nodiscard]] core::Result<bool> scope_has_publications(std::string_view address_space,
                                                             std::uint64_t scope_start) const {
        std::scoped_lock lock(cache_mutex_);
        const std::vector<std::string> values{project_.value(), std::string{address_space},
                                              std::to_string(scope_start)};
        const auto rows = connection_->query_text_rows(
            "SELECT 1 FROM listing_active_publications WHERE project_id=? AND space=? AND scope_start=? LIMIT 1;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() > 1U || (!rows->empty() && rows->front().size() != 1U))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Listing scope publication query returned an invalid row"));
        return !rows->empty();
    }

    /// Returns exact prefix counts for a bounded batch of rank scopes with one indexed SQLite statement.
    [[nodiscard]] core::Result<std::vector<std::optional<ListingScopeRank>>>
    view_scope_prefixes(std::span<const ListingScopeAddress> scopes, bool expand_unknown_bytes) const {
        if (scopes.size() > contracts::maximum_listing_query_page_size)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument, "Listing rank prefix batch exceeds 512 scopes"));
        if (const auto ready = require_rank_index_ready(); !ready)
            return std::unexpected(ready.error());
        std::vector<std::optional<ListingScopeRank>> prefixes(scopes.size());
        if (scopes.empty())
            return prefixes;
        std::string sql{"WITH params(expanded,project_id) AS (VALUES(?,?)),targets(target_index,space,scope_start_key) AS (VALUES "};
        std::vector<std::string> values;
        values.reserve(scopes.size() * 3U + 2U);
        values.push_back(expand_unknown_bytes ? "1" : "0");
        values.push_back(project_.value());
        for (std::size_t index{}; index < scopes.size(); ++index) {
            if (index != 0U)
                sql += ',';
            sql += "(?,?,?)";
            values.push_back(std::to_string(index));
            values.push_back(scopes[index].address_space);
            values.push_back(sqlite_listing_query_detail::address_sort_key(scopes[index].scope_start));
        }
        sql += "),target_rows AS (SELECT t.target_index,t.space,t.scope_start_key,c.scope_start,c.expanded_rows,c.compact_rows,"
               "CAST(CAST(c.scope_start AS INTEGER)/16777216 AS INTEGER) AS block_index,"
               "CAST(CAST(c.scope_start AS INTEGER)/16777216/1024 AS INTEGER) AS superblock_index,"
               "CAST(CAST(c.scope_start AS INTEGER)/16777216/1024/1024 AS INTEGER) AS megablock_index,"
               "CAST(CAST(c.scope_start AS INTEGER)/16777216/1024/1024/1024 AS INTEGER) AS gigablock_index "
               "FROM targets t CROSS JOIN params p LEFT JOIN listing_scope_row_counts c ON c.project_id=p.project_id "
               "AND c.space=t.space AND c.scope_start_key=t.scope_start_key) "
               "SELECT t.target_index,CAST(t.scope_start AS TEXT),CAST(t.expanded_rows AS TEXT),"
               "CAST(t.compact_rows AS TEXT),CAST(COALESCE((SELECT SUM(CASE WHEN p.expanded='1' THEN g.expanded_rows "
               "ELSE g.compact_rows END) FROM listing_rank_gigablocks g WHERE g.project_id=p.project_id AND "
               "(g.space COLLATE BINARY<t.space COLLATE BINARY OR (g.space=t.space AND g.gigablock_index<t.gigablock_index))),0)+"
               "COALESCE((SELECT SUM(CASE WHEN p.expanded='1' THEN m.expanded_rows ELSE m.compact_rows END) "
               "FROM listing_rank_megablocks m WHERE m.project_id=p.project_id AND m.space=t.space "
               "AND m.megablock_index>=t.gigablock_index*1024 AND m.megablock_index<t.megablock_index),0)+"
               "COALESCE((SELECT SUM(CASE WHEN p.expanded='1' THEN s.expanded_rows ELSE s.compact_rows END) "
               "FROM listing_rank_superblocks s WHERE s.project_id=p.project_id AND s.space=t.space "
               "AND s.megablock_index=t.megablock_index AND s.superblock_index<t.superblock_index),0)+"
               "COALESCE((SELECT SUM(CASE WHEN p.expanded='1' THEN b.expanded_rows ELSE b.compact_rows END) "
               "FROM listing_rank_blocks b WHERE b.project_id=p.project_id AND b.space=t.space "
               "AND b.superblock_index=t.superblock_index AND b.block_index<t.block_index),0)+"
               "COALESCE((SELECT SUM(CASE WHEN p.expanded='1' THEN c.expanded_rows ELSE c.compact_rows END) "
               "FROM listing_scope_row_counts c WHERE c.project_id=p.project_id AND c.space=t.space "
               "AND c.scope_start_key>=printf('%020d',t.block_index*16777216) AND c.scope_start_key<t.scope_start_key),0) "
               "AS TEXT) FROM target_rows t CROSS JOIN params p ORDER BY CAST(t.target_index AS INTEGER);";
        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() != scopes.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "Listing rank prefix batch returned an invalid row count"));
        for (std::size_t row_index{}; row_index < rows->size(); ++row_index) {
            const auto& row = (*rows)[row_index];
            if (row.size() != 5U || row[0] != std::to_string(row_index))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure, "Listing rank prefix batch has malformed ordering"));
            if (row[1].empty())
                continue;
            const auto start = sqlite_listing_query_detail::parse_unsigned(row[1], "Listing scope start");
            const auto expanded_rows = sqlite_listing_query_detail::parse_unsigned(row[2], "expanded Listing rows");
            const auto compact_rows = sqlite_listing_query_detail::parse_unsigned(row[3], "compact Listing rows");
            const auto prefix = sqlite_listing_query_detail::parse_unsigned(row[4], "Listing scope prefix");
            if (!start || !expanded_rows || !compact_rows || !prefix)
                return std::unexpected(!start ? start.error()
                                              : !expanded_rows ? expanded_rows.error()
                                                               : !compact_rows ? compact_rows.error() : prefix.error());
            prefixes[row_index] = ListingScopeRank{scopes[row_index].address_space, *start, *expanded_rows,
                                                    *compact_rows, *prefix};
        }
        return prefixes;
    }

    /// Reads only indexed address columns for one direct-entity scope; no events or decoded entities are loaded.
    [[nodiscard]] core::Result<std::vector<ListingScopeAddressRow>>
    view_scope_address_rows(std::string_view address_space, std::uint64_t scope_start,
                            std::uint64_t scope_end, bool include_instruction_rows = true) const {
        telemetry::Span span{"storage.sqlite_listing_query.scope_address_rows", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.project.id", project_.value());
        span.attribute("recode.listing.scope_start", static_cast<std::int64_t>(scope_start));
        const auto start_key = sqlite_listing_query_detail::address_sort_key(scope_start);
        const auto end_key = sqlite_listing_query_detail::address_sort_key(scope_end);
        std::vector<ListingScopeAddressRow> result;
        const auto append_rows = [&](const core::Result<std::vector<std::vector<std::string>>>& rows,
                                     ListingScopeAddressRow::Kind kind,
                                     bool has_length, bool has_import_flag) -> core::Result<void> {
            if (!rows)
                return std::unexpected(rows.error());
            for (const auto& row : *rows) {
                const auto expected_columns = std::size_t{1U} + (has_length ? 1U : 0U) +
                                              (has_import_flag ? 1U : 0U);
                if (row.size() != expected_columns)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "SQLite Listing scope address query returned a malformed row"));
                const auto address = sqlite_listing_query_detail::parse_unsigned(row[0], "Listing row address");
                if (!address)
                    return std::unexpected(address.error());
                ListingScopeAddressRow item{kind, *address, 0U, false};
                if (has_length) {
                    const auto length = sqlite_listing_query_detail::parse_unsigned(row[1], "Listing instruction length");
                    if (!length)
                        return std::unexpected(length.error());
                    item.byte_length = *length;
                }
                if (has_import_flag)
                    item.imported_external = row[1] == "1";
                result.push_back(item);
            }
            return {};
        };

        std::scoped_lock lock(cache_mutex_);
        if (!connection_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "SQLite Listing query has no active connection"));
        const std::vector<std::string> address_parameters{
            project_.value(), std::string{address_space}, start_key, end_key};
        if (include_instruction_rows) {
            const auto instructions = connection_->query_text_rows(
                "SELECT c.address_key,CAST(i.length AS TEXT) FROM instruction_current_by_address c "
                "JOIN instructions i ON i.entity_id=c.entity_id WHERE c.project_id=? AND c.space=? "
                "AND c.address_key BETWEEN ? AND ? ORDER BY c.address_key;",
                address_parameters);
            if (const auto appended = append_rows(instructions, ListingScopeAddressRow::Kind::instruction, true, false);
                !appended)
                return std::unexpected(appended.error());
        }
        const auto functions = connection_->query_text_rows(
            "SELECT c.entry_key,CASE WHEN n.external=1 THEN '1' ELSE '0' END "
            "FROM function_current_by_entry c JOIN function_current_by_name n ON n.project_id=c.project_id "
            "AND n.entity_id=c.entity_id WHERE c.project_id=? AND c.space=? "
            "AND c.entry_key BETWEEN ? AND ? ORDER BY c.entry_key,c.entity_id;",
            address_parameters);
        if (const auto appended = append_rows(functions, ListingScopeAddressRow::Kind::function_entry, false, true);
            !appended)
            return std::unexpected(appended.error());
        const std::vector<std::string> symbol_parameters{
            project_.value(), std::string{address_space}, std::to_string(scope_start), std::to_string(scope_end)};
        const auto symbols = connection_->query_text_rows(
            "SELECT CAST(s.address AS TEXT),CASE WHEN s.kind='external' AND s.source='import' THEN '1' ELSE '0' END "
            "FROM symbols s JOIN current_entity_events c ON c.project_id=? AND c.aggregate_kind='symbol' "
            "AND c.entity_id=s.entity_id WHERE s.space=? AND s.address IS NOT NULL AND s.address BETWEEN ? AND ? "
            "ORDER BY s.address,s.entity_id;",
            symbol_parameters);
        if (const auto appended = append_rows(symbols, ListingScopeAddressRow::Kind::symbol, false, true);
            !appended)
            return std::unexpected(appended.error());
        std::ranges::sort(result, [](const auto& left, const auto& right) {
            return std::tie(left.address, left.kind, left.imported_external) <
                   std::tie(right.address, right.kind, right.imported_external);
        });
        span.attribute("recode.listing.scope_address_row_count", static_cast<std::int64_t>(result.size()));
        span.result("indexed_address_facts_loaded");
        return result;
    }

    /// Reads one stored scope's row-family counters for diagnosing a mismatch against its bounded rendered rows.
    [[nodiscard]] core::Result<std::optional<std::array<std::uint64_t, 8U>>>
    view_scope_row_counts(std::string_view address_space, std::uint64_t scope_start) const {
        std::scoped_lock lock(cache_mutex_);
        if (const auto ready = require_rank_index_ready(); !ready)
            return std::unexpected(ready.error());
        const std::vector<std::string> values{
            project_.value(), std::string{address_space}, std::to_string(scope_start)};
        const auto rows = connection_->query_text_rows(
            "SELECT expanded_rows,compact_rows,instruction_rows,function_header_rows,data_rows,unknown_bytes,"
            "unknown_runs,segment_headers FROM listing_scope_row_counts WHERE project_id=? AND space=? AND scope_start=?;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<std::array<std::uint64_t, 8U>>{};
        if (rows->size() != 1U || rows->front().size() != 8U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "SQLite Listing scope counters have an invalid row shape"));
        std::array<std::uint64_t, 8U> counts{};
        for (std::size_t index{}; index < counts.size(); ++index) {
            const auto parsed = sqlite_listing_query_detail::parse_unsigned(
                rows->front()[index], "Listing scope row-family count");
            if (!parsed)
                return std::unexpected(parsed.error());
            counts[index] = *parsed;
        }
        return std::optional<std::array<std::uint64_t, 8U>>{counts};
    }

    /// Visits effective decoded candidates for one address scope without copying a project-wide manifest or a second
    /// instruction vector.
    /// @param address_space Exact address-space identity.
    /// @param scope_start Aligned 16 KiB scope start.
    /// @param visitor Receives one decoded active candidate at a time.
    /// @param cancellation Cooperative cancellation checked between candidate records.
    /// @param access Cache policy for the bounded scope's immutable objects.
    [[nodiscard]] core::Result<void> visit_scope_records(
        std::string_view address_space, std::uint64_t scope_start,
        const std::function<core::Result<void>(const contracts::ListingQueryRecord&)>& visitor,
        std::stop_token cancellation = {},
        contracts::QueryAccessPattern access = contracts::QueryAccessPattern::sequential_scan) const {
        if (!visitor)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Listing scope visitor is required"));
        return visit_scope_candidates(
            address_space, scope_start,
            [this, &visitor, access](auto& group, const auto& record) -> core::Result<void> {
                auto decoded = decode_record(group, record, access);
                if (!decoded)
                    return std::unexpected(decoded.error());
                return visitor(*decoded);
            },
            cancellation, access);
    }

    /// Visits effective candidate boundaries without parsing or allocating compatibility instruction snapshots.
    /// @param address_space Exact address-space identity.
    /// @param scope_start Aligned 16 KiB scope start.
    /// @param visitor Receives one active candidate's address offset and byte length.
    /// @param cancellation Cooperative cancellation checked between candidate records.
    /// @param access Cache policy for the bounded scope's immutable objects.
    /// @return Success after all boundaries are visited, or a cancellation, storage, or chunk-integrity diagnostic.
    [[nodiscard]] core::Result<void> visit_scope_boundaries(
        std::string_view address_space, std::uint64_t scope_start,
        const std::function<core::Result<void>(std::uint64_t, std::uint32_t)>& visitor,
        std::stop_token cancellation = {},
        contracts::QueryAccessPattern access = contracts::QueryAccessPattern::sequential_scan,
        bool* has_publications = nullptr) const {
        if (!visitor)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Listing boundary visitor is required"));
        return visit_scope_candidates(
            address_space, scope_start,
            [&visitor](auto& group, const auto& record) {
                return visitor(record_address(group, record), record_length(group, record));
            },
            cancellation, access, has_publications);
    }

    /// Returns one positional page in stable address order without retaining a project-wide instruction vector.
    /// @param offset Zero-based position in the candidate stream, measured forward from its first row or backward
    /// from its last row according to `direction`.
    /// @param limit Maximum candidate rows copied to the result; must be between 1 and 512.
    /// @param direction Ascending or descending address/candidate traversal.
    /// @param cancellation Cooperative stop request checked during manifest reads, object loads, and page copies.
    /// @param access Interactive reads may populate the LRU; sequential scans keep cache entries cold and transient.
    /// @return Total candidate count and one bounded page, or a validation, cancellation, storage, or decode error.
    [[nodiscard]] core::Result<contracts::ListingQueryPage>
    page(std::size_t offset, std::size_t limit, contracts::ListingQueryDirection direction,
         std::stop_token cancellation = {},
         contracts::QueryAccessPattern access = contracts::QueryAccessPattern::interactive) const {
        std::scoped_lock lock(cache_mutex_);
        const auto fail = [](const core::Error& error, std::string_view)
            -> core::Result<contracts::ListingQueryPage> { return std::unexpected(error); };
        if (limit == 0U || limit > contracts::maximum_listing_query_page_size)
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "A lazy listing page limit must be from 1 through 512"),
                        "validate_limit");
        if (cancellation.stop_requested())
            return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_before_rank_query");
        if (const auto ready = require_rank_index_ready(); !ready)
            return fail(ready.error(), "candidate_rank_not_ready");
        const auto totals = connection_->query_text_rows(
            "SELECT CAST(candidate_rows AS TEXT) FROM listing_rank_totals WHERE project_id=?;",
            std::array<std::string, 1>{project_.value()});
        if (!totals || totals->size() != 1U || totals->front().size() != 1U)
            return fail(totals ? core::Error::make(
                                    core::DiagnosticCode::projection_failure,
                                    "SQLite candidate rank total has an invalid result shape")
                              : totals.error(),
                        "read_candidate_total");
        const auto parsed_total = sqlite_listing_query_detail::parse_unsigned(totals->front().front(),
                                                                               "candidate total");
        if (!parsed_total || *parsed_total > std::numeric_limits<std::size_t>::max())
            return fail(parsed_total ? core::Error::make(
                                           core::DiagnosticCode::resource_unavailable,
                                           "Listing candidate total exceeds the addressable page range")
                                     : parsed_total.error(),
                        "validate_candidate_total");
        const auto total = static_cast<std::size_t>(*parsed_total);
        if (offset > total)
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "Lazy listing offset exceeds the pinned candidate count"),
                        "validate_offset");

        contracts::ListingQueryPage result;
        result.offset = offset;
        result.total_count = total;
        result.direction = direction;
        result.records.reserve(std::min(limit, total - offset));
        if (offset == total) {
            result.has_more = false;
            return result;
        }
        const bool reverse = direction == contracts::ListingQueryDirection::reverse;
        auto logical_position = reverse ? total - 1U - offset : offset;
        auto selected = candidate_scope_at_position(logical_position);
        if (!selected)
            return fail(selected.error(), "select_candidate_scope");
        while (*selected && result.records.size() < limit) {
            if (cancellation.stop_requested())
                return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_between_scopes");
            const auto& scope = **selected;
            auto manifest = load_scope_manifest(scope.address_space, scope.scope_start, cancellation);
            if (!manifest)
                return fail(manifest.error(), "load_scope_manifest");
            if (manifest->empty())
                return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "Candidate rank references a scope with no active publications"),
                            "validate_candidate_scope_manifest");
            auto cached = load_group(*manifest, 0U, manifest->size() - 1U, cancellation, access);
            if (!cached)
                return fail(cached.error(), "load_scope_group");
            if ((*cached)->records.size() != scope.candidate_rows)
                return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "Listing candidate rank disagrees with its active scope"),
                            "validate_candidate_scope_count");
            auto local_position = logical_position > scope.prefix_rows
                                      ? logical_position - scope.prefix_rows
                                      : 0U;
            while ((!reverse && local_position < scope.candidate_rows) ||
                   (reverse && logical_position >= scope.prefix_rows)) {
                if (result.records.size() == limit)
                    break;
                if (cancellation.stop_requested())
                    return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_copying_page");
                const auto record_index = static_cast<std::size_t>(local_position);
                auto row = decode_record(**cached, (*cached)->records[record_index], access);
                if (!row)
                    return fail(row.error(), "decode_page_record");
                result.records.push_back(std::move(*row));
                if (reverse) {
                    if (logical_position == 0U)
                        break;
                    --logical_position;
                    if (logical_position >= scope.prefix_rows)
                        --local_position;
                    else
                        local_position = scope.candidate_rows;
                } else {
                    ++local_position;
                    ++logical_position;
                }
            }
            if (result.records.size() == limit)
                break;
            if (reverse && logical_position == 0U && local_position == 0U)
                break;
            selected = candidate_scope_at_position(logical_position);
            if (!selected)
                return fail(selected.error(), "select_next_candidate_scope");
        }
        result.has_more = offset + result.records.size() < result.total_count;
        if (const auto valid = contracts::validate_listing_query_page(result, offset, limit); !valid)
            return fail(valid.error(), "validate_page_result");
        return result;
    }

    /// Returns one bounded keyset page, stopping as soon as the requested rows and one continuation fact are known.
    /// @param start_address Optional inclusive address anchor for the first page.
    /// @param cursor Optional exclusive address cursor from the preceding page.
    /// @param limit Maximum candidate rows to return; must be between 1 and 512.
    /// @param direction Ascending or descending address traversal.
    /// @param cancellation Cooperative stop request checked between scopes and records.
    /// @param access Interactive reads may populate the bounded cache; sequential reads do not promote entries.
    /// @return At most `limit` rows, the last-row cursor, and whether another instruction exists without a full count.
    [[nodiscard]] core::Result<contracts::ListingQueryCursorPage>
    cursor_page(std::optional<core::Address> start_address,
                std::optional<contracts::ListingQueryCursor> cursor, std::size_t limit,
                contracts::ListingQueryDirection direction, std::stop_token cancellation = {},
                contracts::QueryAccessPattern access = contracts::QueryAccessPattern::interactive) const {
        std::scoped_lock lock(cache_mutex_);
        const auto fail = [](const core::Error& error, std::string_view)
            -> core::Result<contracts::ListingQueryCursorPage> { return std::unexpected(error); };
        if ((start_address && cursor) || limit == 0U || limit > contracts::maximum_listing_query_page_size ||
            (start_address && start_address->space.empty()) ||
            (cursor && cursor->address.space.empty()))
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "A listing cursor page requires one valid anchor and a limit from 1 through 512"),
                        "validate_request");
        if (cancellation.stop_requested())
            return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_before_manifest");
        contracts::ListingQueryCursorPage result;
        result.direction = direction;
        result.records.reserve(limit);
        const bool reverse = direction == contracts::ListingQueryDirection::reverse;
        const auto anchor_address = cursor ? std::optional<core::Address>{cursor->address} : start_address;
        const auto anchor_scope = anchor_address
                                      ? anchor_address->offset -
                                            (anchor_address->offset % listing::instruction_chunk_scope_size)
                                      : std::uint64_t{};
        auto scope = next_candidate_scope(anchor_address
                                              ? std::optional<std::string_view>{anchor_address->space.name()}
                                              : std::nullopt,
                                          anchor_scope, direction, true);
        if (!scope)
            return fail(scope.error(), "select_initial_candidate_scope");

        const auto location_key = [](std::string_view space, std::uint64_t address) {
            return std::tuple{space, address};
        };
        const auto record_location_key = [&](const CachedGroup& group, const RecordReference& reference) {
            return location_key(group.address_space, record_address(group, reference));
        };
        const auto matching_begin = [&](const CachedGroup& group) {
            if (cursor)
                return std::upper_bound(group.records.begin(), group.records.end(),
                                        location_key(cursor->address.space.name(), cursor->address.offset),
                                        [&](const auto& key, const RecordReference& reference) {
                                            return key < record_location_key(group, reference);
                                        });
            if (start_address)
                return std::lower_bound(group.records.begin(), group.records.end(),
                                        location_key(start_address->space.name(), start_address->offset),
                                        [&](const RecordReference& reference, const auto& key) {
                                            return record_location_key(group, reference) < key;
                                        });
            return group.records.begin();
        };
        const auto matching_end = [&](const CachedGroup& group) {
            if (cursor)
                return std::lower_bound(group.records.begin(), group.records.end(),
                                        location_key(cursor->address.space.name(), cursor->address.offset),
                                        [&](const RecordReference& reference, const auto& key) {
                                            return record_location_key(group, reference) < key;
                                        });
            if (start_address)
                return std::upper_bound(group.records.begin(), group.records.end(),
                                        location_key(start_address->space.name(), start_address->offset),
                                        [&](const auto& key, const RecordReference& reference) {
                                            return key < record_location_key(group, reference);
                                        });
            return group.records.end();
        };
        while (*scope) {
            if (cancellation.stop_requested())
                return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_between_scopes");
            const auto& selected_scope = **scope;
            auto manifest = load_scope_manifest(selected_scope.address_space, selected_scope.scope_start, cancellation);
            if (!manifest)
                return fail(manifest.error(), "load_scope_manifest");
            if (manifest->empty())
                return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "Candidate rank references a scope with no active publications"),
                            "validate_candidate_scope_manifest");
            auto cached = load_group(*manifest, 0U, manifest->size() - 1U, cancellation, access);
            if (!cached)
                return fail(cached.error(), "load_scope_group");
            if ((*cached)->records.size() != selected_scope.candidate_rows)
                return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "Listing candidate rank disagrees with its active scope"),
                            "validate_candidate_scope_count");

            if (!reverse) {
                auto iterator = matching_begin(**cached);
                for (; iterator != (*cached)->records.end(); ++iterator) {
                    if (cancellation.stop_requested())
                        return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_copying_page");
                    if (result.records.size() == limit) {
                        result.has_more = true;
                        break;
                    }
                    auto row = decode_record(**cached, *iterator, access);
                    if (!row)
                        return fail(row.error(), "decode_cursor_record");
                    result.records.push_back(std::move(*row));
                }
                if (result.records.size() == limit) {
                    if (iterator != (*cached)->records.end()) {
                        result.has_more = true;
                    } else {
                        auto next = next_candidate_scope(selected_scope.address_space, selected_scope.scope_start,
                                                         contracts::ListingQueryDirection::forward, false);
                        if (!next)
                            return fail(next.error(), "check_continuation");
                        result.has_more = next->has_value();
                    }
                    break;
                }
            } else {
                auto iterator = matching_end(**cached);
                while (iterator != (*cached)->records.begin()) {
                    --iterator;
                    if (cancellation.stop_requested())
                        return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_copying_page");
                    if (result.records.size() == limit) {
                        result.has_more = true;
                        break;
                    }
                    auto row = decode_record(**cached, *iterator, access);
                    if (!row)
                        return fail(row.error(), "decode_cursor_record");
                    result.records.push_back(std::move(*row));
                }
                if (result.records.size() == limit) {
                    if (iterator != (*cached)->records.begin()) {
                        result.has_more = true;
                    } else {
                        auto next = next_candidate_scope(selected_scope.address_space, selected_scope.scope_start,
                                                         contracts::ListingQueryDirection::reverse, false);
                        if (!next)
                            return fail(next.error(), "check_continuation");
                        result.has_more = next->has_value();
                    }
                    break;
                }
            }

            scope = next_candidate_scope(selected_scope.address_space, selected_scope.scope_start, direction, false);
            if (!scope)
                return fail(scope.error(), "select_next_candidate_scope");
        }

        if (!result.records.empty()) {
            const auto& last = result.records.back();
            result.next_cursor = contracts::ListingQueryCursor{last.instruction.key.address};
        }
        return result;
    }

    /// Returns the active instruction total without loading or deserializing any object.
    /// @param cancellation Cooperative stop request checked before reading the manifest and counts.
    /// @return Exact instruction count for this pinned listing revision, or a storage/cancellation diagnostic.
    [[nodiscard]] core::Result<std::size_t> instruction_count(std::stop_token cancellation = {}) const {
        std::scoped_lock lock(cache_mutex_);
        if (cancellation.stop_requested())
            return std::unexpected(sqlite_listing_query_detail::cancelled_error());
        if (const auto ready = require_rank_index_ready(); !ready)
            return std::unexpected(ready.error());
        const auto rows = connection_->query_text_rows(
            "SELECT CAST(candidate_rows AS TEXT) FROM listing_rank_totals WHERE project_id=?;",
            std::array<std::string, 1>{project_.value()});
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() != 1U || rows->front().size() != 1U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "SQLite candidate rank total has an invalid result shape"));
        const auto count = sqlite_listing_query_detail::parse_unsigned(rows->front().front(), "candidate total");
        if (!count || *count > std::numeric_limits<std::size_t>::max())
            return std::unexpected(!count ? count.error() : core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Listing candidate total exceeds the addressable page range"));
        return static_cast<std::size_t>(*count);
    }

    /// Returns the persisted aligned scopes owned by one exact chunk producer and candidate.
    /// @param owner Listing owner whose old scopes must be considered during a later replacement.
    /// @return Numerically ordered scope starts from this query's pinned SQLite revision.
    [[nodiscard]] core::Result<std::vector<std::uint64_t>> listing_chunk_scopes(
        const listing::ListingChunkScopeOwner& owner) const {
        constexpr std::size_t page_size{4'096U};
        constexpr std::size_t maximum_scope_count{1'000'000U};
        std::scoped_lock lock(cache_mutex_);
        std::vector<std::uint64_t> scopes;
        scopes.reserve(256U);
        std::string after_scope;
        for (;;) {
            std::vector<std::string> values{project_.value(), owner.address_space, owner.module_id,
                                            owner.producer_id, owner.candidate_identity};
            std::string query =
                "SELECT scope_start FROM listing_chunk_scopes WHERE project_id=? AND space=? AND module_id=? AND "
                "producer_id=? AND candidate_id=?";
            if (!after_scope.empty()) {
                query += " AND scope_start>?";
                values.push_back(after_scope);
            }
            query += " ORDER BY scope_start COLLATE BINARY LIMIT 4096;";
            const auto rows = connection_->query_text_rows(query, values);
            if (!rows)
                return std::unexpected(rows.error());
            if (rows->empty())
                break;
            for (const auto& row : *rows) {
                if (row.size() != 1U)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "SQLite Listing chunk-scope query returned an invalid result shape"));
                after_scope = row.front();
                const auto scope = sqlite_listing_query_detail::parse_unsigned(after_scope, "chunk scope start");
                if (!scope)
                    return std::unexpected(scope.error());
                scopes.push_back(*scope);
                if (scopes.size() > maximum_scope_count)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Listing chunk-scope replacement exceeds the one-million-scope bound"));
            }
            if (rows->size() < page_size)
                break;
        }
        std::ranges::sort(scopes);
        return scopes;
    }

    /// Visits the complete active instruction stream while loading each scope group only once.
    /// @param visitor Callback receiving each unique instruction by rvalue.
    /// @param cancellation Cooperative stop request checked before scopes and individual instructions are processed.
    /// @return Success after every active instruction is visited, or the first storage, validation, callback, or
    /// cancellation diagnostic. No scope group survives the call through this scan path.
    /// @remarks Iterates the persistent active-scope address index directly and remains available while the positional
    ///          Listing rank index is being backfilled; page/rank queries still require that index to be ready.
    [[nodiscard]] core::Result<void> for_each_instruction(
        const std::function<core::Result<void>(contracts::ListingQueryRecord&&)>& visitor,
        std::stop_token cancellation = {}) const {
        if (!visitor)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A full Listing scan requires an instruction visitor"));
        return for_each_instruction_batch(
            [&](std::span<contracts::ListingQueryRecord> batch) -> core::Result<void> {
                for (auto& row : batch) {
                    if (cancellation.stop_requested())
                        return std::unexpected(sqlite_listing_query_detail::cancelled_error());
                    if (auto visited = visitor(std::move(row)); !visited)
                        return visited;
                }
                return {};
            },
            cancellation);
    }

    /// Streams at most 512 ordered rows per callback while keeping one budgeted scope group across batches.
    /// The callback owns its processing time outside the cache mutex and can move records out of the batch.
    [[nodiscard]] core::Result<void> for_each_instruction_batch(
        const std::function<core::Result<void>(std::span<contracts::ListingQueryRecord>)>& visitor,
        std::stop_token cancellation = {}) const {
        if (!visitor)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A full Listing scan requires a batch visitor"));
        return scan_instruction_batches<contracts::ListingQueryRecord>(
            visitor,
            [this](auto& group, const auto& record) {
                return decode_record(group, record, contracts::QueryAccessPattern::sequential_scan);
            },
            cancellation);
    }

    /// Reads only the boundary and flow facts from the effective Listing in one address space.
    [[nodiscard]] core::Result<void> for_each_instruction_flow_batch(
        std::string_view space, const contracts::ListingInstructionFlowBatchVisitor& visitor,
        std::stop_token cancellation = {}) const {
        if (!visitor)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A Listing flow scan requires a batch visitor"));
        telemetry::Span span{"storage.sqlite_listing_query.instruction_flow_scan",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        std::size_t full_decode_count{};
        const auto scanned = scan_instruction_batches<contracts::ListingInstructionFlowFact>(
            visitor,
            [&](auto& group, const auto& record) { return read_instruction_flow(group, record, full_decode_count); },
            cancellation, space);
        span.attribute("recode.listing.flow_full_decode_count", static_cast<std::int64_t>(full_decode_count));
        if (!scanned) {
            span.fail(scanned.error(), "scan_instruction_flow");
            return std::unexpected(scanned.error());
        }
        span.result("listing_flow_facts_streamed");
        return {};
    }

private:
    /// Shares scope traversal and bounded callback delivery across full rows and compact facts.
    template <class Row, class Visitor, class Materialize>
    [[nodiscard]] core::Result<void> scan_instruction_batches(
        const Visitor& visitor, Materialize&& materialize, std::stop_token cancellation,
        std::optional<std::string_view> space = std::nullopt) const {
        if (cancellation.stop_requested())
            return std::unexpected(sqlite_listing_query_detail::cancelled_error());
        std::unique_lock lock(cache_mutex_);
        constexpr auto batch_limit = contracts::maximum_listing_query_page_size;
        std::vector<Row> batch;
        batch.reserve(batch_limit);
        const auto flush = [&]() -> core::Result<void> {
            if (batch.empty())
                return {};
            if (cancellation.stop_requested())
                return std::unexpected(sqlite_listing_query_detail::cancelled_error());
            // The local shared_ptr pins the current group's immutable records even if a callback evicts its LRU entry.
            lock.unlock();
            if (auto visited = visitor(std::span<Row>{batch}); !visited)
                return visited;
            batch.clear();
            lock.lock();
            return {};
        };
        std::size_t visited_count{};
        auto scope = next_stream_scope(std::nullopt, 0U, space);
        if (!scope)
            return std::unexpected(scope.error());
        while (*scope) {
            if (cancellation.stop_requested())
                return std::unexpected(sqlite_listing_query_detail::cancelled_error());
            auto manifest = load_scope_manifest((*scope)->address_space, (*scope)->scope_start, cancellation);
            if (!manifest)
                return std::unexpected(manifest.error());
            if (manifest->empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Active Listing scope has no visible publications"));
            // A complete snapshot needs one active group at a time; page-by-page scans otherwise reload a dense group
            // for every 512 rows because sequential reads intentionally bypass the interactive LRU.
            auto group = load_group(*manifest, 0U, manifest->size() - 1U, cancellation,
                                    contracts::QueryAccessPattern::sequential_scan);
            if (!group)
                return std::unexpected(group.error());
            for (const auto& record : (*group)->records) {
                if (cancellation.stop_requested())
                    return std::unexpected(sqlite_listing_query_detail::cancelled_error());
                auto candidate = materialize(**group, record);
                if (!candidate)
                    return std::unexpected(candidate.error());
                if (visited_count == std::numeric_limits<std::size_t>::max())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                             "Listing candidate count exceeds the supported index"));
                ++visited_count;
                batch.push_back(std::move(*candidate));
                if (batch.size() == batch_limit) {
                    if (auto visited = flush(); !visited)
                        return visited;
                }
            }
            scope = next_stream_scope((*scope)->address_space, (*scope)->scope_start, space);
            if (!scope)
                return std::unexpected(scope.error());
        }
        return flush();
    }

public:
    /// Returns one bounded range page while preserving address-space identity and alternative boundaries.
    /// @param range Exact address-space interval, page offset, page size, and direction.
    /// @param cancellation Cooperative stop request checked between scope groups and while copying records.
    /// @param access Interactive reads may populate the LRU; sequential scans keep cache entries cold and transient.
    /// @return Matching total and bounded candidate rows, or a validation, cancellation, storage, or decode error.
    [[nodiscard]] core::Result<contracts::ListingQueryPage>
    range_page(const contracts::ListingQueryRange& range, std::stop_token cancellation = {},
               contracts::QueryAccessPattern access = contracts::QueryAccessPattern::interactive) const {
        std::scoped_lock lock(cache_mutex_);
        const auto fail = [](const core::Error& error, std::string_view)
            -> core::Result<contracts::ListingQueryPage> { return std::unexpected(error); };
        if (range.start_offset > range.end_offset_inclusive || range.limit == 0U ||
            range.limit > contracts::maximum_listing_query_page_size)
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "Lazy listing ranges require ordered bounds and a page limit from 1 through 512"),
                        "validate_range");
        if (cancellation.stop_requested())
            return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_before_manifest");
        std::size_t total{};
        contracts::ListingQueryPage result;
        result.offset = range.offset;
        result.direction = range.direction;
        result.records.reserve(range.limit);
        std::size_t skipped{};
        const bool reverse = range.direction == contracts::ListingQueryDirection::reverse;
        constexpr auto maximum_record_lookahead = static_cast<std::uint64_t>(
            listing::instruction_chunk_maximum_instruction_length - 1U);
        const auto maximum_lookahead = range.include_instructions_overlapping_start ? maximum_record_lookahead : 0U;
        const auto earliest_relevant_address = range.start_offset > maximum_lookahead
                                                   ? range.start_offset - maximum_lookahead
                                                   : 0U;
        const auto first_relevant_scope =
            earliest_relevant_address - earliest_relevant_address % listing::instruction_chunk_scope_size;
        const auto last_relevant_scope =
            range.end_offset_inclusive - range.end_offset_inclusive % listing::instruction_chunk_scope_size;
        // The indexed scope key jumps over unrelated address-space rows before any chunk object is read.
        auto scope = next_candidate_scope(range.address_space.name(),
                                          reverse ? last_relevant_scope : first_relevant_scope,
                                          range.direction, true);
        if (!scope)
            return fail(scope.error(), "select_initial_range_scope");
        while (*scope && (**scope).address_space == range.address_space.name() &&
               (**scope).scope_start >= first_relevant_scope && (**scope).scope_start <= last_relevant_scope) {
            if (cancellation.stop_requested())
                return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_between_scopes");
            const auto& selected_scope = **scope;
            auto manifest = load_scope_manifest(selected_scope.address_space, selected_scope.scope_start, cancellation);
            if (!manifest)
                return fail(manifest.error(), "load_scope_manifest");
            if (manifest->empty())
                return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "Candidate rank references a scope with no active publications"),
                            "validate_candidate_scope_manifest");
            const auto& metadata = manifest->front();
            const auto scope_overlap_end = metadata.scope_end >
                                                   std::numeric_limits<std::uint64_t>::max() - maximum_lookahead
                                               ? std::numeric_limits<std::uint64_t>::max()
                                               : metadata.scope_end + maximum_lookahead;
            if (scope_overlap_end < range.start_offset) {
                scope = next_candidate_scope(selected_scope.address_space, selected_scope.scope_start,
                                             range.direction, false);
                if (!scope)
                    return fail(scope.error(), "select_next_range_scope");
                continue;
            }
            auto cached = load_group(*manifest, 0U, manifest->size() - 1U, cancellation, access);
            if (!cached)
                return fail(cached.error(), "load_scope_group");
            if ((*cached)->records.size() != selected_scope.candidate_rows)
                return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "Listing candidate rank disagrees with its active scope"),
                            "validate_candidate_scope_count");
            const auto record_address = [&](const RecordReference& reference) {
                return SqliteListingQuery::record_address(**cached, reference);
            };
            // Scope objects can contain thousands of instructions, while a function request usually covers only a
            // small slice. The ordered boundary index lets this range visit just starts that can overlap the request.
            const auto first_record = std::lower_bound(
                (*cached)->records.begin(), (*cached)->records.end(), earliest_relevant_address,
                [&](const RecordReference& reference, std::uint64_t address) { return record_address(reference) < address; });
            const auto after_last_record = std::upper_bound(
                first_record, (*cached)->records.end(), range.end_offset_inclusive,
                [&](std::uint64_t address, const RecordReference& reference) { return address < record_address(reference); });
            const auto visit_record = [&](const RecordReference& reference) -> core::Result<void> {
                if (cancellation.stop_requested())
                    return std::unexpected(sqlite_listing_query_detail::cancelled_error());
                const auto start = SqliteListingQuery::record_address(**cached, reference);
                const auto record_end = start + static_cast<std::uint64_t>(
                                                     SqliteListingQuery::record_length(**cached, reference) - 1U);
                if (start > range.end_offset_inclusive || record_end < range.start_offset)
                    return {};
                if (total == std::numeric_limits<std::size_t>::max())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                             "Lazy listing range count exceeds the supported page index"));
                if (skipped < range.offset) {
                    ++skipped;
                } else if (result.records.size() < range.limit) {
                    auto row = decode_record(**cached, reference, access);
                    if (!row)
                        return std::unexpected(row.error());
                    result.records.push_back(std::move(*row));
                }
                ++total;
                return {};
            };
            if (!reverse) {
                for (auto iterator = first_record; iterator != after_last_record; ++iterator) {
                    const auto& reference = *iterator;
                    const auto visited = visit_record(reference);
                    if (!visited)
                        return fail(visited.error(), visited.error().code == core::DiagnosticCode::cancelled
                                                           ? "cancelled_scanning_range"
                                                           : "count_range");
                }
            } else {
                for (auto iterator = after_last_record; iterator != first_record;) {
                    --iterator;
                    const auto visited = visit_record(*iterator);
                    if (!visited)
                        return fail(visited.error(), visited.error().code == core::DiagnosticCode::cancelled
                                                           ? "cancelled_scanning_range"
                                                           : "count_range");
                }
            }
            scope = next_candidate_scope(selected_scope.address_space, selected_scope.scope_start,
                                         range.direction, false);
            if (!scope)
                return fail(scope.error(), "select_next_range_scope");
        }
        if (range.offset > total)
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "Lazy listing range offset exceeds its matching candidate count"),
                        "validate_offset");
        result.total_count = total;
        result.has_more = range.offset + result.records.size() < total;
        if (const auto valid = contracts::validate_listing_query_page(result, range.offset, range.limit); !valid)
            return fail(valid.error(), "validate_range_result");
        return result;
    }

    /// Reads a bounded set of sparse instruction ranges while loading each referenced scope group once.
    /// @param ranges Address ranges from an AddressRangeSet.
    /// @param cancellation Cooperative stop request checked between scope groups and matching records.
    /// @param access Cache policy for the one-at-a-time scope groups read by this batch.
    /// @return Newest effective instruction per address, sorted by address; broad reads must use range_page instead.
    /// @remarks The batch accepts at most 512 ranges and 16 KiB total address coverage. It processes one scope group
    /// at a time and returns at most one decoded instruction per covered address; the existing scope LRU remains
    /// responsible for bounded retention.
    [[nodiscard]] core::Result<std::vector<contracts::ListingQueryRecord>>
    instructions_in_ranges(std::span<const core::AddressRange> ranges, std::stop_token cancellation = {},
                           contracts::QueryAccessPattern access = contracts::QueryAccessPattern::interactive) const {
        using AddressInterval = std::pair<std::uint64_t, std::uint64_t>;
        using ScopeKey = std::pair<std::string, std::uint64_t>;
        constexpr std::size_t maximum_scope_count{1024U};
        if (ranges.size() > maximum_listing_range_batch_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Sparse Listing range batch exceeds the 512-range bound"));
        if (ranges.empty())
            return std::vector<contracts::ListingQueryRecord>{};

        std::map<ScopeKey, std::vector<AddressInterval>> ranges_by_scope;
        std::uint64_t requested_byte_count{};
        const auto scope_size = static_cast<std::uint64_t>(listing::instruction_chunk_scope_size);
        for (const core::AddressRange& range : ranges) {
            if (range.start.space != range.end.space || range.start.offset > range.end.offset)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Sparse Listing range batch contains an invalid address interval"));
            const std::uint64_t distance = range.end.offset - range.start.offset;
            if (distance >= maximum_listing_range_batch_bytes)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Sparse Listing range batch exceeds the 16 KiB address-coverage bound"));
            const std::uint64_t byte_count = distance + 1U;
            if (byte_count > maximum_listing_range_batch_bytes - requested_byte_count)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Sparse Listing range batch exceeds the 16 KiB address-coverage bound"));
            requested_byte_count += byte_count;

            const std::uint64_t last_scope = range.end.offset - range.end.offset % scope_size;
            std::uint64_t scope_start = range.start.offset - range.start.offset % scope_size;
            for (;;) {
                const std::uint64_t scope_end =
                    scope_start > std::numeric_limits<std::uint64_t>::max() - (scope_size - 1U)
                        ? std::numeric_limits<std::uint64_t>::max()
                        : scope_start + scope_size - 1U;
                const ScopeKey key{range.start.space.name(), scope_start};
                ranges_by_scope[key].emplace_back(std::max(range.start.offset, scope_start),
                                                  std::min(range.end.offset, scope_end));
                if (ranges_by_scope.size() > maximum_scope_count)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "Sparse Listing range batch exceeds the 1024-scope bound"));
                if (scope_start == last_scope)
                    break;
                if (scope_start > std::numeric_limits<std::uint64_t>::max() - scope_size)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "Sparse Listing range batch scope arithmetic overflowed"));
                scope_start += scope_size;
            }
        }

        // AddressRangeSet inputs are already normalized, but merging clipped intervals also handles callers that
        // supply adjacent scope-crossing ranges directly and guarantees each candidate record is visited once.
        for (auto& [scope, intervals] : ranges_by_scope) {
            static_cast<void>(scope);
            std::ranges::sort(intervals);
            std::vector<AddressInterval> merged;
            merged.reserve(intervals.size());
            for (const AddressInterval interval : intervals) {
                if (merged.empty()) {
                    merged.push_back(interval);
                    continue;
                }
                auto& previous = merged.back();
                const bool overlaps = interval.first <= previous.second;
                const bool adjacent = previous.second != std::numeric_limits<std::uint64_t>::max() &&
                                      interval.first == previous.second + 1U;
                if (overlaps || adjacent)
                    previous.second = std::max(previous.second, interval.second);
                else
                    merged.push_back(interval);
            }
            intervals = std::move(merged);
        }

        const bool capture_batch_span = ranges.size() >= 16U;
        std::optional<telemetry::Span> batch_span;
        if (capture_batch_span)
            batch_span.emplace("storage.sqlite_listing_query.multi_range", telemetry::current_operation_id(),
                               telemetry::SpanKind::internal, "storage");
        const auto started = std::chrono::steady_clock::now();
        std::uint64_t visited_record_count{};
        std::size_t loaded_scope_count{};
        std::map<core::Address, contracts::ListingQueryRecord> selected;

        std::scoped_lock lock(cache_mutex_);
        for (const auto& [scope, intervals] : ranges_by_scope) {
            if (cancellation.stop_requested()) {
                const auto error = sqlite_listing_query_detail::cancelled_error();
                if (batch_span)
                    batch_span->result("cancelled");
                return std::unexpected(error);
            }
            const auto ranked_scope = next_candidate_scope(scope.first, scope.second,
                                                            contracts::ListingQueryDirection::forward, true);
            if (!ranked_scope) {
                if (batch_span)
                    batch_span->result("scope_lookup_failed");
                return std::unexpected(ranked_scope.error());
            }
            if (!*ranked_scope || (**ranked_scope).address_space != scope.first ||
                (**ranked_scope).scope_start != scope.second)
                continue;
            auto manifest = load_scope_manifest(scope.first, scope.second, cancellation);
            if (!manifest) {
                if (batch_span)
                    batch_span->result("scope_manifest_failed");
                return std::unexpected(manifest.error());
            }
            if (manifest->empty()) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Candidate rank references a scope with no active publications");
                if (batch_span)
                    batch_span->result("scope_manifest_empty");
                return std::unexpected(error);
            }
            auto cached = load_group(*manifest, 0U, manifest->size() - 1U, cancellation, access);
            if (!cached) {
                if (batch_span)
                    batch_span->result("scope_group_load_failed");
                return std::unexpected(cached.error());
            }
            if ((**cached).records.size() != (**ranked_scope).candidate_rows) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Listing candidate rank disagrees with its active scope");
                if (batch_span)
                    batch_span->result("scope_candidate_count_mismatch");
                return std::unexpected(error);
            }
            ++loaded_scope_count;
            CachedGroup& group = **cached;
            const auto record_address = [&](const RecordReference& reference) {
                return SqliteListingQuery::record_address(group, reference);
            };
            for (const AddressInterval interval : intervals) {
                const auto first_record = std::lower_bound(
                    group.records.begin(), group.records.end(), interval.first,
                    [&](const RecordReference& reference, std::uint64_t address) {
                        return record_address(reference) < address;
                    });
                const auto after_last_record = std::upper_bound(
                    first_record, group.records.end(), interval.second,
                    [&](std::uint64_t address, const RecordReference& reference) {
                        return address < record_address(reference);
                    });
                for (auto record = first_record; record != after_last_record; ++record) {
                    if (cancellation.stop_requested()) {
                        const auto error = sqlite_listing_query_detail::cancelled_error();
                        if (batch_span)
                            batch_span->result("cancelled");
                        return std::unexpected(error);
                    }
                    ++visited_record_count;
                    auto decoded = decode_record(group, *record, access);
                    if (!decoded) {
                        if (batch_span)
                            batch_span->result("record_decode_failed");
                        return std::unexpected(decoded.error());
                    }
                    const core::Address address = decoded->instruction.key.address;
                    const auto previous = selected.find(address);
                    if (previous == selected.end() ||
                        decoded->publication_sequence > previous->second.publication_sequence)
                        selected.insert_or_assign(address, std::move(*decoded));
                }
            }
        }

        std::vector<contracts::ListingQueryRecord> result;
        result.reserve(selected.size());
        for (auto& [address, record] : selected) {
            static_cast<void>(address);
            result.push_back(std::move(record));
        }
        if (batch_span) {
            const auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                        std::chrono::steady_clock::now() - started)
                                        .count();
            batch_span->attribute("recode.listing.multi_range.range_count",
                                  static_cast<std::int64_t>(ranges.size()));
            batch_span->attribute("recode.listing.multi_range.requested_byte_count",
                                  static_cast<std::int64_t>(requested_byte_count));
            batch_span->attribute("recode.listing.multi_range.scope_count",
                                  static_cast<std::int64_t>(ranges_by_scope.size()));
            batch_span->attribute("recode.listing.multi_range.loaded_scope_count",
                                  static_cast<std::int64_t>(loaded_scope_count));
            batch_span->attribute("recode.listing.multi_range.visited_record_count",
                                  static_cast<std::int64_t>(visited_record_count));
            batch_span->attribute("recode.listing.multi_range.returned_instruction_count",
                                  static_cast<std::int64_t>(result.size()));
            batch_span->attribute("recode.listing.multi_range.elapsed_us", static_cast<std::int64_t>(elapsed_us));
            batch_span->result("completed");
        }
        return result;
    }

    /// Finds the sole instruction whose bytes cover one address and identifies known undecoded gaps.
    /// @param address Full address-space identity and unsigned offset being queried.
    /// @param cancellation Cooperative stop request checked before scope reads and while scanning candidates.
    /// @param access Interactive reads may populate the LRU; sequential scans keep cache entries cold and transient.
    /// @return One covering instruction or a scope-local gap, or an invariant, cancellation, storage, or decode error.
    [[nodiscard]] core::Result<contracts::ListingAddressLookup>
    lookup(core::Address address, std::stop_token cancellation = {},
           contracts::QueryAccessPattern access = contracts::QueryAccessPattern::interactive) const {
        std::scoped_lock lock(cache_mutex_);
        const auto fail = [](const core::Error& error, std::string_view)
            -> core::Result<contracts::ListingAddressLookup> { return std::unexpected(error); };
        contracts::ListingAddressLookup result;
        result.address = address;
        if (cancellation.stop_requested())
            return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_before_manifest");
        std::optional<std::uint64_t> known_scope_start;
        std::optional<std::uint64_t> known_scope_end;
        std::optional<std::uint64_t> previous_end;
        std::optional<std::uint64_t> next_start;
        constexpr auto lookback = static_cast<std::uint64_t>(listing::instruction_chunk_maximum_instruction_length - 1U);
        const auto earliest_scope_end = address.offset > lookback ? address.offset - lookback : 0U;
        const auto first_relevant_scope =
            earliest_scope_end - earliest_scope_end % listing::instruction_chunk_scope_size;
        const auto last_relevant_scope = address.offset - address.offset % listing::instruction_chunk_scope_size;
        // Point resolution consults only the aligned scopes a maximum-length instruction can cross.
        auto scope = next_candidate_scope(address.space.name(), first_relevant_scope,
                                          contracts::ListingQueryDirection::forward, true);
        if (!scope)
            return fail(scope.error(), "select_initial_lookup_scope");
        while (*scope && (**scope).address_space == address.space.name() &&
               (**scope).scope_start <= last_relevant_scope) {
            const auto& selected_scope = **scope;
            auto manifest = load_scope_manifest(selected_scope.address_space, selected_scope.scope_start, cancellation);
            if (!manifest)
                return fail(manifest.error(), "load_scope_manifest");
            if (manifest->empty())
                return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                              "Candidate rank references a scope with no active publications"),
                            "validate_candidate_scope_manifest");
            const auto& metadata = manifest->front();
            if (metadata.scope_end >= earliest_scope_end) {
                if (cancellation.stop_requested())
                    return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_between_scopes");
                auto cached = load_group(*manifest, 0U, manifest->size() - 1U, cancellation, access);
                if (!cached)
                    return fail(cached.error(), "load_scope_group");
                if ((*cached)->records.size() != selected_scope.candidate_rows)
                    return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                  "Listing candidate rank disagrees with its active scope"),
                                "validate_candidate_scope_count");
                const auto record_address = [&](const RecordReference& reference) {
                    return SqliteListingQuery::record_address(**cached, reference);
                };
                const auto before_address = std::lower_bound(
                    (*cached)->records.begin(), (*cached)->records.end(), address.offset,
                    [&](const RecordReference& reference, std::uint64_t offset) { return record_address(reference) < offset; });
                // With one instruction per start, the nearest prior boundary carries the exact gap boundary.
                if (before_address != (*cached)->records.begin()) {
                    const auto previous = std::prev(before_address);
                    const auto previous_start = record_address(*previous);
                    const auto previous_end_offset = previous_start + static_cast<std::uint64_t>(
                        SqliteListingQuery::record_length(**cached, *previous) - 1U);
                    if (previous_end_offset < address.offset &&
                        (!previous_end || previous_end_offset > *previous_end))
                        previous_end = previous_end_offset;
                }
                const auto after_address = std::upper_bound(
                    before_address, (*cached)->records.end(), address.offset,
                    [&](std::uint64_t offset, const RecordReference& reference) { return offset < record_address(reference); });
                if (after_address != (*cached)->records.end()) {
                    const auto next = record_address(*after_address);
                    next_start = next_start ? std::min(*next_start, next) : next;
                }
                const auto records_begin = std::lower_bound(
                    (*cached)->records.begin(), after_address, earliest_scope_end,
                    [&](const RecordReference& reference, std::uint64_t offset) { return record_address(reference) < offset; });
                // Instruction length is bounded by the chunk contract, so an earlier start cannot cover this address.
                for (auto record = records_begin; record != after_address; ++record) {
                    if (cancellation.stop_requested())
                        return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_scanning_scope");
                    const auto start = SqliteListingQuery::record_address(**cached, *record);
                    const auto end = start + static_cast<std::uint64_t>(
                                                         SqliteListingQuery::record_length(**cached, *record) - 1U);
                    if (start <= address.offset && end >= address.offset) {
                        if (result.instruction)
                            return fail(core::Error::make(
                                            core::DiagnosticCode::event_corrupt,
                                            "The active Listing has multiple instructions covering the requested address"),
                                        "validate_unique_instruction_coverage");
                        auto decoded = decode_record(**cached, *record, access);
                        if (!decoded)
                            return fail(decoded.error(), "decode_lookup_instruction");
                        result.instruction = std::move(*decoded);
                    } else if (end < address.offset && (!previous_end || end > *previous_end)) {
                        previous_end = end;
                    }
                }
                if (metadata.scope_start <= address.offset && metadata.scope_end >= address.offset) {
                    known_scope_start = known_scope_start ? std::min(*known_scope_start, metadata.scope_start)
                                                          : metadata.scope_start;
                    known_scope_end = known_scope_end ? std::max(*known_scope_end, metadata.scope_end)
                                                      : metadata.scope_end;
                }
            }
            scope = next_candidate_scope(selected_scope.address_space, selected_scope.scope_start,
                                         contracts::ListingQueryDirection::forward, false);
            if (!scope)
                return fail(scope.error(), "select_next_lookup_scope");
        }
        if (!result.instruction && known_scope_start && known_scope_end) {
            const auto gap_start = previous_end && *previous_end < std::numeric_limits<std::uint64_t>::max()
                                       ? *previous_end + 1U
                                       : *known_scope_start;
            const auto gap_end = next_start && *next_start > 0U ? *next_start - 1U : *known_scope_end;
            if (gap_start <= address.offset && address.offset <= gap_end)
                result.undecoded_gap = core::AddressRange{core::Address{address.space, gap_start},
                                                          core::Address{address.space, gap_end}};
        }
        return result;
    }

    /// Finds the newest active chunk publication that covers an address without decoding its compatibility snapshot.
    /// @param address Full address-space identity and unsigned offset to inspect.
    /// @param cancellation Cooperative stop request checked before scope reads and while inspecting boundaries.
    /// @return Latest covering publication sequence, or empty when no chunk candidate covers the byte.
    [[nodiscard]] core::Result<std::optional<std::uint64_t>>
    latest_publication_sequence_covering(core::Address address, std::stop_token cancellation = {}) const {
        std::scoped_lock lock(cache_mutex_);
        if (cancellation.stop_requested())
            return std::unexpected(sqlite_listing_query_detail::cancelled_error());
        constexpr auto lookback = static_cast<std::uint64_t>(listing::instruction_chunk_maximum_instruction_length - 1U);
        const auto earliest_scope_end = address.offset > lookback ? address.offset - lookback : 0U;
        const auto first_relevant_scope =
            earliest_scope_end - earliest_scope_end % listing::instruction_chunk_scope_size;
        const auto last_relevant_scope = address.offset - address.offset % listing::instruction_chunk_scope_size;
        auto scope = next_candidate_scope(address.space.name(), first_relevant_scope,
                                          contracts::ListingQueryDirection::forward, true);
        if (!scope)
            return std::unexpected(scope.error());
        std::optional<std::uint64_t> covering_sequence;
        while (*scope && (**scope).address_space == address.space.name() &&
               (**scope).scope_start <= last_relevant_scope) {
            const auto& selected_scope = **scope;
            auto manifest = load_scope_manifest(selected_scope.address_space, selected_scope.scope_start, cancellation);
            if (!manifest)
                return std::unexpected(manifest.error());
            if (manifest->empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Candidate rank references a scope with no active publications"));
            const auto& metadata = manifest->front();
            if (metadata.scope_end >= earliest_scope_end) {
                if (cancellation.stop_requested())
                    return std::unexpected(sqlite_listing_query_detail::cancelled_error());
                auto cached = load_group(*manifest, 0U, manifest->size() - 1U, cancellation);
                if (!cached)
                    return std::unexpected(cached.error());
                if ((*cached)->records.size() != selected_scope.candidate_rows)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt,
                        "Listing candidate rank disagrees with its active scope"));
                const auto record_address = [&](const RecordReference& reference) {
                    return (*cached)->chunks[reference.chunk_index].second.records()[reference.record_index].address_offset;
                };
                const auto first_at_or_after = std::lower_bound(
                    (*cached)->records.begin(), (*cached)->records.end(), address.offset,
                    [&](const RecordReference& reference, std::uint64_t offset) { return record_address(reference) < offset; });
                const auto after_equal = std::upper_bound(
                    first_at_or_after, (*cached)->records.end(), address.offset,
                    [&](std::uint64_t offset, const RecordReference& reference) { return offset < record_address(reference); });
                const auto possible_overlaps = std::lower_bound(
                    (*cached)->records.begin(), after_equal, earliest_scope_end,
                    [&](const RecordReference& reference, std::uint64_t offset) { return record_address(reference) < offset; });
                for (auto candidate = possible_overlaps; candidate != after_equal; ++candidate) {
                    if (cancellation.stop_requested())
                        return std::unexpected(sqlite_listing_query_detail::cancelled_error());
                    const auto& record = (*cached)->chunks[candidate->chunk_index].second.records()[candidate->record_index];
                    const auto end = record.address_offset + static_cast<std::uint64_t>(record.length - 1U);
                    if (record.address_offset <= address.offset && end >= address.offset) {
                        if (covering_sequence)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "The active Listing has multiple instructions covering the requested address"));
                        covering_sequence = (*cached)->chunks[candidate->chunk_index].first.publication_sequence;
                    }
                }
            }
            scope = next_candidate_scope(selected_scope.address_space, selected_scope.scope_start,
                                         contracts::ListingQueryDirection::forward, false);
            if (!scope)
                return std::unexpected(scope.error());
        }
        return covering_sequence;
    }

private:
    /// Prevents positional callers from observing partial ranks while a resumable compatibility rebuild is running.
    [[nodiscard]] core::Result<void> require_rank_index_ready() const {
        const std::vector<std::string> values{project_.value()};
        const auto rows = connection_->query_text_rows(
            "SELECT ready FROM listing_rank_backfill_state WHERE project_id=?;", values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() != 1U || rows->front().size() != 1U ||
            (rows->front().front() != "0" && rows->front().front() != "1"))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "SQLite Listing rank readiness row is malformed"));
        if (rows->front().front() == "0")
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "The exact Listing index is being built for this existing project"));
        return {};
    }

    /// Selects an active-candidate scope and its exact absolute prefix using only the maintained rank hierarchy.
    [[nodiscard]] core::Result<std::optional<ListingCandidateScopeRank>>
    candidate_scope_at_position(std::size_t position) const {
        if (position > static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "Listing candidate position exceeds SQLite integer range"));
        const std::vector<std::string> values{project_.value(), std::to_string(position)};
        const auto rows = connection_->query_text_rows(
            "WITH params(project_id,position) AS (VALUES(?,?)),"
            "giga_rank AS (SELECT g.project_id,g.space,g.gigablock_index,g.candidate_rows,"
            "COALESCE(SUM(g.candidate_rows) OVER (ORDER BY g.space COLLATE BINARY,g.gigablock_index "
            "ROWS BETWEEN UNBOUNDED PRECEDING AND 1 PRECEDING),0) AS global_prefix "
            "FROM listing_rank_gigablocks g JOIN params p ON p.project_id=g.project_id),"
            "selected_giga AS (SELECT g.*,CAST(p.position AS INTEGER)-g.global_prefix AS local_position "
            "FROM giga_rank g CROSS JOIN params p WHERE CAST(p.position AS INTEGER)>=g.global_prefix AND "
            "CAST(p.position AS INTEGER)<g.global_prefix+g.candidate_rows LIMIT 1),"
            "mega_rank AS (SELECT m.project_id,m.space,m.megablock_index,m.candidate_rows,g.global_prefix,g.local_position,"
            "COALESCE(SUM(m.candidate_rows) OVER (PARTITION BY m.space,g.gigablock_index ORDER BY m.megablock_index "
            "ROWS BETWEEN UNBOUNDED PRECEDING AND 1 PRECEDING),0) AS local_prefix "
            "FROM selected_giga g JOIN listing_rank_megablocks m ON m.project_id=g.project_id AND m.space=g.space "
            "AND m.megablock_index>=g.gigablock_index*1024 AND m.megablock_index<(g.gigablock_index+1)*1024),"
            "selected_mega AS (SELECT m.project_id,m.space,m.megablock_index,m.global_prefix+m.local_prefix AS prefix_before,"
            "m.local_position-m.local_prefix AS child_position FROM mega_rank m CROSS JOIN params p "
            "WHERE m.local_position>=m.local_prefix AND m.local_position<m.local_prefix+m.candidate_rows LIMIT 1),"
            "super_rank AS (SELECT s.project_id,s.space,s.megablock_index,s.superblock_index,s.candidate_rows,"
            "m.prefix_before,m.child_position AS local_position,COALESCE(SUM(s.candidate_rows) OVER (PARTITION BY s.space,s.megablock_index "
            "ORDER BY s.superblock_index ROWS BETWEEN UNBOUNDED PRECEDING AND 1 PRECEDING),0) AS local_prefix "
            "FROM selected_mega m JOIN listing_rank_superblocks s ON s.project_id=m.project_id AND s.space=m.space "
            "AND s.megablock_index=m.megablock_index),"
            "selected_super AS (SELECT s.project_id,s.space,s.superblock_index,s.prefix_before+s.local_prefix AS prefix_before,"
            "s.local_position-s.local_prefix AS child_position FROM super_rank s CROSS JOIN params p "
            "WHERE s.local_position>=s.local_prefix AND s.local_position<s.local_prefix+s.candidate_rows LIMIT 1),"
            "block_rank AS (SELECT b.project_id,b.space,b.superblock_index,b.block_index,b.candidate_rows,"
            "s.prefix_before,s.child_position AS local_position,COALESCE(SUM(b.candidate_rows) OVER (PARTITION BY b.space,b.superblock_index "
            "ORDER BY b.block_index ROWS BETWEEN UNBOUNDED PRECEDING AND 1 PRECEDING),0) AS local_prefix "
            "FROM selected_super s JOIN listing_rank_blocks b ON b.project_id=s.project_id AND b.space=s.space "
            "AND b.superblock_index=s.superblock_index),"
            "selected_block AS (SELECT b.project_id,b.space,b.block_index,b.prefix_before+b.local_prefix AS prefix_before,"
            "b.local_position-b.local_prefix AS child_position FROM block_rank b CROSS JOIN params p "
            "WHERE b.local_position>=b.local_prefix AND b.local_position<b.local_prefix+b.candidate_rows LIMIT 1),"
            "scope_rank AS (SELECT c.project_id,c.space,c.scope_start,c.scope_start_key,c.candidate_rows,b.prefix_before,"
            "b.child_position,COALESCE(SUM(c.candidate_rows) OVER (ORDER BY c.scope_start_key "
            "ROWS BETWEEN UNBOUNDED PRECEDING AND 1 PRECEDING),0) AS local_prefix "
            "FROM selected_block b JOIN listing_scope_row_counts c ON c.project_id=b.project_id AND c.space=b.space "
            "AND c.scope_start_key>=printf('%020d',b.block_index*16777216) AND "
            "(b.block_index>=549755813887 OR c.scope_start_key<printf('%020d',(b.block_index+1)*16777216))) "
            "SELECT space,scope_start,CAST(candidate_rows AS TEXT),CAST(prefix_before+local_prefix AS TEXT) "
            "FROM scope_rank WHERE child_position>=local_prefix AND child_position<local_prefix+candidate_rows LIMIT 1;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<ListingCandidateScopeRank>{};
        if (rows->size() != 1U || rows->front().size() != 4U || rows->front()[0].empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "SQLite candidate rank scope has an invalid result shape"));
        const auto start = sqlite_listing_query_detail::parse_unsigned(rows->front()[1], "candidate scope start");
        const auto count = sqlite_listing_query_detail::parse_unsigned(rows->front()[2], "scope candidate count");
        const auto prefix = sqlite_listing_query_detail::parse_unsigned(rows->front()[3], "candidate scope prefix");
        if (!start || !count || !prefix)
            return std::unexpected(!start ? start.error() : !count ? count.error() : prefix.error());
        return std::optional<ListingCandidateScopeRank>{
            ListingCandidateScopeRank{rows->front()[0], *start, *count, *prefix}};
    }

    /// Reads the next non-empty candidate scope using the address-key rank index and a one-row SQL limit.
    [[nodiscard]] core::Result<std::optional<ListingCandidateScopeRank>>
    next_candidate_scope(std::optional<std::string_view> address_space, std::uint64_t scope_start,
                         contracts::ListingQueryDirection direction, bool inclusive) const {
        const bool reverse = direction == contracts::ListingQueryDirection::reverse;
        const auto scope_key = sqlite_listing_query_detail::address_sort_key(scope_start);
        std::vector<std::string> values{project_.value()};
        std::string sql{"SELECT space,scope_start,CAST(candidate_rows AS TEXT) FROM listing_scope_row_counts "
                        "WHERE project_id=? AND candidate_rows>0"};
        if (address_space) {
            if (reverse) {
                sql += " AND (space<? OR (space=? AND scope_start_key";
            } else {
                sql += " AND (space>? OR (space=? AND scope_start_key";
            }
            sql += inclusive ? (reverse ? "<=" : ">=") : (reverse ? "<" : ">");
            sql += "?))";
            values.emplace_back(*address_space);
            values.emplace_back(*address_space);
            values.emplace_back(scope_key);
        }
        sql += reverse ? " ORDER BY space COLLATE BINARY DESC,scope_start_key DESC LIMIT 1;"
                       : " ORDER BY space COLLATE BINARY,scope_start_key LIMIT 1;";
        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<ListingCandidateScopeRank>{};
        if (rows->size() != 1U || rows->front().size() != 3U || rows->front()[0].empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "SQLite candidate scope lookup has an invalid result shape"));
        const auto start = sqlite_listing_query_detail::parse_unsigned(rows->front()[1], "candidate scope start");
        const auto count = sqlite_listing_query_detail::parse_unsigned(rows->front()[2], "scope candidate count");
        if (!start || !count)
            return std::unexpected(!start ? start.error() : count.error());
        return std::optional<ListingCandidateScopeRank>{
            ListingCandidateScopeRank{rows->front()[0], *start, *count, 0U}};
    }

    /// Selects the next active Listing scope by its persistent address index, independent of positional rank state.
    /// @param after_space Last visited address space, or no value to start at the first visible scope.
    /// @param after_scope Last visited scope start; ignored when `after_space` is empty.
    /// @param exact_space Restricts an analysis scan to one address space and its ordered scope keys.
    /// @return The next visible scope in stable address order, or no value after the final scope.
    [[nodiscard]] core::Result<std::optional<ListingStreamScope>>
    next_stream_scope(std::optional<std::string_view> after_space, std::uint64_t after_scope,
                      std::optional<std::string_view> exact_space = std::nullopt) const {
        std::vector<std::string> values{project_.value()};
        std::string sql{
            "SELECT a.space,a.scope_start FROM listing_active_publications AS a INDEXED BY listing_active_scope "
            "JOIN listing_scopes AS s ON s.project_id=a.project_id AND s.space=a.space AND "
            "s.module_id=a.module_id AND s.producer_id=a.producer_id AND s.scope_start=a.scope_start "
            "WHERE a.project_id=? AND s.visible=1"};
        if (exact_space) {
            sql += " AND a.space=?";
            values.emplace_back(*exact_space);
            if (after_space) {
                sql += " AND a.scope_start_key>?";
                values.push_back(sqlite_listing_query_detail::address_sort_key(after_scope));
            }
        } else if (after_space) {
            sql += " AND (a.space COLLATE BINARY>? OR (a.space=? AND a.scope_start_key>?))";
            values.emplace_back(*after_space);
            values.emplace_back(*after_space);
            values.push_back(sqlite_listing_query_detail::address_sort_key(after_scope));
        }
        sql += " ORDER BY a.space COLLATE BINARY,a.scope_start_key COLLATE BINARY LIMIT 1;";
        const auto rows = connection_->query_text_rows(sql, values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->empty())
            return std::optional<ListingStreamScope>{};
        if (rows->size() != 1U || rows->front().size() != 2U || rows->front()[0].empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure, "SQLite Listing stream scope has an invalid result shape"));
        const auto start = sqlite_listing_query_detail::parse_unsigned(rows->front()[1], "stream scope start");
        if (!start)
            return std::unexpected(start.error());
        return std::optional<ListingStreamScope>{ListingStreamScope{rows->front()[0], *start}};
    }

    /// Address-space and scope key shared by base chunks and their sparse instruction overlays.
    using ScopeCacheKey = std::pair<std::string, std::uint64_t>;

    /// Records one active object and its logical candidate ownership from the SQLite manifest.
    struct ChunkMetadata final {
        /// Exact address-space name used to prevent cross-space address aliasing.
        std::string address_space;
        /// Module identity whose bytes and context produced this chunk.
        std::string module_id;
        /// Producer that owns this logical scope.
        std::string producer_id;
        /// Candidate identity represented by this publication.
        std::string candidate_identity;
        /// Aligned inclusive scope start.
        std::uint64_t scope_start{};
        /// Aligned inclusive scope end.
        std::uint64_t scope_end{};
        /// Version of the active logical scope when this publication was committed.
        std::uint64_t scope_version{};
        /// Publication service provenance copied from the durable event.
        std::string provenance;
        /// Immutable object-store reference fields needed for bounded loading.
        objects::ObjectReference object;
        /// Number of candidate boundaries declared by the publication event.
        std::uint32_t entry_count{};
        /// Stable identity of the publishing event's immutable object reference.
        std::string publication_identity;
        /// Event sequence at which this exact candidate became active.
        std::uint64_t publication_sequence{};
    };

    /// Represents one currently active sparse user edit without copying an immutable chunk record.
    struct OverlayRecord final {
        /// Address space and module scope containing the edited candidate.
        std::string address_space;
        std::string module_id;
        /// Candidate start and stable candidate identities used to fence the immutable base publication.
        std::uint64_t address{};
        std::string candidate_id;
        std::string base_producer_id;
        std::string base_candidate_id;
        std::string base_publication_id;
        /// Override event identity, operation, and order among current active edits.
        std::string override_id;
        std::string operation;
        std::uint64_t event_sequence{};
        /// Typed event facts decoded once for bounded candidate resolution.
        std::map<std::string, std::string> payload_fields;
    };

    /// Names one record by indices so sorting a scope requires only a compact boundary index.
    struct RecordReference final {
        /// Index of the loaded object owning the record.
        std::size_t chunk_index{};
        /// Index of the record in its immutable chunk.
        std::size_t record_index{};
        /// Effective user-edited candidate when this reference is replaced or user-authored.
        std::optional<contracts::ListingQueryRecord> effective_record;
    };

    /// Holds one decoded aligned scope group and its deterministic candidate ordering.
    struct CachedGroup final {
        /// Address space shared by every object in the group.
        std::string address_space;
        /// Scope start shared by every object in the group.
        std::uint64_t scope_start{};
        /// Loaded immutable candidate chunks, bounded to one address scope group.
        std::vector<std::pair<ChunkMetadata, listing::InstructionChunk>> chunks;
        /// Small sorted references into `chunks`, avoiding copied Instruction values for skipped rows.
        std::vector<RecordReference> records;
        /// Encoded object bytes represented by the group and charged against the shared cache budget.
        std::uint64_t encoded_byte_length{};
        /// Shared lease for the estimated resident chunk group, retained while this group is pinned or cached.
        CacheBudgetLease resident_budget;
        /// Decoded candidates reused by point and page reads while this immutable group remains in the LRU.
        std::map<std::pair<std::size_t, std::size_t>, core::Instruction> decoded_records;
        /// Conservative retained-byte estimate charged for decoded candidates in this group.
        std::uint64_t decoded_byte_length{};
        /// Shared lease for memoized decoded instructions; it follows the group until its last reader releases it.
        std::optional<CacheBudgetLease> decoded_budget;
        /// True only when the group is retained in `cached_groups_` and may own reusable decoded candidates.
        bool admitted_to_lru{};
    };

    /// Reads active object references for one indexed address scope and validates their compact metadata.
    /// @param address_space Exact address-space identity for the requested scope.
    /// @param scope_start Aligned scope start in that address space.
    /// @param cancellation Cooperative stop request checked for every selected metadata row.
    /// @return At most 64 active object references for the scope, or a cancellation, SQLite, or malformed-row error.
    [[nodiscard]] core::Result<std::vector<ChunkMetadata>>
    load_scope_manifest(std::string_view address_space, std::uint64_t scope_start,
                        std::stop_token cancellation) const {
        const auto scope_key = sqlite_listing_query_detail::address_sort_key(scope_start);
        const std::vector<std::string> values{project_.value(), std::string{address_space}, scope_key};
        const auto rows = connection_->query_text_rows(
            "SELECT s.space,s.module_id,s.producer_id,c.candidate_id,s.scope_start,s.scope_end,s.scope_version,"
            "s.provenance,c.object_id,c.object_namespace,c.object_schema,c.object_byte_length,c.entry_count,"
            "c.publication_id,c.publication_sequence FROM listing_active_publications a "
            "JOIN listing_scopes s ON s.project_id=a.project_id AND s.space=a.space AND s.module_id=a.module_id AND "
            "s.producer_id=a.producer_id AND s.scope_start=a.scope_start "
            "JOIN listing_chunks c ON c.project_id=a.project_id AND c.publication_id=a.publication_id "
            "WHERE a.project_id=? AND a.space=? AND a.scope_start_key=? AND s.visible=1 "
            "ORDER BY s.space COLLATE BINARY,s.scope_start_key COLLATE BINARY,c.candidate_id COLLATE BINARY,"
            "c.publication_sequence,c.publication_id COLLATE BINARY;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        constexpr std::size_t maximum_active_scope_objects{64U};
        if (rows->size() > maximum_active_scope_objects)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "One listing scope has more than 64 active instruction candidate objects"));
        std::vector<ChunkMetadata> parsed;
        parsed.reserve(rows->size());
        for (const auto& row : *rows) {
            if (cancellation.stop_requested())
                return std::unexpected(sqlite_listing_query_detail::cancelled_error());
            if (row.size() != 15U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure, "SQLite scope manifest returned an unexpected row shape"));
            const auto row_start = sqlite_listing_query_detail::parse_unsigned(row[4], "scope start");
            const auto scope_end = sqlite_listing_query_detail::parse_unsigned(row[5], "scope end");
            const auto scope_version = sqlite_listing_query_detail::parse_unsigned(row[6], "scope version");
            const auto object_schema = sqlite_listing_query_detail::parse_unsigned(row[10], "object schema");
            const auto object_length = sqlite_listing_query_detail::parse_unsigned(row[11], "object length");
            const auto entry_count = sqlite_listing_query_detail::parse_unsigned(row[12], "entry count");
            const auto sequence = sqlite_listing_query_detail::parse_unsigned(row[14], "publication sequence");
            if (!row_start || !scope_end || !scope_version || !object_schema || !object_length || !entry_count ||
                !sequence || row[0].empty() || row[1].empty() || row[2].empty() || row[3].empty() || row[7].empty() ||
                row[8].empty() || row[9].empty() || row[13].empty() || *row_start != scope_start ||
                *row_start > *scope_end || *object_schema == 0U ||
                *object_schema > std::numeric_limits<std::uint32_t>::max() || *object_length == 0U ||
                *entry_count > listing::instruction_chunk_maximum_record_count ||
                *entry_count > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "SQLite listing scope metadata is malformed"));
            parsed.push_back(ChunkMetadata{
                row[0], row[1], row[2], row[3], *row_start, *scope_end, *scope_version, row[7],
                objects::ObjectReference{objects::ObjectId{row[8]}, row[9], static_cast<std::uint32_t>(*object_schema),
                                         *object_length},
                static_cast<std::uint32_t>(*entry_count), row[13], *sequence});
        }
        return parsed;
    }

    /// Loads active overlay facts for a single scope and ignores edits based on superseded immutable publications.
    /// @param manifest Active object references for the target scope.
    /// @param cancellation Cooperative stop request checked while decoding overlay events.
    /// @return Success after the one-scope overlay index is cached, or a SQLite/corruption diagnostic.
    [[nodiscard]] core::Result<std::vector<OverlayRecord>>
    load_scope_overlays(const std::vector<ChunkMetadata>& manifest, std::stop_token cancellation) const {
        if (manifest.empty())
            return std::vector<OverlayRecord>{};
        const auto& first = manifest.front();
        const ScopeCacheKey key{first.address_space, first.scope_start};
        const auto last_address = first.scope_start > std::numeric_limits<std::uint64_t>::max() -
                                                       (listing::instruction_chunk_scope_size - 1U)
                                      ? std::numeric_limits<std::uint64_t>::max()
                                      : first.scope_start + listing::instruction_chunk_scope_size - 1U;
        const std::vector<std::string> values{project_.value(), first.address_space,
                                              sqlite_listing_query_detail::address_sort_key(first.scope_start),
                                              sqlite_listing_query_detail::address_sort_key(last_address)};
        const auto rows = connection_->query_text_rows(
            "SELECT space,module_id,address,candidate_id,base_producer_id,base_candidate_id,base_publication_id,"
            "override_id,operation,event_sequence,payload FROM listing_instruction_overlays "
            "WHERE project_id=? AND space=? AND address_key BETWEEN ? AND ? AND active=1 ORDER BY event_sequence;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        std::vector<OverlayRecord> scope_overlays;
        using PublicationKey = std::tuple<std::string, std::string, std::string, std::string, std::string>;
        std::set<PublicationKey> active_publications;
        for (const auto& metadata : manifest)
            active_publications.emplace(metadata.address_space, metadata.module_id, metadata.producer_id,
                                         metadata.candidate_identity, metadata.publication_identity);
        for (const auto& row : *rows) {
            if (cancellation.stop_requested())
                return std::unexpected(sqlite_listing_query_detail::cancelled_error());
            if (row.size() != 11U || row[0].empty() || row[1].empty() || row[3].empty() || row[4].empty() ||
                row[5].empty() || row[6].empty() || row[7].empty() || row[8].empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "SQLite Listing scope overlay row is malformed"));
            const auto address = sqlite_listing_query_detail::parse_unsigned(row[2], "overlay address");
            const auto sequence = sqlite_listing_query_detail::parse_unsigned(row[9], "overlay sequence");
            if (!address || !sequence)
                return std::unexpected(!address ? address.error() : sequence.error());
            if (!active_publications.contains(PublicationKey{row[0], row[1], row[4], row[5], row[6]}))
                continue;
            auto fields = core::events::decode_fields(row[10]);
            scope_overlays.push_back(OverlayRecord{row[0], row[1], *address, row[3], row[4], row[5], row[6], row[7],
                                                   row[8], *sequence, std::move(fields)});
        }
        (void)key;
        return scope_overlays;
    }

    /// Returns an effective candidate's unsigned start without decoding an unchanged chunk record.
    /// @param group Loaded scope containing the candidate reference.
    /// @param reference Candidate index selected from the scope boundary list.
    /// @return Candidate start address from its edited view or compact base record.
    [[nodiscard]] static std::uint64_t record_address(const CachedGroup& group, const RecordReference& reference) {
        if (reference.effective_record)
            return reference.effective_record->instruction.key.address.offset;
        return group.chunks[reference.chunk_index].second.records()[reference.record_index].address_offset;
    }

    /// Returns an effective candidate boundary length while keeping unchanged references compact.
    /// @param group Loaded scope containing the candidate reference.
    /// @param reference Candidate index selected from the scope boundary list.
    /// @return Effective instruction length in bytes.
    [[nodiscard]] static std::uint32_t record_length(const CachedGroup& group, const RecordReference& reference) {
        if (reference.effective_record)
            return static_cast<std::uint32_t>(reference.effective_record->instruction.length);
        return group.chunks[reference.chunk_index].second.records()[reference.record_index].length;
    }

    /// Loads one bounded effective scope and dispatches its compact candidate references to a purpose-specific visitor.
    /// @param address_space Exact address-space identity.
    /// @param scope_start Aligned 16 KiB scope start.
    /// @param visitor Receives the loaded group and one ordered candidate boundary reference at a time.
    /// @param cancellation Cooperative cancellation checked before IO and between candidates.
    /// @param access Cache policy for the bounded scope's immutable objects.
    /// @return Success after the active scope is visited, or a cancellation, storage, or chunk-integrity diagnostic.
    template <class Visitor>
    [[nodiscard]] core::Result<void> visit_scope_candidates(
        std::string_view address_space, std::uint64_t scope_start, Visitor&& visitor,
        std::stop_token cancellation, contracts::QueryAccessPattern access,
        bool* has_publications = nullptr) const {
        std::scoped_lock lock{cache_mutex_};
        if (cancellation.stop_requested())
            return std::unexpected(sqlite_listing_query_detail::cancelled_error());
        auto manifest = load_scope_manifest(address_space, scope_start, cancellation);
        if (!manifest)
            return std::unexpected(manifest.error());
        if (has_publications != nullptr)
            *has_publications = !manifest->empty();
        if (manifest->empty())
            return {};
        const ScopeCacheKey cache_key{std::string{address_space}, scope_start};
        const bool already_cached = cached_groups_.contains(cache_key);
        std::vector<OverlayRecord> scope_overlays;
        if (!already_cached) {
            auto overlays = load_scope_overlays(*manifest, cancellation);
            if (!overlays)
                return std::unexpected(overlays.error());
            scope_overlays = std::move(*overlays);
        }
        auto group = load_group(*manifest, 0U, manifest->size() - 1U, cancellation, access,
                                already_cached ? nullptr : std::addressof(scope_overlays));
        if (!group)
            return std::unexpected(group.error());
        for (const auto& record : (*group)->records) {
            if (cancellation.stop_requested())
                return std::unexpected(sqlite_listing_query_detail::cancelled_error());
            if (auto accepted = std::invoke(visitor, **group, record); !accepted)
                return accepted;
        }
        return {};
    }

    /// Returns the stable candidate identity used for deterministic ordering and overlay lookup.
    /// @param group Loaded scope containing the candidate reference.
    /// @param reference Candidate index selected from the scope boundary list.
    /// @return Candidate identity from the effective record or its immutable chunk record.
    [[nodiscard]] static std::string_view record_candidate_identity(const CachedGroup& group,
                                                                     const RecordReference& reference) {
        if (reference.effective_record)
            return reference.effective_record->candidate_identity;
        const auto& metadata = group.chunks[reference.chunk_index].first;
        const auto& record = group.chunks[reference.chunk_index].second.records()[reference.record_index];
        return record.candidate_identity.empty() ? std::string_view{metadata.candidate_identity}
                                                 : std::string_view{record.candidate_identity};
    }

    /// Returns the publication order that established the current candidate view.
    /// @param group Loaded scope containing the candidate reference.
    /// @param reference Candidate index selected from the scope boundary list.
    /// @return User override sequence for edited rows or original publication sequence for unchanged rows.
    [[nodiscard]] static std::uint64_t record_publication_sequence(const CachedGroup& group,
                                                                    const RecordReference& reference) {
        return reference.effective_record
                   ? reference.effective_record->publication_sequence
                   : group.chunks[reference.chunk_index].first.publication_sequence;
    }

    /// Resolves one overlay event's context fields onto a candidate without retaining duplicate names.
    /// @param fields Complete key/value payload decoded from one overlay event.
    /// @param context Context destination accumulating later overlay values by register name.
    /// @return Success after validating names and unsigned values, or a corruption diagnostic.
    [[nodiscard]] static core::Result<void> apply_context_fields(const std::map<std::string, std::string>& fields,
                                                                  core::ProcessorContext& context) {
        const auto count_field = fields.find("context_count");
        if (count_field == fields.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Instruction context override has no value count"));
        std::uint64_t count{};
        const auto [count_end, count_error] = std::from_chars(count_field->second.data(),
                                                              count_field->second.data() + count_field->second.size(),
                                                              count);
        if (count_error != std::errc{} || count_end != count_field->second.data() + count_field->second.size() ||
            count > 256U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Instruction context override has an invalid value count"));
        for (std::uint64_t index = 0U; index < count; ++index) {
            const auto name = fields.find("context." + std::to_string(index) + ".name");
            const auto value = fields.find("context." + std::to_string(index) + ".value");
            std::uint64_t parsed{};
            if (name == fields.end() || name->second.empty() || name->second.size() > 256U || value == fields.end())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Instruction context override has an incomplete value"));
            const auto [value_end, value_error] = std::from_chars(value->second.data(),
                                                                  value->second.data() + value->second.size(), parsed);
            if (value_error != std::errc{} || value_end != value->second.data() + value->second.size())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Instruction context override has a non-numeric value"));
            const auto existing = std::ranges::find(context.values, name->second, &std::pair<std::string, std::uint64_t>::first);
            if (existing == context.values.end())
                context.values.emplace_back(name->second, parsed);
            else
                existing->second = parsed;
        }
        std::ranges::sort(context.values, {}, &std::pair<std::string, std::uint64_t>::first);
        return {};
    }

    /// Replays active sparse edits over one instruction and inserts or removes its effective reference.
    /// @param group Scope data whose compact base references and chunk objects are already verified.
    /// @param base_reference Immutable reference identifying the instruction's originating chunk record.
    /// @param operations Ordered active operations for the one base identity.
    /// @param base_candidate_id Immutable identity of the sole instruction publication.
    /// @return Success after updating or removing the instruction, or a corruption/decode diagnostic.
    [[nodiscard]] core::Result<void> apply_instruction_overlays(CachedGroup& group,
                                                                 const RecordReference& base_reference,
                                                                 const std::vector<OverlayRecord>& operations,
                                                                 std::string_view base_candidate_id) const {
        auto base_record = decode_record(group, base_reference);
        if (!base_record)
            return std::unexpected(base_record.error());
        contracts::ListingQueryRecord effective = std::move(*base_record);
        effective.base_candidate_identity = std::string{base_candidate_id};
        effective.base_publication_identity = effective.publication_identity;
        effective.base_producer_identity = effective.producer_id;
        bool visible = true;
        for (const auto& operation : operations) {
            const auto field = [&](std::string_view name) -> std::string_view {
                const auto found = operation.payload_fields.find(std::string{name});
                return found == operation.payload_fields.end() ? std::string_view{} : found->second;
            };
            if (operation.operation == "replace") {
                auto replacement = listing::decode_listing_snapshot(field("instruction"), "user");
                if (!replacement || replacement->key.address.space.name() != operation.address_space ||
                    replacement->key.address.offset != operation.address ||
                    operation.candidate_id != base_candidate_id || replacement->length == 0U ||
                    replacement->bytes.size() != replacement->length)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Sparse instruction replacement disagrees with its address"));
                effective.instruction = std::move(*replacement);
                effective.publication_sequence = operation.event_sequence;
                effective.override_identity = operation.override_id;
                visible = true;
            } else if (operation.operation == "undefine") {
                visible = false;
                effective.override_identity = operation.override_id;
            } else if (operation.operation == "set_mask") {
                auto mask = sqlite_listing_query_detail::decode_hex(field("instruction_mask"));
                if (!mask || mask->size() != effective.instruction.length)
                    return std::unexpected(!mask ? mask.error()
                                                 : core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                     "Instruction mask override disagrees with its boundary"));
                effective.instruction.instruction_mask = std::move(*mask);
                effective.publication_sequence = operation.event_sequence;
                effective.override_identity = operation.override_id;
            } else if (operation.operation == "set_context") {
                if (const auto applied = apply_context_fields(operation.payload_fields, effective.processor_context);
                    !applied)
                    return applied;
                effective.publication_sequence = operation.event_sequence;
                effective.override_identity = operation.override_id;
            } else {
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Sparse instruction overlay has an unknown operation"));
            }
        }
        const auto existing = std::ranges::find_if(group.records, [&](const RecordReference& reference) {
            return !reference.effective_record && record_address(group, reference) == operation_address(operations) &&
                   record_candidate_identity(group, reference) == base_candidate_id &&
                   group.chunks[reference.chunk_index].first.publication_identity == effective.base_publication_identity;
        });
        if (existing == group.records.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Sparse instruction overlay refers to a missing base instruction"));
        if (visible)
            existing->effective_record = std::move(effective);
        else
            group.records.erase(existing);
        return {};
    }

    /// Returns the common address of an already grouped candidate overlay operation sequence.
    /// @param operations Ordered overlay events for one candidate at one exact address.
    /// @return Candidate start address, or zero for an invalid empty operation sequence.
    [[nodiscard]] static std::uint64_t operation_address(const std::vector<OverlayRecord>& operations) {
        return operations.empty() ? 0U : operations.front().address;
    }

    /// Applies all sparse edits associated with one loaded scope to its verified immutable instructions.
    /// @param group Decoded scope group whose original boundary references are already indexed.
    /// @return Success after replacements and deletions are materialized, or a corrupt-state error.
    [[nodiscard]] core::Result<void> apply_scope_overlays(
        CachedGroup& group, std::span<const OverlayRecord> scope_records) const {
        if (scope_records.empty())
            return {};
        using BaseKey = std::tuple<std::string, std::string, std::uint64_t, std::string, std::string, std::string>;
        std::map<BaseKey, std::vector<OverlayRecord>> grouped;
        for (const auto& operation : scope_records) {
            grouped[BaseKey{operation.address_space, operation.module_id, operation.address,
                            operation.base_producer_id, operation.base_candidate_id,
                            operation.base_publication_id}]
                .push_back(operation);
        }
        std::map<BaseKey, RecordReference> immutable_references;
        for (const auto& [base_key, operations] : grouped) {
            if (std::ranges::any_of(operations, [&](const OverlayRecord& operation) {
                    return operation.candidate_id != std::get<4>(base_key);
                }))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Instruction overlay changed its immutable publication identity"));
            const auto& address_space = std::get<0>(base_key);
            const auto& module_id = std::get<1>(base_key);
            const auto address = std::get<2>(base_key);
            const auto& producer_id = std::get<3>(base_key);
            const auto& base_candidate_id = std::get<4>(base_key);
            const auto& publication_id = std::get<5>(base_key);
            const auto base_reference = std::ranges::find_if(group.records, [&](const RecordReference& reference) {
                const auto& metadata = group.chunks[reference.chunk_index].first;
                return !reference.effective_record && metadata.address_space == address_space &&
                       metadata.module_id == module_id && metadata.producer_id == producer_id &&
                       metadata.publication_identity == publication_id &&
                       record_address(group, reference) == address &&
                       record_candidate_identity(group, reference) == base_candidate_id;
            });
            if (base_reference == group.records.end())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Active instruction overlay has no matching candidate in its base publication"));
            immutable_references.emplace(base_key, *base_reference);
        }
        for (const auto& [base_key, operations] : grouped) {
            const auto& base_candidate_id = std::get<4>(base_key);
            const auto& immutable_reference = immutable_references.at(base_key);
            if (const auto applied = apply_instruction_overlays(group, immutable_reference, operations,
                                                                 base_candidate_id);
                !applied)
                return applied;
        }
        return {};
    }

    /// Loads and indexes one active scope group, reusing cached immutable data across nearby queries.
    /// @param manifest Ordered active chunk metadata from the pinned snapshot.
    /// @param begin First forward manifest row in the scope group.
    /// @param end Last forward manifest row in the scope group.
    /// @param cancellation Cooperative stop request checked before each object and record indexing pass.
    /// @param access Interactive reads may populate the local LRU; bounded and sequential scans keep transient data.
    /// @return Shared decoded scope data, or a cancellation, storage, validation, or decode error.
    [[nodiscard]] core::Result<std::shared_ptr<CachedGroup>>
    load_group(const std::vector<ChunkMetadata>& manifest, std::size_t begin, std::size_t end,
               std::stop_token cancellation,
               contracts::QueryAccessPattern access = contracts::QueryAccessPattern::interactive,
               const std::vector<OverlayRecord>* scope_overlay_records = nullptr) const {
        const auto& first = manifest[begin];
        const ScopeCacheKey cache_key{first.address_space, first.scope_start};
        if (const auto cached = cached_groups_.find(cache_key); cached != cached_groups_.end()) {
            // Bulk traversal may reuse a hot group but must not make scan-only data look recently interactive.
            if (access == contracts::QueryAccessPattern::interactive) {
                const auto recent = std::ranges::find(recent_scope_keys_, cache_key);
                if (recent != recent_scope_keys_.end())
                    recent_scope_keys_.erase(recent);
                recent_scope_keys_.push_front(cache_key);
            }
            return cached->second;
        }
        telemetry::Span load_span{"storage.sqlite_listing_query.group_load", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "storage"};
        load_span.attribute("recode.listing.scope_start", static_cast<std::int64_t>(first.scope_start));
        load_span.attribute("recode.listing.scope_candidate_chunk_count",
                            static_cast<std::int64_t>(end - begin + 1U));
        std::vector<OverlayRecord> local_overlay_records;
        if (scope_overlay_records == nullptr) {
            auto selected_overlays = load_scope_overlays(manifest, cancellation);
            if (!selected_overlays)
                return std::unexpected(selected_overlays.error());
            local_overlay_records = std::move(*selected_overlays);
            scope_overlay_records = &local_overlay_records;
        }
        CachedGroup replacement;
        replacement.address_space = first.address_space;
        replacement.scope_start = first.scope_start;
        std::uint64_t total_bytes{};
        std::uint64_t estimated_resident_bytes{sizeof(CachedGroup)};
        std::uint64_t record_count{};
        constexpr std::size_t maximum_chunks_in_one_scope{64U};
        constexpr std::uint64_t maximum_scope_cache_bytes{256ULL * 1024ULL * 1024ULL};
        constexpr std::uint64_t resident_bytes_per_encoded_byte{4U};
        constexpr std::uint64_t estimated_bytes_per_record_reference{sizeof(RecordReference) + 96U};
        if (end - begin + 1U > maximum_chunks_in_one_scope)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "One listing scope contains too many simultaneously active candidate objects",
                "Reduce competing candidates for this scope before querying its listing."));
        for (auto index = begin; index <= end; ++index) {
            const auto& metadata = manifest[index];
            if (metadata.object.byte_length > maximum_scope_cache_bytes - total_bytes)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Active candidate objects for one scope exceed the bounded listing cache",
                    "Reduce competing candidates or split the listing scope before querying it."));
            total_bytes += metadata.object.byte_length;
            if (metadata.entry_count > std::numeric_limits<std::uint64_t>::max() - record_count)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Listing scope record count exceeds cache accounting limits"));
            record_count += metadata.entry_count;
            if (metadata.object.byte_length >
                (std::numeric_limits<std::uint64_t>::max() - estimated_resident_bytes) /
                    resident_bytes_per_encoded_byte)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Listing scope size exceeds cache accounting limits"));
            estimated_resident_bytes += metadata.object.byte_length * resident_bytes_per_encoded_byte;
        }
        load_span.attribute("recode.listing.scope_encoded_bytes", static_cast<std::int64_t>(std::min<std::uint64_t>(
                                total_bytes, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        load_span.attribute("recode.listing.scope_candidate_record_count",
                            static_cast<std::int64_t>(std::min<std::uint64_t>(
                                record_count, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        load_span.attribute("recode.listing.scope_estimated_resident_bytes",
                            static_cast<std::int64_t>(std::min<std::uint64_t>(
                                estimated_resident_bytes,
                                static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        if (record_count >
            (std::numeric_limits<std::uint64_t>::max() - estimated_resident_bytes) /
                estimated_bytes_per_record_reference)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Listing scope index exceeds cache accounting limits"));
        estimated_resident_bytes += record_count * estimated_bytes_per_record_reference;
        constexpr std::size_t maximum_cached_scope_groups{64U};
        constexpr std::uint64_t maximum_cached_scope_bytes{64ULL * 1024ULL * 1024ULL};
        const bool eligible_for_local_cache = total_bytes <= maximum_cached_scope_bytes;
        const auto cache_access =
            access == contracts::QueryAccessPattern::sequential_scan
                ? CacheAccessPattern::sequential_scan
                : access == contracts::QueryAccessPattern::bounded_transient
                      ? CacheAccessPattern::bounded_transient
                      : CacheAccessPattern::interactive;
        bool retain_interactive_cache = cache_access == CacheAccessPattern::interactive;
        // Interactive reads evict their own cold scopes and make one immediate retry; waiting for another reader to
        // release a lease would serialize independent decompiler workers. Sequential scans retain their cancellation-
        // aware retry window because their results are required to complete a bulk materialization.
        constexpr std::size_t maximum_interactive_cache_admission_retries{1U};
        constexpr std::size_t maximum_sequential_cache_admission_retries{400U};
        constexpr auto cache_admission_retry_delay = std::chrono::milliseconds{5};
        const auto maximum_cache_admission_retries =
            access == contracts::QueryAccessPattern::sequential_scan
                ? maximum_sequential_cache_admission_retries
                : maximum_interactive_cache_admission_retries;
        const auto retry_started = std::chrono::steady_clock::now();
        std::size_t cache_admission_retry_count{};
        const auto evict_cold_local_groups = [&] {
            while (!recent_scope_keys_.empty()) {
                // This query may release only its own LRU leases; another pinned revision owns its cache independently.
                const auto evicted_key = std::move(recent_scope_keys_.back());
                recent_scope_keys_.pop_back();
                const auto evicted = cached_groups_.find(evicted_key);
                if (evicted == cached_groups_.end())
                    continue;
                cached_scope_bytes_ -= evicted->second->encoded_byte_length;
                cached_decoded_bytes_ -= evicted->second->decoded_byte_length;
                cached_groups_.erase(evicted);
            }
        };
        auto resident_budget = cache_budget_->try_reserve(
            CacheCategory::listing_chunks, CacheFootprint{estimated_resident_bytes, 0U, 0U},
            cache_access);
        const auto limits = cache_budget_->limits();
        const auto listing_category_index = static_cast<std::size_t>(CacheCategory::listing_chunks);
        const auto reserved_bytes =
            access == contracts::QueryAccessPattern::sequential_scan
                ? limits.interactive_reserve_bytes
                : access == contracts::QueryAccessPattern::interactive
                      ? limits.bounded_transient_reserve_bytes
                      : std::uint64_t{};
        const bool can_fit_when_other_leases_release =
            estimated_resident_bytes <= limits.category_limits[listing_category_index].resident_bytes &&
            reserved_bytes <= limits.total_resident_bytes &&
            estimated_resident_bytes <= limits.total_resident_bytes - reserved_bytes;
        // Decompiler workers and interactive Listing pages share one process budget. If another revision briefly
        // owns the available leases, wait for that bounded work to release them instead of converting contention
        // into an apparently successful but instruction-empty compatibility snapshot.
        while (!resident_budget && can_fit_when_other_leases_release &&
               cache_admission_retry_count < maximum_cache_admission_retries && !cancellation.stop_requested()) {
            if (access != contracts::QueryAccessPattern::interactive || eligible_for_local_cache)
                evict_cold_local_groups();
            if (cache_admission_retry_count != 0U)
                std::this_thread::sleep_for(cache_admission_retry_delay);
            if (cancellation.stop_requested())
                break;
            ++cache_admission_retry_count;
            resident_budget = cache_budget_->try_reserve(
                CacheCategory::listing_chunks, CacheFootprint{estimated_resident_bytes, 0U, 0U}, cache_access);
        }
        std::size_t transient_fallback_attempt_count{};
        if (!resident_budget && access == contracts::QueryAccessPattern::interactive && !cancellation.stop_requested()) {
            // Keep a requested page usable when retained caches occupy the interactive share. One bounded scope can
            // borrow the reserved transient share, then its lease is released with the query instead of entering the
            // LRU; the rendered RPC page still owns only its bounded response rows.
            constexpr std::size_t maximum_transient_fallback_attempts{1U};
            const auto& listing_limit = limits.category_limits[listing_category_index];
            const bool transient_request_can_fit =
                estimated_resident_bytes <= listing_limit.resident_bytes &&
                estimated_resident_bytes <= limits.total_resident_bytes;
            while (transient_request_can_fit && !resident_budget &&
                   transient_fallback_attempt_count < maximum_transient_fallback_attempts &&
                   !cancellation.stop_requested()) {
                ++transient_fallback_attempt_count;
                resident_budget = cache_budget_->try_reserve(
                    CacheCategory::listing_chunks, CacheFootprint{estimated_resident_bytes, 0U, 0U},
                    CacheAccessPattern::bounded_transient);
                break;
            }
            if (resident_budget) {
                retain_interactive_cache = false;
                telemetry::log(
                    telemetry::Severity::info, "storage",
                    "Listing scope used bounded transient capacity under retained-cache pressure",
                    std::array{telemetry::Field{"recode.cache.category", std::string{"listing_chunks"}},
                               telemetry::Field{"recode.cache.access_pattern", std::string{"bounded_transient"}},
                               telemetry::Field{"recode.cache.requested_resident_bytes",
                                                static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                    estimated_resident_bytes,
                                                    static_cast<std::uint64_t>(
                                                        std::numeric_limits<std::int64_t>::max())))},
                               telemetry::Field{"recode.cache.admission_retry_count",
                                                static_cast<std::int64_t>(cache_admission_retry_count +
                                                                          transient_fallback_attempt_count)}});
            }
        }
        if (!resident_budget && cancellation.stop_requested())
            return std::unexpected(sqlite_listing_query_detail::cancelled_error());
        const auto admission_wait = std::chrono::steady_clock::now() - retry_started;
        const auto admission_wait_ms = static_cast<std::int64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(admission_wait).count());
        load_span.attribute("recode.listing.scope_cache_admission_retry_count",
                            static_cast<std::int64_t>(cache_admission_retry_count));
        load_span.attribute("recode.listing.scope_transient_fallback_attempt_count",
                            static_cast<std::int64_t>(transient_fallback_attempt_count));
        load_span.attribute("recode.listing.scope_cache_admission_wait_ms", admission_wait_ms);
        if (resident_budget && cache_admission_retry_count != 0U && retain_interactive_cache)
            telemetry::log(telemetry::Severity::debug, "storage",
                           "Listing scope admitted after shared cache pressure cleared",
                           std::array{telemetry::Field{"recode.cache.category", std::string{"listing_chunks"}},
                                      telemetry::Field{"recode.cache.access_pattern",
                                                       std::string{access == contracts::QueryAccessPattern::sequential_scan
                                                                       ? "sequential_scan"
                                                                       : access == contracts::QueryAccessPattern::bounded_transient
                                                                             ? "bounded_transient"
                                                                             : "interactive"}},
                                      telemetry::Field{"recode.cache.admission_retry_count",
                                                       static_cast<std::int64_t>(cache_admission_retry_count)},
                                      telemetry::Field{"recode.cache.admission_wait_ms", admission_wait_ms}});
        if (!resident_budget) {
            // Returning a pressure diagnostic is safer than decoding an unaccounted scope beyond the shared cap.
            const auto reported_bytes = std::min<std::uint64_t>(
                estimated_resident_bytes, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()));
            const auto cache_usage = cache_budget_->snapshot();
            const auto& listing_usage = cache_usage.by_category[listing_category_index];
            const auto& listing_limit = limits.category_limits[listing_category_index];
            telemetry::log(
                telemetry::Severity::warning, "storage", "Listing scope admission exceeded the shared cache budget",
                std::array{telemetry::Field{"recode.cache.category", std::string{"listing_chunks"}},
                           telemetry::Field{"recode.cache.requested_resident_bytes",
                                            static_cast<std::int64_t>(reported_bytes)},
                           telemetry::Field{"recode.cache.admission_retry_count",
                                            static_cast<std::int64_t>(cache_admission_retry_count)},
                           telemetry::Field{"recode.cache.admission_wait_ms", admission_wait_ms},
                           telemetry::Field{"recode.cache.access_pattern",
                                            std::string{access == contracts::QueryAccessPattern::sequential_scan
                                                            ? "sequential_scan"
                                                            : access == contracts::QueryAccessPattern::bounded_transient
                                                                  ? "bounded_transient"
                                                                  : "interactive"}}});
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                std::format("The shared runtime cache budget cannot admit this listing scope (requested {} resident "
                            "bytes; listing chunks reserve {}/{} bytes; process reserve {}/{} bytes)",
                            estimated_resident_bytes, listing_usage.resident_bytes, listing_limit.resident_bytes,
                            cache_usage.total.resident_bytes, limits.total_resident_bytes),
                "Finish or cancel other large reads, reduce concurrent project activity, or retry a smaller listing page."));
        }
        replacement.resident_budget = std::move(*resident_budget);
        if (eligible_for_local_cache && retain_interactive_cache) {
            // Keep this reader's encoded-byte and group-count caps independent from the shared process budget.
            while (!recent_scope_keys_.empty() &&
                   (cached_groups_.size() >= maximum_cached_scope_groups ||
                    cached_scope_bytes_ > maximum_cached_scope_bytes - total_bytes)) {
                const auto evicted_key = std::move(recent_scope_keys_.back());
                recent_scope_keys_.pop_back();
                const auto evicted = cached_groups_.find(evicted_key);
                if (evicted != cached_groups_.end()) {
                    cached_scope_bytes_ -= evicted->second->encoded_byte_length;
                    cached_decoded_bytes_ -= evicted->second->decoded_byte_length;
                    cached_groups_.erase(evicted);
                }
            }
        }
        replacement.chunks.reserve(end - begin + 1U);
        for (auto index = begin; index <= end; ++index) {
            if (cancellation.stop_requested())
                return std::unexpected(sqlite_listing_query_detail::cancelled_error());
            const auto& metadata = manifest[index];
            // Full-range reads verify the SHA-256 while decoding each checksummed segment, avoiding a second disk pass.
            const auto bytes = object_store_->read_range(metadata.object, 0U, metadata.object.byte_length);
            if (!bytes)
                return std::unexpected(bytes.error());
            const auto byte_span = std::span{reinterpret_cast<const std::byte*>(bytes->data()), bytes->size()};
            auto chunk = listing::InstructionChunk::deserialize(byte_span);
            if (!chunk)
                return std::unexpected(chunk.error());
            const auto& header = chunk->header();
            if (header.address_space.name() != metadata.address_space || header.module_id != metadata.module_id ||
                header.producer_id != metadata.producer_id || header.candidate_identity != metadata.candidate_identity ||
                header.scope_start != metadata.scope_start || header.scope_end_inclusive != metadata.scope_end ||
                chunk->records().size() != metadata.entry_count)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "SQLite listing object disagrees with its active manifest row"));
            // Deserialization has already checked every record's wire invariants. Rebuilding the legacy JSON snapshot
            // for every record here would eagerly allocate an Instruction-sized payload during a bounded lookup;
            // defer that compatibility conversion until a caller actually selects the record.
            for (std::size_t record_index = 0U; record_index < chunk->records().size(); ++record_index) {
                replacement.records.push_back(RecordReference{
                    replacement.chunks.size(), record_index});
            }
            replacement.chunks.emplace_back(metadata, std::move(*chunk));
        }
        const auto record_less = [&](const RecordReference& left, const RecordReference& right) {
            return record_address(replacement, left) < record_address(replacement, right);
        };
        // Sparse overlays locate their immutable base publication by identity and address, not vector position.
        // Defer the one required address-order pass until overlays are applied.
        const auto overlays_applied = apply_scope_overlays(replacement, *scope_overlay_records);
        if (!overlays_applied)
            return std::unexpected(overlays_applied.error());
        const auto sort_started = std::chrono::steady_clock::now();
        const bool sort_needed = !std::ranges::is_sorted(replacement.records, record_less);
        if (sort_needed)
            std::ranges::sort(replacement.records, record_less);
        const auto sort_elapsed = std::chrono::steady_clock::now() - sort_started;
        load_span.attribute("recode.listing.scope_ordering_required", sort_needed);
        load_span.attribute("recode.listing.scope_ordering_elapsed_us",
                            static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
                                                          sort_elapsed)
                                                          .count()));
        for (auto current = replacement.records.begin(); current != replacement.records.end();) {
            const auto next = std::next(current);
            if (next == replacement.records.end())
                break;
            if (record_address(replacement, *current) == record_address(replacement, *next))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "The active Listing contains more than one instruction at the same address"));
            current = next;
        }
        replacement.encoded_byte_length = total_bytes;
        auto loaded_group = std::make_shared<CachedGroup>(std::move(replacement));
        if (eligible_for_local_cache && retain_interactive_cache) {
            recent_scope_keys_.push_front(cache_key);
            cached_scope_bytes_ += loaded_group->encoded_byte_length;
            loaded_group->admitted_to_lru = true;
            cached_groups_.emplace(cache_key, loaded_group);
        }
        load_span.result("scope_loaded");
        return loaded_group;
    }

    /// Reads the effective flow, honoring applied edits before inspecting the immutable base record.
    [[nodiscard]] core::Result<contracts::ListingInstructionFlowFact>
    read_instruction_flow(CachedGroup& group, const RecordReference& reference, std::size_t& full_decode_count) const {
        const auto from_instruction = [](const core::Instruction& instruction)
            -> core::Result<contracts::ListingInstructionFlowFact> {
            if (instruction.length == 0U || instruction.length > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Listing flow contains an invalid instruction length"));
            return contracts::ListingInstructionFlowFact{
                instruction.key.address.offset, static_cast<std::uint32_t>(instruction.length),
                instruction.flow.kind, instruction.flow.has_fallthrough};
        };
        if (reference.effective_record)
            return from_instruction(reference.effective_record->instruction);
        const auto& [metadata, chunk] = group.chunks[reference.chunk_index];
        const auto& record = chunk.records()[reference.record_index];
        if (metadata.address_space == "ram") {
            const auto payload = listing::listing_snapshot_payload(record);
            if (!payload)
                return std::unexpected(payload.error());
            if (auto fact = sqlite_listing_query_detail::read_ram_flow_fact(*payload, record.address_offset,
                                                                          record.length))
                return *fact;
        }
        ++full_decode_count;
        auto decoded = decode_record(group, reference, contracts::QueryAccessPattern::sequential_scan);
        if (!decoded)
            return std::unexpected(decoded.error());
        return from_instruction(decoded->instruction);
    }

    /// Decodes or reuses one candidate's compatibility value from its already verified chunk record.
    /// @param group Cached immutable objects and record index for the candidate.
    /// @param reference Small index selecting a chunk and its canonical record.
    /// @param access Non-interactive scans decode without memoizing results in the interactive LRU.
    /// @return Candidate value annotated with scope and publication identity, or a record-decode diagnostic.
    /// @post Repeated reads reuse decoded values while the owning scope remains within the byte-bounded LRU.
    [[nodiscard]] core::Result<contracts::ListingQueryRecord>
    decode_record(CachedGroup& group, const RecordReference& reference,
                  contracts::QueryAccessPattern access = contracts::QueryAccessPattern::interactive) const {
        if (reference.effective_record)
            return *reference.effective_record;
        const auto& [metadata, chunk] = group.chunks[reference.chunk_index];
        const auto& record = chunk.records()[reference.record_index];
        const auto cache_key = std::pair{reference.chunk_index, reference.record_index};
        core::Instruction instruction;
        const auto cached = group.decoded_records.find(cache_key);
        if (cached != group.decoded_records.end()) {
            instruction = cached->second;
        } else {
            const auto payload = listing::listing_snapshot_payload(record);
            if (!payload)
                return std::unexpected(payload.error());
            auto decoded = listing::decode_listing_snapshot(*payload, record.provenance);
            if (!decoded)
                return std::unexpected(decoded.error());
            if (decoded->key.address.space.name() != metadata.address_space ||
                decoded->key.address.offset != record.address_offset || decoded->length != record.length)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Listing candidate payload disagrees with its stored boundary"));
            instruction = std::move(*decoded);
            constexpr std::uint64_t maximum_decoded_cache_bytes{16ULL * 1024ULL * 1024ULL};
            // Charge a conservative multiple of the serialized payload plus a node allowance for domain vectors and
            // map bookkeeping; this keeps decoded reuse bounded independently from compressed object bytes.
            const auto payload_bytes = static_cast<std::uint64_t>(payload->size());
            const auto maximum_payload_before_overflow =
                (std::numeric_limits<std::uint64_t>::max() - sizeof(core::Instruction) - 256U) / 4U;
            const auto estimated_bytes = payload_bytes > maximum_payload_before_overflow
                                             ? std::numeric_limits<std::uint64_t>::max()
                                             : payload_bytes * 4U + sizeof(core::Instruction) + 256U;
            if (access == contracts::QueryAccessPattern::interactive && group.admitted_to_lru &&
                estimated_bytes <= maximum_decoded_cache_bytes &&
                cached_decoded_bytes_ <= maximum_decoded_cache_bytes - estimated_bytes) {
                bool reserved{};
                if (group.decoded_budget) {
                    reserved = group.decoded_budget->grow(CacheFootprint{estimated_bytes, 0U, 0U},
                                                          CacheAccessPattern::interactive);
                } else if (auto lease = cache_budget_->try_reserve(
                               CacheCategory::decoded_instructions, CacheFootprint{estimated_bytes, 0U, 0U},
                               CacheAccessPattern::interactive)) {
                    group.decoded_budget.emplace(std::move(*lease));
                    reserved = true;
                }
                if (reserved) {
                    group.decoded_records.emplace(cache_key, instruction);
                    group.decoded_byte_length += estimated_bytes;
                    cached_decoded_bytes_ += estimated_bytes;
                }
            }
        }
        contracts::ListingQueryRecord result{std::move(instruction), metadata.module_id, metadata.producer_id,
                                             record.candidate_identity.empty() ? metadata.candidate_identity
                                                                               : record.candidate_identity,
                                             metadata.publication_identity, metadata.publication_sequence};
        result.base_candidate_identity = result.candidate_identity;
        result.base_publication_identity = metadata.publication_identity;
        result.base_producer_identity = metadata.producer_id;
        return result;
    }

    /// SQLite read transaction whose snapshot keeps scope visibility stable across a pagination sequence.
    std::shared_ptr<SqliteConnection> connection_;
    /// Immutable object source whose lifetime matches this project query snapshot.
    std::shared_ptr<objects::ObjectStore> object_store_;
    /// Project identity used in every manifest lookup.
    core::ProjectId project_;
    /// Software-model checkpoint captured when this reader was opened.
    core::Revision revision_;
    /// Process-shared budget that prevents concurrent readers from multiplying their local LRU limits.
    std::shared_ptr<CacheBudgetManager> cache_budget_;
    /// Mutex protecting the pinned SQLite connection, manifest, and bounded scope-cache recency index.
    mutable std::mutex cache_mutex_;
    /// Recent scope keys, newest first, for bounded least-recently-used eviction.
    mutable std::list<ScopeCacheKey> recent_scope_keys_;
    /// Immutable decoded groups retained up to the fixed encoded-byte and scope-count bounds.
    mutable std::map<ScopeCacheKey, std::shared_ptr<CachedGroup>> cached_groups_;
    /// Sum of encoded chunk bytes represented by entries in `cached_groups_`.
    mutable std::uint64_t cached_scope_bytes_{};
    /// Conservative bytes charged for decoded candidates retained alongside LRU groups.
    mutable std::uint64_t cached_decoded_bytes_{};
};

} // namespace recode::runtime::storage
