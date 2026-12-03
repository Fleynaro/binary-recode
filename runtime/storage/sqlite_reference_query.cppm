// Module purpose: This module reads the unified SQLite reference projection in both address directions and in bounded
// batches. It keeps reference payloads on disk between queries while giving Listing and analyzers typed, revision-aware
// copies only for the rows they requested. Incoming Listing previews probe at most nine indexed rows per destination,
// leaving exact high-fan-in counts to the on-demand XREF detail RPC.
export module recode.runtime.storage.sqlite_reference_query;

import std;
import recode.core;
import recode.observability.telemetry;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.reference_projection;

namespace recode::runtime::storage::reference_query_detail {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;

/// Names every persisted reference payload column in the order consumed by `decode_reference`.
[[nodiscard]] constexpr std::string_view reference_columns() noexcept {
    return "r.entity_id,source_space.name AS source_space,r.source_address AS source_address,"
           "target_space.name AS target_space,r.target_address AS target_address,r.target_entity,r.operand_index,r.kind,"
           "r.origin,r.location_kind,r.offset_present,r.reference_offset,r.shift_present,r.reference_shift,"
           "r.location_name,r.primary_reference,r.source_reference,r.flow_override_present,r.flow_override_space,"
           "r.flow_override_address,r.flow_override_kind,r.flow_override_target_present,r.flow_override_target_space,"
           "r.flow_override_target_address,r.stack_offset,r.external,r.entry_point,r.access,r.provenance";
}

/// Names the decoded reference columns projected by a batch CTE after address-space joins are complete.
[[nodiscard]] constexpr std::string_view reference_row_column_names() noexcept {
    return "entity_id,source_space,source_address,target_space,target_address,target_entity,operand_index,kind,"
           "origin,location_kind,offset_present,reference_offset,shift_present,reference_shift,location_name,"
           "primary_reference,source_reference,flow_override_present,flow_override_space,flow_override_address,"
           "flow_override_kind,flow_override_target_present,flow_override_target_space,"
           "flow_override_target_address,stack_offset,external,entry_point,access,provenance";
}

/// Parses one bounded unsigned decimal field from SQLite without accepting signs or trailing characters.
/// @param value Text copied from one SQLite result column.
/// @param field Stable field name used in the corruption diagnostic.
/// @return Exact unsigned value, or an event-corruption error for malformed text.
[[nodiscard]] core::Result<std::uint64_t> parse_unsigned(std::string_view value, std::string_view field) {
    std::uint64_t parsed{};
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), parsed);
    if (value.empty() || error != std::errc{} || end != value.data() + value.size())
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "SQLite reference row has an invalid " + std::string{field}));
    return parsed;
}

/// Parses one bounded signed decimal field from SQLite without accepting trailing characters.
/// @param value Text copied from one SQLite result column.
/// @param field Stable field name used in the corruption diagnostic.
/// @return Exact signed value, or an event-corruption error for malformed text.
[[nodiscard]] core::Result<std::int64_t> parse_signed(std::string_view value, std::string_view field) {
    std::int64_t parsed{};
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), parsed);
    if (value.empty() || error != std::errc{} || end != value.data() + value.size())
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "SQLite reference row has an invalid " + std::string{field}));
    return parsed;
}

/// Parses a required SQLite boolean stored as the canonical `0` or `1` token.
/// @param value Text copied from one SQLite result column.
/// @param field Stable field name used in the corruption diagnostic.
/// @return Boolean value, or an event-corruption error for a noncanonical token.
[[nodiscard]] core::Result<bool> parse_boolean(std::string_view value, std::string_view field) {
    if (value == "0")
        return false;
    if (value == "1")
        return true;
    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                             "SQLite reference row has an invalid " + std::string{field}));
}

/// Decodes a stored reference kind from the canonical integer format or an older readable enum token.
/// @param value Kind column copied from the materialized reference row.
/// @return Typed relationship kind, or an event-corruption error for an unknown value.
[[nodiscard]] core::Result<core::ReferenceKind> parse_reference_kind(std::string_view value) {
    const auto numeric = parse_unsigned(value, "kind");
    if (numeric) {
        if (*numeric <= std::to_underlying(core::ReferenceKind::data_indirect))
            return static_cast<core::ReferenceKind>(*numeric);
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::event_corrupt, "SQLite reference row has an unknown kind value"));
    }
    for (std::uint64_t index = 0U; index <= std::to_underlying(core::ReferenceKind::data_indirect); ++index) {
        const auto kind = static_cast<core::ReferenceKind>(index);
        if (value == core::reference_kind_name(kind))
            return kind;
    }
    return std::unexpected(
        core::Error::make(core::DiagnosticCode::event_corrupt, "SQLite reference row has an unknown kind value"));
}

/// Decodes a stored memory-access direction from its canonical integer or text representation.
/// @param value Access column copied from the materialized reference row.
/// @return Typed access direction, or an event-corruption error for an unknown value.
[[nodiscard]] core::Result<core::ReferenceAccess> parse_reference_access(std::string_view value) {
    const auto numeric = parse_unsigned(value, "access kind");
    if (numeric) {
        if (*numeric <= std::to_underlying(core::ReferenceAccess::read_write))
            return static_cast<core::ReferenceAccess>(*numeric);
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "SQLite reference row has an unknown access value"));
    }
    if (value == "unspecified")
        return core::ReferenceAccess::unspecified;
    if (value == "read")
        return core::ReferenceAccess::read;
    if (value == "write")
        return core::ReferenceAccess::write;
    if (value == "read_write")
        return core::ReferenceAccess::read_write;
    return std::unexpected(
        core::Error::make(core::DiagnosticCode::event_corrupt, "SQLite reference row has an unknown access value"));
}

