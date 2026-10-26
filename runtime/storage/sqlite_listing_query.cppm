// Module purpose: This module resolves active listing chunk publications from SQLite and reads only the scope groups
// needed for bounded, revision-pinned instruction queries. It keeps candidate alternatives in immutable chunk objects
// and supports one-pass compatibility materialization without a second project-wide candidate vector.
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
            return fail(sqlite_listing_query_detail::cancelled_error(), "cancelled_before_manifest");
        auto manifest = load_manifest(cancellation);
        if (!manifest)
            return fail(manifest.error(), "load_manifest");
        if (const auto overlays = ensure_overlay_index(*manifest, cancellation); !overlays)
            return fail(overlays.error(), "load_sparse_overlays");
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
            const auto count = scope_group_candidate_count(*manifest, group_begin, group_end);
            if (!count)
                return fail(count.error(), "count_scope_group");
            const auto candidate_count = *count;
            if (remaining_skip >= candidate_count) {
                remaining_skip -= candidate_count;
            } else {
                // Scope counts in the manifest let positional skips bypass object reads and boundary scans entirely.
                auto cached = load_group(*manifest, group_begin, group_end, cancellation, access);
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
                    auto row = decode_record(**cached, (*cached)->records[ordered_index], access);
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

    /// Returns the active candidate total without loading or deserializing any instruction object.
    /// @param cancellation Cooperative stop request checked before reading the manifest and counts.
    /// @return Exact candidate count for this pinned listing revision, or a storage/cancellation diagnostic.
    [[nodiscard]] core::Result<std::size_t> candidate_count(std::stop_token cancellation = {}) const {
        std::scoped_lock lock(cache_mutex_);
        if (cancellation.stop_requested())
            return std::unexpected(sqlite_listing_query_detail::cancelled_error());
        const auto manifest = load_manifest(cancellation);
        if (!manifest)
            return std::unexpected(manifest.error());
        return total_count(*manifest);
    }

    /// Visits the complete active candidate stream while loading each scope group only once.
    /// @param visitor Callback receiving each resolved candidate by rvalue; it may update a caller-owned address map.
    /// @param cancellation Cooperative stop request checked before scopes and individual candidates are processed.
    /// @return Success after every active candidate is visited, or the first storage, validation, callback, or
    /// cancellation diagnostic. No candidate group survives the call through this scan path.
    [[nodiscard]] core::Result<void> for_each_candidate(
        const std::function<core::Result<void>(contracts::ListingQueryRecord&&)>& visitor,
        std::stop_token cancellation = {}) const {
        std::scoped_lock lock(cache_mutex_);
        if (!visitor)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A full Listing scan requires a candidate visitor"));
        if (cancellation.stop_requested())
            return std::unexpected(sqlite_listing_query_detail::cancelled_error());
        auto manifest = load_manifest(cancellation);
        if (!manifest)
            return std::unexpected(manifest.error());
        if (const auto overlays = ensure_overlay_index(*manifest, cancellation); !overlays)
            return std::unexpected(overlays.error());
        const auto expected_total = total_count(*manifest);
        if (!expected_total)
            return std::unexpected(expected_total.error());

        std::size_t visited_count{};
        std::size_t group_index{};
        while (group_index < manifest->size()) {
            if (cancellation.stop_requested())
                return std::unexpected(sqlite_listing_query_detail::cancelled_error());
            const auto group_begin = group_begin_index(*manifest, group_index, false);
            const auto group_end = group_end_index(*manifest, group_index, false);
            const auto expected_group_count = scope_group_candidate_count(*manifest, group_begin, group_end);
            if (!expected_group_count)
                return std::unexpected(expected_group_count.error());

            // A complete snapshot needs one active group at a time; page-by-page scans otherwise reload a dense group
            // for every 512 rows because sequential reads intentionally bypass the interactive LRU.
            auto group = load_group(*manifest, group_begin, group_end, cancellation,
                                    contracts::QueryAccessPattern::sequential_scan);
            if (!group)
                return std::unexpected(group.error());
            if ((*group)->records.size() != *expected_group_count)
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Listing chunk counts disagree with the active manifest"));

            for (const auto& record : (*group)->records) {
                if (cancellation.stop_requested())
                    return std::unexpected(sqlite_listing_query_detail::cancelled_error());
                auto candidate = decode_record(**group, record, contracts::QueryAccessPattern::sequential_scan);
                if (!candidate)
                    return std::unexpected(candidate.error());
                auto visited = visitor(std::move(*candidate));
                if (!visited)
                    return std::unexpected(visited.error());
                if (visited_count == std::numeric_limits<std::size_t>::max())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                             "Listing candidate count exceeds the supported index"));
                ++visited_count;
            }
            group_index = group_end + 1U;
        }
        if (visited_count != *expected_total)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Listing full scan did not visit its advertised candidate count"));
        return {};
    }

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
        auto manifest = load_manifest(cancellation);
        if (!manifest)
            return fail(manifest.error(), "load_manifest");
        if (const auto overlays = ensure_overlay_index(*manifest, cancellation); !overlays)
            return fail(overlays.error(), "load_sparse_overlays");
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
            auto cached = load_group(*manifest, group_start_index, group_end, cancellation, access);
            if (!cached)
                return fail(cached.error(), "load_scope_group");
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
    /// @param access Interactive reads may populate the LRU; sequential scans keep cache entries cold and transient.
    /// @return Overlapping boundaries or a scope-local gap, or a cancellation, storage, or decode error.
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
        auto manifest = load_manifest(cancellation);
        if (!manifest)
            return fail(manifest.error(), "load_manifest");
        if (const auto overlays = ensure_overlay_index(*manifest, cancellation); !overlays)
            return fail(overlays.error(), "load_sparse_overlays");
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
                auto cached = load_group(*manifest, group_index, group_end, cancellation, access);
                if (!cached)
                    return fail(cached.error(), "load_scope_group");
                const auto record_address = [&](const RecordReference& reference) {
                    return SqliteListingQuery::record_address(**cached, reference);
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
                        const auto start = SqliteListingQuery::record_address(**cached, *previous);
                        const auto record_end = start + static_cast<std::uint64_t>(
                                                             SqliteListingQuery::record_length(**cached, *previous) - 1U);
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
                    const auto start = SqliteListingQuery::record_address(**cached, *candidate);
                    const auto end = start + static_cast<std::uint64_t>(
                                                         SqliteListingQuery::record_length(**cached, *candidate) - 1U);
                    if (start <= address.offset && end >= address.offset) {
                        auto decoded = decode_record(**cached, *candidate, access);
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
        if (const auto overlays = ensure_overlay_index(*manifest, cancellation); !overlays)
            return std::unexpected(overlays.error());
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

    /// Loads only sparse active override facts and builds per-scope count deltas for this pinned SQLite snapshot.
    /// @param manifest Ordered immutable candidate publications that remain active in this reader.
    /// @param cancellation Cooperative stop request checked while sparse event rows are decoded.
    /// @return Success after indexing overlays, or a cancellation, SQLite, or malformed-event diagnostic.
    [[nodiscard]] core::Result<void> ensure_overlay_index(const std::vector<ChunkMetadata>& manifest,
                                                           std::stop_token cancellation) const {
        if (overlay_index_loaded_)
            return {};
        const std::vector<std::string> project_value{project_.value()};
        const auto rows = connection_->query_text_rows(
            "SELECT space,module_id,address,candidate_id,base_producer_id,base_candidate_id,base_publication_id,"
            "override_id,operation,event_sequence,payload FROM listing_instruction_overlays "
            "WHERE project_id=? AND active=1 ORDER BY event_sequence;",
            project_value);
        if (!rows)
            return std::unexpected(rows.error());
        using PublicationKey = std::tuple<std::string, std::string, std::string, std::string, std::string>;
        std::set<PublicationKey> active_publications;
        for (const auto& metadata : manifest)
            active_publications.emplace(metadata.address_space, metadata.module_id, metadata.producer_id,
                                         metadata.candidate_identity, metadata.publication_identity);
        using CandidateKey = std::tuple<std::string, std::string, std::uint64_t, std::string, std::string,
                                        std::string, std::string>;
        std::map<CandidateKey, std::vector<OverlayRecord>> target_operations;
        std::map<ScopeCacheKey, std::vector<OverlayRecord>> parsed_scope_overlays;
        std::map<ScopeCacheKey, std::int64_t> parsed_count_deltas;
        constexpr auto scope_size = listing::instruction_chunk_scope_size;
        for (const auto& row : *rows) {
            if (cancellation.stop_requested())
                return std::unexpected(sqlite_listing_query_detail::cancelled_error());
            if (row.size() != 11U || row[0].empty() || row[1].empty() || row[3].empty() || row[4].empty() ||
                row[5].empty() || row[6].empty() || row[7].empty() || row[8].empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "SQLite sparse listing overlay row is malformed"));
            const auto address = sqlite_listing_query_detail::parse_unsigned(row[2], "overlay address");
            const auto sequence = sqlite_listing_query_detail::parse_unsigned(row[9], "overlay event sequence");
            if (!address || !sequence)
                return std::unexpected(!address ? address.error() : sequence.error());
            // A publication replacement makes older edits historical only; those rows remain in the event log.
            if (!active_publications.contains(PublicationKey{row[0], row[1], row[4], row[5], row[6]}))
                continue;
            auto fields = core::events::decode_fields(row[10]);
            OverlayRecord overlay{row[0], row[1], *address, row[3], row[4], row[5], row[6], row[7], row[8],
                                  *sequence, std::move(fields)};
            const auto scope_start = *address - (*address % scope_size);
            parsed_scope_overlays[ScopeCacheKey{row[0], scope_start}].push_back(overlay);
            target_operations[CandidateKey{row[0], row[1], *address, row[4], row[5], row[6], row[3]}]
                .push_back(std::move(overlay));
        }
        for (const auto& [key, operations] : target_operations) {
            const auto& space = std::get<0>(key);
            const auto& module = std::get<1>(key);
            const auto address = std::get<2>(key);
            const auto& producer = std::get<3>(key);
            const auto& base_candidate = std::get<4>(key);
            const auto& publication = std::get<5>(key);
            const auto& candidate = std::get<6>(key);
            bool visible = candidate == base_candidate;
            for (const auto& operation : operations) {
                if (operation.operation == "undefine")
                    visible = false;
                else if (operation.operation == "replace" || operation.operation == "alternative")
                    visible = true;
            }
            const auto baseline = candidate == base_candidate ? std::int64_t{1} : std::int64_t{0};
            const auto effective = visible ? std::int64_t{1} : std::int64_t{0};
            const auto delta = effective - baseline;
            if (delta != 0) {
                const auto scope_start = address - (address % scope_size);
                auto& scope_delta = parsed_count_deltas[ScopeCacheKey{space, scope_start}];
                if ((delta > 0 && scope_delta == std::numeric_limits<std::int64_t>::max()) ||
                    (delta < 0 && scope_delta == std::numeric_limits<std::int64_t>::min()))
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                             "Sparse listing overlay count exceeds the supported range"));
                scope_delta += delta;
            }
            (void)module;
            (void)producer;
            (void)publication;
        }
        // Publish both indexes together so cancellation or malformed rows cannot leave a half-counted cache.
        overlay_records_by_scope_ = std::move(parsed_scope_overlays);
        overlay_count_deltas_ = std::move(parsed_count_deltas);
        overlay_index_loaded_ = true;
        return {};
    }

    /// Sums active candidate counts with overflow checks after applying sparse per-scope visibility deltas.
    /// @param manifest Ordered active chunk metadata in the pinned snapshot.
    /// @return Exact effective candidate count or a bounded-resource diagnostic.
    [[nodiscard]] core::Result<std::size_t> total_count(const std::vector<ChunkMetadata>& manifest) const {
        std::size_t total{};
        for (const auto& chunk : manifest) {
            if (chunk.entry_count > std::numeric_limits<std::size_t>::max() - total)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Active listing candidate count exceeds the supported page index"));
            total += chunk.entry_count;
        }
        for (const auto& [scope, delta] : overlay_count_deltas_) {
            (void)scope;
            if (delta < 0) {
                const auto removed = static_cast<std::size_t>(-(delta + 1)) + 1U;
                if (removed > total)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Sparse listing overlays hide more candidates than the base manifest contains"));
                total -= removed;
            } else if (static_cast<std::uint64_t>(delta) > std::numeric_limits<std::size_t>::max() - total) {
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Effective listing candidate count exceeds the supported page index"));
            } else {
                total += static_cast<std::size_t>(delta);
            }
        }
        return total;
    }

    /// Applies one address-space/scope overlay count delta to its active manifest candidate count.
    /// @param manifest Ordered active chunk metadata in the pinned snapshot.
    /// @param begin First manifest row in the scope group.
    /// @param end Last manifest row in the scope group.
    /// @return Exact effective scope count or a bounded-resource diagnostic.
    [[nodiscard]] core::Result<std::size_t> scope_group_candidate_count(const std::vector<ChunkMetadata>& manifest,
                                                                         std::size_t begin,
                                                                         std::size_t end) const {
        std::size_t total{};
        for (auto index = begin; index <= end; ++index) {
            if (manifest[index].entry_count > std::numeric_limits<std::size_t>::max() - total)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "One listing scope group exceeds the supported page index"));
            total += manifest[index].entry_count;
        }
        const auto delta = overlay_count_deltas_.find(
            ScopeCacheKey{manifest[begin].address_space, manifest[begin].scope_start});
        if (delta != overlay_count_deltas_.end()) {
            if (delta->second < 0) {
                const auto removed = static_cast<std::size_t>(-(delta->second + 1)) + 1U;
                if (removed > total)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Sparse listing overlays hide more candidates than their scope contains"));
                total -= removed;
            } else if (static_cast<std::uint64_t>(delta->second) > std::numeric_limits<std::size_t>::max() - total) {
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Effective listing scope count exceeds the supported page index"));
            } else {
                total += static_cast<std::size_t>(delta->second);
            }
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

    /// Replays active sparse edits over one base candidate and inserts or removes its effective reference.
    /// @param group Scope candidate data whose compact base references and chunk objects are already verified.
    /// @param base_reference Immutable reference identifying the candidate's originating chunk record.
    /// @param operations Ordered active operations for one candidate identity.
    /// @param base_candidate_id Immutable identity that all sibling alternatives preserve as their edit precondition.
    /// @param candidate_id Effective candidate identity changed by this operation list.
    /// @return Success after updating the sorted candidate set, or a corruption/decode diagnostic.
    [[nodiscard]] core::Result<void> apply_candidate_overlays(CachedGroup& group, const RecordReference& base_reference,
                                                               const std::vector<OverlayRecord>& operations,
                                                               std::string_view base_candidate_id,
                                                               std::string_view candidate_id) const {
        auto base_record = decode_record(group, base_reference);
        if (!base_record)
            return std::unexpected(base_record.error());
        contracts::ListingQueryRecord effective = std::move(*base_record);
        effective.base_candidate_identity = std::string{base_candidate_id};
        effective.base_publication_identity = effective.publication_identity;
        effective.base_producer_identity = effective.producer_id;
        bool visible = candidate_id == base_candidate_id;
        bool created_alternative = visible;
        for (const auto& operation : operations) {
            const auto field = [&](std::string_view name) -> std::string_view {
                const auto found = operation.payload_fields.find(std::string{name});
                return found == operation.payload_fields.end() ? std::string_view{} : found->second;
            };
            if (operation.operation == "replace" || operation.operation == "alternative") {
                auto replacement = listing::decode_listing_snapshot(field("instruction"), "user");
                if (!replacement || replacement->key.address.space.name() != operation.address_space ||
                    replacement->key.address.offset != operation.address || replacement->length == 0U ||
                    replacement->bytes.size() != replacement->length)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Sparse instruction replacement disagrees with its address"));
                if (operation.operation == "alternative" && operation.candidate_id != base_candidate_id)
                    created_alternative = true;
                effective.instruction = std::move(*replacement);
                effective.candidate_identity = operation.candidate_id;
                effective.producer_id = operation.operation == "alternative" ? "user" : effective.producer_id;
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
        // A reverted alternative's remaining later edit rows cannot recreate it without its active creation event.
        if (candidate_id != base_candidate_id && !created_alternative)
            visible = false;
        const auto existing = std::ranges::find_if(group.records, [&](const RecordReference& reference) {
            return !reference.effective_record && record_address(group, reference) == operation_address(operations) &&
                   record_candidate_identity(group, reference) == base_candidate_id &&
                   group.chunks[reference.chunk_index].first.publication_identity == effective.base_publication_identity;
        });
        if (candidate_id == base_candidate_id) {
            if (existing == group.records.end())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Sparse instruction overlay refers to a missing base candidate"));
            if (visible)
                existing->effective_record = std::move(effective);
            else
                group.records.erase(existing);
        } else if (visible) {
            group.records.push_back(RecordReference{base_reference.chunk_index, base_reference.record_index,
                                                    std::move(effective)});
        }
        return {};
    }

    /// Returns the common address of an already grouped candidate overlay operation sequence.
    /// @param operations Ordered overlay events for one candidate at one exact address.
    /// @return Candidate start address, or zero for an invalid empty operation sequence.
    [[nodiscard]] static std::uint64_t operation_address(const std::vector<OverlayRecord>& operations) {
        return operations.empty() ? 0U : operations.front().address;
    }

    /// Applies all sparse edits associated with one loaded scope to its verified immutable candidates.
    /// @param group Decoded scope group whose original boundary references are already indexed.
    /// @return Success after replacements, deletions, and alternatives are materialized, or a corrupt-state error.
    [[nodiscard]] core::Result<void> apply_scope_overlays(CachedGroup& group) const {
        const auto indexed = overlay_records_by_scope_.find(ScopeCacheKey{group.address_space, group.scope_start});
        if (indexed == overlay_records_by_scope_.end())
            return {};
        using BaseKey = std::tuple<std::string, std::string, std::uint64_t, std::string, std::string, std::string>;
        using CandidateOperations = std::map<std::string, std::vector<OverlayRecord>>;
        std::map<BaseKey, CandidateOperations> grouped;
        for (const auto& operation : indexed->second) {
            grouped[BaseKey{operation.address_space, operation.module_id, operation.address,
                            operation.base_producer_id, operation.base_candidate_id,
                            operation.base_publication_id}][operation.candidate_id]
                .push_back(operation);
        }
        std::map<BaseKey, RecordReference> immutable_references;
        for (const auto& [base_key, candidates] : grouped) {
            (void)candidates;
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
        for (const auto& [base_key, candidates] : grouped) {
            const auto& base_candidate_id = std::get<4>(base_key);
            const auto& immutable_reference = immutable_references.at(base_key);
            for (const auto& [candidate_id, operations] : candidates) {
                if (const auto applied = apply_candidate_overlays(group, immutable_reference, operations,
                                                                  base_candidate_id, candidate_id);
                    !applied)
                    return applied;
            }
        }
        return {};
    }

    /// Loads and indexes one active scope group, reusing cached immutable data across nearby queries.
    /// @param manifest Ordered active chunk metadata from the pinned snapshot.
    /// @param begin First forward manifest row in the scope group.
    /// @param end Last forward manifest row in the scope group.
    /// @param cancellation Cooperative stop request checked before each object and record indexing pass.
    /// @param access Interactive reads may populate the local LRU; sequential scans hold only transient scope data.
    /// @return Shared decoded scope data, or a cancellation, storage, validation, or decode error.
    [[nodiscard]] core::Result<std::shared_ptr<CachedGroup>>
    load_group(const std::vector<ChunkMetadata>& manifest, std::size_t begin, std::size_t end,
               std::stop_token cancellation,
               contracts::QueryAccessPattern access = contracts::QueryAccessPattern::interactive) const {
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
        if (record_count >
            (std::numeric_limits<std::uint64_t>::max() - estimated_resident_bytes) /
                estimated_bytes_per_record_reference)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Listing scope index exceeds cache accounting limits"));
        estimated_resident_bytes += record_count * estimated_bytes_per_record_reference;
        constexpr std::size_t maximum_cached_scope_groups{64U};
        constexpr std::uint64_t maximum_cached_scope_bytes{64ULL * 1024ULL * 1024ULL};
        const bool eligible_for_local_cache = total_bytes <= maximum_cached_scope_bytes;
        const auto cache_access = access == contracts::QueryAccessPattern::sequential_scan
                                      ? CacheAccessPattern::sequential_scan
                                      : CacheAccessPattern::interactive;
        // A one-shot compatibility snapshot has no subsequent UI retry, so sequential reads get a bounded two-second
        // window for concurrent decompiler leases to drain; interactive pages retain their shorter latency bound.
        constexpr std::size_t maximum_interactive_cache_admission_retries{12U};
        constexpr std::size_t maximum_sequential_cache_admission_retries{80U};
        constexpr auto cache_admission_retry_delay = std::chrono::milliseconds{25};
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
        const auto sequential_reserve = access == contracts::QueryAccessPattern::sequential_scan
                                           ? limits.interactive_reserve_bytes
                                           : std::uint64_t{};
        const bool can_fit_when_other_leases_release =
            estimated_resident_bytes <= limits.category_limits[listing_category_index].resident_bytes &&
            sequential_reserve <= limits.total_resident_bytes &&
            estimated_resident_bytes <= limits.total_resident_bytes - sequential_reserve;
        // Decompiler workers and interactive Listing pages share one process budget. If another revision briefly
        // owns the available leases, wait for that bounded work to release them instead of converting contention
        // into an apparently successful but instruction-empty compatibility snapshot.
        while (!resident_budget && can_fit_when_other_leases_release &&
               cache_admission_retry_count < maximum_cache_admission_retries && !cancellation.stop_requested()) {
            if (access == contracts::QueryAccessPattern::sequential_scan || eligible_for_local_cache)
                evict_cold_local_groups();
            std::this_thread::sleep_for(cache_admission_retry_delay);
            if (cancellation.stop_requested())
                break;
            ++cache_admission_retry_count;
            resident_budget = cache_budget_->try_reserve(
                CacheCategory::listing_chunks, CacheFootprint{estimated_resident_bytes, 0U, 0U}, cache_access);
        }
        if (!resident_budget && cancellation.stop_requested())
            return std::unexpected(sqlite_listing_query_detail::cancelled_error());
        const auto admission_wait = std::chrono::steady_clock::now() - retry_started;
        const auto admission_wait_ms = static_cast<std::int64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(admission_wait).count());
        if (resident_budget && cache_admission_retry_count != 0U)
            telemetry::log(telemetry::Severity::debug, "storage",
                           "Listing scope admitted after shared cache pressure cleared",
                           std::array{telemetry::Field{"recode.cache.category", std::string{"listing_chunks"}},
                                      telemetry::Field{"recode.cache.access_pattern",
                                                       std::string{access == contracts::QueryAccessPattern::sequential_scan
                                                                       ? "sequential_scan"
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
        if (eligible_for_local_cache && access == contracts::QueryAccessPattern::interactive) {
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
        const auto sort_records = [&](std::vector<RecordReference>& records) {
            std::ranges::sort(records, [&](const RecordReference& left, const RecordReference& right) {
            const auto& left_chunk = replacement.chunks[left.chunk_index];
            const auto& right_chunk = replacement.chunks[right.chunk_index];
            const auto& left_record = left_chunk.second.records()[left.record_index];
            const auto& right_record = right_chunk.second.records()[right.record_index];
            const auto left_producer = left.effective_record ? std::string_view{left.effective_record->producer_id}
                                                              : std::string_view{left_chunk.first.producer_id};
            const auto right_producer = right.effective_record ? std::string_view{right.effective_record->producer_id}
                                                                : std::string_view{right_chunk.first.producer_id};
            const auto left_module = left.effective_record ? std::string_view{left.effective_record->module_id}
                                                            : std::string_view{left_chunk.first.module_id};
            const auto right_module = right.effective_record ? std::string_view{right.effective_record->module_id}
                                                              : std::string_view{right_chunk.first.module_id};
            const auto left_provenance = left.effective_record
                                             ? std::string_view{left.effective_record->instruction.provenance}
                                             : std::string_view{left_record.provenance};
            const auto right_provenance = right.effective_record
                                              ? std::string_view{right.effective_record->instruction.provenance}
                                              : std::string_view{right_record.provenance};
            return std::tuple{record_address(replacement, left), record_candidate_identity(replacement, left),
                              record_publication_sequence(replacement, left), left_producer, left_module,
                              left_provenance} <
                   std::tuple{record_address(replacement, right), record_candidate_identity(replacement, right),
                              record_publication_sequence(replacement, right), right_producer, right_module,
                              right_provenance};
            });
        };
        sort_records(replacement.records);
        if (const auto overlays_applied = apply_scope_overlays(replacement); !overlays_applied)
            return std::unexpected(overlays_applied.error());
        sort_records(replacement.records);
        replacement.encoded_byte_length = total_bytes;
        auto loaded_group = std::make_shared<CachedGroup>(std::move(replacement));
        if (eligible_for_local_cache && access == contracts::QueryAccessPattern::interactive) {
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
    /// @param access Sequential scans decode without memoizing results in the interactive LRU.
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
    /// Ordered scope and candidate metadata decoded once from the pinned manifest.
    mutable std::optional<std::vector<ChunkMetadata>> manifest_;
    /// Indicates that active overlay history has been indexed from this reader's pinned SQLite snapshot.
    mutable bool overlay_index_loaded_{};
    /// Active event rows grouped by address scope so a page loads only edits near its selected chunk.
    mutable std::map<ScopeCacheKey, std::vector<OverlayRecord>> overlay_records_by_scope_;
    /// Effective candidate-count adjustments that allow positional skips without scanning immutable records.
    mutable std::map<ScopeCacheKey, std::int64_t> overlay_count_deltas_;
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
