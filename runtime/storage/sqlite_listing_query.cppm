// Module purpose: This module resolves active listing chunk publications from SQLite and reads only the scope groups
// needed for bounded, revision-pinned instruction queries. It keeps candidate alternatives in immutable chunk objects
// while avoiding a second per-instruction SQL table or a project-wide vector of decoded instruction values.
// High-level RPC, projection-materialization, and decompiler callers own spans; this hot provider avoids one span per
// range page because analyzers and function decompilers issue many such reads within one already traced operation.
export module recode.runtime.storage.sqlite_listing_query;

import std;
import recode.core;
import recode.core.contracts.project_query;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.objects.store;
import recode.runtime.storage.listing.instruction_chunk;
import recode.runtime.storage.listing.instruction_chunk_publisher;

export namespace recode::runtime::storage {

namespace core = recode::core;
namespace contracts = recode::core::contracts;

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

/// Creates the stable cancellation diagnostic shared by page and point queries.
/// @return Error explaining that the caller stopped the bounded read before completion.
[[nodiscard]] core::Error cancelled_error() {
    return core::Error::make(core::DiagnosticCode::cancelled, "Lazy listing query was cancelled");
}

} // namespace sqlite_listing_query_detail

/// Reads chunk-backed listing candidates through a project checkpoint-pinned SQLite transaction.
/// It keeps a byte-bounded least-recently-used cache of aligned scope groups; callers receive at most 512 decoded rows.
class SqliteListingQuery final {
public:
    /// Binds an immutable SQLite reader to the object store and project revision it represents.
    /// @param connection Read-only connection whose transaction pins manifest visibility.
    /// @param object_store Project-local immutable object owner for verified listing chunks.
    /// @param project Project identity used to isolate manifest rows.
    /// @param revision Software-model revision expected by this SQLite read view.
    SqliteListingQuery(std::shared_ptr<SqliteConnection> connection,
                       std::shared_ptr<objects::ObjectStore> object_store, core::ProjectId project,
                       core::Revision revision)
        : connection_(std::move(connection)), object_store_(std::move(object_store)), project_(std::move(project)),
          revision_(revision) {}