/// Converts one persisted reference result row into its complete core value.
/// @param row Ordered SQLite text columns beginning at `base_column`.
/// @param base_column First column owned by the reference payload; batch queries prepend ordinal and count columns.
/// @return Complete typed reference, or a corruption diagnostic for a malformed persisted field.
[[nodiscard]] core::Result<core::Reference> decode_reference(const std::vector<std::string>& row,
                                                              std::size_t base_column = 0U) {
    constexpr std::size_t column_count{29U};
    if (row.size() < base_column + column_count)
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::event_corrupt, "SQLite reference row has an invalid shape"));
    const auto value = [&](std::size_t index) -> const std::string& { return row[base_column + index]; };
    const auto source_offset = parse_unsigned(value(2U), "source address");
    const auto kind_value = parse_reference_kind(value(7U));
    const auto offset_present = parse_boolean(value(10U), "offset presence");
    const auto shift_present = parse_boolean(value(12U), "shift presence");
    const auto primary = parse_boolean(value(15U), "primary flag");
    const auto source_reference = parse_boolean(value(16U), "source-reference flag");
    const auto flow_present = parse_boolean(value(17U), "flow-override presence");
    const auto flow_target_present = parse_boolean(value(21U), "flow-override target presence");
    const auto external = parse_boolean(value(25U), "external flag");
    const auto entry_point = parse_boolean(value(26U), "entry-point flag");
    const auto access_value = parse_reference_access(value(27U));
    if (!source_offset || !kind_value || !offset_present || !shift_present || !primary || !source_reference ||
        !flow_present || !flow_target_present || !external || !entry_point || !access_value)
        return std::unexpected(!source_offset          ? source_offset.error()
                               : !kind_value           ? kind_value.error()
                               : !offset_present      ? offset_present.error()
                               : !shift_present       ? shift_present.error()
                               : !primary             ? primary.error()
                               : !source_reference   ? source_reference.error()
                               : !flow_present        ? flow_present.error()
                               : !flow_target_present ? flow_target_present.error()
                               : !external            ? external.error()
                               : !entry_point         ? entry_point.error()
                                                       : access_value.error());

    core::Reference reference;
    reference.id = core::EntityId{value(0U)};
    reference.source = core::Address{core::AddressSpaceId{value(1U)}, *source_offset};
    reference.kind = *kind_value;
    reference.primary = *primary;
    reference.source_reference = *source_reference;
    reference.external = *external;
    reference.entry_point = *entry_point;
    reference.access = *access_value;
    reference.provenance = value(28U);
    if (!value(3U).empty() && !value(4U).empty()) {
        const auto target_offset = parse_unsigned(value(4U), "target address");
        if (!target_offset)
            return std::unexpected(target_offset.error());
        reference.target = core::Address{core::AddressSpaceId{value(3U)}, *target_offset};
    }
    if (!value(5U).empty())
        reference.target_entity = core::EntityId{value(5U)};
    if (!value(6U).empty()) {
        const auto operand = parse_unsigned(value(6U), "operand index");
        if (!operand || *operand > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(operand ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                               "SQLite reference operand index exceeds its range")
                                           : operand.error());
        reference.operand_index = static_cast<std::uint32_t>(*operand);
    }

    if (value(8U) == "default")
        reference.origin = core::ReferenceOrigin::default_origin;
    else if (value(8U) == "analysis")
        reference.origin = core::ReferenceOrigin::analysis;
    else if (value(8U) == "imported")
        reference.origin = core::ReferenceOrigin::imported;
    else if (value(8U) == "user_defined")
        reference.origin = core::ReferenceOrigin::user_defined;
    else if (value(8U) == "ai")
        reference.origin = core::ReferenceOrigin::ai;
    else
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::event_corrupt, "SQLite reference row has an unknown origin"));

    if (value(9U) == "memory")
        reference.location_kind = core::ReferenceLocationKind::memory;
    else if (value(9U) == "offset_memory")
        reference.location_kind = core::ReferenceLocationKind::offset_memory;
    else if (value(9U) == "shifted_memory")
        reference.location_kind = core::ReferenceLocationKind::shifted_memory;
    else if (value(9U) == "stack")
        reference.location_kind = core::ReferenceLocationKind::stack;
    else if (value(9U) == "register")
        reference.location_kind = core::ReferenceLocationKind::register_location;
    else if (value(9U) == "external")
        reference.location_kind = core::ReferenceLocationKind::external;
    else
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "SQLite reference row has an unknown location kind"));

    if (*offset_present) {
        const auto offset = parse_signed(value(11U), "offset");
        if (!offset)
            return std::unexpected(offset.error());
        reference.offset = *offset;
    }
    if (*shift_present) {
        const auto shift = parse_unsigned(value(13U), "shift");
        if (!shift || *shift > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(shift ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "SQLite reference shift exceeds its range")
                                         : shift.error());
        reference.shift = static_cast<std::uint32_t>(*shift);
    }
    reference.location_name = value(14U);
    if (*flow_present) {
        const auto flow_address = parse_unsigned(value(19U), "flow-override address");
        if (!flow_address || value(18U).empty() || value(20U).empty())
            return std::unexpected(flow_address ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                     "SQLite flow override is incomplete")
                                                : flow_address.error());
        core::FlowOverride flow_override{core::Address{core::AddressSpaceId{value(18U)}, *flow_address}, value(20U),
                                         std::nullopt};
        if (*flow_target_present) {
            const auto flow_target = parse_unsigned(value(23U), "flow-override target");
            if (!flow_target || value(22U).empty())
                return std::unexpected(flow_target ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                       "SQLite flow-override target is incomplete")
                                                    : flow_target.error());
            flow_override.target = core::Address{core::AddressSpaceId{value(22U)}, *flow_target};
        }
        reference.flow_override = std::move(flow_override);
    }
    if (!value(24U).empty()) {
        const auto stack_offset = parse_signed(value(24U), "stack offset");
        if (!stack_offset)
            return std::unexpected(stack_offset.error());
        reference.stack_offset = *stack_offset;
    }
    return reference;
}

/// Builds a source- or destination-address count statement while excluding inferred fallthrough rows.
/// @param direction Indexed address column name selected by the typed query method.
/// @return SQL that uses the corresponding composite address index.
[[nodiscard]] std::string superseded_listing_flow_filter_sql() {
    const auto kinds = control_flow_reference_kind_values_sql();
    // A migrated analyzer may also publish the decoded machine-code branch/call. When the active Listing
    // candidate has the same endpoints, its flow row is canonical for XREF presentation, even if the imported
    // row classifies that route differently. Preserve user-created references and all non-flow analyzer rows.
    return " AND NOT (r.producer_id<>'listing_flow_projection' AND r.origin<>'user_defined' AND r.kind IN (" + kinds +
           ") AND EXISTS (SELECT 1 FROM references_projection AS listing_flow "
           "INDEXED BY references_projection_source_flow_key WHERE "
           "listing_flow.producer_id='listing_flow_projection' AND "
           "listing_flow.source_space_id=r.source_space_id AND "
           "listing_flow.source_address_key=r.source_address_key AND "
           "listing_flow.target_space_id=r.target_space_id AND "
           "listing_flow.target_address_key=r.target_address_key AND "
           "listing_flow.target_address_key<>X'' AND listing_flow.kind IN (" + kinds + ")))";
}

[[nodiscard]] std::string count_sql(std::string_view direction) {
    return "SELECT COUNT(*) FROM references_projection AS r WHERE (r.set_id='' OR r.set_id=(SELECT active_set_id "
           "FROM reference_scope_heads AS h WHERE h.producer_id=r.producer_id AND "
           "h.resource_scope=r.resource_scope)) AND r." + std::string{direction} +
           "_space_id=? AND r." + std::string{direction} +
           "_address_key=? AND (kind<>? OR origin='user_defined')" +
           (direction == "target" ? superseded_listing_flow_filter_sql() : std::string{}) + ";";
}

/// Builds one bounded, deterministically ordered page for a source or destination address.
/// @param direction Indexed address column name selected by the typed query method.
/// @return SQL selecting complete reference rows in event and payload order.
[[nodiscard]] std::string page_sql(std::string_view direction) {
    return "SELECT " + std::string{reference_columns()} + " FROM references_projection AS r "
           "LEFT JOIN reference_address_spaces AS source_space ON source_space.space_id=r.source_space_id "
           "LEFT JOIN reference_address_spaces AS target_space ON target_space.space_id=r.target_space_id "
           "WHERE (r.set_id='' OR r.set_id=(SELECT active_set_id FROM reference_scope_heads AS h WHERE "
           "h.producer_id=r.producer_id AND h.resource_scope=r.resource_scope)) AND r." + std::string{direction} +
           "_space_id=? AND r." + std::string{direction} +
           "_address_key=? AND (r.kind<>? OR r.origin='user_defined') "
           + (direction == "target" ? superseded_listing_flow_filter_sql() : std::string{}) +
           " ORDER BY r.order_sequence,r.order_index,r.entity_id LIMIT ? OFFSET ?;";
}

} // namespace recode::runtime::storage::reference_query_detail

export namespace recode::runtime::storage {

namespace core = recode::core;

/// Reads typed reference rows through short-lived live readers or a revision-pinned SQLite read transaction.
/// The reader owns no reference payload index; every direction and batch is served by SQLite's composite indexes.
class SqliteReferenceQuery final {
public:
    /// Binds one already-open SQLite connection to an immutable reference snapshot.
    /// @param connection Read-only connection whose transaction keeps the snapshot revision visible for its lifetime.
    explicit SqliteReferenceQuery(std::shared_ptr<SqliteConnection> connection) : connection_(std::move(connection)) {}

    /// Creates a live query facade that opens one bounded read transaction for each operation.
    /// @param location Shared file or in-memory identity of the project's SQLite projection.
    /// @param mmap_enabled Whether file-backed reader connections should request mapped database reads.
    /// @param mmap_size_bytes Optional explicit mapping ceiling for benchmark or caller overrides.
    explicit SqliteReferenceQuery(SqliteDatabaseLocation location, bool mmap_enabled = true,
                                  std::optional<std::uint64_t> mmap_size_bytes = std::nullopt)
        : database_location_(std::move(location)), mmap_enabled_(mmap_enabled),
          mmap_size_bytes_(mmap_size_bytes) {}

    /// Counts outgoing reference rows at one address without copying their payloads.
    /// @param source Exact source address whose outgoing rows are counted.
    /// @return Active row count, or the SQLite query error.
    [[nodiscard]] core::Result<std::size_t> count_from(const core::Address& source) const {
        return with_reader([&](const SqliteReferenceQuery& reader) { return reader.count("source", source); });
    }

    /// Counts incoming reference rows at one address without copying their payloads.
    /// @param target Exact target address whose incoming rows are counted.
    /// @return Active row count, or the SQLite query error.
    [[nodiscard]] core::Result<std::size_t> count_to(const core::Address& target) const {
        return with_reader([&](const SqliteReferenceQuery& reader) { return reader.count("target", target); });
    }

    /// Reads a bounded source-indexed page in event sequence and event payload order.
    /// @param source Exact source address whose outgoing rows are requested.
    /// @param offset Zero-based offset within the matching reference set.
    /// @param limit Maximum number of rows to copy; zero requests an empty page.
    /// @return Stable total and the requested page, or an SQLite or row-decoding error.
    [[nodiscard]] core::Result<core::ReferencePage> page_from(const core::Address& source, std::size_t offset,
                                                              std::size_t limit) const {
        return with_reader(
            [&](const SqliteReferenceQuery& reader) { return reader.page("source", source, offset, limit); });
    }