    /// Returns one positional page in stable address order without retaining a project-wide instruction vector.
    /// @param offset Zero-based position in the candidate stream, measured forward from its first row or backward
    /// from its last row according to `direction`.
    /// @param limit Maximum candidate rows copied to the result; must be between 1 and 512.
    /// @param direction Ascending or descending address/candidate traversal.
    /// @param cancellation Cooperative stop request checked during manifest reads, object loads, and page copies.
    /// @return Total candidate count and one bounded page, or a validation, cancellation, storage, or decode error.
    [[nodiscard]] core::Result<contracts::ListingQueryPage>
    page(std::size_t offset, std::size_t limit, contracts::ListingQueryDirection direction,
         std::stop_token cancellation = {}) const {
        std::scoped_lock lock(cache_mutex_);
        const auto fail = [](const core::Error& error, std::string_view)
            -> core::Result<contracts::ListingQueryPage> { return std::unexpected(error); };
        if (limit == 0U || limit > contracts::maximum_listing_query_page_size)
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "A lazy listing page limit must be from 1 through 512"),
                        "validate_limit");
        if (cancellation.stop_requested())
            return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_before_manifest");
        auto manifest = load_manifest(cancellation);
        if (!manifest)
            return fail(manifest.error(), "load_manifest");
        const auto total = total_count(*manifest);
        if (!total)
            return fail(total.error(), "count_candidates");
        if (offset > *total)
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "Lazy listing offset exceeds the pinned candidate count"),
                        "validate_offset");

        contracts::ListingQueryPage result;
        result.offset = offset;
        result.total_count = *total;
        result.direction = direction;
        result.records.reserve(std::min(limit, *total - offset));
        if (offset == *total) {
            result.has_more = false;
            return result;
        }
        auto remaining_skip = offset;
        auto remaining_take = limit;
        auto group = std::size_t{};
        const bool reverse = direction == contracts::ListingQueryDirection::reverse;
        while (group < manifest->size() && remaining_take != 0U) {
            if (cancellation.stop_requested())
                return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_between_scopes");
            const auto selected_index = reverse ? manifest->size() - 1U - group : group;
            const auto group_begin = group_begin_index(*manifest, selected_index, false);
            const auto group_end = group_end_index(*manifest, selected_index, false);
            std::size_t candidate_count{};
            for (auto index = group_begin; index <= group_end; ++index) {
                if (manifest->at(index).entry_count > std::numeric_limits<std::size_t>::max() - candidate_count)
                    return fail(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                  "One listing scope group exceeds the supported page index"),
                                "count_scope_group");
                candidate_count += manifest->at(index).entry_count;
            }
            if (remaining_skip >= candidate_count) {
                remaining_skip -= candidate_count;
            } else {
                // Scope counts in the manifest let positional skips bypass object reads and boundary scans entirely.
                auto cached = load_group(*manifest, group_begin, group_end, cancellation);
                if (!cached)
                    return fail(cached.error(), "load_scope_group");
                if ((*cached)->records.size() != candidate_count)
                    return fail(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                  "Listing chunk counts disagree with the active manifest"),
                                "validate_scope_group_count");
                auto local_index = remaining_skip;
                remaining_skip = 0U;
                while (local_index < candidate_count && remaining_take != 0U) {
                    if (cancellation.stop_requested())
                        return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_copying_page");
                    const auto ordered_index = reverse ? candidate_count - 1U - local_index : local_index;
                    auto row = decode_record(**cached, (*cached)->records[ordered_index]);
                    if (!row)
                        return fail(row.error(), "decode_page_record");
                    result.records.push_back(std::move(*row));
                    ++local_index;
                    --remaining_take;
                }
            }
            group += group_end - group_begin + 1U;
        }
        result.has_more = offset + result.records.size() < result.total_count;
        if (const auto valid = contracts::validate_listing_query_page(result, offset, limit); !valid)
            return fail(valid.error(), "validate_page_result");
        return result;
    }

    /// Returns one bounded range page while preserving address-space identity and alternative boundaries.
    /// @param range Exact address-space interval, page offset, page size, and direction.
    /// @param cancellation Cooperative stop request checked between scope groups and while copying records.
    /// @return Matching total and bounded candidate rows, or a validation, cancellation, storage, or decode error.
    [[nodiscard]] core::Result<contracts::ListingQueryPage>
    range_page(const contracts::ListingQueryRange& range, std::stop_token cancellation = {}) const {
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
        auto manifest = load_manifest(cancellation);
        if (!manifest)
            return fail(manifest.error(), "load_manifest");
        std::size_t total{};
        contracts::ListingQueryPage result;
        result.offset = range.offset;
        result.direction = range.direction;
        result.records.reserve(range.limit);
        std::size_t skipped{};
        const bool reverse = range.direction == contracts::ListingQueryDirection::reverse;
        constexpr auto maximum_lookahead = static_cast<std::uint64_t>(
            listing::instruction_chunk_maximum_instruction_length - 1U);
        const auto earliest_relevant_address = range.start_offset > maximum_lookahead
                                                   ? range.start_offset - maximum_lookahead
                                                   : 0U;
        const auto first_relevant_scope =
            earliest_relevant_address - earliest_relevant_address % listing::instruction_chunk_scope_size;
        const auto last_relevant_scope =
            range.end_offset_inclusive - range.end_offset_inclusive % listing::instruction_chunk_scope_size;
        // The address index jumps over unrelated spaces and earlier scopes before range scanning begins.
        auto next_forward_group = lower_bound_scope_group(*manifest, range.address_space.name(), first_relevant_scope);
        const auto after_last_relevant_group =
            upper_bound_scope_group(*manifest, range.address_space.name(), last_relevant_scope);
        auto next_reverse_group = after_last_relevant_group == 0U ? 0U : after_last_relevant_group - 1U;
        bool has_reverse_group = after_last_relevant_group != 0U;
        while (reverse ? has_reverse_group : next_forward_group < manifest->size()) {
            if (cancellation.stop_requested())
                return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_between_scopes");
            const auto selected_index = reverse ? next_reverse_group : next_forward_group;
            const auto group_start_index = group_begin_index(*manifest, selected_index, false);
            const auto group_end = group_end_index(*manifest, selected_index, false);
            const auto& metadata = manifest->at(group_start_index);
            const auto scope_overlap_end = metadata.scope_end >
                                                   std::numeric_limits<std::uint64_t>::max() - maximum_lookahead
                                               ? std::numeric_limits<std::uint64_t>::max()
                                               : metadata.scope_end + maximum_lookahead;
            if (metadata.address_space != range.address_space.name() || metadata.scope_start < first_relevant_scope ||
                metadata.scope_start > last_relevant_scope)
                break;
            if (scope_overlap_end < range.start_offset) {
                if (reverse) {
                    has_reverse_group = group_start_index != 0U;
                    if (has_reverse_group)
                        next_reverse_group = group_start_index - 1U;
                } else {
                    next_forward_group = group_end + 1U;
                }
                continue;
            }
            auto cached = load_group(*manifest, group_start_index, group_end, cancellation);
            if (!cached)
                return fail(cached.error(), "load_scope_group");
            const auto record_address = [&](const RecordReference& reference) {
                return (*cached)->chunks[reference.chunk_index].second.records()[reference.record_index].address_offset;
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
                const auto& record = (*cached)->chunks[reference.chunk_index].second.records()[reference.record_index];
                const auto record_end = record.address_offset + static_cast<std::uint64_t>(record.length - 1U);
                if (record.address_offset > range.end_offset_inclusive || record_end < range.start_offset)
                    return {};
                if (total == std::numeric_limits<std::size_t>::max())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                             "Lazy listing range count exceeds the supported page index"));
                if (skipped < range.offset) {
                    ++skipped;
                } else if (result.records.size() < range.limit) {
                    auto row = decode_record(**cached, reference);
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
            if (reverse) {
                has_reverse_group = group_start_index != 0U;
                if (has_reverse_group)
                    next_reverse_group = group_start_index - 1U;
            } else {
                next_forward_group = group_end + 1U;
            }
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

    /// Resolves every candidate whose instruction bytes cover one address and identifies known undecoded gaps.
    /// @param address Full address-space identity and unsigned offset being queried.
    /// @param cancellation Cooperative stop request checked before scope reads and while scanning candidates.
    /// @return Overlapping boundaries or a scope-local gap, or a cancellation, storage, or decode error.
    [[nodiscard]] core::Result<contracts::ListingAddressLookup>
    lookup(core::Address address, std::stop_token cancellation = {}) const {
        std::scoped_lock lock(cache_mutex_);
        const auto fail = [](const core::Error& error, std::string_view)
            -> core::Result<contracts::ListingAddressLookup> { return std::unexpected(error); };
        contracts::ListingAddressLookup result;
        result.address = address;
        if (cancellation.stop_requested())
            return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_before_manifest");
        auto manifest = load_manifest(cancellation);
        if (!manifest)
            return fail(manifest.error(), "load_manifest");
        std::optional<std::uint64_t> known_scope_start;
        std::optional<std::uint64_t> known_scope_end;
        std::optional<std::uint64_t> previous_end;
        std::optional<std::uint64_t> next_start;
        constexpr auto lookback = static_cast<std::uint64_t>(listing::instruction_chunk_maximum_instruction_length - 1U);
        const auto earliest_scope_end = address.offset > lookback ? address.offset - lookback : 0U;
        const auto first_relevant_scope =
            earliest_scope_end - earliest_scope_end % listing::instruction_chunk_scope_size;
        const auto last_relevant_scope = address.offset - address.offset % listing::instruction_chunk_scope_size;
        // Point resolution consults only the at most five aligned scopes a maximum-length instruction can cross.
        std::size_t group_index = lower_bound_scope_group(*manifest, address.space.name(), first_relevant_scope);
        while (group_index < manifest->size()) {
            const auto group_end = group_end_index(*manifest, group_index, false);
            const auto& metadata = manifest->at(group_index);
            if (metadata.address_space != address.space.name() || metadata.scope_start > last_relevant_scope)
                break;
            if (metadata.scope_end >= earliest_scope_end) {
                if (cancellation.stop_requested())
                    return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_between_scopes");
                auto cached = load_group(*manifest, group_index, group_end, cancellation);
                if (!cached)
                    return fail(cached.error(), "load_scope_group");
                const auto record_address = [&](const RecordReference& reference) {
                    return (*cached)->chunks[reference.chunk_index].second.records()[reference.record_index].address_offset;
                };
                const auto before_address = std::lower_bound(
                    (*cached)->records.begin(), (*cached)->records.end(), address.offset,
                    [&](const RecordReference& reference, std::uint64_t offset) { return record_address(reference) < offset; });
                // The nearest prior instruction start carries the best gap boundary; only its alternatives need a scan.
                if (before_address != (*cached)->records.begin()) {
                    auto previous = before_address;
                    --previous;
                    const auto previous_start = record_address(*previous);
                    std::optional<std::uint64_t> local_previous_end;
                    do {
                        const auto& record = (*cached)->chunks[previous->chunk_index].second.records()[previous->record_index];
                        const auto record_end = record.address_offset + static_cast<std::uint64_t>(record.length - 1U);
                        local_previous_end = local_previous_end ? std::max(*local_previous_end, record_end) : record_end;
                        if (previous == (*cached)->records.begin())
                            break;
                        --previous;
                    } while (record_address(*previous) == previous_start);
                    if (*local_previous_end < address.offset &&
                        (!previous_end || *local_previous_end > *previous_end))
                        previous_end = *local_previous_end;
                }
                const auto after_address = std::upper_bound(
                    before_address, (*cached)->records.end(), address.offset,
                    [&](std::uint64_t offset, const RecordReference& reference) { return offset < record_address(reference); });
                if (after_address != (*cached)->records.end()) {
                    const auto next = record_address(*after_address);
                    next_start = next_start ? std::min(*next_start, next) : next;
                }
                const auto candidates_begin = std::lower_bound(
                    (*cached)->records.begin(), after_address, earliest_scope_end,
                    [&](const RecordReference& reference, std::uint64_t offset) { return record_address(reference) < offset; });
                // Instruction length is bounded by the chunk contract, so an earlier start cannot cover this address.
                for (auto candidate = candidates_begin; candidate != after_address; ++candidate) {
                    if (cancellation.stop_requested())
                        return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_scanning_scope");
                    const auto& record = (*cached)->chunks[candidate->chunk_index].second.records()[candidate->record_index];
                    const auto end = record.address_offset + static_cast<std::uint64_t>(record.length - 1U);
                    if (record.address_offset <= address.offset && end >= address.offset) {
                        auto decoded = decode_record(**cached, *candidate);
                        if (!decoded)
                            return fail(decoded.error(), "decode_lookup_candidate");
                        result.candidates.push_back(std::move(*decoded));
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
            group_index = group_end + 1U;
        }
        if (result.candidates.empty() && known_scope_start && known_scope_end) {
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
        auto manifest = load_manifest(cancellation);
        if (!manifest)
            return std::unexpected(manifest.error());
        constexpr auto lookback = static_cast<std::uint64_t>(listing::instruction_chunk_maximum_instruction_length - 1U);
        const auto earliest_scope_end = address.offset > lookback ? address.offset - lookback : 0U;
        const auto first_relevant_scope =
            earliest_scope_end - earliest_scope_end % listing::instruction_chunk_scope_size;
        const auto last_relevant_scope = address.offset - address.offset % listing::instruction_chunk_scope_size;
        auto group_index = lower_bound_scope_group(*manifest, address.space.name(), first_relevant_scope);
        std::optional<std::uint64_t> latest_sequence;
        while (group_index < manifest->size()) {
            const auto group_end = group_end_index(*manifest, group_index, false);
            const auto& metadata = manifest->at(group_index);
            if (metadata.address_space != address.space.name() || metadata.scope_start > last_relevant_scope)
                break;
            if (metadata.scope_end >= earliest_scope_end) {
                if (cancellation.stop_requested())
                    return std::unexpected(sqlite_listing_query_detail::cancelled_error());
                auto cached = load_group(*manifest, group_index, group_end, cancellation);
                if (!cached)
                    return std::unexpected(cached.error());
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
                    if (record.address_offset <= address.offset && end >= address.offset)
                        latest_sequence = latest_sequence ? std::max(*latest_sequence,
                                                                    (*cached)->chunks[candidate->chunk_index]
                                                                        .first.publication_sequence)
                                                          : (*cached)->chunks[candidate->chunk_index]
                                                                .first.publication_sequence;
                }
            }
            group_index = group_end + 1U;
        }
        return latest_sequence;
    }

private:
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

    /// Names one record by indices so sorting a scope requires only a compact boundary index.
    struct RecordReference final {
        /// Index of the loaded object owning the record.
        std::size_t chunk_index{};
        /// Index of the record in its immutable chunk.
        std::size_t record_index{};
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
        /// Decoded candidates reused by point and page reads while this immutable group remains in the LRU.
        std::map<std::pair<std::size_t, std::size_t>, core::Instruction> decoded_records;
        /// Conservative retained-byte estimate charged for decoded candidates in this group.
        std::uint64_t decoded_byte_length{};
        /// True only when the group is retained in `cached_groups_` and may own reusable decoded candidates.
        bool admitted_to_lru{};
    };

    /// Reads active object references in address order and caches only their compact manifest metadata.
    /// @param cancellation Cooperative stop request checked for each manifest row.
    /// @return Ordered active chunk references or a cancellation, SQLite, or malformed-row diagnostic.
    [[nodiscard]] core::Result<std::vector<ChunkMetadata>>
    load_manifest(std::stop_token cancellation) const {
        if (manifest_)
            return *manifest_;
        const std::vector<std::string> values{project_.value()};
        const auto rows = connection_->query_text_rows(
            "SELECT s.space,s.module_id,s.producer_id,c.candidate_id,s.scope_start,s.scope_end,s.scope_version,"
            "s.provenance,c.object_id,c.object_namespace,c.object_schema,c.object_byte_length,c.entry_count,"
            "c.publication_id,c.publication_sequence FROM listing_active_publications a "
            "JOIN listing_scopes s ON s.project_id=a.project_id AND s.space=a.space AND s.module_id=a.module_id AND "
            "s.producer_id=a.producer_id AND s.scope_start=a.scope_start "
            "JOIN listing_chunks c ON c.project_id=a.project_id AND c.publication_id=a.publication_id "
            "WHERE a.project_id=? AND s.visible=1 ORDER BY s.space COLLATE BINARY,s.scope_start_key COLLATE BINARY,"
            "c.candidate_id COLLATE BINARY,c.publication_sequence,c.publication_id COLLATE BINARY;",
            values);
        if (!rows)
            return std::unexpected(rows.error());
        std::vector<ChunkMetadata> parsed;
        parsed.reserve(rows->size());
        for (const auto& row : *rows) {
            if (cancellation.stop_requested())
                return std::unexpected(sqlite_listing_query_detail::cancelled_error());
            if (row.size() != 15U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "SQLite listing manifest returned an unexpected row shape"));
            const auto scope_start = sqlite_listing_query_detail::parse_unsigned(row[4], "scope start");
            const auto scope_end = sqlite_listing_query_detail::parse_unsigned(row[5], "scope end");
            const auto scope_version = sqlite_listing_query_detail::parse_unsigned(row[6], "scope version");
            const auto object_schema = sqlite_listing_query_detail::parse_unsigned(row[10], "object schema");
            const auto object_length = sqlite_listing_query_detail::parse_unsigned(row[11], "object length");
            const auto entry_count = sqlite_listing_query_detail::parse_unsigned(row[12], "entry count");
            const auto sequence = sqlite_listing_query_detail::parse_unsigned(row[14], "publication sequence");
            if (!scope_start || !scope_end || !scope_version || !object_schema || !object_length || !entry_count ||
                !sequence || row[0].empty() || row[1].empty() || row[2].empty() || row[3].empty() || row[7].empty() ||
                row[8].empty() || row[9].empty() || row[13].empty() || *scope_start > *scope_end ||
                *object_schema == 0U || *object_schema > std::numeric_limits<std::uint32_t>::max() ||
                *object_length == 0U || *entry_count > listing::instruction_chunk_maximum_record_count ||
                *entry_count > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "SQLite listing manifest contains malformed publication metadata"));
            parsed.push_back(ChunkMetadata{
                row[0], row[1], row[2], row[3], *scope_start, *scope_end, *scope_version, row[7],
                objects::ObjectReference{objects::ObjectId{row[8]}, row[9], static_cast<std::uint32_t>(*object_schema),
                                         *object_length},
                static_cast<std::uint32_t>(*entry_count), row[13], *sequence});
        }
        manifest_ = std::move(parsed);
        return *manifest_;
    }

    /// Sums active candidate counts with overflow checks before a positional query is selected.
    /// @param manifest Ordered active chunk metadata in the pinned snapshot.
    /// @return Exact candidate count or a bounded-resource diagnostic.
    [[nodiscard]] static core::Result<std::size_t> total_count(const std::vector<ChunkMetadata>& manifest) {
        std::size_t total{};
        for (const auto& chunk : manifest) {
            if (chunk.entry_count > std::numeric_limits<std::size_t>::max() - total)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Active listing candidate count exceeds the supported page index"));
            total += chunk.entry_count;
        }
        return total;
    }

    /// Finds the first manifest row at or after one address-space and aligned-scope key.
    /// @param manifest Complete manifest ordered by binary address-space name and aligned scope start.
    /// @param address_space Exact address-space identity to constrain the search.
    /// @param scope_start First aligned scope start that may overlap the requested lookup.
    /// @return Index of the lower-bound row, or the manifest size when no row can match.
    [[nodiscard]] static std::size_t lower_bound_scope_group(const std::vector<ChunkMetadata>& manifest,
                                                              std::string_view address_space,
                                                              std::uint64_t scope_start) {
        const auto found = std::lower_bound(
            manifest.begin(), manifest.end(), scope_start,
            [address_space](const ChunkMetadata& entry, std::uint64_t start) {
                return entry.address_space < address_space ||
                       (entry.address_space == address_space && entry.scope_start < start);
            });
        return static_cast<std::size_t>(found - manifest.begin());
    }

    /// Finds the first manifest row strictly after one address-space and aligned-scope key.
    /// @param manifest Complete manifest ordered by binary address-space name and aligned scope start.
    /// @param address_space Exact address-space identity to constrain the search.
    /// @param scope_start Last aligned scope start allowed in a reverse range query.
    /// @return Index after the upper-bound row, or the manifest size when no later row exists.
    [[nodiscard]] static std::size_t upper_bound_scope_group(const std::vector<ChunkMetadata>& manifest,
                                                              std::string_view address_space,
                                                              std::uint64_t scope_start) {
        const auto found = std::upper_bound(
            manifest.begin(), manifest.end(), scope_start,
            [address_space](std::uint64_t start, const ChunkMetadata& entry) {
                return address_space < entry.address_space ||
                       (address_space == entry.address_space && start < entry.scope_start);
            });
        return static_cast<std::size_t>(found - manifest.begin());
    }

    /// Finds the inclusive end of one contiguous address-space/scope group in either traversal direction.
    /// @param manifest Complete ordered active manifest.
    /// @param index First row in the requested group.
    /// @param reverse True when the caller starts from the final row of a group.
    /// @return Last forward index belonging to the same address-space/scope group.
    [[nodiscard]] static std::size_t group_end_index(const std::vector<ChunkMetadata>& manifest, std::size_t index,
                                                      bool reverse) {
        const auto& selected = manifest[index];
        auto end = index;
        if (!reverse) {
            while (end + 1U < manifest.size() && manifest[end + 1U].address_space == selected.address_space &&
                   manifest[end + 1U].scope_start == selected.scope_start)
                ++end;
        } else {
            while (end > 0U && manifest[end - 1U].address_space == selected.address_space &&
                   manifest[end - 1U].scope_start == selected.scope_start)
                --end;
        }
        return end;
    }

    /// Finds the inclusive beginning of one contiguous address-space/scope group in either traversal direction.
    /// @param manifest Complete ordered active manifest.
    /// @param index Last row in a reverse-selected group or first row in a forward-selected group.
    /// @param reverse True when the group was selected from its final row.
    /// @return First forward index belonging to the same address-space/scope group.
    [[nodiscard]] static std::size_t group_begin_index(const std::vector<ChunkMetadata>& manifest, std::size_t index,
                                                        bool reverse) {
        const auto& selected = manifest[index];
        auto begin = index;
        if (reverse) {
            while (begin + 1U < manifest.size() && manifest[begin + 1U].address_space == selected.address_space &&
                   manifest[begin + 1U].scope_start == selected.scope_start)
                ++begin;
        } else {
            while (begin > 0U && manifest[begin - 1U].address_space == selected.address_space &&
                   manifest[begin - 1U].scope_start == selected.scope_start)
                --begin;
        }
        return begin;
    }

    /// Loads and indexes one active scope group, reusing cached immutable data across nearby queries.
    /// @param manifest Ordered active chunk metadata from the pinned snapshot.
    /// @param begin First forward manifest row in the scope group.
    /// @param end Last forward manifest row in the scope group.
    /// @param cancellation Cooperative stop request checked before each object and record indexing pass.
    /// @return Shared decoded scope data, or a cancellation, storage, validation, or decode error.
    [[nodiscard]] core::Result<std::shared_ptr<CachedGroup>>
    load_group(const std::vector<ChunkMetadata>& manifest, std::size_t begin, std::size_t end,
               std::stop_token cancellation) const {
        const auto& first = manifest[begin];
        const ScopeCacheKey cache_key{first.address_space, first.scope_start};
        if (const auto cached = cached_groups_.find(cache_key); cached != cached_groups_.end()) {
            // A hit moves the immutable group to the LRU front while the query mutex keeps list and map in sync.
            const auto recent = std::ranges::find(recent_scope_keys_, cache_key);
            if (recent != recent_scope_keys_.end())
                recent_scope_keys_.erase(recent);
            recent_scope_keys_.push_front(cache_key);
            return cached->second;
        }
        CachedGroup replacement;
        replacement.address_space = first.address_space;
        replacement.scope_start = first.scope_start;
        std::uint64_t total_bytes{};
        constexpr std::size_t maximum_chunks_in_one_scope{64U};
        constexpr std::uint64_t maximum_scope_cache_bytes{256ULL * 1024ULL * 1024ULL};
        if (end - begin + 1U > maximum_chunks_in_one_scope)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "One listing scope contains too many simultaneously active candidate objects",
                "Reduce competing candidates for this scope before querying its listing."));
        replacement.chunks.reserve(end - begin + 1U);
        for (auto index = begin; index <= end; ++index) {
            if (cancellation.stop_requested())
                return std::unexpected(sqlite_listing_query_detail::cancelled_error());
            const auto& metadata = manifest[index];
            if (metadata.object.byte_length > maximum_scope_cache_bytes - total_bytes)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Active candidate objects for one scope exceed the bounded listing cache",
                    "Reduce competing candidates or split the listing scope before querying it."));
            total_bytes += metadata.object.byte_length;
            const auto verified = object_store_->verify(metadata.object);
            if (!verified)
                return std::unexpected(verified.error());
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
        std::ranges::sort(replacement.records, [&](const RecordReference& left, const RecordReference& right) {
            const auto& left_chunk = replacement.chunks[left.chunk_index];
            const auto& right_chunk = replacement.chunks[right.chunk_index];
            const auto& left_record = left_chunk.second.records()[left.record_index];
            const auto& right_record = right_chunk.second.records()[right.record_index];
            const auto& left_candidate = left_record.candidate_identity.empty()
                                             ? left_chunk.first.candidate_identity
                                             : left_record.candidate_identity;
            const auto& right_candidate = right_record.candidate_identity.empty()
                                              ? right_chunk.first.candidate_identity
                                              : right_record.candidate_identity;
            return std::tie(left_record.address_offset, left_candidate,
                            left_chunk.first.publication_sequence, left_chunk.first.producer_id,
                            left_chunk.first.module_id, left_record.provenance) <
                   std::tie(right_record.address_offset, right_candidate,
                            right_chunk.first.publication_sequence, right_chunk.first.producer_id,
                            right_chunk.first.module_id, right_record.provenance);
        });
        replacement.encoded_byte_length = total_bytes;
        auto loaded_group = std::make_shared<CachedGroup>(std::move(replacement));
        constexpr std::size_t maximum_cached_scope_groups{64U};
        constexpr std::uint64_t maximum_cached_scope_bytes{64ULL * 1024ULL * 1024ULL};
        if (loaded_group->encoded_byte_length <= maximum_cached_scope_bytes) {
            // Evict least-recently-used complete scopes before admission so the cache never exceeds either bound.
            while (!recent_scope_keys_.empty() &&
                   (cached_groups_.size() >= maximum_cached_scope_groups ||
                    cached_scope_bytes_ > maximum_cached_scope_bytes - loaded_group->encoded_byte_length)) {
                const auto evicted_key = std::move(recent_scope_keys_.back());
                recent_scope_keys_.pop_back();
                const auto evicted = cached_groups_.find(evicted_key);
                if (evicted != cached_groups_.end()) {
                    cached_scope_bytes_ -= evicted->second->encoded_byte_length;
                    cached_decoded_bytes_ -= evicted->second->decoded_byte_length;
                    cached_groups_.erase(evicted);
                }
            }
            recent_scope_keys_.push_front(cache_key);
            cached_scope_bytes_ += loaded_group->encoded_byte_length;
            loaded_group->admitted_to_lru = true;
            cached_groups_.emplace(cache_key, loaded_group);
        }
        return loaded_group;
    }

    /// Decodes or reuses one candidate's compatibility value from its already verified chunk record.
    /// @param group Cached immutable objects and record index for the candidate.
    /// @param reference Small index selecting a chunk and its canonical record.
    /// @return Candidate value annotated with scope and publication identity, or a record-decode diagnostic.
    /// @post Repeated reads reuse decoded values while the owning scope remains within the byte-bounded LRU.
    [[nodiscard]] core::Result<contracts::ListingQueryRecord>
    decode_record(CachedGroup& group, const RecordReference& reference) const {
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
            if (group.admitted_to_lru && estimated_bytes <= maximum_decoded_cache_bytes &&
                cached_decoded_bytes_ <= maximum_decoded_cache_bytes - estimated_bytes) {
                group.decoded_records.emplace(cache_key, instruction);
                group.decoded_byte_length += estimated_bytes;
                cached_decoded_bytes_ += estimated_bytes;
            }
        }
        return contracts::ListingQueryRecord{std::move(instruction), metadata.module_id, metadata.producer_id,
                                             record.candidate_identity.empty() ? metadata.candidate_identity
                                                                               : record.candidate_identity,
                                             metadata.publication_identity, metadata.publication_sequence};
    }

    /// SQLite read transaction whose snapshot keeps scope visibility stable across a pagination sequence.
    std::shared_ptr<SqliteConnection> connection_;
    /// Immutable object source whose lifetime matches this project query snapshot.
    std::shared_ptr<objects::ObjectStore> object_store_;
    /// Project identity used in every manifest lookup.
    core::ProjectId project_;
    /// Software-model checkpoint captured when this reader was opened.
    core::Revision revision_;
    /// Mutex protecting the pinned SQLite connection, manifest, and bounded scope-cache recency index.
    mutable std::mutex cache_mutex_;
    /// Ordered scope and candidate metadata decoded once from the pinned manifest.
    mutable std::optional<std::vector<ChunkMetadata>> manifest_;
    /// Address-space and scope key used to share the same LRU cache entry across point and range requests.
    using ScopeCacheKey = std::pair<std::string, std::uint64_t>;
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