    /// Reads one bounded keyset page of references starting inside an inclusive address range.
    /// @param range Inclusive address interval, typically one initialized image section.
    /// @param after Optional last-row cursor returned from the preceding page.
    /// @param limit Maximum number of references copied into the page.
    /// @return Bounded rows and a next-page cursor, or the first validation, SQL, or decoding error.
    [[nodiscard]] core::Result<core::ReferenceRangePage>
    page_from_range(const core::AddressRange& range, std::optional<core::ReferenceRangeCursor> after,
                    std::size_t limit) const {
        return with_reader([&](const SqliteReferenceQuery& reader) {
            return reader.page_from_range_internal(range, after, limit);
        });
    }

    /// Reads a bounded target-indexed page in event sequence and event payload order.
    /// @param target Exact target address whose incoming rows are requested.
    /// @param offset Zero-based offset within the matching reference set.
    /// @param limit Maximum number of rows to copy; zero requests an empty page.
    /// @return Stable total and the requested page, or an SQLite or row-decoding error.
    [[nodiscard]] core::Result<core::ReferencePage> page_to(const core::Address& target, std::size_t offset,
                                                            std::size_t limit) const {
        return with_reader(
            [&](const SqliteReferenceQuery& reader) { return reader.page("target", target, offset, limit); });
    }

    /// Reads one bounded page for each requested destination using one set-oriented SQLite query.
    /// @param targets Unique or repeated target addresses whose XREF pages are requested in input order.
    /// @param offset Zero-based page offset shared by all targets.
    /// @param limit Maximum number of rows per target, capped at 64 for bounded Listing responses.
    /// @return Aligned pages; the eight-row Listing preview reports a lower bound when a ninth row is found.
    /// Otherwise page counts are exact, or the first validation, SQLite, or row-decoding error.
    [[nodiscard]] core::Result<std::vector<core::ReferencePage>>
    pages_to(std::span<const core::Address> targets, std::size_t offset, std::size_t limit) const {
        return with_reader(
            [&](const SqliteReferenceQuery& reader) { return reader.pages("target", targets, offset, limit, false); });
    }

    /// Reads one bounded page for each requested source using one windowed SQLite query.
    /// @param sources Source addresses whose outgoing references are requested in input order.
    /// @param offset Zero-based page offset shared by all sources.
    /// @param limit Maximum number of rows per source, capped at 64.
    /// @return Aligned pages and counts, or a validation, SQLite, or row-decoding error.
    [[nodiscard]] core::Result<std::vector<core::ReferencePage>>
    pages_from(std::span<const core::Address> sources, std::size_t offset, std::size_t limit) const {
        return with_reader(
            [&](const SqliteReferenceQuery& reader) { return reader.pages("source", sources, offset, limit, false); });
    }

    /// Reads bounded control-flow references for each target through the reverse SQLite index.
    /// Unlike the general XREF preview, data references are excluded inside SQLite before window totals are computed.
    /// @param targets Target addresses whose incoming call/jump references are requested.
    /// @param offset Zero-based page offset shared by every target.
    /// @param limit Maximum control-flow rows copied per target, capped at 64.
    /// @return Aligned pages and exact control-flow totals, or the first validation, SQLite, or decoding error.
    [[nodiscard]] core::Result<std::vector<core::ReferencePage>>
    flow_pages_to(std::span<const core::Address> targets, std::size_t offset, std::size_t limit) const {
        return with_reader([&](const SqliteReferenceQuery& reader) {
            return reader.pages("target", targets, offset, limit, true);
        });
    }

    /// Reads bounded control-flow references for each source through the forward SQLite index.
    /// Data references are excluded inside SQLite before window totals are computed.
    /// @param sources Source addresses whose outgoing call/jump references are requested.
    /// @param offset Zero-based page offset shared by every source.
    /// @param limit Maximum control-flow rows copied per source, capped at 64.
    /// @return Aligned pages and exact control-flow totals, or the first validation, SQLite, or decoding error.
    [[nodiscard]] core::Result<std::vector<core::ReferencePage>>
    flow_pages_from(std::span<const core::Address> sources, std::size_t offset, std::size_t limit) const {
        return with_reader([&](const SqliteReferenceQuery& reader) {
            return reader.pages("source", sources, offset, limit, true);
        });
    }

private:
    /// Reads an address-range page after an opaque event-order cursor without rescanning prior pages.
    [[nodiscard]] core::Result<core::ReferenceRangePage>
    page_from_range_internal(const core::AddressRange& range,
                             const std::optional<core::ReferenceRangeCursor>& after,
                             std::size_t limit) const {
        constexpr std::size_t maximum_page_size{8192U};
        if (range.start.space.empty() || range.start.space != range.end.space ||
            range.end.offset < range.start.offset || limit == 0U || limit > maximum_page_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Reference range page requires a valid range and 1 through 8,192 rows"));
        if (after && (after->source.space != range.start.space || after->source.offset < range.start.offset ||
                      after->source.offset > range.end.offset || after->entity_id.value().empty()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Reference range cursor is outside the requested address range"));
        const auto space_id = lookup_reference_address_space_id(*connection_, range.start.space.name());
        if (!space_id)
            return std::unexpected(space_id.error());
        if (!*space_id)
            return core::ReferenceRangePage{};

        std::vector<SqliteParameter> values{
            **space_id,
            packed_reference_address_key(range.start.offset),
            packed_reference_address_key(range.end.offset),
            std::to_string(std::to_underlying(core::ReferenceKind::fallthrough))};
        std::string cursor_predicate;
        if (after) {
            cursor_predicate =
                "AND (r.source_address_key,r.order_sequence,r.order_index,r.entity_id) > "
                "(?,CAST(? AS INTEGER),CAST(? AS INTEGER),?) ";
            values.push_back(packed_reference_address_key(after->source.offset));
            values.push_back(std::to_string(after->order_sequence));
            values.push_back(std::to_string(after->order_index));
            values.push_back(after->entity_id.value());
        }
        values.push_back(std::to_string(limit + 1U));
        const auto rows = connection_->query_parameter_rows(
            "SELECT " + std::string{reference_query_detail::reference_columns()} +
                ",r.order_sequence,r.order_index "
                " FROM references_projection AS r INDEXED BY references_projection_source_key "
                "LEFT JOIN reference_address_spaces AS source_space ON source_space.space_id=r.source_space_id "
                "LEFT JOIN reference_address_spaces AS target_space ON target_space.space_id=r.target_space_id "
                "WHERE (r.set_id='' OR r.set_id=(SELECT active_set_id FROM reference_scope_heads AS h WHERE "
                "h.producer_id=r.producer_id AND h.resource_scope=r.resource_scope)) AND r.source_space_id=? "
                "AND r.source_address_key BETWEEN ? AND ? AND (r.kind<>? OR r.origin='user_defined') " +
                cursor_predicate +
                "ORDER BY r.source_address_key,r.order_sequence,r.order_index,r.entity_id LIMIT ?;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        core::ReferenceRangePage result;
        const bool has_more = rows->size() > limit;
        const auto selected_size = std::min(rows->size(), limit);
        result.references.reserve(selected_size);
        for (std::size_t index{}; index < selected_size; ++index) {
            const auto& row = (*rows)[index];
            if (row.size() < 31U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "SQLite reference range page returned an invalid row shape"));
            auto decoded = reference_query_detail::decode_reference(row);
            if (!decoded)
                return std::unexpected(decoded.error());
            result.references.push_back(std::move(*decoded));
        }
        if (has_more) {
            const auto& last_row = (*rows)[selected_size - 1U];
            const auto order_sequence = reference_query_detail::parse_unsigned(last_row[29U], "event sequence");
            const auto order_index = reference_query_detail::parse_unsigned(last_row[30U], "event row order");
            if (!order_sequence || !order_index)
                return std::unexpected(!order_sequence ? order_sequence.error() : order_index.error());
            const auto& last_reference = result.references.back();
            result.next_cursor = core::ReferenceRangeCursor{last_reference.source, *order_sequence, *order_index,
                                                            last_reference.id};
        }
        return result;
    }

    /// Runs one logical lookup on an isolated live reader or an already-pinned immutable snapshot.
    /// @param operation Query operation that consumes the reader only for the duration of this call.
    /// @return Query result, or a connection, checkpoint, or transaction diagnostic.
    /// @pre Pinned readers already own a read transaction; live readers acquire and release one here.
    template <typename Operation>
    [[nodiscard]] auto with_reader(Operation&& operation) const
        -> std::invoke_result_t<Operation, const SqliteReferenceQuery&> {
        using Result = std::invoke_result_t<Operation, const SqliteReferenceQuery&>;
        telemetry::Span span{"storage.sqlite_reference_query", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "storage"};
        span.attribute("recode.storage.sqlite.reference_reader.mode", connection_ ? "pinned" : "live_transaction");
        if (connection_) {
            // Immutable snapshots retain their checkpoint-pinned connection; live facades open per-call readers.
            auto result = std::invoke(std::forward<Operation>(operation), *this);
            if (!result) {
                span.fail(result.error(), "pinned_query");
                return result;
            }
            span.result("pinned_read");
            return result;
        }

        auto connection = SqliteConnection::open_readonly(database_location_, mmap_enabled_, mmap_size_bytes_);
        if (!connection) {
            span.fail(connection.error(), "open_live_reader");
            return Result{std::unexpected(connection.error())};
        }
        if (const auto begun = (*connection)->execute("BEGIN;"); !begun) {
            span.fail(begun.error(), "begin_live_read");
            return Result{std::unexpected(begun.error())};
        }

        // The temporary facade uses this connection directly so page totals and rows share the same transaction.
        const SqliteReferenceQuery reader{*connection};
        auto result = std::invoke(std::forward<Operation>(operation), reader);
        if (!result) {
            // Returning destroys the local connection, which rolls back the read transaction without retaining it.
            span.fail(result.error(), "live_query");
            return result;
        }
        if (const auto committed = (*connection)->execute("COMMIT;"); !committed) {
            span.fail(committed.error(), "commit_live_read");
            return Result{std::unexpected(committed.error())};
        }
        span.result("live_read");
        return result;
    }

    /// Runs one indexed batch in either source or target direction, with a bounded fast path for Listing previews.
    /// @param direction Either `source` or `target`, selected only by the typed public methods.
    /// @param addresses Addresses whose matching references are requested in input order.
    /// @param offset Zero-based page offset shared by every address.
    /// @param limit Maximum number of references copied for each address.
    /// @return Aligned bounded pages with exact per-address totals, including empty later pages, or an error.
    [[nodiscard]] core::Result<std::vector<core::ReferencePage>>
    pages(std::string_view direction, std::span<const core::Address> addresses, std::size_t offset,
          std::size_t limit, bool control_flow_only) const {
        constexpr std::size_t maximum_batch_targets{1024U};
        constexpr std::size_t maximum_page_size{64U};
        if (addresses.size() > maximum_batch_targets || limit == 0U || limit > maximum_page_size ||
            offset > std::numeric_limits<std::size_t>::max() - limit)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Reference batch requires 1 through 64 rows and no more than 1,024 addresses"));
        // Listing requests eight incoming-reference previews at a time. Probe one additional indexed row to detect
        // truncation, but leave exact counts to the XREF detail RPC: high-fan-in targets can have many thousands of
        // active references, and counting all of them for every viewport page made ordinary scrolling expensive.
        if (!control_flow_only && direction == "target" && offset == 0U && limit == 8U)
            return target_preview_pages(addresses);
        std::vector<core::ReferencePage> pages;
        pages.reserve(addresses.size());
        for (std::size_t index = 0; index < addresses.size(); ++index)
            pages.push_back(core::ReferencePage{offset, 0U, {}});
        if (addresses.empty())
            return pages;

        std::string sql{"WITH requested(ordinal,space_id,address_key) AS (VALUES "};
        std::vector<SqliteParameter> values;
        values.reserve(addresses.size() * 2U + 3U);
        // A body batch normally uses one address space for every instruction. Resolve that space once per distinct
        // name rather than preparing the same address-space lookup for every source address in the batch.
        std::map<std::string, std::int64_t, std::less<>> address_space_ids;
        for (std::size_t index = 0; index < addresses.size(); ++index) {
            if (index != 0U)
                sql.push_back(',');
            sql += "(" + std::to_string(index) + ",?,?)";
            const auto space_name = addresses[index].space.name();
            auto space_id = address_space_ids.find(space_name);
            if (space_id == address_space_ids.end()) {
                const auto resolved = lookup_reference_address_space_id(*connection_, space_name);
                if (!resolved)
                    return std::unexpected(resolved.error());
                const auto [inserted, unused] = address_space_ids.emplace(
                    space_name, *resolved ? **resolved : std::int64_t{0});
                static_cast<void>(unused);
                space_id = inserted;
            }
            values.push_back(space_id->second);
            values.push_back(packed_reference_address_key(addresses[index].offset));
        }
        // Keep the bounded request set as the outer loop and force the composite address index for each lookup.
        // Without this join order SQLite may scan the entire references_projection table, even though each requested
        // address has an indexed source/target key. On GTA5 that planner choice made a 311-address batch take 8.5s;
        // indexed probes for the same addresses took under 8ms.
        const auto append_requested_reference_lookup = [&](bool include_address_space_names) {
            sql += " FROM requested CROSS JOIN references_projection AS r INDEXED BY ";
            if (control_flow_only)
                sql += direction == "source" ? "references_projection_source_flow_key "
                                              : "references_projection_target_flow_key ";
            else
                sql += direction == "source" ? "references_projection_source_key "
                                              : "references_projection_target_key ";
            if (include_address_space_names)
                sql += "LEFT JOIN reference_address_spaces AS source_space ON source_space.space_id=r.source_space_id "
                       "LEFT JOIN reference_address_spaces AS target_space ON target_space.space_id=r.target_space_id ";
            sql += "WHERE r.";
            sql += direction;
            sql += "_space_id=requested.space_id AND r.";
            sql += direction;
            sql += "_address_key=requested.address_key AND r.";
            sql += direction;
            sql += "_address_key<>X'' AND (r.set_id='' OR r.set_id=(SELECT active_set_id "
                   "FROM reference_scope_heads AS h WHERE h.producer_id=r.producer_id AND "
                   "h.resource_scope=r.resource_scope)) AND (r.kind<>? OR r.origin='user_defined')";
            if (direction == "target" || control_flow_only)
                sql += reference_query_detail::superseded_listing_flow_filter_sql();
            if (control_flow_only) {
                sql += " AND r.target_address_key<>X'' AND r.kind IN (";
                sql += control_flow_reference_kind_values_sql();
                sql.push_back(')');
            }
        };

        if (offset == 0U) {
            // The common first page always carries a row for every non-empty bucket, so its window total is exact.
            // Preserve this single-pass payload path; later pages use a narrow key CTE to retain totals for buckets
            // that have no row at the requested offset.
            sql += "), ranked AS (SELECT requested.ordinal,COUNT(*) OVER (PARTITION BY requested.ordinal) AS total_count, ";
            sql += "ROW_NUMBER() OVER (PARTITION BY requested.ordinal ORDER BY r.order_sequence,r.order_index,r.entity_id) AS row_number, ";
            sql += reference_query_detail::reference_columns();
            append_requested_reference_lookup(true);
            sql += ") SELECT ordinal,total_count,";
            sql += reference_query_detail::reference_row_column_names();
            sql += " FROM ranked WHERE row_number<=CAST(? AS INTEGER) ORDER BY ordinal,row_number;";
        } else {
            sql += "), matches AS MATERIALIZED (SELECT requested.ordinal,r.set_id,r.entity_id,r.order_sequence,r.order_index ";
            append_requested_reference_lookup(false);
            sql += "), ranked AS (SELECT ordinal,set_id,entity_id,order_sequence,order_index,"
                   "ROW_NUMBER() OVER (PARTITION BY ordinal ORDER BY order_sequence,order_index,entity_id) AS row_number "
                   "FROM matches), totals AS (SELECT ordinal,COUNT(*) AS total_count FROM matches GROUP BY ordinal) "
                   "SELECT requested.ordinal,COALESCE(totals.total_count,0),COALESCE(ranked.row_number,0),";
            sql += reference_query_detail::reference_columns();
            // Materialize only bounded requested rows' identity/order columns for ranking. Fetch payload columns only
            // for the selected page, and keep the exact bucket total even when that page has no reference row.
            // query_text_rows binds page boundaries as TEXT, so cast them to keep numeric window ordering.
            sql += " FROM requested LEFT JOIN totals ON totals.ordinal=requested.ordinal "
                   "LEFT JOIN ranked ON ranked.ordinal=requested.ordinal AND ranked.row_number>CAST(? AS INTEGER) "
                   "AND ranked.row_number<=CAST(? AS INTEGER) "
                   "LEFT JOIN references_projection AS r ON r.set_id=ranked.set_id AND r.entity_id=ranked.entity_id "
                   "LEFT JOIN reference_address_spaces AS source_space ON source_space.space_id=r.source_space_id "
                   "LEFT JOIN reference_address_spaces AS target_space ON target_space.space_id=r.target_space_id "
                   "ORDER BY requested.ordinal,ranked.row_number;";
        }
        values.push_back(std::to_string(std::to_underlying(core::ReferenceKind::fallthrough)));
        if (offset != 0U)
            values.push_back(std::to_string(offset));
        values.push_back(std::to_string(offset + limit));

        const auto rows = connection_->query_parameter_rows(sql, values);
        if (!rows)
            return std::unexpected(rows.error());
        for (const auto& row : *rows) {
            const auto required_columns = offset == 0U ? 31U : 32U;
            if (row.size() < required_columns)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "SQLite reference batch returned an invalid row shape"));
            const auto ordinal = reference_query_detail::parse_unsigned(row[0U], "batch ordinal");
            const auto total = reference_query_detail::parse_unsigned(row[1U], "batch total count");
            if (!ordinal || !total || *ordinal >= pages.size() ||
                *total > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()))
                return std::unexpected(!ordinal ? ordinal.error()
                                       : !total    ? total.error()
                                                  : core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                      "SQLite reference batch metadata is invalid"));
            auto& page = pages[static_cast<std::size_t>(*ordinal)];
            page.total_count = static_cast<std::size_t>(*total);
            if (offset != 0U && row[2U] == "0")
                continue;
            const auto reference_columns_offset = offset == 0U ? 2U : 3U;
            auto decoded = reference_query_detail::decode_reference(row, reference_columns_offset);
            if (!decoded)
                return std::unexpected(decoded.error());
            page.references.push_back(std::move(*decoded));
        }
        return pages;
    }

    /// Reads exact target counts with a grouped index lookup, then selects only the first eight typed rows per target.
    /// @param targets Unique or repeated requested destination addresses in caller order.
    /// @return Aligned exact-count pages, or the first SQLite/row-decoding error.
    [[nodiscard]] core::Result<std::vector<core::ReferencePage>>
    target_preview_pages(std::span<const core::Address> targets) const {
        constexpr std::size_t maximum_batch_targets{1024U};
        constexpr std::size_t maximum_union_pages{128U};
        std::vector<core::ReferencePage> pages;
        pages.reserve(targets.size());
        for (std::size_t index{}; index < targets.size(); ++index)
            pages.push_back(core::ReferencePage{0U, 0U, {}});
        if (targets.empty())
            return pages;
        if (targets.size() > maximum_batch_targets)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Reference preview batch exceeds 1,024 targets"));
        telemetry::Span preview_span{"storage.sqlite_reference_query.target_preview",
                                     telemetry::current_operation_id(), telemetry::SpanKind::internal, "storage"};
        preview_span.attribute("recode.storage.sqlite.reference_preview.target_count",
                               static_cast<std::int64_t>(targets.size()));
        preview_span.attribute("recode.storage.sqlite.reference_preview.visible_limit", std::int64_t{8});
        preview_span.attribute("recode.storage.sqlite.reference_preview.truncation_probe_limit", std::int64_t{9});

        std::map<std::string, std::int64_t, std::less<>> address_spaces;
        std::vector<std::int64_t> space_ids;
        std::vector<std::array<std::byte, 8U>> address_keys;
        space_ids.reserve(targets.size());
        address_keys.reserve(targets.size());
        for (const auto& target : targets) {
            auto found = address_spaces.find(target.space.name());
            if (found == address_spaces.end()) {
                const auto selected = lookup_reference_address_space_id(*connection_, target.space.name());
                if (!selected)
                    return std::unexpected(selected.error());
                found = address_spaces.emplace(target.space.name(), *selected ? **selected : std::int64_t{0}).first;
            }
            space_ids.push_back(found->second);
            address_keys.push_back(packed_reference_address_key(target.offset));
        }

        // SQLite caps compound SELECTs at 500 terms. Four bounded statements cover the largest 512-row Listing page
        // while still avoiding one statement, connection operation, and sort per visible row. The ninth result is a
        // truncation probe and is deliberately not decoded into the returned preview.
        for (std::size_t batch_start{}; batch_start < targets.size(); batch_start += maximum_union_pages) {
            const auto batch_end = std::min(targets.size(), batch_start + maximum_union_pages);
            std::string sql{"WITH "};
            std::vector<SqliteParameter> values;
            values.reserve((batch_end - batch_start) * 3U);
            for (std::size_t index = batch_start; index < batch_end; ++index) {
                if (index != batch_start)
                    sql.push_back(',');
                sql += "page" + std::to_string(index - batch_start) + " AS (SELECT " + std::to_string(index) + ",";
                sql += reference_query_detail::reference_columns();
                sql += ",r.order_sequence AS preview_order_sequence,r.order_index AS preview_order_index,";
                sql += "r.entity_id AS preview_entity_id";
                sql += " FROM references_projection AS r "
                       "LEFT JOIN reference_address_spaces AS source_space ON source_space.space_id=r.source_space_id "
                       "LEFT JOIN reference_address_spaces AS target_space ON target_space.space_id=r.target_space_id "
                       "WHERE (r.set_id='' OR r.set_id=(SELECT active_set_id FROM reference_scope_heads AS h WHERE "
                       "h.producer_id=r.producer_id AND h.resource_scope=r.resource_scope)) AND "
                       "r.target_space_id=? AND r.target_address_key=? AND r.target_address_key<>X'' AND "
                       "(r.kind<>? OR r.origin='user_defined')";
                sql += reference_query_detail::superseded_listing_flow_filter_sql();
                sql += " ";
                sql +=
                       "ORDER BY r.order_sequence,r.order_index,r.entity_id LIMIT 9)";
                values.push_back(space_ids[index]);
                values.push_back(address_keys[index]);
                values.push_back(std::to_string(std::to_underlying(core::ReferenceKind::fallthrough)));
            }
            sql += " SELECT * FROM page0";
            for (std::size_t index = batch_start + 1U; index < batch_end; ++index)
                sql += " UNION ALL SELECT * FROM page" + std::to_string(index - batch_start);
            sql += " ORDER BY 1,31,32,33;";
            const auto rows = connection_->query_parameter_rows(sql, values);
            if (!rows)
                return std::unexpected(rows.error());
            for (const auto& row : *rows) {
                if (row.size() < 33U)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "SQLite target preview batch returned a malformed row"));
                const auto ordinal = reference_query_detail::parse_unsigned(row[0U], "reference preview ordinal");
                if (!ordinal || *ordinal < batch_start || *ordinal >= batch_end)
                    return std::unexpected(ordinal ? core::Error::make(
                                                        core::DiagnosticCode::event_corrupt,
                                                        "SQLite target preview ordinal is outside its batch")
                                                   : ordinal.error());
                auto& page = pages[static_cast<std::size_t>(*ordinal)];
                if (page.references.size() == 8U) {
                    page.total_count = 8U;
                    page.total_count_is_exact = false;
                    continue;
                }
                auto decoded = reference_query_detail::decode_reference(row, 1U);
                if (!decoded)
                    return std::unexpected(decoded.error());
                page.references.push_back(std::move(*decoded));
            }
        }
        std::size_t preview_rows{};
        std::size_t truncated_target_count{};
        for (auto& page : pages) {
            preview_rows += page.references.size();
            if (page.total_count_is_exact)
                page.total_count = page.references.size();
            else
                ++truncated_target_count;
        }
        preview_span.attribute("recode.storage.sqlite.reference_preview.returned_rows",
                               static_cast<std::int64_t>(preview_rows));
        preview_span.attribute("recode.storage.sqlite.reference_preview.truncated_target_count",
                               static_cast<std::int64_t>(truncated_target_count));
        preview_span.result("bounded_preview_ready");
        return pages;
    }

    /// Counts or pages one address bucket through its address-space-aware SQLite composite index.
    /// @param direction Either `source` or `target`, selected only by the typed public methods.
    /// @param address Exact named-space address whose bucket is queried.
    /// @return Active match count or a bounded typed page, or the first SQL/decoding error.
    [[nodiscard]] core::Result<std::size_t> count(std::string_view direction, const core::Address& address) const {
        const auto space_id = lookup_reference_address_space_id(*connection_, address.space.name());
        if (!space_id)
            return std::unexpected(space_id.error());
        if (!*space_id)
            return 0U;
        const std::vector<SqliteParameter> values{
            **space_id, packed_reference_address_key(address.offset),
            std::to_string(std::to_underlying(core::ReferenceKind::fallthrough))};
        const auto rows = connection_->query_parameter_rows(reference_query_detail::count_sql(direction), values);
        if (!rows)
            return std::unexpected(rows.error());
        if (rows->size() != 1U || rows->front().size() != 1U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "SQLite reference count query returned an invalid row shape"));
        const auto total = reference_query_detail::parse_unsigned(rows->front().front(), "reference count");
        if (!total)
            return std::unexpected(total.error());
        if (*total > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()))
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Reference count exceeds the supported address-bucket size"));
        return static_cast<std::size_t>(*total);
    }

    /// Materializes only the requested page and obtains its stable total through the opposite index query.
    /// @param direction Either `source` or `target`, selected only by the typed public methods.
    /// @param address Exact named-space address whose bucket is queried.
    /// @param offset Zero-based offset within the matching reference set.
    /// @param limit Maximum number of rows to copy into the result.
    /// @return Page metadata and typed reference copies, or the first query/decoding error.
    [[nodiscard]] core::Result<core::ReferencePage> page(std::string_view direction, const core::Address& address,
                                                         std::size_t offset, std::size_t limit) const {
        const auto total = count(direction, address);
        if (!total)
            return std::unexpected(total.error());
        core::ReferencePage result{offset, *total, {}};
        if (offset >= *total || limit == 0U)
            return result;
        constexpr std::size_t maximum_page_size{8192U};
        if (limit > maximum_page_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Reference page exceeds its 8,192-row limit"));
        const auto space_id = lookup_reference_address_space_id(*connection_, address.space.name());
        if (!space_id)
            return std::unexpected(space_id.error());
        if (!*space_id)
            return result;
        const std::vector<SqliteParameter> values{
            **space_id,
            packed_reference_address_key(address.offset),
            std::to_string(std::to_underlying(core::ReferenceKind::fallthrough)),
            std::to_string(std::min(limit, *total - offset)),
            std::to_string(offset)};
        const auto rows = connection_->query_parameter_rows(reference_query_detail::page_sql(direction), values);
        if (!rows)
            return std::unexpected(rows.error());
        result.references.reserve(rows->size());
        for (const auto& row : *rows) {
            auto decoded = reference_query_detail::decode_reference(row);
            if (!decoded)
                return std::unexpected(decoded.error());
            result.references.push_back(std::move(*decoded));
        }
        return result;
    }

    /// Read-only connection retained only by immutable snapshots that must keep historical rows visible.
    std::shared_ptr<SqliteConnection> connection_;
    /// Shared database identity used to open live readers without sharing the projection writer handle.
    SqliteDatabaseLocation database_location_;
    /// Whether each file-backed live reader should use SQLite's memory-mapped I/O.
    bool mmap_enabled_{true};
    /// Optional explicit read-only mapping ceiling propagated from the projection store's connection policy.
    std::optional<std::uint64_t> mmap_size_bytes_;
};

} // namespace recode::runtime::storage
