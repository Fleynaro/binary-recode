// Module purpose: This module projects canonical snapshots into bounded listing rows, range and edge results,
// bookmarks, breakpoint state, and listing settings.
export module recode.runtime.rpc.service.listing;

import recode.core;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.service.listing_row;
import recode.observability.telemetry;
import std;

export namespace recode::runtime::rpc::service {

namespace core = recode::core;
namespace telemetry = recode::observability::telemetry;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;
using recode::runtime::rpc::RpcError;
using recode::runtime::rpc::service::ListingRow;

/// Supplies immutable listing snapshots, process-local marker state, and narrow presentation callbacks.
struct ListingRpcContext final {
    /// Projected function records owned or indexed by this value.
    const std::vector<core::FunctionSnapshot>& functions;
    /// Decoded instructions that make up the represented function or range.
    const std::vector<core::Instruction>& instructions;
    /// Callback that returns symbol snapshots for the active project.
    const std::vector<core::Symbol>& symbols;
    /// Projected PE regions that contribute one bounded header row each.
    const std::vector<core::MemoryRegion>& memory_regions;
    /// Projected listing rows returned for the requested range.
    const std::vector<ListingRow>& listing_rows;
    /// Compact unknown-byte spans used to synthesize one row per byte on demand.
    const std::vector<ListingUnknownSpan>& unknown_spans;
    /// Identity of the binary image loaded into the project.
    const std::string& image_id;
    /// Version of listing state associated with this snapshot.
    const std::uint64_t& listing_version;
    /// Callback that returns bookmark markers for the selected address range.
    JsonValue::Array& bookmarks;
    /// Breakpoint definitions owned by the session.
    JsonValue::Array& breakpoints;
    /// Callback that returns the frontend listing display settings.
    JsonValue& settings;
    /// Sequence number used to identify the active marker update.
    std::uint64_t& marker_sequence;
    /// Timestamp captured when this listing context was created.
    std::uint64_t& service_timestamp;
    /// Callback that validates an image identity supplied by the client.
    std::function<void(const JsonValue&)> validate_image;
    /// Callback that parses a client address spelling into the core address type.
    std::function<core::Address(std::string_view)> parse_address;
    /// Callback that formats a core address for RPC output.
    std::function<std::string(const core::Address&)> address_string;
    /// Callback that formats a function snapshot as a listing entry.
    std::function<JsonValue(const core::FunctionSnapshot&)> listing_function;
    /// Callback that builds the listing JSON value for an instruction.
    std::function<JsonValue(const core::Instruction&, const core::FunctionSnapshot*, bool)> instruction_value;
    /// Callback that pulls a bounded page from the active chunk-candidate stream.
    std::function<core::Result<core::contracts::ListingQueryPage>(
        std::size_t, std::size_t, core::contracts::ListingQueryDirection, std::stop_token)> listing_candidate_page;
    /// Callback that reads one bounded candidate page by address cursor without computing a full result count.
    std::function<core::Result<core::contracts::ListingQueryCursorPage>(
        std::optional<core::Address>, std::optional<core::contracts::ListingQueryCursor>, std::size_t,
        core::contracts::ListingQueryDirection, std::stop_token)> listing_cursor_page;
    /// Callback that pulls one bounded candidate page for an exact address-space interval.
    std::function<core::Result<core::contracts::ListingQueryPage>(const core::contracts::ListingQueryRange&,
                                                                  std::stop_token)>
        listing_candidate_range;
    /// Callback that resolves overlapping candidate boundaries and a possible undecoded gap at one address.
    std::function<core::Result<core::contracts::ListingAddressLookup>(core::Address, std::stop_token)>
        listing_candidate_address;
    /// Callback that copies a bounded source-indexed page from the SQLite reference projection.
    std::function<core::Result<core::ReferencePage>(core::Address, std::size_t, std::size_t)> reference_page_from;
    /// Callback that copies a bounded destination-indexed page from the SQLite reference projection.
    std::function<core::Result<core::ReferencePage>(core::Address, std::size_t, std::size_t)> reference_page_to;
    /// Callback that reads one destination-indexed XREF page per address with a single SQLite query.
    std::function<core::Result<std::vector<core::ReferencePage>>(std::span<const core::Address>, std::size_t,
                                                                 std::size_t)>
        reference_pages_to;
    /// Callback that reads one source-indexed reference page per address with a single SQLite query.
    std::function<core::Result<std::vector<core::ReferencePage>>(std::span<const core::Address>, std::size_t,
                                                                 std::size_t)>
        reference_pages_from;
    /// Callback that reads a bounded range from the immutable primary image for unknown-byte presentation.
    std::function<core::Result<core::Bytes>(core::Address, std::size_t)> read_primary_image;
    /// Callback that resolves the canonical containing function for a bounded Listing page in one indexed query.
    std::function<core::Result<std::vector<core::contracts::ProjectModelFunctionContainmentMatch>>(
        std::span<const core::Address>)> function_owners_batch;
    /// Callback that returns the exact global row count from compact SQLite Listing ranks.
    std::function<core::Result<std::size_t>(bool)> mixed_listing_count;
    /// Callback that reads a bounded absolute-position page from the unified mixed Listing stream.
    std::function<core::Result<core::contracts::ListingViewPage>(std::size_t, std::size_t, bool)> mixed_listing_page;
    /// Callback that resolves up to 512 addresses to exact or containing unified Listing positions.
    std::function<core::Result<std::vector<std::optional<std::size_t>>>(std::span<const core::Address>, bool)>
        mixed_listing_positions;
    /// Callback that returns PE region bounds and their exact unified Listing positions.
    std::function<core::Result<std::vector<core::contracts::ListingViewSegment>>(bool)> mixed_listing_segments;
    /// Callback that reads only destination-bearing control-flow references for edge rendering.
    std::function<core::Result<std::vector<core::ReferencePage>>(std::span<const core::Address>, std::size_t,
                                                                 std::size_t)>
        control_flow_reference_pages_to;
    /// Callback that reads only destination-bearing control-flow references for edge rendering.
    std::function<core::Result<std::vector<core::ReferencePage>>(std::span<const core::Address>, std::size_t,
                                                                 std::size_t)>
        control_flow_reference_pages_from;
    /// Reads one keyset page from the canonical SQLite bookmark projection.
    std::function<core::Result<core::ListingBookmarkPage>(std::optional<std::uint64_t>, std::string_view,
                                                           std::size_t)> load_bookmark_page;
    /// Resolves at most one bookmark per address for a bounded Listing page in one indexed batch.
    std::function<core::Result<std::vector<core::ListingBookmark>>(std::span<const core::Address>)>
        load_bookmarks_at_addresses;
    /// Resolves one bookmark by its SQLite primary key.
    std::function<std::optional<JsonValue>(std::string_view)> find_bookmark;
    /// Commits a complete bookmark snapshot through the event log and SQLite reducer.
    std::function<JsonValue(const JsonValue&)> persist_bookmark;
    /// Commits one bookmark tombstone and returns false when the identity is unknown.
    std::function<bool(std::string_view)> remove_bookmark;
    /// Callback that synchronizes a static address with the debugger listing.
    std::function<void(std::string_view, bool, std::optional<std::string_view>, bool)> synchronize_listing_address;

    /// Binds query/state references and callbacks for one request protected by the backend request lock.
    /// @param active_functions Projected functions used to build the listing response.
    /// @param active_instructions Decoded instructions used to build the listing response.
    /// @param active_symbols Projected symbols used to build the listing response.
    /// @param active_memory_regions Projected PE regions used to build segment headers and image bounds.
    /// @param active_rows Listing rows captured for the active project revision.
    /// @param active_unknown_spans Mapped byte gaps retained as compact descriptors for bounded lazy page reads.
    /// @param active_image_id Identity of the binary image currently loaded in the project.
    /// @param active_listing_version Listing version captured for this request.
    /// @param active_bookmarks Bookmark values captured from the project projection.
    /// @param active_breakpoints Breakpoint values captured from the debugger session.
    /// @param active_settings Analyzer settings captured for the active project.
    /// @param active_marker_sequence Marker sequence that is currently active for the project.
    /// @param active_service_timestamp Timestamp of the current service snapshot.
    /// @param image_validator Callback that validates a binary image identity.
    /// @param address_parser Callback that parses an external program address.
    /// @param address_formatter Callback that formats an address for the RPC response.
    /// @param function_formatter Callback that converts a function snapshot to its RPC DTO.
    /// @param instruction_formatter Callback that converts an instruction to its RPC DTO.
    /// @param candidate_page Callback that reads a bounded chunk-candidate page.
    /// @param candidate_range Callback that reads a bounded chunk-candidate address range.
    /// @param candidate_address Callback that resolves candidates and a possible gap at one address.
    /// @param source_reference_page Callback that reads a bounded source-indexed SQLite page.
    /// @param target_reference_page Callback that reads a bounded destination-indexed SQLite page.
    /// @param target_reference_pages Callback that reads destination pages for a complete address batch.
    /// @param source_reference_pages Callback that reads source pages for a complete address batch.
    /// @param breakpoint_synchronizer Callback that keeps backend breakpoints synchronized with the listing.
    ListingRpcContext(
        const std::vector<core::FunctionSnapshot>& active_functions,
        const std::vector<core::Instruction>& active_instructions, const std::vector<core::Symbol>& active_symbols,
        const std::vector<core::MemoryRegion>& active_memory_regions, const std::vector<ListingRow>& active_rows,
        const std::vector<ListingUnknownSpan>& active_unknown_spans,
        const std::string& active_image_id, const std::uint64_t& active_listing_version,
        JsonValue::Array& active_bookmarks, JsonValue::Array& active_breakpoints, JsonValue& active_settings,
        std::uint64_t& active_marker_sequence, std::uint64_t& active_service_timestamp,
        std::function<void(const JsonValue&)> image_validator,
        std::function<core::Address(std::string_view)> address_parser,
        std::function<std::string(const core::Address&)> address_formatter,
        std::function<JsonValue(const core::FunctionSnapshot&)> function_formatter,
        std::function<JsonValue(const core::Instruction&, const core::FunctionSnapshot*, bool)> instruction_formatter,
        std::function<core::Result<core::contracts::ListingQueryPage>(
            std::size_t, std::size_t, core::contracts::ListingQueryDirection, std::stop_token)> candidate_page,
        std::function<core::Result<core::contracts::ListingQueryCursorPage>(
            std::optional<core::Address>, std::optional<core::contracts::ListingQueryCursor>, std::size_t,
            core::contracts::ListingQueryDirection, std::stop_token)> cursor_page,
        std::function<core::Result<core::contracts::ListingQueryPage>(const core::contracts::ListingQueryRange&,
                                                                      std::stop_token)> candidate_range,
        std::function<core::Result<core::contracts::ListingAddressLookup>(core::Address, std::stop_token)>
            candidate_address,
        std::function<core::Result<core::ReferencePage>(core::Address, std::size_t, std::size_t)> source_reference_page,
        std::function<core::Result<core::ReferencePage>(core::Address, std::size_t, std::size_t)> target_reference_page,
        std::function<core::Result<std::vector<core::ReferencePage>>(std::span<const core::Address>, std::size_t,
                                                                     std::size_t)>
            target_reference_pages,
        std::function<core::Result<std::vector<core::ReferencePage>>(std::span<const core::Address>, std::size_t,
                                                                     std::size_t)>
            source_reference_pages,
        std::function<void(std::string_view, bool, std::optional<std::string_view>, bool)> breakpoint_synchronizer,
        std::function<core::Result<core::Bytes>(core::Address, std::size_t)> image_reader = {},
        std::function<core::Result<std::vector<core::contracts::ProjectModelFunctionContainmentMatch>>(
            std::span<const core::Address>)> owner_batch = {},
        std::function<core::Result<std::size_t>(bool)> mixed_count = {},
        std::function<core::Result<core::contracts::ListingViewPage>(std::size_t, std::size_t, bool)> mixed_page = {},
        std::function<core::Result<std::vector<std::optional<std::size_t>>>(std::span<const core::Address>, bool)>
            mixed_positions = {},
        std::function<core::Result<std::vector<core::contracts::ListingViewSegment>>(bool)> mixed_segments = {},
        std::function<core::Result<std::vector<core::ReferencePage>>(std::span<const core::Address>, std::size_t,
                                                                     std::size_t)> flow_target_reference_pages = {},
        std::function<core::Result<std::vector<core::ReferencePage>>(std::span<const core::Address>, std::size_t,
                                                                     std::size_t)> flow_source_reference_pages = {},
        std::function<core::Result<core::ListingBookmarkPage>(std::optional<std::uint64_t>, std::string_view,
                                                               std::size_t)> bookmark_page_loader = {},
        std::function<core::Result<std::vector<core::ListingBookmark>>(std::span<const core::Address>)>
            bookmark_address_loader = {},
        std::function<std::optional<JsonValue>(std::string_view)> bookmark_finder = {},
        std::function<JsonValue(const JsonValue&)> bookmark_persister = {},
        std::function<bool(std::string_view)> bookmark_remover = {})
        : functions(active_functions), instructions(active_instructions), symbols(active_symbols),
          memory_regions(active_memory_regions),
          listing_rows(active_rows), unknown_spans(active_unknown_spans),
          image_id(active_image_id),
          listing_version(active_listing_version), bookmarks(active_bookmarks), breakpoints(active_breakpoints),
          settings(active_settings), marker_sequence(active_marker_sequence),
          service_timestamp(active_service_timestamp), validate_image(std::move(image_validator)),
          parse_address(std::move(address_parser)), address_string(std::move(address_formatter)),
          listing_function(std::move(function_formatter)), instruction_value(std::move(instruction_formatter)),
          listing_candidate_page(std::move(candidate_page)), listing_cursor_page(std::move(cursor_page)),
          listing_candidate_range(std::move(candidate_range)),
          listing_candidate_address(std::move(candidate_address)),
          reference_page_from(std::move(source_reference_page)), reference_page_to(std::move(target_reference_page)),
          reference_pages_to(std::move(target_reference_pages)),
          reference_pages_from(std::move(source_reference_pages)),
          read_primary_image(std::move(image_reader)),
          function_owners_batch(std::move(owner_batch)),
          mixed_listing_count(std::move(mixed_count)), mixed_listing_page(std::move(mixed_page)),
          mixed_listing_positions(std::move(mixed_positions)), mixed_listing_segments(std::move(mixed_segments)),
          control_flow_reference_pages_to(std::move(flow_target_reference_pages)),
          control_flow_reference_pages_from(std::move(flow_source_reference_pages)),
          load_bookmark_page(std::move(bookmark_page_loader)),
          load_bookmarks_at_addresses(std::move(bookmark_address_loader)), find_bookmark(std::move(bookmark_finder)),
          persist_bookmark(std::move(bookmark_persister)), remove_bookmark(std::move(bookmark_remover)),
          synchronize_listing_address(std::move(breakpoint_synchronizer)) {}
};

/// Implements listing queries, row projection, process-local markers, settings, and breakpoint presentation.
class ListingRpcService final {
public:
    /// Creates an endpoint service over the active listing snapshot and presentation state.
    /// @param context RPC context containing the project services needed by this endpoint.
    explicit ListingRpcService(ListingRpcContext context) : context_(std::move(context)) {}

    /// Creates normalized settings defaults shared by new projects and the listing settings endpoint.
    [[nodiscard]] static JsonValue default_settings() {
        return object({
            // Detailed P-Code is opt-in so the first listing view stays compact.
            {"showPCode", false},
            {"showAddresses", true},
            {"showHexBytes", true},
            {"showEolComments", true},
            {"showXRefs", true},
            {"showJumpArrows", true},
            {"showFunctionHeaders", true},
            {"showDataTypes", true},
            {"showBreakpoints", true},
            {"showBookmarks", true},
            // Ghidra-style byte rows are the default; compact mode folds each unknown run into one row.
            {"showUnknownBytes", true},
            {"maxPCodeLines", std::int64_t{20}},
            {"columnWidths",
             object({{"address", std::int64_t{128}}, {"bytes", std::int64_t{160}}, {"code", std::int64_t{120}}})},
        });
    }

    /// Returns the address used to order one canonical listing row.
    /// @param row Database row or projected listing row to decode.
    [[nodiscard]] core::Address listing_row_address(const ListingRow& row) const {
        return recode::runtime::rpc::service::listing_row_address(row, context_.functions, context_.instructions,
                                                                  context_.symbols, context_.memory_regions);
    }

    /// Reports whether the current layout expands each unknown byte into its own logical row.
    [[nodiscard]] bool show_unknown_bytes() const noexcept {
        const auto* setting = context_.settings.find("showUnknownBytes");
        return setting == nullptr || !setting->is_boolean() || setting->boolean();
    }

    /// Resolves whether one bounded Listing response should include derived P-Code rows.
    /// @param params RPC object whose optional `includePCode` flag requests an on-demand expansion.
    /// @returns True when the persistent display preference or this request asks for P-Code.
    /// @throws RpcError when an explicitly supplied expansion flag is not a JSON boolean.
    [[nodiscard]] bool include_pcode(const JsonValue& params) const {
        const auto* setting = context_.settings.find("showPCode");
        const bool globally_visible = setting != nullptr && setting->is_boolean() && setting->boolean();
        const auto* requested = params.find("includePCode");
        if (requested == nullptr)
            return globally_visible;
        if (!requested->is_boolean())
            throw RpcError{-32602, "listing includePCode must be a boolean"};
        return globally_visible || requested->boolean();
    }

    /// Resolves a run-relative byte offset while keeping the retained span descriptor compact.
    /// @param span Unknown-byte run whose mapped region supplies the base address.
    /// @return Absolute offset in the run's address space.
    [[nodiscard]] std::uint64_t unknown_span_start_offset(const ListingUnknownSpan& span) const noexcept {
        return context_.memory_regions[span.memory_region_index].range.start.offset + span.start_delta;
    }

    /// Returns the current logical row count while retaining only compact byte-run descriptors in memory.
    [[nodiscard]] std::size_t logical_entry_count() const noexcept {
        if (context_.mixed_listing_count) {
            const auto count = context_.mixed_listing_count(show_unknown_bytes());
            return count ? *count : 0U;
        }
        std::uint64_t count = context_.listing_rows.size();
        for (const auto& span : context_.unknown_spans)
            count += show_unknown_bytes() ? span.byte_count : 1U;
        return static_cast<std::size_t>(std::min<std::uint64_t>(count, std::numeric_limits<std::size_t>::max()));
    }

    /// Converts a physical descriptor index to its canonical logical position using the preceding byte runs.
    /// @param physical_index Index into the bounded vector of stored listing descriptors.
    /// @return Position in the expanded or compact logical listing document.
    [[nodiscard]] std::size_t logical_position_for_physical(std::size_t physical_index) const noexcept {
        const auto after = std::ranges::upper_bound(
            context_.unknown_spans, physical_index, std::ranges::less{},
            [](const ListingUnknownSpan& span) { return static_cast<std::size_t>(span.physical_index); });
        const auto span_count = static_cast<std::size_t>(after - context_.unknown_spans.begin());
        if (span_count == 0U)
            return physical_index;
        const auto& previous = *(after - 1);
        const auto inserted = show_unknown_bytes()
                                  ? static_cast<std::size_t>(previous.expanded_prefix_count) + previous.byte_count
                                  : span_count;
        return physical_index + inserted;
    }

    /// Finds a compact unknown-byte run containing a logical row position without scanning the run inventory.
    /// @param position Canonical position in the currently selected expanded or compact layout.
    /// @return Run index and byte offset, or no value when the position refers to a stored descriptor.
    [[nodiscard]] std::optional<std::pair<std::size_t, std::size_t>> unknown_run_at_position(
        std::size_t position) const noexcept {
        std::size_t low{};
        std::size_t high = context_.unknown_spans.size();
        while (low < high) {
            const auto middle = low + (high - low) / 2U;
            const auto& span = context_.unknown_spans[middle];
            const auto start = static_cast<std::size_t>(span.physical_index) +
                               (show_unknown_bytes() ? span.expanded_prefix_count : middle);
            if (start <= position)
                low = middle + 1U;
            else
                high = middle;
        }
        if (low == 0U)
            return std::nullopt;
        const auto index = low - 1U;
        const auto& span = context_.unknown_spans[index];
        const auto start = static_cast<std::size_t>(span.physical_index) +
                           (show_unknown_bytes() ? span.expanded_prefix_count : index);
        const auto count = show_unknown_bytes() ? span.byte_count : 1U;
        if (position < start || position - start >= count)
            return std::nullopt;
        return std::pair{index, show_unknown_bytes() ? position - start : 0U};
    }

    /// Maps a logical position back to one stored descriptor index when it is not an unknown-byte row.
    /// @param position Canonical position in the current listing layout.
    /// @return Physical descriptor index for ordinary rows, or empty when the position is an unknown-byte row.
    [[nodiscard]] std::optional<std::size_t> physical_index_at_position(std::size_t position) const noexcept {
        if (unknown_run_at_position(position))
            return std::nullopt;
        std::size_t low{};
        std::size_t high = context_.unknown_spans.size();
        while (low < high) {
            const auto middle = low + (high - low) / 2U;
            const auto& span = context_.unknown_spans[middle];
            const auto start = static_cast<std::size_t>(span.physical_index) +
                               (show_unknown_bytes() ? span.expanded_prefix_count : middle);
            if (start < position)
                low = middle + 1U;
            else
                high = middle;
        }
        std::size_t inserted{};
        if (low > 0U) {
            const auto& previous = context_.unknown_spans[low - 1U];
            inserted = show_unknown_bytes()
                           ? static_cast<std::size_t>(previous.expanded_prefix_count) + previous.byte_count
                           : low;
        }
        if (position < inserted)
            return std::nullopt;
        const auto physical = position - inserted;
        return physical < context_.listing_rows.size() ? std::optional{physical} : std::nullopt;
    }

    /// Resolves one instruction's Listing row through the address-sorted mixed-row sequence.
    /// @param instruction_index Index in the address-ordered instruction snapshot.
    /// @return Logical listing position, or empty when the instruction is not represented in the Listing.
    [[nodiscard]] std::optional<std::size_t> listing_instruction_position(std::size_t instruction_index) const {
        if (instruction_index >= context_.instructions.size())
            return std::nullopt;
        const auto& address = context_.instructions[instruction_index].key.address;
        const auto first_at_or_after = std::ranges::lower_bound(
            context_.listing_rows, address, std::ranges::less{},
            [this](const ListingRow& row) { return listing_row_address(row); });
        for (auto row = first_at_or_after; row != context_.listing_rows.end(); ++row) {
            if (listing_row_address(*row) != address)
                break;
            if (row->memory_region_index == ListingRow::no_memory_region_index && !row->function_header &&
                !row->data_row && row->instruction_index == instruction_index)
                return logical_position_for_physical(
                    static_cast<std::size_t>(row - context_.listing_rows.begin()));
        }
        return std::nullopt;
    }

    /// Resolves an exact row or containing instruction without scanning every listing entry.
    /// @param address Address whose listing position is requested; function-entry instructions remain selectable.
    /// @return The exact data/instruction row, containing instruction, or standalone function header position; empty if
    /// no listing row owns the address.
    [[nodiscard]] std::optional<std::size_t> listing_position(const core::Address& address) const {
        if (context_.mixed_listing_positions) {
            const std::array requested{address};
            const auto positions = context_.mixed_listing_positions(requested, show_unknown_bytes());
            if (!positions)
                throw RpcError{-32001, "Unable to resolve unified Listing address: " + positions.error().message};
            if (positions->size() != 1U)
                throw RpcError{-32001, "Unified Listing address query returned an invalid result count"};
            return positions->front();
        }
        const auto first_at_or_after = std::ranges::lower_bound(
            context_.listing_rows, address, std::ranges::less{},
            [this](const ListingRow& row) { return listing_row_address(row); });
        std::optional<std::size_t> standalone_header_position;
        for (auto row_it = first_at_or_after; row_it != context_.listing_rows.end(); ++row_it) {
            if (listing_row_address(*row_it) != address)
                break;
            const auto position = logical_position_for_physical(
                static_cast<std::size_t>(row_it - context_.listing_rows.begin()));
            if (row_it->memory_region_index != ListingRow::no_memory_region_index) {
                // A section start remains navigable even if no instruction or data symbol owns that address.
                if (!standalone_header_position.has_value()) standalone_header_position = position;
                continue;
            }
            if (row_it->function_header) {
                // Keep the prior fallback for functions that have a header but no selectable instruction row.
                if (!standalone_header_position.has_value()) standalone_header_position = position;
                continue;
            }
            if (row_it->data_row) {
                if (row_it->symbol_index < context_.symbols.size() &&
                    context_.symbols[row_it->symbol_index].address == address)
                    return position;
                continue;
            }
            if (row_it->instruction_index >= context_.instructions.size())
                continue;
            const auto& instruction = context_.instructions[row_it->instruction_index];
            const auto start = instruction.key.address.offset;
            const auto length = std::max<std::uint64_t>(instruction.length, 1U);
            if (instruction.key.address.space == address.space && address.offset >= start &&
                address.offset - start < length)
                return position;
        }
        if (standalone_header_position.has_value()) return standalone_header_position;

        // A mapped byte with no code, symbol, or boundary fact still owns an addressable Listing row.
        auto span = std::ranges::upper_bound(context_.unknown_spans, address.offset, std::ranges::less{},
                                             [this](const ListingUnknownSpan& value) {
                                                 return unknown_span_start_offset(value);
                                             });
        if (span != context_.unknown_spans.begin()) {
            --span;
            if (span->memory_region_index < context_.memory_regions.size()) {
                const auto& region = context_.memory_regions[span->memory_region_index];
                const auto span_start = unknown_span_start_offset(*span);
                if (region.range.start.space == address.space && address.offset >= span_start &&
                    address.offset - span_start < span->byte_count) {
                    const auto index = static_cast<std::size_t>(span - context_.unknown_spans.begin());
                    const auto start = static_cast<std::size_t>(span->physical_index) +
                                       (show_unknown_bytes() ? span->expanded_prefix_count : index);
                    return start + (show_unknown_bytes() ? address.offset - span_start : 0U);
                }
            }
        }

        // An in-instruction address has no exact row; binary-search the canonical sorted instruction vector.
        auto instruction_it = std::ranges::upper_bound(
            context_.instructions, address, std::ranges::less{},
            [](const core::Instruction& instruction) -> const core::Address& { return instruction.key.address; });
        if (instruction_it == context_.instructions.begin()) return std::nullopt;
        --instruction_it;
        // A legacy projection can contain duplicate addresses; the old unique map selected the first row.
        const auto predecessor_address = instruction_it->key.address;
        instruction_it = std::ranges::lower_bound(
            context_.instructions, predecessor_address, std::ranges::less{},
            [](const core::Instruction& instruction) -> const core::Address& { return instruction.key.address; });
        const auto instruction_index = static_cast<std::size_t>(instruction_it - context_.instructions.begin());
        if (instruction_index >= context_.instructions.size())
            return std::nullopt;
        const auto& instruction = context_.instructions[instruction_index];
        const auto start = instruction.key.address.offset;
        const auto length = std::max<std::uint64_t>(instruction.length, 1U);
        const auto position = listing_instruction_position(instruction_index);
        if (instruction.key.address.space == address.space && address.offset >= start &&
            address.offset - start < length && position && *position < logical_entry_count())
            return position;
        return std::nullopt;
    }

    /// Returns the stable backend entry identity for one indexed Listing row.
    /// @param row Listing row whose indexes refer to the current canonical snapshots.
    /// @return Function-header, data-symbol, or instruction identity suitable for XREF navigation.
    [[nodiscard]] std::string listing_entry_id(const ListingRow& row) const {
        if (row.memory_region_index != ListingRow::no_memory_region_index)
            return "segment." + context_.memory_regions[row.memory_region_index].id.value();
        if (row.function_header)
            return "header." + context_.functions[row.function_index].key.entity.value();
        if (row.data_row)
            return "data." + context_.symbols[row.symbol_index].id.value();
        return "entry." + context_.address_string(context_.instructions[row.instruction_index].key.address);
    }

    /// Resolves a logical row identity while keeping synthesized unknown bytes stable across page requests.
    /// @param position Canonical logical listing position.
    /// @return Stable entry identity for a stored row or synthesized byte row.
    [[nodiscard]] std::string listing_entry_id_at(std::size_t position) const {
        if (context_.mixed_listing_page) {
            const auto page = context_.mixed_listing_page(position, 1U, show_unknown_bytes());
            if (!page || page->rows.size() != 1U)
                throw RpcError{-32001, page ? "Unified Listing position has no row"
                                            : "Unable to read unified Listing position: " + page.error().message};
            return mixed_listing_entry_id(page->rows.front());
        }
        if (const auto unknown = unknown_run_at_position(position)) {
            const auto& span = context_.unknown_spans[unknown->first];
            const auto address = core::Address{
                context_.memory_regions[span.memory_region_index].range.start.space,
                unknown_span_start_offset(span) + unknown->second};
            return "byte." + context_.address_string(address);
        }
        const auto physical = physical_index_at_position(position);
        return physical ? listing_entry_id(context_.listing_rows[*physical]) : "entry.0x0";
    }

    /// Resolves the address represented by a logical row, including the first byte of a compact unknown run.
    /// @param position Canonical logical listing position.
    /// @return Address used by selection, scrolling, and edge presentation.
    [[nodiscard]] core::Address listing_address_at(std::size_t position) const {
        if (context_.mixed_listing_page) {
            const auto page = context_.mixed_listing_page(position, 1U, show_unknown_bytes());
            if (!page || page->rows.size() != 1U)
                throw RpcError{-32001, page ? "Unified Listing position has no row"
                                            : "Unable to read unified Listing position: " + page.error().message};
            return page->rows.front().address;
        }
        if (const auto unknown = unknown_run_at_position(position)) {
            const auto& span = context_.unknown_spans[unknown->first];
            return core::Address{context_.memory_regions[span.memory_region_index].range.start.space,
                                 unknown_span_start_offset(span) + unknown->second};
        }
        const auto physical = physical_index_at_position(position);
        if (!physical)
            throw RpcError{-32001, "Listing position does not resolve to an address"};
        return listing_row_address(context_.listing_rows[*physical]);
    }

    /// Resolves the stable source identity used by an incoming XREF, retaining address navigation for off-listing rows.
    /// @param source Exact reference source address.
    /// @return Existing Listing identity or the deterministic instruction-style identity for an external row.
    [[nodiscard]] std::string reference_source_id(const core::Address& source) const {
        if (const auto position = listing_position(source))
            return listing_entry_id_at(*position);
        return "entry." + context_.address_string(source);
    }

    /// Returns a stable frontend identity for one semantic row selected from the unified SQLite listing.
    [[nodiscard]] std::string mixed_listing_entry_id(const core::contracts::ListingViewRow& row) const {
        using Kind = core::contracts::ListingViewRowKind;
        switch (row.kind) {
            case Kind::segment_header:
                if (const auto* region = std::get_if<core::MemoryRegion>(&row.payload))
                    return "segment." + region->id.value();
                break;
            case Kind::function_header:
                if (const auto* function = std::get_if<core::FunctionSnapshot>(&row.payload))
                    return "header." + function->key.entity.value();
                break;
            case Kind::data_symbol:
                if (const auto* symbol = std::get_if<core::Symbol>(&row.payload))
                    return "data." + symbol->id.value();
                break;
            case Kind::instruction:
                if (const auto* record = std::get_if<core::contracts::ListingQueryRecord>(&row.payload)) {
                    auto id = "entry." + context_.address_string(row.address);
                    if (row.identity_disambiguated)
                        id += "." + record->candidate_identity;
                    return id;
                }
                break;
            case Kind::unknown_bytes:
                return "byte." + context_.address_string(row.address);
        }
        throw RpcError{-32001, "Unified Listing row payload does not match its semantic kind"};
    }

    /// Maps rich reference semantics into the stable coarse XREF display category.
    /// @param reference Typed project reference whose relationship is displayed.
    /// @return Category used for restrained badge color and compatibility with existing listing clients.
    [[nodiscard]] static std::string_view xref_category(const core::Reference& reference) noexcept {
        if (core::is_call_reference(reference.kind))
            return "call";
        if (core::is_jump_reference(reference.kind))
            return "branch";
        if (reference.access == core::ReferenceAccess::read || reference.kind == core::ReferenceKind::read ||
            reference.kind == core::ReferenceKind::read_indirect)
            return "read";
        if (reference.access == core::ReferenceAccess::write || reference.kind == core::ReferenceKind::write ||
            reference.kind == core::ReferenceKind::write_indirect)
            return "write";
        switch (core::effective_reference_kind(reference)) {
            case core::ReferenceKind::stack: return "stack";
            case core::ReferenceKind::scalar: return "scalar";
            case core::ReferenceKind::read: return "read";
            case core::ReferenceKind::write: return "write";
            case core::ReferenceKind::external:
            case core::ReferenceKind::external_reference: return "external";
            case core::ReferenceKind::parameter: return "parameter";
            case core::ReferenceKind::indirection: return "indirection";
            case core::ReferenceKind::read_write:
            case core::ReferenceKind::read_write_indirect:
                return "read_write";
            default:
                return "data";
        }
    }

    /// Creates a short human-readable label from the semantic kind and source address.
    /// @param reference Typed project relation shown as a destination-side XREF.
    /// @return Compact relationship label that remains understandable in a narrow Listing column.
    [[nodiscard]] std::string xref_label(const core::Reference& reference) const {
        std::string label{core::reference_kind_name(core::effective_reference_kind(reference))};
        std::ranges::replace(label, '_', ' ');
        label += " from ";
        label += context_.address_string(reference.source);
        return label;
    }

    /// Converts one canonical reference into the complete typed Listing XREF DTO.
    /// @param reference Indexed reference copied from the destination-address page.
    /// @param target_id Stable identity of the Listing row containing the destination address.
    /// @return JSON object retaining source identity, exact addresses, semantics, and operand metadata.
    /// @throws RpcError If an indexed target-address row violates the required destination invariant.
    [[nodiscard]] JsonValue xref_value(
        const core::Reference& reference, std::string_view target_id,
        const std::map<core::Address, std::string>* source_ids = nullptr) const {
        if (!reference.target)
            throw RpcError{-32001, "Address XREF page contains a reference without a destination"};
        const auto source = source_ids == nullptr ? std::map<core::Address, std::string>::const_iterator{}
                                                   : source_ids->find(reference.source);
        const auto source_id = source_ids == nullptr
                                   ? context_.mixed_listing_count
                                         ? "entry." + context_.address_string(reference.source)
                                         : reference_source_id(reference.source)
                                   : source != source_ids->end()
                                         ? source->second
                                         : "entry." + context_.address_string(reference.source);
        auto fields = object({{"id", "xref." + reference.id.value()},
                              {"sourceId", source_id},
                              {"sourceAddress", context_.address_string(reference.source)},
                              {"targetId", std::string{target_id}},
                              {"targetAddress", context_.address_string(*reference.target)},
                              {"kind", std::string{xref_category(reference)}},
                              {"referenceKind", std::string{core::reference_kind_name(core::effective_reference_kind(reference))}},
                              {"sourceType", std::string{core::reference_origin_name(reference.origin)}},
                              {"locationKind", std::string{core::reference_location_kind_name(reference.location_kind)}},
                              {"access", std::string{core::reference_access_name(reference.access)}},
                              {"primary", reference.primary},
                              {"label", xref_label(reference)}}).object();
        if (reference.operand_index)
            fields.emplace("operandIndex", static_cast<std::int64_t>(*reference.operand_index));
        if (reference.offset)
            fields.emplace("offset", std::to_string(*reference.offset));
        if (reference.shift)
            fields.emplace("shift", static_cast<std::int64_t>(*reference.shift));
        if (!reference.location_name.empty())
            fields.emplace("locationName", reference.location_name);
        return JsonValue{std::move(fields)};
    }

    struct IncomingXrefs final {
        JsonValue::Array references;
        std::size_t total_count{};
        bool total_count_is_exact{true};
    };

    /// Builds a bounded incoming XREF list from a preloaded range page or one indexed SQLite lookup.
    /// @param target Exact address rendered by the current Listing row.
    /// @param target_id Stable identity of the destination Listing entry.
    /// @param prefetched Address-to-page map prepared once for the complete Listing range, if available.
    /// @return At most eight typed XREF DTOs and an exact count or bounded-preview lower bound.
    /// @throws RpcError If the reference query fails or an indexed row violates the destination invariant.
    [[nodiscard]] IncomingXrefs incoming_xrefs(const core::Address& target, std::string_view target_id,
                                                const std::map<core::Address, core::ReferencePage>* prefetched = nullptr,
                                                const std::map<core::Address, std::string>* source_ids = nullptr) const {
        constexpr std::size_t visible_reference_limit{8U};
        std::optional<core::ReferencePage> queried_page;
        const core::ReferencePage* page{};
        if (prefetched != nullptr) {
            const auto found = prefetched->find(target);
            if (found != prefetched->end())
                page = &found->second;
        }
        if (page == nullptr) {
            auto result = context_.reference_page_to(target, 0U, visible_reference_limit);
            if (!result)
                throw RpcError{-32001, "Unable to read Listing XREFs: " + result.error().message};
            queried_page = std::move(*result);
            page = &*queried_page;
        }
        JsonValue::Array xrefs;
        xrefs.reserve(page->references.size());
        for (const auto& reference : page->references)
            xrefs.push_back(xref_value(reference, target_id, source_ids));
        return IncomingXrefs{std::move(xrefs), page->total_count, page->total_count_is_exact};
    }

    /// Converts one indexed listing row into the complete frontend entry DTO.
    /// @param row Database row or projected listing row to decode.
    /// @param position Replay or source position at which the operation begins.
    /// @param prefetched Address-to-reference pages prepared once for the complete Listing range, when available.
    /// @param indexed_owner_rows Aggregate counter for constant-time ownership lookups.
    /// @param fallback_owner_scans Aggregate counter for directly constructed legacy rows.
    /// @param include_instruction_pcode True when the bounded range explicitly requests P-Code.
    /// @return Complete JSON DTO with bounded destination-side references for navigable rows.
    /// @throws RpcError If an indexed row points outside its captured listing snapshots.
    [[nodiscard]] JsonValue listing_row_value(const ListingRow& row, std::size_t position,
                                             const std::map<core::Address, core::ReferencePage>* prefetched =
                                                 nullptr,
                                             std::size_t* indexed_owner_rows = nullptr,
                                             std::size_t* fallback_owner_scans = nullptr,
                                             const core::FunctionSnapshot* owner_override = nullptr,
                                             bool owner_resolved = false,
                                             bool include_instruction_pcode = false) const {
        if (row.memory_region_index != ListingRow::no_memory_region_index) {
            if (row.memory_region_index >= context_.memory_regions.size())
                throw RpcError{-32001, "Listing segment header is out of range"};
            const auto& region = context_.memory_regions[row.memory_region_index];
            const auto category = region.permissions.executable
                                     ? "CODE"
                                     : region.permissions.writable ? "DATA" : "RODATA";
            return object({{"id", "segment." + region.id.value()},
                           {"position", static_cast<std::int64_t>(position)},
                           {"address", context_.address_string(region.range.start)},
                           {"endAddress", context_.address_string(region.range.end)},
                           {"segmentEndPosition",
                            static_cast<std::int64_t>(listing_position(region.range.end).value_or(position))},
                           {"segmentName", region.name},
                           {"byteLength", std::int64_t{0}},
                           {"bytes", ""},
                           {"region", category},
                           {"xrefs", JsonValue::Array{}},
                           {"kind", "segment-header"}});
        }
        if (row.function_header) {
            if (row.function_index >= context_.functions.size())
                throw RpcError{-32001, "Listing function header is out of range"};
            const auto& function = context_.functions[row.function_index];
            auto function_value = context_.listing_function(function).object();
            auto incoming = incoming_xrefs(function.key.entry, "header." + function.key.entity.value(), prefetched);
            function_value["xrefs"] = std::move(incoming.references);
            function_value["xrefCount"] = static_cast<std::int64_t>(incoming.total_count);
            function_value["xrefCountIsLowerBound"] = !incoming.total_count_is_exact;
            return object({{"id", "header." + function.key.entity.value()},
                           {"position", static_cast<std::int64_t>(position)},
                           {"address", context_.address_string(function.key.entry)},
                           {"byteLength", std::int64_t{0}},
                           {"bytes", ""},
                           {"region", "CODE"},
                           {"xrefs", JsonValue::Array{}},
                           {"kind", "function-header"},
                           {"function", JsonValue{std::move(function_value)}},
                           {"eolComment", "entry point"}});
        }
        if (row.data_row) {
            if (row.symbol_index >= context_.symbols.size() || !context_.symbols[row.symbol_index].address)
                throw RpcError{-32001, "Listing data row is out of range"};
            const auto& symbol = context_.symbols[row.symbol_index];
            const auto entry_id = "data." + symbol.id.value();
            auto incoming = incoming_xrefs(*symbol.address, entry_id, prefetched);
            std::string bytes;
            if (context_.read_primary_image) {
                const auto raw = context_.read_primary_image(*symbol.address, 1U);
                if (raw && raw->size() == 1U)
                    bytes = std::format("{:02x}", static_cast<unsigned int>(raw->values().front()));
            }
            // Only PE-import identities represent references to a separately linked external function or object.
            const bool imported_external =
                symbol.kind == core::SymbolKind::external && symbol.source == core::SymbolSource::import;
            const auto symbol_category = [&]() -> std::string {
                switch (symbol.kind) {
                    case core::SymbolKind::function:
                        return "function";
                    case core::SymbolKind::data:
                        return "data";
                    case core::SymbolKind::label:
                        return "label";
                    case core::SymbolKind::external:
                    case core::SymbolKind::namespace_scope:
                    case core::SymbolKind::unknown:
                        return "symbol";
                }
                return "symbol";
            }();
            std::string type_id;
            std::string type_name;
            if (imported_external) {
                type_id = "type.external";
                type_name = "external symbol";
            } else if (symbol.data_type) {
                type_id = symbol.data_type->value();
                type_name = type_id;
            } else {
                type_id = "type.symbol";
                type_name = symbol_category;
            }
            const auto type_kind = imported_external ? "pointer" : "primitive";
            const auto memory_region = std::ranges::find_if(context_.memory_regions, [&](const auto& candidate) {
                return candidate.range.contains(*symbol.address);
            });
            const auto region = memory_region != context_.memory_regions.end() && memory_region->permissions.executable
                                    ? "CODE"
                                    : "DATA";
            return object({{"id", "data." + symbol.id.value()},
                           {"position", static_cast<std::int64_t>(position)},
                           {"address", context_.address_string(*symbol.address)},
                           {"byteLength", std::int64_t{1}},
                           {"bytes", std::move(bytes)},
                           {"region", region},
                           {"xrefs", std::move(incoming.references)},
                           {"xrefCount", static_cast<std::int64_t>(incoming.total_count)},
                           {"xrefCountIsLowerBound", !incoming.total_count_is_exact},
                           {"xrefsTruncated", !incoming.total_count_is_exact || incoming.total_count > 8U},
                           {"kind", "data"},
                           {"dataTypeId", type_id},
                           {"dataTypeName", type_name},
                           {"dataTypeKind", type_kind},
                           {"value", symbol.name},
                           {"children", JsonValue::Array{}},
                           {"expandable", false}});
        }
        if (row.instruction_index >= context_.instructions.size())
            throw RpcError{-32001, "Listing instruction row is out of range"};
        const auto& instruction = context_.instructions[row.instruction_index];
        const auto* owner = static_cast<const core::FunctionSnapshot*>(nullptr);
        if (owner_resolved) {
            owner = owner_override;
        } else if (row.function_owner_indexed) {
            if (indexed_owner_rows != nullptr)
                ++*indexed_owner_rows;
            if (row.function_index < context_.functions.size())
                owner = &context_.functions[row.function_index];
        } else {
            if (fallback_owner_scans != nullptr)
                ++*fallback_owner_scans;
            // Retain compatibility for callers/tests that construct legacy ListingRows directly.
            for (const auto& function : context_.functions)
                if (function.body.contains(instruction.key.address)) {
                    owner = &function;
                    break;
                }
        }
        auto result = context_.instruction_value(instruction, owner, include_instruction_pcode).object();
        result.emplace("id", "entry." + context_.address_string(instruction.key.address));
        result.emplace("position", static_cast<std::int64_t>(position));
        result.emplace("byteLength", static_cast<std::int64_t>(instruction.length));
        result.emplace("region", "CODE");
        const auto entry_id = "entry." + context_.address_string(instruction.key.address);
        auto incoming = incoming_xrefs(instruction.key.address, entry_id, prefetched);
        result.emplace("xrefs", std::move(incoming.references));
        result.emplace("xrefCount", static_cast<std::int64_t>(incoming.total_count));
        result.emplace("xrefCountIsLowerBound", !incoming.total_count_is_exact);
        result.emplace("xrefsTruncated", !incoming.total_count_is_exact || incoming.total_count > 8U);
        result.emplace("kind", "instruction");
        result.emplace("functionId", owner ? owner->key.entity.value() : "");
        result.emplace("registers", JsonValue::Array{});
        if (instruction.flow.target) {
            result.emplace("branchTarget", context_.address_string(*instruction.flow.target));
            switch (instruction.flow.kind) {
                case core::FlowKind::conditional_branch:
                    result.emplace("branchKind", "conditional");
                    break;
                case core::FlowKind::call:
                case core::FlowKind::conditional_call:
                case core::FlowKind::indirect_call:
                    result.emplace("branchKind", "call");
                    break;
                default:
                    result.emplace("branchKind", "unconditional");
                    break;
            }
        }
        return JsonValue{std::move(result)};
    }

    /// Presents one SQLite-ranked mixed page while keeping all entity and annotation reads bounded to that page.
    /// @param begin Absolute first row position requested by the frontend.
    /// @param count Requested row count, already capped by the RPC contract.
    /// @param total Exact global count from the persisted scope ranks.
    /// @param include_instruction_pcode True when the bounded range explicitly requests P-Code.
    /// @param span Listing RPC span receiving bounded query measurements.
    /// @return Existing Listing DTO shape populated from the unified mixed-row query.
    [[nodiscard]] JsonValue mixed_listing_range(std::size_t begin, std::size_t count, std::size_t total,
                                                bool include_instruction_pcode, telemetry::Span& span) const {
        if (count == 0U)
            return object({{"imageId", context_.image_id},
                           {"startPosition", static_cast<std::int64_t>(begin)},
                           {"endPosition", static_cast<std::int64_t>(begin)},
                           {"entries", JsonValue::Array{}},
                           {"version", static_cast<std::int64_t>(context_.listing_version)}});
        if (!context_.mixed_listing_page)
            throw RpcError{-32001, "The unified SQLite Listing query is unavailable"};
        const auto page = context_.mixed_listing_page(begin, count, show_unknown_bytes());
        if (!page)
            throw RpcError{-32001, "Unable to read the unified Listing page: " + page.error().message};
        if (const auto valid = core::contracts::validate_listing_view_page(*page, begin, count); !valid ||
            page->total_count != total)
            throw RpcError{-32001, valid ? "Unified Listing page count changed during the pinned request"
                                         : "Unified Listing page is invalid: " + valid.error().message};

        using Kind = core::contracts::ListingViewRowKind;
        std::set<core::Address> reference_targets;
        std::set<core::Address> instruction_addresses;
        std::map<std::string, std::size_t, std::less<>> segment_end_positions;
        std::vector<std::string> segment_ids;
        std::vector<core::Address> segment_end_addresses;
        for (const auto& row : page->rows) {
            if (row.kind == Kind::segment_header) {
                const auto* region = std::get_if<core::MemoryRegion>(&row.payload);
                if (!region)
                    throw RpcError{-32001, "Unified Listing section row has no memory-region payload"};
                segment_ids.push_back(region->id.value());
                segment_end_addresses.push_back(region->range.end);
                continue;
            }
            if (row.kind == Kind::unknown_bytes)
                continue;
            reference_targets.insert(row.address);
            if (row.kind == Kind::instruction)
                instruction_addresses.insert(row.address);
        }
        if (!segment_end_addresses.empty()) {
            if (!context_.mixed_listing_positions)
                throw RpcError{-32001, "Unified Listing section position query is unavailable"};
            const auto positions = context_.mixed_listing_positions(segment_end_addresses, show_unknown_bytes());
            if (!positions)
                throw RpcError{-32001, "Unable to resolve Listing section end positions: " + positions.error().message};
            if (positions->size() != segment_ids.size())
                throw RpcError{-32001, "Unified Listing section position query returned an invalid row count"};
            for (std::size_t index{}; index < positions->size(); ++index) {
                if (!(*positions)[index])
                    throw RpcError{-32001, "Unified Listing section end has no absolute row position"};
                segment_end_positions.emplace(segment_ids[index], *(*positions)[index]);
            }
        }

        std::vector<core::Address> addresses(reference_targets.begin(), reference_targets.end());
        std::map<core::Address, core::ReferencePage> prefetched;
        std::optional<core::Error> reference_error;
        if (context_.reference_pages_to && !addresses.empty()) {
            const auto selected = context_.reference_pages_to(addresses, 0U, 8U);
            if (!selected)
                reference_error = selected.error();
            else if (selected->size() != addresses.size())
                reference_error = core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "SQLite Listing reference batch returned an inconsistent address count");
            else
                for (std::size_t index{}; index < addresses.size(); ++index)
                    prefetched.emplace(addresses[index], (*selected)[index]);
        } else if (!addresses.empty()) {
            reference_error = core::Error::make(
                core::DiagnosticCode::unsupported, "Unified Listing reference batches are unavailable");
        }
        if (reference_error)
            for (const auto& address : addresses)
                prefetched.try_emplace(address, core::ReferencePage{});

        std::map<core::Address, core::FunctionSnapshot> owners;
        std::vector<core::Address> owner_addresses(instruction_addresses.begin(), instruction_addresses.end());
        if (context_.function_owners_batch && !owner_addresses.empty()) {
            const auto selected = context_.function_owners_batch(owner_addresses);
            if (!selected)
                throw RpcError{-32001, "Unable to resolve Listing function owners: " + selected.error().message};
            for (const auto& match : *selected) {
                if (match.address_index >= owner_addresses.size() ||
                    !match.function.body.contains(owner_addresses[match.address_index]))
                    throw RpcError{-32001, "Function-owner query returned an invalid Listing address match"};
                owners.insert_or_assign(owner_addresses[match.address_index], match.function);
            }
        }
        span.attribute("recode.listing.function_owner_batch_address_count",
                       static_cast<std::int64_t>(owner_addresses.size()));
        span.attribute("recode.listing.function_owner_batch_match_count", static_cast<std::int64_t>(owners.size()));
        span.attribute("recode.listing.fallback_function_owner_scans", std::int64_t{0});
        span.attribute("recode.listing.xref.batch_address_count", static_cast<std::int64_t>(addresses.size()));
        span.attribute("recode.listing.xref.batch_status", reference_error ? "unavailable" : "available");

        std::map<core::Address, std::pair<int, std::string>> prioritized_source_ids;
        for (const auto& row : page->rows) {
            int priority{};
            std::string id;
            switch (row.kind) {
                case Kind::instruction: {
                    priority = 4;
                    const auto* record = std::get_if<core::contracts::ListingQueryRecord>(&row.payload);
                    if (!record)
                        throw RpcError{-32001, "Unified Listing instruction row has no candidate payload"};
                    id = "entry." + context_.address_string(row.address);
                    if (row.identity_disambiguated)
                        id += "." + record->candidate_identity;
                    break;
                }
                case Kind::data_symbol: {
                    priority = 3;
                    const auto* symbol = std::get_if<core::Symbol>(&row.payload);
                    if (!symbol)
                        throw RpcError{-32001, "Unified Listing data row has no symbol payload"};
                    id = "data." + symbol->id.value();
                    break;
                }
                case Kind::function_header: {
                    priority = 2;
                    const auto* function = std::get_if<core::FunctionSnapshot>(&row.payload);
                    if (!function)
                        throw RpcError{-32001, "Unified Listing function header has no function payload"};
                    id = "header." + function->key.entity.value();
                    break;
                }
                case Kind::segment_header: {
                    priority = 1;
                    const auto* region = std::get_if<core::MemoryRegion>(&row.payload);
                    if (!region)
                        throw RpcError{-32001, "Unified Listing segment row has no region payload"};
                    id = "segment." + region->id.value();
                    break;
                }
                case Kind::unknown_bytes:
                    priority = 0;
                    id = "byte." + context_.address_string(row.address);
                    break;
            }
            auto [selected, inserted] = prioritized_source_ids.try_emplace(row.address, priority, std::move(id));
            if (!inserted && priority > selected->second.first)
                selected->second = {priority, std::move(id)};
        }
        std::map<core::Address, std::string> source_ids;
        for (auto& [address, selected] : prioritized_source_ids)
            source_ids.emplace(address, std::move(selected.second));

        // Expanded unknown bytes are read as bounded adjacent runs, never one byte RPC per row.
        std::vector<std::optional<core::Byte>> unknown_bytes(page->rows.size());
        if (show_unknown_bytes()) {
            for (std::size_t index{}; index < page->rows.size();) {
                if (page->rows[index].kind != Kind::unknown_bytes) {
                    ++index;
                    continue;
                }
                const auto first = index;
                auto end = index + 1U;
                while (end < page->rows.size() && page->rows[end].kind == Kind::unknown_bytes &&
                       page->rows[end].address.space == page->rows[end - 1U].address.space &&
                       page->rows[end - 1U].address.offset != std::numeric_limits<std::uint64_t>::max() &&
                       page->rows[end].address.offset == page->rows[end - 1U].address.offset + 1U)
                    ++end;
                if (!context_.read_primary_image)
                    throw RpcError{-32001, "Primary image bytes are unavailable for unknown Listing rows"};
                const auto raw = context_.read_primary_image(page->rows[first].address, end - first);
                if (!raw || raw->size() != end - first)
                    throw RpcError{-32001, raw ? "Primary image returned an incomplete byte read"
                                               : "Unable to read Listing bytes: " + raw.error().message};
                for (auto offset = first; offset < end; ++offset)
                    unknown_bytes[offset] = raw->values()[offset - first];
                index = end;
            }
        }

        JsonValue::Array entries;
        entries.reserve(page->rows.size());
        for (std::size_t index{}; index < page->rows.size(); ++index) {
            const auto& row = page->rows[index];
            const auto position = begin + index;
            const auto address_text = context_.address_string(row.address);
            JsonValue entry;
            switch (row.kind) {
                case Kind::segment_header: {
                    const auto* region = std::get_if<core::MemoryRegion>(&row.payload);
                    if (!region)
                        throw RpcError{-32001, "Unified Listing segment row has no memory-region payload"};
                    const auto metadata = segment_end_positions.find(region->id.value());
                    if (metadata == segment_end_positions.end())
                        throw RpcError{-32001, "Unified Listing section has no resolved end position"};
                    const auto category = region->permissions.executable
                                              ? "CODE"
                                              : region->permissions.writable ? "DATA" : "RODATA";
                    entry = object({{"id", "segment." + region->id.value()},
                                    {"position", static_cast<std::int64_t>(position)},
                                    {"address", address_text},
                                    {"endAddress", context_.address_string(region->range.end)},
                                    {"segmentEndPosition", static_cast<std::int64_t>(metadata->second)},
                                    {"segmentName", region->name},
                                    {"byteLength", std::int64_t{0}},
                                    {"bytes", ""},
                                    {"region", category},
                                    {"xrefs", JsonValue::Array{}},
                                    {"kind", "segment-header"}});
                    break;
                }
                case Kind::function_header: {
                    const auto* function = std::get_if<core::FunctionSnapshot>(&row.payload);
                    if (!function)
                        throw RpcError{-32001, "Unified Listing function header has no function payload"};
                    auto value = context_.listing_function(*function).object();
                    auto incoming = incoming_xrefs(function->key.entry,
                                                   "header." + function->key.entity.value(), &prefetched, &source_ids);
                    value.insert_or_assign("xrefs", std::move(incoming.references));
                    value.insert_or_assign("xrefCount", static_cast<std::int64_t>(incoming.total_count));
                    value.insert_or_assign("xrefCountIsLowerBound", !incoming.total_count_is_exact);
                    value.insert_or_assign("xrefsTruncated",
                                           !incoming.total_count_is_exact || incoming.total_count > 8U);
                    entry = object({{"id", "header." + function->key.entity.value()},
                                    {"position", static_cast<std::int64_t>(position)},
                                    {"address", address_text},
                                    {"byteLength", std::int64_t{0}},
                                    {"bytes", ""},
                                    {"region", "CODE"},
                                    {"xrefs", JsonValue::Array{}},
                                    {"kind", "function-header"},
                                    {"function", JsonValue{std::move(value)}},
                                    {"eolComment", "entry point"}});
                    break;
                }
                case Kind::data_symbol: {
                    const auto* symbol = std::get_if<core::Symbol>(&row.payload);
                    if (!symbol)
                        throw RpcError{-32001, "Unified Listing data row has no symbol payload"};
                    const auto entry_id = "data." + symbol->id.value();
                    auto incoming = incoming_xrefs(row.address, entry_id, &prefetched, &source_ids);
                    std::string bytes;
                    if (context_.read_primary_image) {
                        const auto raw = context_.read_primary_image(row.address, 1U);
                        if (raw && raw->size() == 1U)
                            bytes = std::format("{:02x}", static_cast<unsigned int>(raw->values().front()));
                    }
                    const bool imported_external =
                        symbol->kind == core::SymbolKind::external && symbol->source == core::SymbolSource::import;
                    std::string category{"symbol"};
                    switch (symbol->kind) {
                        case core::SymbolKind::function: category = "function"; break;
                        case core::SymbolKind::data: category = "data"; break;
                        case core::SymbolKind::label: category = "label"; break;
                        case core::SymbolKind::external:
                        case core::SymbolKind::namespace_scope:
                        case core::SymbolKind::unknown: break;
                    }
                    const auto type_id = imported_external ? std::string{"type.external"}
                                         : symbol->data_type     ? symbol->data_type->value()
                                                                 : std::string{"type.symbol"};
                    const auto type_name = imported_external ? std::string{"external symbol"}
                                           : symbol->data_type     ? symbol->data_type->value()
                                                                   : category;
                    const auto memory_region = std::ranges::find_if(context_.memory_regions, [&](const auto& candidate) {
                        return candidate.range.contains(row.address);
                    });
                    const auto display_region = memory_region != context_.memory_regions.end() &&
                                                        memory_region->permissions.executable
                                                    ? "CODE"
                                                    : "DATA";
                    entry = object({{"id", entry_id},
                                    {"position", static_cast<std::int64_t>(position)},
                                    {"address", address_text},
                                    {"byteLength", std::int64_t{1}},
                                    {"bytes", std::move(bytes)},
                                    {"region", display_region},
                                    {"xrefs", std::move(incoming.references)},
                                    {"xrefCount", static_cast<std::int64_t>(incoming.total_count)},
                                    {"xrefCountIsLowerBound", !incoming.total_count_is_exact},
                                    {"xrefsTruncated", !incoming.total_count_is_exact || incoming.total_count > 8U},
                                    {"kind", "data"},
                                    {"dataTypeId", type_id},
                                    {"dataTypeName", type_name},
                                    {"dataTypeKind", imported_external ? "pointer" : "primitive"},
                                    {"value", symbol->name},
                                    {"children", JsonValue::Array{}},
                                    {"expandable", false}});
                    break;
                }
                case Kind::instruction: {
                    const auto* record = std::get_if<core::contracts::ListingQueryRecord>(&row.payload);
                    if (!record)
                        throw RpcError{-32001, "Unified Listing instruction row has no candidate payload"};
                    const auto owner = owners.find(row.address);
                    const auto* function = owner == owners.end() ? nullptr : &owner->second;
                    auto value = context_.instruction_value(record->instruction, function,
                                                            include_instruction_pcode).object();
                    auto entry_id = "entry." + address_text;
                    if (row.identity_disambiguated)
                        entry_id += "." + record->candidate_identity;
                    value.insert_or_assign("id", entry_id);
                    value.insert_or_assign("position", static_cast<std::int64_t>(position));
                    value.insert_or_assign("byteLength", static_cast<std::int64_t>(record->instruction.length));
                    value.insert_or_assign("region", "CODE");
                    value.insert_or_assign("kind", "instruction");
                    value.insert_or_assign("functionId", function ? function->key.entity.value() : std::string{});
                    value.insert_or_assign("registers", JsonValue::Array{});
                    if (row.identity_disambiguated)
                        value.insert_or_assign("candidateId", record->candidate_identity);
                    if (reference_error) {
                        value.insert_or_assign("xrefs", JsonValue::Array{});
                        value.erase("xrefCount");
                        value.erase("xrefsTruncated");
                    } else {
                        auto incoming = incoming_xrefs(row.address, "entry." + address_text, &prefetched,
                                                       &source_ids);
                        value.insert_or_assign("xrefs", std::move(incoming.references));
                        value.insert_or_assign("xrefCount", static_cast<std::int64_t>(incoming.total_count));
                        value.insert_or_assign("xrefCountIsLowerBound", !incoming.total_count_is_exact);
                        value.insert_or_assign("xrefsTruncated",
                                               !incoming.total_count_is_exact || incoming.total_count > 8U);
                    }
                    if (record->instruction.flow.target) {
                        value.insert_or_assign("branchTarget",
                                               context_.address_string(*record->instruction.flow.target));
                        std::string_view branch_kind{"unconditional"};
                        switch (record->instruction.flow.kind) {
                            case core::FlowKind::conditional_branch: branch_kind = "conditional"; break;
                            case core::FlowKind::call:
                            case core::FlowKind::conditional_call:
                            case core::FlowKind::indirect_call: branch_kind = "call"; break;
                            default: break;
                        }
                        value.insert_or_assign("branchKind", std::string{branch_kind});
                    }
                    entry = JsonValue{std::move(value)};
                    break;
                }
                case Kind::unknown_bytes: {
                    const auto expanded = show_unknown_bytes();
                    std::string bytes;
                    if (expanded) {
                        if (!unknown_bytes[index])
                            throw RpcError{-32001, "Expanded unknown Listing byte was not included in its image read"};
                        bytes = std::format("{:02x}", static_cast<unsigned int>(*unknown_bytes[index]));
                    }
                    const auto region = std::ranges::find_if(context_.memory_regions, [&](const auto& candidate) {
                        return candidate.range.contains(row.address);
                    });
                    const auto category = region != context_.memory_regions.end() && region->permissions.executable
                                              ? "CODE"
                                              : region != context_.memory_regions.end() && region->permissions.writable
                                                    ? "DATA"
                                                    : "RODATA";
                    entry = object({{"id", "byte." + address_text},
                                    {"position", static_cast<std::int64_t>(position)},
                                    {"address", address_text},
                                    {"byteLength", static_cast<std::int64_t>(row.byte_length)},
                                    {"bytes", std::move(bytes)},
                                    {"region", category},
                                    {"xrefs", JsonValue::Array{}},
                                    {"kind", "padding"},
                                    {"value", expanded ? "??" : "Unknown data (" +
                                                   std::to_string(row.byte_length) + " bytes)"}});
                    break;
                }
            }
            if (reference_error) {
                auto& fields = entry.object();
                fields.erase("xrefCount");
                fields.erase("xrefsTruncated");
                if (auto* function = entry.find("function"); function != nullptr && function->is_object())
                    function->object().erase("xrefCount");
            }
            entries.push_back(std::move(entry));
        }
        attach_bookmarks(entries, span);
        span.result(reference_error ? "page_returned_without_xrefs" : "page_returned");
        return object({{"imageId", context_.image_id},
                       {"startPosition", static_cast<std::int64_t>(begin)},
                       {"endPosition", static_cast<std::int64_t>(begin + entries.size())},
                       {"entries", std::move(entries)},
                       {"version", static_cast<std::int64_t>(context_.listing_version)}});
    }

    /// Returns the logical listing document over code/data rows and mapped PE segment headers.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @return Image identity, row count, mapped address bounds, version, and display settings.
    [[nodiscard]] JsonValue listing_info(const JsonValue& params) const {
        telemetry::Span span{"rpc.listing.info", telemetry::current_operation_id(), telemetry::SpanKind::server,
                             "rpc"};
        try {
            context_.validate_image(params);
        } catch (const RpcError&) {
            span.fail("Listing metadata request used an unknown image");
            throw;
        }
        if (context_.mixed_listing_count) {
            const auto count = context_.mixed_listing_count(show_unknown_bytes());
            if (!count)
                throw RpcError{-32001, "Unable to read the unified Listing count: " + count.error().message};
            JsonValue::Array segments;
            std::optional<core::Address> first_segment_start;
            std::optional<core::Address> last_segment_row_address;
            if (context_.mixed_listing_segments) {
                const auto selected = context_.mixed_listing_segments(show_unknown_bytes());
                if (!selected)
                    throw RpcError{-32001, "Unable to read unified Listing sections: " + selected.error().message};
                segments.reserve(selected->size());
                if (!selected->empty()) {
                    first_segment_start = selected->front().start;
                    last_segment_row_address = selected->back().end_row_address;
                }
                for (const auto& segment : *selected)
                    segments.push_back(object({{"id", "segment." + segment.id.value()},
                                               {"position", static_cast<std::int64_t>(segment.position)},
                                               {"address", context_.address_string(segment.start)},
                                               {"endAddress", context_.address_string(segment.end)},
                                               {"segmentName", segment.name},
                                               {"segmentEndPosition", static_cast<std::int64_t>(segment.end_position)}}));
            }
            std::string first_address{"0x0"};
            std::string last_address{"0x0"};
            if (*count != 0U) {
                if (first_segment_start && last_segment_row_address) {
                    // PE section metadata already resolves the first and last visible rows. Reusing those exact
                    // boundaries avoids decoding the first and last Listing scopes a second time on project open.
                    first_address = context_.address_string(*first_segment_start);
                    last_address = context_.address_string(*last_segment_row_address);
                } else {
                    if (!context_.mixed_listing_page)
                        throw RpcError{-32001, "The unified SQLite Listing page query is unavailable"};
                    const auto first = context_.mixed_listing_page(0U, 1U, show_unknown_bytes());
                    const auto last = context_.mixed_listing_page(*count - 1U, 1U, show_unknown_bytes());
                    if (!first)
                        throw RpcError{-32001, "Unable to read first unified Listing row: " + first.error().message};
                    if (!last)
                        throw RpcError{-32001, "Unable to read last unified Listing row: " + last.error().message};
                    if (first->rows.empty() || last->rows.empty())
                        throw RpcError{-32001, "Unified Listing rank returned an empty address-bounds page"};
                    first_address = context_.address_string(first->rows.front().address);
                    last_address = context_.address_string(last->rows.back().address);
                }
            } else if (!context_.memory_regions.empty()) {
                first_address = context_.address_string(context_.memory_regions.front().range.start);
                last_address = context_.address_string(context_.memory_regions.back().range.end);
            }
            span.attribute("recode.listing.total_row_count", static_cast<std::int64_t>(*count));
            span.attribute("recode.listing.segment_count", static_cast<std::int64_t>(segments.size()));
            span.result("sqlite_ranked_unified_listing");
            return object({{"imageId", context_.image_id},
                           {"entryCount", static_cast<std::int64_t>(*count)},
                           {"firstAddress", std::move(first_address)},
                           {"lastAddress", std::move(last_address)},
                           {"version", static_cast<std::int64_t>(context_.listing_version)},
                           {"segments", std::move(segments)},
                           {"settings", context_.settings}});
        }
        span.attribute("recode.listing.total_row_count", static_cast<std::int64_t>(logical_entry_count()));
        span.attribute("recode.listing.segment_count", static_cast<std::int64_t>(context_.memory_regions.size()));
        auto segments = listing_segment_metadata();
        span.attribute("recode.listing.segment_metadata_count", static_cast<std::int64_t>(segments.size()));
        span.result("ok");
        return object({{"imageId", context_.image_id},
                       {"entryCount", static_cast<std::int64_t>(logical_entry_count())},
                       {"firstAddress", first_address()},
                       {"lastAddress", last_address()},
                       {"version", static_cast<std::int64_t>(context_.listing_version)},
                       {"segments", std::move(segments)},
                       {"settings", context_.settings}});
    }

    /// Returns a bounded logical listing range over canonical instructions. XREF metadata is optional enrichment:
    /// if its SQLite batch read fails, the visible listing rows still return with empty XREF pages.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue listing_range(const JsonValue& params) const {
        telemetry::Span span{"rpc.listing.range", telemetry::current_operation_id(), telemetry::SpanKind::server,
                             "rpc"};
        context_.validate_image(params);
        const auto* start = params.find("startPosition");
        const auto* count = params.find("count");
        if (start == nullptr || count == nullptr || !start->is_number() || !count->is_number() ||
            start->integer() < 0 || count->integer() <= 0)
            throw RpcError{-32602, "listing range requires non-negative start and positive count"};
        const bool include_instruction_pcode = include_pcode(params);
        span.attribute("recode.listing.pcode_included", include_instruction_pcode);
        if (context_.mixed_listing_count) {
            const auto total = context_.mixed_listing_count(show_unknown_bytes());
            if (!total)
                throw RpcError{-32001, "Unable to read unified Listing count: " + total.error().message};
            const auto begin = std::min(static_cast<std::size_t>(start->integer()), *total);
            const auto requested = std::min<std::size_t>(static_cast<std::size_t>(count->integer()), 512U);
            const auto bounded_count = std::min(requested, *total - begin);
            span.attribute("recode.listing.requested_start_position", start->integer());
            span.attribute("recode.listing.requested_count", count->integer());
            span.attribute("recode.listing.effective_start_position", static_cast<std::int64_t>(begin));
            span.attribute("recode.listing.effective_end_position",
                           static_cast<std::int64_t>(begin + bounded_count));
            span.attribute("recode.listing.total_row_count", static_cast<std::int64_t>(*total));
            span.attribute("recode.listing.returned_row_count", static_cast<std::int64_t>(bounded_count));
            span.attribute("recode.listing.page_limit_applied", count->integer() > 512);
            span.attribute("recode.listing.unknown_byte_layout", show_unknown_bytes() ? "expanded" : "compact");
            return mixed_listing_range(begin, bounded_count, *total, include_instruction_pcode, span);
        }
        const auto total_count = logical_entry_count();
        const auto begin = std::min<std::size_t>(static_cast<std::size_t>(start->integer()), total_count);
        const auto end = std::min<std::size_t>(begin +
                                                   std::min<std::size_t>(static_cast<std::size_t>(count->integer()),
                                                                         512U),
                                               total_count);
        span.attribute("recode.listing.requested_start_position", start->integer());
        span.attribute("recode.listing.requested_count", count->integer());
        span.attribute("recode.listing.effective_start_position", static_cast<std::int64_t>(begin));
        span.attribute("recode.listing.effective_end_position", static_cast<std::int64_t>(end));
        span.attribute("recode.listing.total_row_count", static_cast<std::int64_t>(total_count));
        span.attribute("recode.listing.returned_row_count", static_cast<std::int64_t>(end - begin));
        span.attribute("recode.listing.page_limit_applied", count->integer() > 512);
        span.attribute("recode.listing.unknown_byte_layout", show_unknown_bytes() ? "expanded" : "compact");
        std::size_t indexed_owner_rows{};
        std::size_t fallback_owner_scans{};
        std::set<core::Address> unique_targets;
        std::set<core::Address> unique_instruction_addresses;
        for (std::size_t position = begin; position < end; ++position) {
            const auto physical = physical_index_at_position(position);
            if (!physical)
                continue;
            const auto& row = context_.listing_rows[*physical];
            if (row.function_header && row.function_index < context_.functions.size()) {
                unique_targets.insert(context_.functions[row.function_index].key.entry);
            } else if (row.data_row && row.symbol_index < context_.symbols.size() &&
                       context_.symbols[row.symbol_index].address) {
                unique_targets.insert(*context_.symbols[row.symbol_index].address);
            } else if (row.memory_region_index == ListingRow::no_memory_region_index && !row.function_header &&
                       !row.data_row && row.instruction_index < context_.instructions.size()) {
                const auto& address = context_.instructions[row.instruction_index].key.address;
                unique_targets.insert(address);
                unique_instruction_addresses.insert(address);
            }
        }
        std::vector<core::Address> instruction_addresses(unique_instruction_addresses.begin(),
                                                         unique_instruction_addresses.end());
        std::map<core::Address, core::FunctionSnapshot> prefetched_owners;
        if (context_.function_owners_batch && !instruction_addresses.empty()) {
            const auto owners = context_.function_owners_batch(instruction_addresses);
            if (!owners)
                throw RpcError{-32001, "Unable to resolve Listing function owners: " + owners.error().message};
            for (const auto& match : *owners) {
                if (match.address_index >= instruction_addresses.size() ||
                    !match.function.body.contains(instruction_addresses[match.address_index]))
                    throw RpcError{-32001, "Function-owner query returned an invalid Listing address match"};
                prefetched_owners.insert_or_assign(instruction_addresses[match.address_index], match.function);
            }
            span.attribute("recode.listing.function_owner_batch_match_count",
                           static_cast<std::int64_t>(prefetched_owners.size()));
        }
        span.attribute("recode.listing.function_owner_batch_address_count",
                       static_cast<std::int64_t>(instruction_addresses.size()));
        const std::vector<core::Address> target_addresses(unique_targets.begin(), unique_targets.end());
        auto reference_pages = context_.reference_pages_to(target_addresses, 0U, 8U);
        std::map<core::Address, core::ReferencePage> prefetched;
        std::optional<core::Error> reference_error;
        if (!reference_pages) {
            reference_error = reference_pages.error();
        } else if (reference_pages->size() != target_addresses.size()) {
            reference_error = core::Error::make(
                core::DiagnosticCode::projection_failure,
                "SQLite reference batch returned an inconsistent number of address pages");
        }
        if (reference_error) {
            // XREF badges are auxiliary to the instruction rows; a transient SQLite snapshot gap must not blank the
            // Listing page. Seed every target with an empty page so row formatting does not retry the failed lookup.
            span.attribute("recode.listing.xref.batch_status", "unavailable");
            span.attribute("recode.error.code",
                           std::string{core::diagnostic_code_name(reference_error->code)});
            telemetry::log(telemetry::Severity::warning, "listing",
                           "Listing rows returned without XREF metadata",
                           std::array{telemetry::Field{"recode.listing.xref.batch_status", std::string{"unavailable"}},
                                      telemetry::Field{"recode.listing.xref.batch_address_count",
                                                       static_cast<std::int64_t>(target_addresses.size())},
                                      telemetry::Field{"recode.error.code",
                                                       std::string{core::diagnostic_code_name(reference_error->code)}}});
            for (const auto& address : target_addresses)
                prefetched.emplace(address, core::ReferencePage{});
        } else {
            span.attribute("recode.listing.xref.batch_status", "available");
            for (std::size_t index = 0U; index < target_addresses.size(); ++index)
                prefetched.emplace(target_addresses[index], std::move((*reference_pages)[index]));
        }
        span.attribute("recode.listing.xref.batch_address_count", static_cast<std::int64_t>(target_addresses.size()));
        std::vector<std::optional<core::Byte>> unknown_page_bytes(end - begin);
        if (show_unknown_bytes()) {
            // Read adjacent unknown bytes as one bounded memory slice so the hot RPC path never performs a read per row.
            for (std::size_t position = begin; position < end;) {
                const auto first = unknown_run_at_position(position);
                if (!first) {
                    ++position;
                    continue;
                }
                const auto first_offset = first->second;
                auto run_end = position + 1U;
                while (run_end < end) {
                    const auto next = unknown_run_at_position(run_end);
                    if (!next || next->first != first->first || next->second != first_offset + run_end - position)
                        break;
                    ++run_end;
                }
                if (!context_.read_primary_image)
                    throw RpcError{-32001, "Primary image bytes are unavailable for unknown Listing rows"};
                const auto& span = context_.unknown_spans[first->first];
                const auto& region = context_.memory_regions[span.memory_region_index];
                const auto address = core::Address{region.range.start.space,
                                                   unknown_span_start_offset(span) + first_offset};
                const auto raw = context_.read_primary_image(address, run_end - position);
                if (!raw || raw->size() != run_end - position)
                    throw RpcError{-32001, raw ? "Primary image returned an incomplete byte read"
                                               : "Unable to read unknown Listing bytes: " + raw.error().message};
                for (std::size_t index{}; index < raw->size(); ++index)
                    unknown_page_bytes[position - begin + index] = raw->values()[index];
                position = run_end;
            }
        }
        JsonValue::Array entries;
        for (std::size_t position = begin; position < end; ++position) {
            JsonValue entry;
            if (const auto unknown = unknown_run_at_position(position)) {
                const auto& span = context_.unknown_spans[unknown->first];
                const auto& region = context_.memory_regions[span.memory_region_index];
                const auto address = core::Address{region.range.start.space,
                                                   unknown_span_start_offset(span) + unknown->second};
                const bool expanded = show_unknown_bytes();
                std::string bytes;
                if (expanded) {
                    const auto raw = unknown_page_bytes[position - begin];
                    if (!raw)
                        throw RpcError{-32001, "Unknown Listing byte was not included in its bounded image read"};
                    bytes = std::format("{:02x}", static_cast<unsigned int>(*raw));
                }
                const auto address_text = context_.address_string(address);
                const auto count = expanded ? 1U : span.byte_count;
                const auto category = region.permissions.executable
                                          ? "CODE"
                                          : region.permissions.writable ? "DATA" : "RODATA";
                entry = object({{"id", "byte." + address_text},
                                {"position", static_cast<std::int64_t>(position)},
                                {"address", address_text},
                                {"byteLength", static_cast<std::int64_t>(count)},
                                {"bytes", std::move(bytes)},
                                {"region", category},
                                {"xrefs", JsonValue::Array{}},
                                {"kind", "padding"},
                                {"value", expanded ? "??" : "Unknown data (" + std::to_string(count) + " bytes)"}});
            } else {
                const auto physical = physical_index_at_position(position);
                if (!physical)
                    throw RpcError{-32001, "Listing position does not resolve to a row"};
                const auto& row = context_.listing_rows[*physical];
                const core::FunctionSnapshot* owner{};
                const bool owner_resolved = context_.function_owners_batch && !row.function_header && !row.data_row &&
                                            row.memory_region_index == ListingRow::no_memory_region_index;
                if (owner_resolved && row.instruction_index < context_.instructions.size()) {
                    const auto found = prefetched_owners.find(
                        context_.instructions[row.instruction_index].key.address);
                    if (found != prefetched_owners.end())
                        owner = &found->second;
                }
                entry = listing_row_value(row, position, &prefetched,
                                          &indexed_owner_rows, &fallback_owner_scans, owner, owner_resolved,
                                          include_instruction_pcode);
            }
            if (reference_error) {
                // Omit unavailable counts so callers can distinguish a failed preview from a true zero-reference row.
                auto& fields = entry.object();
                fields.erase("xrefCount");
                fields.erase("xrefsTruncated");
                if (auto* function = entry.find("function"); function != nullptr && function->is_object())
                    function->object().erase("xrefCount");
            }
            entries.push_back(std::move(entry));
        }
        attach_bookmarks(entries, span);
        span.attribute("recode.listing.indexed_function_owner_rows",
                       static_cast<std::int64_t>(indexed_owner_rows));
        span.attribute("recode.listing.fallback_function_owner_scans",
                       static_cast<std::int64_t>(fallback_owner_scans));
        const auto page_result = end < total_count ? "page_returned_more_rows" : "page_reached_end";
        span.result(reference_error ? std::string{page_result} + "_without_xrefs" : page_result);
        return object({{"imageId", context_.image_id},
                       {"startPosition", static_cast<std::int64_t>(begin)},
                       {"endPosition", static_cast<std::int64_t>(end)},
                       {"entries", std::move(entries)},
                       {"version", static_cast<std::int64_t>(context_.listing_version)}});
    }

    /// Returns one bounded page of active chunk candidates, retaining alternative decodes at equal addresses.
    /// @param params JSON-RPC object with imageId, offset, limit, and optional traversal direction.
    /// @return Candidate metadata and decoded instructions from the pinned project query revision.
    /// @throws RpcError If request fields are invalid or the chunk-backed query cannot be read.
    [[nodiscard]] JsonValue listing_candidate_page(const JsonValue& params) const {
        telemetry::Span span{"rpc.listing.candidate_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "rpc"};
        context_.validate_image(params);
        const auto offset = nonnegative_index(params, "offset");
        const auto limit = positive_index(params, "limit");
        if (limit > core::contracts::maximum_listing_query_page_size)
            throw RpcError{-32602, "listing candidate limit must not exceed 512"};
        const auto direction = listing_query_direction(params);
        auto page = context_.listing_candidate_page(offset, limit, direction, {});
        if (!page)
            throw RpcError{-32001, "Unable to read listing candidate page: " + page.error().message};
        if (const auto valid = core::contracts::validate_listing_query_page(*page, offset, limit); !valid)
            throw RpcError{-32001, "Listing candidate provider returned an invalid page: " + valid.error().message};
        span.attribute("recode.listing.candidate.offset", static_cast<std::int64_t>(offset));
        span.attribute("recode.listing.candidate.limit", static_cast<std::int64_t>(limit));
        span.attribute("recode.listing.candidate.total_count", static_cast<std::int64_t>(page->total_count));
        span.attribute("recode.listing.candidate.returned_count", static_cast<std::int64_t>(page->records.size()));
        span.attribute("recode.listing.candidate.direction",
                       direction == core::contracts::ListingQueryDirection::forward ? "forward" : "reverse");
        span.result(page->has_more ? "page_returned_more_candidates" : "page_reached_end");
        return object({{"imageId", context_.image_id},
                       {"offset", static_cast<std::int64_t>(offset)},
                       {"totalCount", static_cast<std::int64_t>(page->total_count)},
                       {"direction", direction == core::contracts::ListingQueryDirection::forward ? "forward" : "reverse"},
                       {"hasMore", page->has_more},
                       {"candidates", listing_candidate_values(page->records)},
                       {"version", static_cast<std::int64_t>(context_.listing_version)}});
    }

    /// Returns a bounded chunk-backed candidate page using an address cursor and no full-range count.
    /// @param params JSON-RPC object with imageId, limit, optional start address or cursor, and direction.
    /// @return Candidate records, an exclusive continuation cursor, and a bounded has-more flag.
    [[nodiscard]] JsonValue listing_cursor_page(const JsonValue& params) const {
        telemetry::Span span{"rpc.listing.cursor_page", telemetry::current_operation_id(), telemetry::SpanKind::server,
                             "rpc"};
        context_.validate_image(params);
        const auto limit = positive_index(params, "limit");
        if (limit > core::contracts::maximum_listing_query_page_size)
            throw RpcError{-32602, "listing cursor page limit must not exceed 512"};
        const auto direction = listing_query_direction(params);
        std::optional<core::Address> start_address;
        if (params.find("addressSpace") != nullptr || params.find("startOffset") != nullptr) {
            const auto address_space = required_string(params, "addressSpace");
            if (address_space.empty() || address_space.size() > 128U)
                throw RpcError{-32602, "addressSpace must contain between one and 128 characters"};
            start_address = core::Address{core::AddressSpaceId{address_space}, unsigned_offset(params, "startOffset")};
        }
        std::optional<core::contracts::ListingQueryCursor> cursor;
        if (const auto* value = params.find("cursor"); value != nullptr) {
            if (!value->is_object())
                throw RpcError{-32602, "cursor must be an object"};
            const auto address_space = required_string(*value, "addressSpace");
            if (address_space.empty() || address_space.size() > 128U)
                throw RpcError{-32602, "cursor.addressSpace must contain between one and 128 characters"};
            const auto candidate_identity = required_string(*value, "candidateId");
            const auto producer_id = required_string(*value, "producerId");
            const auto module_id = required_string(*value, "moduleId");
            const auto provenance = required_string(*value, "provenance");
            const auto publication_sequence = nonnegative_index(*value, "publicationSequence");
            cursor = core::contracts::ListingQueryCursor{
                core::Address{core::AddressSpaceId{address_space}, unsigned_offset(*value, "addressOffset")},
                candidate_identity, static_cast<std::uint64_t>(publication_sequence), producer_id, module_id,
                provenance};
        }
        if (start_address && cursor)
            throw RpcError{-32602, "cursor and start address are mutually exclusive"};
        auto page = context_.listing_cursor_page(start_address, cursor, limit, direction, {});
        if (!page)
            throw RpcError{-32001, "Unable to read listing cursor page: " + page.error().message};
        if (page->records.size() > limit || (page->has_more && page->records.empty()))
            throw RpcError{-32001, "Listing cursor provider returned an invalid bounded page"};
        span.attribute("recode.listing.cursor.limit", static_cast<std::int64_t>(limit));
        span.attribute("recode.listing.cursor.direction",
                       direction == core::contracts::ListingQueryDirection::forward ? "forward" : "reverse");
        span.attribute("recode.listing.cursor.has_anchor", start_address.has_value() || cursor.has_value());
        span.attribute("recode.listing.cursor.returned_count", static_cast<std::int64_t>(page->records.size()));
        span.attribute("recode.listing.cursor.has_more", page->has_more);
        span.result(page->records.empty() ? "empty" : page->has_more ? "page_returned_more" : "page_reached_end");
        JsonValue::Object response{{"imageId", context_.image_id},
                                   {"direction", direction == core::contracts::ListingQueryDirection::forward
                                                     ? "forward"
                                                     : "reverse"},
                                   {"hasMore", page->has_more},
                                   {"candidates", listing_candidate_values(page->records)},
                                   {"version", static_cast<std::int64_t>(context_.listing_version)}};
        if (page->next_cursor) {
            const auto& next = *page->next_cursor;
            response.emplace("nextCursor",
                             object({{"addressSpace", std::string{next.address.space.name()}},
                                     {"addressOffset", std::to_string(next.address.offset)},
                                     {"candidateId", next.candidate_identity},
                                     {"publicationSequence",
                                      static_cast<std::int64_t>(next.publication_sequence)},
                                     {"producerId", next.producer_id},
                                     {"moduleId", next.module_id},
                                     {"provenance", next.provenance}}));
        }
        return JsonValue{std::move(response)};
    }

    /// Returns one bounded range page without collapsing candidate alternatives or address-space identity.
    /// @param params JSON-RPC object with imageId, addressSpace, startOffset, endOffset, offset, limit, and direction.
    /// @return All candidate boundaries overlapping the requested inclusive interval, up to the page limit.
    /// @throws RpcError If the interval or pagination fields are invalid or the provider fails.
    [[nodiscard]] JsonValue listing_candidate_range(const JsonValue& params) const {
        telemetry::Span span{"rpc.listing.candidate_range", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "rpc"};
        context_.validate_image(params);
        const auto address_space = required_string(params, "addressSpace");
        if (address_space.empty() || address_space.size() > 128U)
            throw RpcError{-32602, "addressSpace must contain between one and 128 characters"};
        const auto start = unsigned_offset(params, "startOffset");
        const auto end = unsigned_offset(params, "endOffset");
        const auto offset = nonnegative_index(params, "offset");
        const auto limit = positive_index(params, "limit");
        if (start > end)
            throw RpcError{-32602, "listing candidate range startOffset must not exceed endOffset"};
        if (limit > core::contracts::maximum_listing_query_page_size)
            throw RpcError{-32602, "listing candidate limit must not exceed 512"};
        const auto direction = listing_query_direction(params);
        const core::contracts::ListingQueryRange request{core::AddressSpaceId{address_space}, start, end, offset,
                                                         limit, direction};
        auto page = context_.listing_candidate_range(request, {});
        if (!page)
            throw RpcError{-32001, "Unable to read listing candidate range: " + page.error().message};
        if (const auto valid = core::contracts::validate_listing_query_page(*page, offset, limit); !valid)
            throw RpcError{-32001, "Listing candidate provider returned an invalid range page: " +
                                       valid.error().message};
        span.attribute("recode.listing.candidate.range_space", address_space);
        span.attribute("recode.listing.candidate.range_offset", static_cast<std::int64_t>(offset));
        span.attribute("recode.listing.candidate.range_limit", static_cast<std::int64_t>(limit));
        span.attribute("recode.listing.candidate.range_total_count", static_cast<std::int64_t>(page->total_count));
        span.result(page->has_more ? "range_page_returned_more_candidates" : "range_page_reached_end");
        return object({{"imageId", context_.image_id},
                       {"addressSpace", address_space},
                       {"offset", static_cast<std::int64_t>(offset)},
                       {"totalCount", static_cast<std::int64_t>(page->total_count)},
                       {"direction", direction == core::contracts::ListingQueryDirection::forward ? "forward" : "reverse"},
                       {"hasMore", page->has_more},
                       {"candidates", listing_candidate_values(page->records)},
                       {"version", static_cast<std::int64_t>(context_.listing_version)}});
    }

    /// Returns all chunk candidates covering an address or the bounds of a known undecoded gap.
    /// @param params JSON-RPC object with imageId, addressSpace, and unsigned decimal or hexadecimal offset.
    /// @return Overlapping candidate instructions, known gap bounds, and listing version.
    /// @throws RpcError If address identity is invalid or the provider fails.
    [[nodiscard]] JsonValue listing_candidate_address(const JsonValue& params) const {
        telemetry::Span span{"rpc.listing.candidate_address", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "rpc"};
        context_.validate_image(params);
        const auto address_space = required_string(params, "addressSpace");
        if (address_space.empty() || address_space.size() > 128U)
            throw RpcError{-32602, "addressSpace must contain between one and 128 characters"};
        const core::Address address{core::AddressSpaceId{address_space}, unsigned_offset(params, "offset")};
        auto lookup = context_.listing_candidate_address(address, {});
        if (!lookup)
            throw RpcError{-32001, "Unable to resolve listing candidates: " + lookup.error().message};
        JsonValue gap{nullptr};
        if (lookup->undecoded_gap)
            gap = object({{"startOffset", std::to_string(lookup->undecoded_gap->start.offset)},
                          {"endOffset", std::to_string(lookup->undecoded_gap->end.offset)}});
        span.attribute("recode.listing.candidate.address_space", address_space);
        span.attribute("recode.listing.candidate.address_candidate_count",
                       static_cast<std::int64_t>(lookup->candidates.size()));
        span.result(!lookup->candidates.empty() ? "candidate_found" : lookup->undecoded_gap ? "known_gap" : "unmapped");
        return object({{"imageId", context_.image_id},
                       {"addressSpace", address_space},
                       {"offset", std::to_string(address.offset)},
                       {"candidates", listing_candidate_values(lookup->candidates)},
                       {"undecodedGap", std::move(gap)},
                       {"version", static_cast<std::int64_t>(context_.listing_version)}});
    }

    /// Returns one bounded incoming-XREF page from the canonical target-to-source index.
    /// @param params JSON-RPC object containing imageId, address, offset, and limit.
    /// @return Exact typed references, total count, continuation state, and listing version.
    /// @throws RpcError If the image, target address, offset, or page limit is invalid.
    [[nodiscard]] JsonValue listing_xrefs(const JsonValue& params) const {
        telemetry::Span span{"rpc.listing.xrefs", telemetry::current_operation_id(), telemetry::SpanKind::server,
                             "rpc"};
        context_.validate_image(params);
        const auto* offset_value = params.find("offset");
        const auto* limit_value = params.find("limit");
        // Validate signed values before conversion so malformed offsets cannot wrap into a huge size_t.
        if (offset_value == nullptr || limit_value == nullptr || !offset_value->is_number() ||
            !limit_value->is_number() || offset_value->integer() < 0 || limit_value->integer() <= 0)
            throw RpcError{-32602, "listing XREFs require a non-negative offset and positive limit"};

        constexpr std::size_t maximum_page_size{64U};
        const auto offset = static_cast<std::size_t>(offset_value->integer());
        const auto limit = std::min<std::size_t>(static_cast<std::size_t>(limit_value->integer()), maximum_page_size);
        const auto target = context_.parse_address(required_string(params, "address"));
        const auto target_position = listing_position(target);
        const auto target_id = target_position ? listing_entry_id_at(*target_position)
                                               : "entry." + context_.address_string(target);
        const auto page_result = context_.reference_page_to(target, offset, limit);
        if (!page_result)
            throw RpcError{-32001, "Unable to read Listing XREF page: " + page_result.error().message};
        const auto& page = *page_result;
        JsonValue::Array references;
        references.reserve(page.references.size());
        for (const auto& reference : page.references)
            references.push_back(xref_value(reference, target_id));
        const auto next_offset = offset + references.size();
        const bool has_more = next_offset < page.total_count;
        span.attribute("recode.listing.xref.offset", static_cast<std::int64_t>(offset));
        span.attribute("recode.listing.xref.page_limit", static_cast<std::int64_t>(limit));
        span.attribute("recode.listing.xref.total_count", static_cast<std::int64_t>(page.total_count));
        span.attribute("recode.listing.xref.returned_count", static_cast<std::int64_t>(references.size()));
        span.result(has_more ? "page_returned_more_references" : "page_reached_end");
        return object({{"imageId", context_.image_id},
                       {"address", context_.address_string(target)},
                       {"offset", static_cast<std::int64_t>(offset)},
                       {"totalCount", static_cast<std::int64_t>(page.total_count)},
                       {"references", std::move(references)},
                       {"hasMore", has_more},
                       {"nextOffset", static_cast<std::int64_t>(next_offset)},
                       {"version", static_cast<std::int64_t>(context_.listing_version)}});
    }

    /// Resolves a real instruction address through the sorted listing index.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @return The logical listing row owning the requested address, or a bounded invalid-parameter error.
    [[nodiscard]] JsonValue listing_resolve_position(const JsonValue& params) const {
        telemetry::Span span{"rpc.listing.resolve_position", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "rpc"};
        span.attribute("recode.listing.total_row_count", static_cast<std::int64_t>(logical_entry_count()));
        context_.validate_image(params);
        const auto address = context_.parse_address(required_string(params, "address"));
        if (context_.mixed_listing_positions) {
            const std::array addresses{address};
            const auto positions = context_.mixed_listing_positions(addresses, show_unknown_bytes());
            if (!positions)
                throw RpcError{-32001, "Unable to resolve Listing position: " + positions.error().message};
            if (positions->size() != 1U || !positions->front()) {
                span.result("address_not_found");
                throw RpcError{-32602, "Address does not identify a listing entry"};
            }
            const auto position = *positions->front();
            const auto page = context_.mixed_listing_page(position, 1U, show_unknown_bytes());
            if (!page || page->rows.size() != 1U)
                throw RpcError{-32001, page ? "Listing position has no row"
                                            : "Unable to read Listing position: " + page.error().message};
            span.attribute("recode.listing.total_row_count",
                           static_cast<std::int64_t>(logical_entry_count()));
            span.result("position_resolved");
            return object({{"imageId", context_.image_id},
                           {"position", static_cast<std::int64_t>(position)},
                           {"entryId", mixed_listing_entry_id(page->rows.front())},
                           {"address", context_.address_string(page->rows.front().address)}});
        }
        const auto position = listing_position(address);
        if (!position) {
            span.result("address_not_found");
            throw RpcError{-32602, "Address does not identify a listing entry"};
        }
        const auto resolved_address = listing_address_at(*position);
        span.result("position_resolved");
        return object(
            {{"imageId", context_.image_id},
             {"position", static_cast<std::int64_t>(*position)},
             {"entryId", listing_entry_id_at(*position)},
             {"address", context_.address_string(resolved_address)}});
    }

    /// Resolves a bounded source-selection batch through one indexed rank-prefix operation.
    /// @param params JSON-RPC object containing an image ID and at most 512 addresses.
    /// @return Input-ordered canonical addresses and nullable exact or containing Listing positions.
    [[nodiscard]] JsonValue listing_resolve_positions(const JsonValue& params) const {
        telemetry::Span span{"rpc.listing.resolve_positions", telemetry::current_operation_id(),
                             telemetry::SpanKind::server, "rpc"};
        context_.validate_image(params);
        const auto* requested = params.find("addresses");
        if (requested == nullptr || !requested->is_array())
            throw RpcError{-32602, "listing resolvePositions requires an addresses array"};
        if (requested->array().size() > core::contracts::maximum_listing_query_page_size)
            throw RpcError{-32602, "listing resolvePositions accepts at most 512 addresses"};
        std::vector<core::Address> addresses;
        addresses.reserve(requested->array().size());
        for (const auto& value : requested->array()) {
            if (!value.is_string())
                throw RpcError{-32602, "listing resolvePositions addresses must be strings"};
            addresses.push_back(context_.parse_address(value.string()));
        }

        core::Result<std::vector<std::optional<std::size_t>>> resolved =
            std::vector<std::optional<std::size_t>>{};
        if (context_.mixed_listing_positions) {
            resolved = context_.mixed_listing_positions(addresses, show_unknown_bytes());
        } else {
            std::vector<std::optional<std::size_t>> positions;
            positions.reserve(addresses.size());
            for (const auto& address : addresses)
                positions.push_back(listing_position(address));
            resolved = std::move(positions);
        }
        if (!resolved)
            throw RpcError{-32001, "Unable to resolve Listing positions: " + resolved.error().message};
        if (resolved->size() != addresses.size())
            throw RpcError{-32001, "Listing batch position query returned an invalid result count"};

        JsonValue::Array positions;
        positions.reserve(addresses.size());
        for (std::size_t index{}; index < addresses.size(); ++index) {
            const auto position = (*resolved)[index];
            if (position && *position > static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))
                throw RpcError{-32001, "Listing position exceeds the JSON integer range"};
            positions.push_back(object({
                {"address", context_.address_string(addresses[index])},
                {"position", position ? JsonValue{static_cast<std::int64_t>(*position)} : JsonValue{nullptr}}}));
        }
        span.attribute("recode.listing.requested_address_count", static_cast<std::int64_t>(addresses.size()));
        span.attribute("recode.listing.resolved_address_count",
                       static_cast<std::int64_t>(std::ranges::count_if(*resolved, [](const auto& value) {
                           return value.has_value();
                       })));
        span.result("positions_resolved");
        return object({{"imageId", context_.image_id}, {"positions", std::move(positions)}});
    }

    /// Returns bounded control-flow edges selected from the unified source and destination reference indexes.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @return A versioned edge page limited by the request range and reference scan budget.
    [[nodiscard]] JsonValue listing_edges(const JsonValue& params) const {
        telemetry::Span span{"rpc.listing.edges", telemetry::current_operation_id(), telemetry::SpanKind::server,
                             "rpc"};
        context_.validate_image(params);
        span.attribute("recode.listing.edge.reference_query_mode",
                       context_.control_flow_reference_pages_to && context_.control_flow_reference_pages_from
                           ? "sqlite_control_flow_index"
                           : "general_reference_fallback");
        const auto* start = params.find("startPosition");
        const auto* end = params.find("endPosition");
        if (start == nullptr || end == nullptr || !start->is_number() || !end->is_number())
            throw RpcError{-32602, "listing edges require startPosition and endPosition"};
        if (context_.mixed_listing_count && context_.mixed_listing_page) {
            using Kind = core::contracts::ListingViewRowKind;
            const auto total_result = context_.mixed_listing_count(show_unknown_bytes());
            if (!total_result)
                throw RpcError{-32001, "Unable to read unified Listing count: " + total_result.error().message};
            const auto total = *total_result;
            const auto range_start = std::min<std::size_t>(
                total, static_cast<std::size_t>(std::max<std::int64_t>(0, start->integer())));
            const auto requested_end = std::max<std::int64_t>(start->integer(), end->integer());
            const auto range_end = std::min<std::size_t>(
                total, range_start + std::min<std::size_t>(
                           static_cast<std::size_t>(std::max<std::int64_t>(0, requested_end -
                                                                                  static_cast<std::int64_t>(range_start))),
                           512U));
            const auto row_count = range_end - range_start;
            const auto page = row_count == 0U
                                  ? core::Result<core::contracts::ListingViewPage>{
                                        core::contracts::ListingViewPage{range_start, total, {}}}
                                  : context_.mixed_listing_page(range_start, row_count, show_unknown_bytes());
            if (!page)
                throw RpcError{-32001, "Unable to read Listing edge window: " + page.error().message};

            std::set<core::Address> source_addresses;
            std::set<core::Address> target_addresses;
            std::map<core::Address, std::string> visible_ids;
            std::map<core::Address, std::string> visible_mnemonics;
            std::map<core::Address, core::FlowInfo> visible_instruction_flows;
            std::map<core::Address, std::size_t> visible_positions;
            std::map<core::Address, std::uint8_t> visible_row_priorities;
            std::optional<core::Address> first_visible_address;
            std::optional<core::Address> last_visible_address;
            for (std::size_t row_index{}; row_index < page->rows.size(); ++row_index) {
                const auto& row = page->rows[row_index];
                // Headers are before their entry instruction in the mixed-row document. For edge targets, keep
                // address resolution attached to the instruction row whenever both are visible at that address.
                const auto priority = row.kind == Kind::instruction       ? std::uint8_t{3U}
                                      : row.kind == Kind::data_symbol      ? std::uint8_t{2U}
                                      : row.kind == Kind::function_header  ? std::uint8_t{1U}
                                                                           : std::uint8_t{0U};
                const auto previous_priority = visible_row_priorities.find(row.address);
                const bool replace_visible =
                    previous_priority == visible_row_priorities.end() || previous_priority->second < priority;
                if (replace_visible) {
                    visible_row_priorities.insert_or_assign(row.address, priority);
                    visible_ids.insert_or_assign(row.address, mixed_listing_entry_id(row));
                }
                if (row.kind != Kind::segment_header && row.kind != Kind::unknown_bytes) {
                    const auto previous_position = visible_positions.find(row.address);
                    if (previous_position == visible_positions.end() || replace_visible)
                        visible_positions.insert_or_assign(row.address, range_start + row_index);
                    if (!first_visible_address)
                        first_visible_address = row.address;
                    last_visible_address = row.address;
                    target_addresses.insert(row.address);
                }
                if (row.kind == Kind::instruction) {
                    source_addresses.insert(row.address);
                    if (const auto* record = std::get_if<core::contracts::ListingQueryRecord>(&row.payload)) {
                        visible_mnemonics.try_emplace(row.address, record->instruction.mnemonic);
                        visible_instruction_flows.try_emplace(row.address, record->instruction.flow);
                    }
                }
            }

            JsonValue::Array edges;
            std::set<std::string> emitted;
            std::vector<core::Reference> candidates;
            constexpr std::size_t page_size{64U};
            constexpr std::size_t reference_scan_budget{8192U};
            constexpr std::size_t candidate_limit{513U};
            std::size_t scanned{};
            std::optional<core::Error> reference_error;
            std::string reference_failure_stage;
            const auto fail_reference_query = [&](std::string_view stage, core::Error error) {
                reference_failure_stage = stage;
                reference_error = std::move(error);
            };
            const auto collect = [&](const auto& address_set, const auto& query_pages, std::string_view direction) {
                std::vector<core::Address> active(address_set.begin(), address_set.end());
                std::size_t offset{};
                while (!active.empty() && scanned < reference_scan_budget && candidates.size() < candidate_limit) {
                    const auto limit = std::min(page_size, reference_scan_budget - scanned);
                    const auto selected = query_pages(active, offset, limit);
                    if (!selected) {
                        fail_reference_query(direction == "source" ? "source_page_query" : "target_page_query",
                                             selected.error());
                        return;
                    }
                    if (selected->size() != active.size()) {
                        fail_reference_query(
                            direction == "source" ? "source_page_shape" : "target_page_shape",
                            core::Error::make(core::DiagnosticCode::projection_failure,
                                              "SQLite Listing edge batch returned an inconsistent address count"));
                        return;
                    }
                    std::vector<core::Address> next;
                    for (std::size_t index{}; index < active.size(); ++index) {
                        const auto& reference_page = (*selected)[index];
                        if (reference_page.offset != offset ||
                            (reference_page.total_count > offset && reference_page.references.empty())) {
                            fail_reference_query(
                                direction == "source" ? "source_page_contents" : "target_page_contents",
                                core::Error::make(core::DiagnosticCode::projection_failure,
                                                  "SQLite Listing edge batch returned an incomplete reference page"));
                            return;
                        }
                        for (const auto& reference : reference_page.references) {
                            if (scanned >= reference_scan_budget || candidates.size() >= candidate_limit)
                                break;
                            ++scanned;
                            if (!reference.target ||
                                (!core::is_jump_reference(reference.kind) && !core::is_call_reference(reference.kind)) ||
                                !emitted.insert(reference.id.value()).second)
                                continue;
                            const auto selected_flow = visible_instruction_flows.find(reference.source);
                            if (selected_flow != visible_instruction_flows.end() && selected_flow->second.target &&
                                selected_flow->second.target != reference.target)
                                continue;
                            if (selected_flow != visible_instruction_flows.end() &&
                                selected_flow->second.kind != core::FlowKind::none &&
                                selected_flow->second.kind != core::FlowKind::return_op) {
                                const auto flow_kind = selected_flow->second.kind;
                                const bool selected_call = flow_kind == core::FlowKind::call ||
                                                           flow_kind == core::FlowKind::conditional_call ||
                                                           flow_kind == core::FlowKind::indirect_call;
                                const bool selected_conditional = flow_kind == core::FlowKind::conditional_branch ||
                                                                 flow_kind == core::FlowKind::conditional_call;
                                const bool reference_conditional =
                                    reference.kind == core::ReferenceKind::conditional_jump ||
                                    reference.kind == core::ReferenceKind::conditional_call ||
                                    reference.kind == core::ReferenceKind::conditional_computed_jump ||
                                    reference.kind == core::ReferenceKind::conditional_computed_call;
                                if (selected_call != core::is_call_reference(reference.kind) ||
                                    selected_conditional != reference_conditional)
                                    continue;
                            }
                            candidates.push_back(reference);
                        }
                        if (reference_page.total_count - std::min(reference_page.total_count, offset) >
                            reference_page.references.size())
                            next.push_back(active[index]);
                    }
                    if (next.empty())
                        break;
                    offset += limit;
                    active = std::move(next);
                }
            };
            const auto& source_reference_query = context_.control_flow_reference_pages_from
                                                     ? context_.control_flow_reference_pages_from
                                                     : context_.reference_pages_from;
            const auto& target_reference_query = context_.control_flow_reference_pages_to
                                                     ? context_.control_flow_reference_pages_to
                                                     : context_.reference_pages_to;
            collect(source_addresses, source_reference_query, "source");
            if (!reference_error && scanned < reference_scan_budget && candidates.size() < candidate_limit)
                collect(target_addresses, target_reference_query, "target");

            std::set<core::Address> endpoint_set;
            std::set<std::string> emitted_routes;
            for (const auto& reference : candidates) {
                endpoint_set.insert(reference.source);
                if (reference.target)
                    endpoint_set.insert(*reference.target);
            }
            std::vector<core::Address> endpoints(endpoint_set.begin(), endpoint_set.end());
            std::map<core::Address, std::size_t> positions_by_address;
            std::set<core::Address> unresolved_visible_endpoints;
            const auto address_less = [](const core::Address& left, const core::Address& right) {
                if (left.space.name() != right.space.name())
                    return left.space.name() < right.space.name();
                return left.offset < right.offset;
            };
            for (const auto& address : endpoints) {
                if (const auto visible = visible_positions.find(address); visible != visible_positions.end()) {
                    positions_by_address.emplace(address, visible->second);
                    continue;
                }
                if (first_visible_address && address_less(address, *first_visible_address)) {
                    if (range_start > 0U)
                        positions_by_address.emplace(address, range_start - 1U);
                    continue;
                }
                if (last_visible_address && address_less(*last_visible_address, address)) {
                    if (range_end < total)
                        positions_by_address.emplace(address, range_end);
                    continue;
                }
                unresolved_visible_endpoints.insert(address);
            }
            if (!reference_error && context_.mixed_listing_positions && !unresolved_visible_endpoints.empty()) {
                std::vector<core::Address> unresolved(unresolved_visible_endpoints.begin(),
                                                     unresolved_visible_endpoints.end());
                for (std::size_t offset{}; offset < unresolved.size(); offset += 512U) {
                    const auto batch = std::span<const core::Address>{unresolved}.subspan(
                        offset, std::min<std::size_t>(512U, unresolved.size() - offset));
                    const auto positions = context_.mixed_listing_positions(batch, show_unknown_bytes());
                    if (!positions) {
                        fail_reference_query("mixed_listing_position_query", positions.error());
                        break;
                    }
                    if (positions->size() != batch.size()) {
                        fail_reference_query(
                            "mixed_listing_position_shape",
                            core::Error::make(core::DiagnosticCode::projection_failure,
                                              "Unified Listing edge position batch returned an inconsistent address count"));
                        break;
                    }
                    for (std::size_t index{}; index < positions->size(); ++index)
                        if ((*positions)[index])
                            positions_by_address.insert_or_assign(batch[index], *(*positions)[index]);
                }
            }
            span.attribute("recode.listing.edge.endpoint_count", static_cast<std::int64_t>(endpoints.size()));
            span.attribute("recode.listing.edge.endpoint_position_lookup_count",
                           static_cast<std::int64_t>(unresolved_visible_endpoints.size()));
            span.attribute("recode.listing.edge.endpoint_position_mode", "visible_rows_and_viewport_boundary");
            if (reference_error) {
                span.attribute("recode.listing.edge.reference_batch_status", "unavailable");
                span.attribute("recode.error.code", std::string{core::diagnostic_code_name(reference_error->code)});
                span.attribute("recode.listing.edge.failure_stage", reference_failure_stage);
                span.attribute("recode.listing.edge.failure_message", reference_error->message.substr(0U, 256U));
                span.attribute("recode.listing.edge.visible_row_count", static_cast<std::int64_t>(page->rows.size()));
                span.attribute("recode.listing.edge.candidate_count", static_cast<std::int64_t>(candidates.size()));
                span.result("references_unavailable");
                return object({{"imageId", context_.image_id}, {"edges", JsonValue::Array{}},
                               {"version", static_cast<std::int64_t>(context_.listing_version)}});
            }

            for (const auto& reference : candidates) {
                if (!reference.target)
                    continue;
                const auto source = positions_by_address.find(reference.source);
                const auto target = positions_by_address.find(*reference.target);
                if (source == positions_by_address.end() || target == positions_by_address.end() ||
                    (source->second < range_start || source->second >= range_end) &&
                        (target->second < range_start || target->second >= range_end))
                    continue;
                const bool call = core::is_call_reference(reference.kind);
                const bool conditional = reference.kind == core::ReferenceKind::conditional_jump ||
                                         reference.kind == core::ReferenceKind::conditional_call ||
                                         reference.kind == core::ReferenceKind::conditional_computed_jump ||
                                         reference.kind == core::ReferenceKind::conditional_computed_call;
                const std::string_view kind = call ? "call" : conditional ? "conditional" : "unconditional";
                const auto route_identity = context_.address_string(reference.source) + "|" +
                                            context_.address_string(*reference.target) + "|" + std::string{kind};
                // Distinct candidate publications can retain separate reference IDs for the same rendered route.
                if (!emitted_routes.insert(route_identity).second)
                    continue;
                const std::string_view reference_type = call ? "call" : "jump";
                const std::string_view source_kind = call ? "call" : conditional ? "conditional-branch"
                                                                                   : "unconditional-branch";
                std::string label{core::reference_kind_name(reference.kind)};
                std::ranges::replace(label, '_', ' ');
                const auto source_id = visible_ids.contains(reference.source)
                                           ? visible_ids.at(reference.source)
                                           : "entry." + context_.address_string(reference.source);
                const auto target_id = visible_ids.contains(*reference.target)
                                           ? visible_ids.at(*reference.target)
                                           : "entry." + context_.address_string(*reference.target);
                auto edge = object({{"id", "edge." + reference.id.value()},
                                    {"sourceId", source_id},
                                    {"targetId", target_id},
                                    {"sourceAddress", context_.address_string(reference.source)},
                                    {"targetAddress", context_.address_string(*reference.target)},
                                    {"sourcePosition", static_cast<std::int64_t>(source->second)},
                                    {"targetPosition", static_cast<std::int64_t>(target->second)},
                                    {"kind", std::string(kind)},
                                    {"referenceType", std::string(reference_type)},
                                    {"sourceInstructionKind", std::string(source_kind)},
                                    {"label", std::move(label)}});
                if (const auto mnemonic = visible_mnemonics.find(reference.source);
                    mnemonic != visible_mnemonics.end())
                    edge.object().emplace("sourceMnemonic", mnemonic->second);
                edges.push_back(std::move(edge));
                if (edges.size() == 512U)
                    break;
            }
            span.attribute("recode.listing.edge.effective_start_position", static_cast<std::int64_t>(range_start));
            span.attribute("recode.listing.edge.effective_end_position", static_cast<std::int64_t>(range_end));
            span.attribute("recode.listing.edge.reference_scan_count", static_cast<std::int64_t>(scanned));
            span.attribute("recode.listing.edge.returned_count", static_cast<std::int64_t>(edges.size()));
            span.attribute("recode.listing.edge.reference_batch_status", "available");
            span.result("complete");
            return object({{"imageId", context_.image_id}, {"edges", std::move(edges)},
                           {"version", static_cast<std::int64_t>(context_.listing_version)}});
        }
        const auto total_count = logical_entry_count();
        const auto range_start = std::min<std::size_t>(
            total_count, static_cast<std::size_t>(std::max<std::int64_t>(0, start->integer())));
        const auto range_end = std::max(
            range_start,
            std::min<std::size_t>(total_count,
                                  static_cast<std::size_t>(std::max<std::int64_t>(0, end->integer()))));
        span.attribute("recode.listing.edge.requested_start_position", start->integer());
        span.attribute("recode.listing.edge.requested_end_position", end->integer());
        span.attribute("recode.listing.edge.effective_start_position", static_cast<std::int64_t>(range_start));
        span.attribute("recode.listing.edge.effective_end_position", static_cast<std::int64_t>(range_end));
        span.attribute("recode.listing.edge.indexed_row_count", static_cast<std::int64_t>(range_end - range_start));
        JsonValue::Array edges;
        std::set<std::string> emitted_reference_ids;
        std::set<std::string> emitted_route_identities;
        std::set<core::Address> source_addresses;
        std::set<core::Address> target_addresses;
        for (std::size_t position = range_start; position < range_end; ++position) {
            const auto physical = physical_index_at_position(position);
            if (!physical)
                continue;
            const auto& row = context_.listing_rows[*physical];
            if (row.memory_region_index == ListingRow::no_memory_region_index && !row.function_header)
                target_addresses.insert(listing_row_address(row));
            if (row.memory_region_index == ListingRow::no_memory_region_index && !row.function_header &&
                !row.data_row && row.instruction_index < context_.instructions.size())
                source_addresses.insert(context_.instructions[row.instruction_index].key.address);
        }
        // Keep only resolvable control-flow rows whose source or destination touches the requested visible window.
        const auto append_edge = [&](const core::Reference& reference) {
            if (!reference.target || (!core::is_jump_reference(reference.kind) && !core::is_call_reference(reference.kind)) ||
                !emitted_reference_ids.insert(reference.id.value()).second)
                return;
            const auto source_instruction = std::ranges::lower_bound(
                context_.instructions, reference.source, std::ranges::less{},
                [](const core::Instruction& instruction) -> const core::Address& {
                    return instruction.key.address;
                });
            if (source_instruction == context_.instructions.end() ||
                source_instruction->key.address != reference.source)
                return;
            const auto source_index = static_cast<std::size_t>(source_instruction - context_.instructions.begin());
            if (source_index >= context_.instructions.size())
                return;
            const auto source_position = listing_instruction_position(source_index);
            if (!source_position)
                return;
            const auto target_position = listing_position(*reference.target);
            if (!target_position || (*source_position < range_start && *target_position < range_start) ||
                (*source_position >= range_end && *target_position >= range_end))
                return;
            const auto& source = context_.instructions[source_index];
            const auto source_row_position = listing_position(source.key.address);
            if (!source_row_position)
                return;
            const auto source_id = listing_entry_id_at(*source_row_position);
            const auto target_address = listing_address_at(*target_position);
            const auto target_id = listing_entry_id_at(*target_position);
            const bool call = core::is_call_reference(reference.kind);
            const bool conditional = reference.kind == core::ReferenceKind::conditional_jump ||
                                     reference.kind == core::ReferenceKind::conditional_call ||
                                     reference.kind == core::ReferenceKind::conditional_computed_jump ||
                                     reference.kind == core::ReferenceKind::conditional_computed_call;
            const std::string_view kind = call ? "call" : conditional ? "conditional" : "unconditional";
            const auto route_identity = context_.address_string(reference.source) + "|" +
                                        context_.address_string(*reference.target) + "|" + std::string{kind};
            // Analyzer and candidate projections may preserve distinct IDs for one visible machine-code edge.
            if (!emitted_route_identities.insert(route_identity).second)
                return;
            const std::string_view reference_type = call ? "call" : "jump";
            const std::string_view source_kind = call ? "call" : conditional ? "conditional-branch"
                                                                         : "unconditional-branch";
            std::string label{core::reference_kind_name(reference.kind)};
            std::ranges::replace(label, '_', ' ');
            edges.push_back(object({{"id", "edge." + reference.id.value()},
                                    {"sourceId", source_id},
                                    {"targetId", target_id},
                                    {"sourceAddress", context_.address_string(source.key.address)},
                                    {"targetAddress", context_.address_string(target_address)},
                                    {"sourcePosition", static_cast<std::int64_t>(*source_position)},
                                    {"targetPosition", static_cast<std::int64_t>(*target_position)},
                                    {"kind", std::string(kind)},
                                    {"referenceType", std::string(reference_type)},
                                    {"sourceInstructionKind", std::string(source_kind)},
                                    {"sourceMnemonic", source.mnemonic},
                                    {"label", std::move(label)}}));
        };
        constexpr std::size_t page_size{64U};
        constexpr std::size_t reference_scan_budget{8192U};
        constexpr std::size_t candidate_limit{513U};
        std::size_t scanned_reference_count{};
        std::optional<core::Error> reference_error;
        std::string_view failed_direction;
        // Page every visible address bucket together so moving reference reads to SQLite does not recreate the old
        // per-row query pattern for flow edges.
        /// Batches one direction of the visible edge window and captures the first optional-projection failure.
        /// @param addresses Unique source or target addresses selected from the visible listing rows.
        /// @param query_batch Indexed SQLite batch reader for the supplied address direction.
        /// @param direction Stable bounded label retained for degraded-result telemetry.
        /// @return Nothing; appends edges until its scan bounds are reached or records a reference error.
        const auto collect_indexed = [&](const auto& addresses, const auto& query_batch,
                                         std::string_view direction) {
            std::vector<core::Address> active_addresses(addresses.begin(), addresses.end());
            std::size_t offset{};
            while (!active_addresses.empty() && scanned_reference_count < reference_scan_budget &&
                   edges.size() < candidate_limit) {
                const auto page_limit =
                    std::min(page_size, reference_scan_budget - scanned_reference_count);
                auto result = query_batch(active_addresses, offset, page_limit);
                if (!result) {
                    reference_error = result.error();
                    failed_direction = direction;
                    return;
                }
                if (result->size() != active_addresses.size()) {
                    reference_error = core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "SQLite flow-reference batch returned an inconsistent address count");
                    failed_direction = direction;
                    return;
                }
                std::vector<core::Address> next_addresses;
                for (std::size_t index = 0U; index < active_addresses.size(); ++index) {
                    const auto& page = (*result)[index];
                    if (page.offset != offset || (page.total_count > offset && page.references.empty())) {
                        reference_error = core::Error::make(
                            core::DiagnosticCode::projection_failure,
                            "SQLite flow-reference batch returned an incomplete page");
                        failed_direction = direction;
                        return;
                    }
                    for (const auto& reference : page.references) {
                        if (scanned_reference_count >= reference_scan_budget || edges.size() >= candidate_limit)
                            return;
                        ++scanned_reference_count;
                        append_edge(reference);
                    }
                    if (page.total_count - std::min(page.total_count, offset) > page.references.size())
                        next_addresses.push_back(active_addresses[index]);
                }
                if (next_addresses.empty())
                    break;
                offset += page_limit;
                active_addresses = std::move(next_addresses);
            }
        };
        const auto& source_reference_query = context_.control_flow_reference_pages_from
                                                 ? context_.control_flow_reference_pages_from
                                                 : context_.reference_pages_from;
        const auto& target_reference_query = context_.control_flow_reference_pages_to
                                                 ? context_.control_flow_reference_pages_to
                                                 : context_.reference_pages_to;
        collect_indexed(source_addresses, source_reference_query, "source");
        if (!reference_error && scanned_reference_count < reference_scan_budget && edges.size() < candidate_limit)
            collect_indexed(target_addresses, target_reference_query, "target");
        if (reference_error) {
            // Flow lines are an optional overlay; discard partial results so an unavailable reference snapshot is
            // never presented as a complete edge window or surfaced as a failed listing operation.
            span.attribute("recode.listing.edge.reference_batch_status", "unavailable");
            span.attribute("recode.listing.edge.failed_direction", failed_direction);
            span.attribute("recode.error.code", std::string{core::diagnostic_code_name(reference_error->code)});
            telemetry::log(telemetry::Severity::warning, "listing",
                           "Listing flow edges omitted because a reference batch was unavailable",
                           std::array{telemetry::Field{"recode.listing.edge.reference_batch_status",
                                                       std::string{"unavailable"}},
                                      telemetry::Field{"recode.listing.edge.failed_direction",
                                                       std::string{failed_direction}},
                                      telemetry::Field{"recode.listing.edge.reference_scan_count",
                                                       static_cast<std::int64_t>(scanned_reference_count)},
                                      telemetry::Field{"recode.error.code",
                                                       std::string{core::diagnostic_code_name(reference_error->code)}}});
            span.result("references_unavailable");
            return object({{"imageId", context_.image_id},
                           {"edges", JsonValue::Array{}},
                           {"version", static_cast<std::int64_t>(context_.listing_version)}});
        }
        span.attribute("recode.listing.edge.reference_batch_status", "available");
        span.attribute("recode.listing.edge.reference_scan_count", static_cast<std::int64_t>(scanned_reference_count));
        const auto candidate_edge_count = edges.size();
        if (edges.size() > 512U)
            edges.resize(512U);
        span.attribute("recode.listing.edge.candidate_count", static_cast<std::int64_t>(candidate_edge_count));
        span.attribute("recode.listing.edge.returned_count", static_cast<std::int64_t>(edges.size()));
        span.attribute("recode.listing.edge.limit_applied", candidate_edge_count > edges.size());
        span.result(candidate_edge_count > edges.size() ? "page_limited" : "complete");
        return object({{"imageId", context_.image_id},
                       {"edges", std::move(edges)},
                       {"version", static_cast<std::int64_t>(context_.listing_version)}});
    }

    /// Returns one bounded recent-first bookmark page from the canonical SQLite projection.
    [[nodiscard]] JsonValue listing_bookmarks(const JsonValue& params) const {
        const auto limit = positive_index(params, "limit");
        if (limit > 512U)
            throw RpcError{-32602, "listing bookmarks limit must not exceed 512"};

        std::optional<std::uint64_t> cursor_last_modified;
        std::string cursor_id;
        if (const auto* cursor = params.find("cursor"); cursor != nullptr) {
            if (!cursor->is_object())
                throw RpcError{-32602, "listing bookmarks cursor must be an object"};
            const auto* last_modified = cursor->find("lastModified");
            if (last_modified == nullptr || !last_modified->is_number() || last_modified->integer() < 0)
                throw RpcError{-32602, "listing bookmarks cursor.lastModified must be non-negative"};
            cursor_id = required_string(*cursor, "id");
            if (cursor_id.empty())
                throw RpcError{-32602, "listing bookmarks cursor.id must not be empty"};
            cursor_last_modified = static_cast<std::uint64_t>(last_modified->integer());
        }
        if (!context_.load_bookmark_page)
            throw RpcError{-32001, "The indexed bookmark page query is unavailable"};
        const auto page = context_.load_bookmark_page(cursor_last_modified, cursor_id, limit);
        if (!page)
            throw RpcError{-32001, "Unable to read project bookmark page: " + page.error().message};

        JsonValue::Array items;
        items.reserve(page->items.size());
        for (const auto& bookmark : page->items) {
            items.push_back(object({{"id", bookmark.id},
                                    {"entryId", bookmark.entry_id},
                                    {"address", context_.address_string(bookmark.address)},
                                    {"color", bookmark.color},
                                    {"comment", bookmark.comment},
                                    {"name", bookmark.name},
                                    {"category", bookmark.category},
                                    {"source", bookmark.source},
                                    {"lastModified", static_cast<std::int64_t>(bookmark.last_modified)}}));
        }
        JsonValue next_cursor{nullptr};
        if (page->has_more && page->next_cursor)
            next_cursor = object({{"lastModified", static_cast<std::int64_t>(page->next_cursor->first)},
                                  {"id", page->next_cursor->second}});
        return object({{"items", std::move(items)}, {"hasMore", page->has_more}, {"nextCursor", std::move(next_cursor)}});
    }

    /// Resolves one bookmark by stable identity through the indexed primary-key lookup.
    [[nodiscard]] JsonValue listing_bookmark_get(const JsonValue& params) const {
        const auto id = required_string(params, "bookmarkId");
        if (!context_.find_bookmark)
            throw RpcError{-32001, "The indexed bookmark lookup is unavailable"};
        auto bookmark = context_.find_bookmark(id);
        if (!bookmark)
            throw RpcError{-32602, "Unknown bookmark"};
        return std::move(*bookmark);
    }

    /// Creates a validated durable bookmark for a real listing row.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue bookmark_create(const JsonValue& params) {
        const auto entry = required_string(params, "entryId");
        const auto address = required_string(params, "address");
        validate_entry(entry, address);
        const auto color = required_string(params, "color");
        if (!valid_color(color))
            throw RpcError{-32602, "Invalid bookmark color"};
        const auto comment = required_string(params, "comment");
        const auto last_modified = current_time_millis();
        const auto sequence = ++context_.marker_sequence;
        const auto unique_material = std::to_string(last_modified) + ":" +
                                     std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ":" +
                                     std::to_string(sequence) + ":" + entry + ":" + address;
        const auto id = "bookmark.user." + core::sha256_digest_hex(unique_material);
        auto bookmark = object({{"id", id},
                                {"entryId", entry},
                                {"address", address},
                                {"color", color},
                                {"comment", comment},
                                {"name", comment},
                                {"category", "user"},
                                {"source", "user"},
                                {"lastModified", static_cast<std::int64_t>(last_modified)}});
        if (context_.persist_bookmark)
            return context_.persist_bookmark(bookmark);
        context_.bookmarks.push_back(bookmark);
        return bookmark;
    }

    /// Updates one bookmark by stable ID.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue bookmark_update(const JsonValue& params) {
        const auto id = required_string(params, "bookmarkId");
        if (context_.find_bookmark) {
            auto bookmark = context_.find_bookmark(id);
            if (!bookmark)
                throw RpcError{-32602, "Unknown bookmark"};
            const auto color = required_string(params, "color");
            if (!valid_color(color))
                throw RpcError{-32602, "Invalid bookmark color"};
            bookmark->object()["color"] = color;
            bookmark->object()["comment"] = required_string(params, "comment");
            bookmark->object()["name"] = required_string(params, "comment");
            bookmark->object()["lastModified"] = static_cast<std::int64_t>(current_time_millis());
            return context_.persist_bookmark ? context_.persist_bookmark(*bookmark) : *bookmark;
        }
        for (auto& bookmark : context_.bookmarks) {
            if (bookmark.at("id").string() != id)
                continue;
            const auto color = required_string(params, "color");
            if (!valid_color(color))
                throw RpcError{-32602, "Invalid bookmark color"};
            bookmark.object()["color"] = color;
            bookmark.object()["comment"] = required_string(params, "comment");
            bookmark.object()["name"] = required_string(params, "comment");
            bookmark.object()["lastModified"] = static_cast<std::int64_t>(current_time_millis());
            return bookmark;
        }
        throw RpcError{-32602, "Unknown bookmark"};
    }

    /// Deletes one bookmark by stable ID.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue bookmark_delete(const JsonValue& params) {
        const auto id = required_string(params, "bookmarkId");
        if (context_.remove_bookmark) {
            if (!context_.remove_bookmark(id))
                throw RpcError{-32602, "Unknown bookmark"};
            return object({{"bookmarkId", id}});
        }
        const auto iterator =
            std::ranges::find(context_.bookmarks, id, [](const auto& bookmark) { return bookmark.at("id").string(); });
        if (iterator == context_.bookmarks.end())
            throw RpcError{-32602, "Unknown bookmark"};
        context_.bookmarks.erase(iterator);
        return object({{"bookmarkId", id}});
    }

    /// Returns persisted process-local breakpoints.
    [[nodiscard]] JsonValue listing_breakpoints() const {
        return context_.breakpoints;
    }

    /// Creates, updates, or removes one validated breakpoint.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue breakpoint_set(const JsonValue& params) {
        const auto entry = required_string(params, "entryId");
        const auto address = required_string(params, "address");
        validate_entry(entry, address);
        const auto enabled = params.find("enabled");
        if (enabled == nullptr || !enabled->is_boolean())
            throw RpcError{-32602, "enabled must be boolean"};
        const auto* requested_name = params.find("name");
        if (requested_name != nullptr && (!requested_name->is_string() || requested_name->string().empty() ||
                                          requested_name->string().size() > 128U))
            throw RpcError{-32602, "name must contain between one and 128 characters"};
        const auto* requested_one_shot = params.find("oneShot");
        if (requested_one_shot != nullptr && !requested_one_shot->is_boolean())
            throw RpcError{-32602, "oneShot must be boolean"};
        const auto iterator = std::ranges::find_if(
            context_.breakpoints, [&](const auto& breakpoint) { return breakpoint.at("entryId").string() == entry; });
        if (!enabled->boolean()) {
            const auto removed_address =
                iterator == context_.breakpoints.end() ? address : iterator->at("address").string();
            if (iterator != context_.breakpoints.end())
                context_.breakpoints.erase(iterator);
            context_.synchronize_listing_address(removed_address, false, std::nullopt, false);
            return JsonValue{};
        }
        const auto one_shot = requested_one_shot != nullptr ? requested_one_shot->boolean()
                              : iterator != context_.breakpoints.end() && iterator->find("oneShot") != nullptr
                                  ? iterator->at("oneShot").boolean()
                                  : false;
        if (iterator != context_.breakpoints.end()) {
            const auto old_address = iterator->at("address").string();
            iterator->object()["address"] = address;
            if (requested_name != nullptr)
                iterator->object()["name"] = requested_name->string();
            if (iterator->find("name") == nullptr)
                iterator->object()["name"] = "Breakpoint at " + address;
            iterator->object()["oneShot"] = one_shot;
            iterator->object()["lastModified"] = static_cast<std::int64_t>(current_time_millis());
            if (old_address != address)
                context_.synchronize_listing_address(old_address, false, std::nullopt, false);
            context_.synchronize_listing_address(address, true, std::nullopt, one_shot);
            return *iterator;
        }
        const auto name = requested_name == nullptr ? "Breakpoint at " + address : requested_name->string();
        auto breakpoint = object({{"id", "breakpoint." + std::to_string(++context_.marker_sequence)},
                                  {"entryId", entry},
                                  {"address", address},
                                  {"name", name},
                                  {"oneShot", one_shot},
                                  {"enabled", true},
                                  {"lastModified", static_cast<std::int64_t>(current_time_millis())}});
        context_.breakpoints.push_back(breakpoint);
        context_.synchronize_listing_address(address, true, std::nullopt, one_shot);
        return breakpoint;
    }

    /// Returns current normalized listing settings.
    [[nodiscard]] JsonValue settings_get() const {
        return context_.settings;
    }

    /// Validates and stores normalized listing settings.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue settings_set(const JsonValue& params) {
        if (!params.is_object())
            throw RpcError{-32602, "Listing settings must be an object"};
        const auto& defaults = default_settings();
        const auto boolean_keys = {"showPCode",       "showAddresses",  "showHexBytes",        "showEolComments",
                                   "showXRefs",       "showJumpArrows", "showFunctionHeaders", "showDataTypes",
                                   "showBreakpoints", "showBookmarks",  "showUnknownBytes"};
        auto normalized = defaults.object();
        for (const auto key : boolean_keys) {
            const auto* value = params.find(key);
            if (value == nullptr || !value->is_boolean())
                throw RpcError{-32602, "Listing settings member must be boolean: " + std::string(key)};
            normalized[key] = *value;
        }
        const auto* max_pcode_lines = params.find("maxPCodeLines");
        if (max_pcode_lines == nullptr || !max_pcode_lines->is_number())
            throw RpcError{-32602, "maxPCodeLines must be an integer"};
        normalized["maxPCodeLines"] = std::clamp(max_pcode_lines->integer(), std::int64_t{1}, std::int64_t{1000});
        const auto* column_widths = params.find("columnWidths");
        if (column_widths == nullptr || !column_widths->is_object())
            throw RpcError{-32602, "columnWidths must be an object"};
        auto normalized_widths = defaults.at("columnWidths").object();
        const auto width_limits = std::array<std::tuple<std::string_view, std::int64_t, std::int64_t>, 3>{
            {{"address", 80, 240}, {"bytes", 96, 240}, {"code", 64, 180}}};
        for (const auto& [key, minimum, maximum] : width_limits) {
            const auto* width = column_widths->find(key);
            if (width == nullptr || !width->is_number())
                throw RpcError{-32602, "column width must be an integer: " + std::string(key)};
            normalized_widths[std::string(key)] = std::clamp(width->integer(), minimum, maximum);
        }
        normalized["columnWidths"] = JsonValue{std::move(normalized_widths)};
        context_.settings = JsonValue{std::move(normalized)};
        return context_.settings;
    }

private:
    /// Adds at most one current bookmark per visible row using a single address-batch query.
    /// @param entries Bounded listing page with at most 512 rows.
    /// @param span Listing span receiving batch cardinality and result metadata.
    void attach_bookmarks(JsonValue::Array& entries, telemetry::Span& span) const {
        if (entries.empty() || !context_.load_bookmarks_at_addresses)
            return;
        std::vector<core::Address> addresses;
        addresses.reserve(entries.size());
        for (const auto& entry : entries) {
            const auto* address = entry.find("address");
            if (address != nullptr && address->is_string())
                addresses.push_back(context_.parse_address(address->string()));
        }
        if (addresses.empty())
            return;
        const auto selected = context_.load_bookmarks_at_addresses(addresses);
        if (!selected)
            throw RpcError{-32001, "Unable to read bookmarks for the Listing page: " + selected.error().message};
        std::unordered_map<std::string, JsonValue> by_address;
        by_address.reserve(selected->size());
        for (const auto& bookmark : *selected) {
            const auto address = context_.address_string(bookmark.address);
            by_address.insert_or_assign(
                address,
                object({{"id", bookmark.id},
                        {"entryId", bookmark.entry_id},
                        {"address", address},
                        {"color", bookmark.color},
                        {"comment", bookmark.comment},
                        {"name", bookmark.name},
                        {"category", bookmark.category},
                        {"source", bookmark.source},
                        {"lastModified", static_cast<std::int64_t>(bookmark.last_modified)}}));
        }
        std::size_t attached{};
        for (auto& entry : entries) {
            const auto* address = entry.find("address");
            if (address == nullptr || !address->is_string())
                continue;
            const auto found = by_address.find(address->string());
            if (found == by_address.end())
                continue;
            entry.object().insert_or_assign("bookmark", found->second);
            ++attached;
        }
        span.attribute("recode.listing.bookmark.batch_address_count", static_cast<std::int64_t>(addresses.size()));
        span.attribute("recode.listing.bookmark.returned_count", static_cast<std::int64_t>(selected->size()));
        span.attribute("recode.listing.bookmark.attached_count", static_cast<std::int64_t>(attached));
    }

    /// Converts one provider page into candidate DTOs without assigning a false unique identity by address.
    /// @param records Candidate records selected from the pinned manifest page.
    /// @return Candidate metadata paired with the shared instruction presentation DTO.
    [[nodiscard]] JsonValue::Array listing_candidate_values(
        const std::vector<core::contracts::ListingQueryRecord>& records) const {
        JsonValue::Array candidates;
        candidates.reserve(records.size());
        for (const auto& record : records) {
            candidates.push_back(object({{"candidateId", record.candidate_identity},
                                         {"moduleId", record.module_id},
                                         {"producerId", record.producer_id},
                                         {"baseProducerId", record.base_producer_identity},
                                         {"baseCandidateId", record.base_candidate_identity},
                                         {"basePublicationId", record.base_publication_identity},
                                         {"overrideId", record.override_identity},
                                         {"publicationId", record.publication_identity},
                                         {"publicationSequence", static_cast<std::int64_t>(record.publication_sequence)},
                                         {"instructionLength", static_cast<std::int64_t>(record.instruction.length)},
                                         {"instruction", context_.instruction_value(record.instruction, nullptr,
                                                                                    include_pcode(JsonValue::Object{}))}}));
        }
        return candidates;
    }

    /// Reads one non-negative JSON integer used for a stable page offset.
    /// @param params RPC parameter object containing the integer member.
    /// @param key Required member name.
    /// @return Validated size_t value, or an invalid-parameter RPC error.
    [[nodiscard]] static std::size_t nonnegative_index(const JsonValue& params, std::string_view key) {
        const auto* value = params.find(key);
        if (value == nullptr || !value->is_integer() || value->integer() < 0)
            throw RpcError{-32602, std::string{key} + " must be a non-negative integer"};
        return static_cast<std::size_t>(value->integer());
    }

    /// Reads one positive JSON integer used for a bounded page size.
    /// @param params RPC parameter object containing the integer member.
    /// @param key Required member name.
    /// @return Positive size_t value, or an invalid-parameter RPC error.
    [[nodiscard]] static std::size_t positive_index(const JsonValue& params, std::string_view key) {
        const auto* value = params.find(key);
        if (value == nullptr || !value->is_integer() || value->integer() <= 0)
            throw RpcError{-32602, std::string{key} + " must be a positive integer"};
        return static_cast<std::size_t>(value->integer());
    }

    /// Parses an unsigned decimal or hexadecimal offset from its string representation without signed truncation.
    /// @param params RPC parameter object containing the offset string.
    /// @param key Required member name.
    /// @return Full-width unsigned address offset, or an invalid-parameter RPC error.
    [[nodiscard]] static std::uint64_t unsigned_offset(const JsonValue& params, std::string_view key) {
        const auto* value = params.find(key);
        if (value == nullptr || !value->is_string() || value->string().empty())
            throw RpcError{-32602, std::string{key} + " must be a decimal or hexadecimal string"};
        const auto& text = value->string();
        const bool hexadecimal = text.starts_with("0x") || text.starts_with("0X");
        const auto* begin = text.data() + (hexadecimal ? 2U : 0U);
        std::uint64_t offset{};
        const auto [end, error] = std::from_chars(begin, text.data() + text.size(), offset, hexadecimal ? 16 : 10);
        if (begin == text.data() + text.size() || error != std::errc{} || end != text.data() + text.size())
            throw RpcError{-32602, std::string{key} + " is not a valid unsigned 64-bit offset"};
        return offset;
    }

    /// Reads the optional stable traversal direction and rejects unsupported spellings.
    /// @param params RPC parameter object that may contain direction.
    /// @return Forward direction when omitted, otherwise the exact requested direction.
    [[nodiscard]] static core::contracts::ListingQueryDirection listing_query_direction(const JsonValue& params) {
        const auto* direction = params.find("direction");
        if (direction == nullptr)
            return core::contracts::ListingQueryDirection::forward;
        if (!direction->is_string())
            throw RpcError{-32602, "direction must be 'forward' or 'reverse'"};
        if (direction->string() == "forward")
            return core::contracts::ListingQueryDirection::forward;
        if (direction->string() == "reverse")
            return core::contracts::ListingQueryDirection::reverse;
        throw RpcError{-32602, "direction must be 'forward' or 'reverse'"};
    }

    /// Project callbacks and listing version used by listing RPC methods.
    ListingRpcContext context_;

    /// Validates that the entry ID and address identify the same real instruction row.
    /// @param entry Function entry address to decode.
    /// @param address Canonical address text to validate against the entry ID.
    void validate_entry(std::string_view entry, std::string_view address) const {
        const auto parsed = context_.parse_address(address);
        if (context_.listing_candidate_address) {
            const auto lookup = context_.listing_candidate_address(parsed, {});
            if (!lookup)
                throw RpcError{-32001, "Unable to validate Listing entry address: " + lookup.error().message};
            const auto expected_entry = "entry." + context_.address_string(parsed);
            const auto candidate_identity = entry.starts_with(expected_entry + ".")
                                                ? entry.substr(expected_entry.size() + 1U)
                                                : std::string_view{};
            const auto exact_candidate = std::ranges::find_if(lookup->candidates, [&](const auto& candidate) {
                return candidate.instruction.key.address == parsed &&
                       (entry == expected_entry ||
                        (!candidate_identity.empty() && candidate.candidate_identity == candidate_identity));
            });
            if (exact_candidate == lookup->candidates.end())
                throw RpcError{-32602, "Listing entry and address do not identify the same instruction"};
            return;
        }
        const auto iterator = std::ranges::find_if(context_.instructions, [&](const auto& instruction) {
            return "entry." + context_.address_string(instruction.key.address) == entry &&
                   instruction.key.address == parsed;
        });
        if (iterator == context_.instructions.end())
            throw RpcError{-32602, "Listing entry and address do not identify the same instruction"};
    }

    /// Returns whether a marker color is part of the frontend contract.
    /// @param color Color text to validate and normalize.
    [[nodiscard]] static bool valid_color(std::string_view color) {
        return color == "blue" || color == "green" || color == "yellow" || color == "red" || color == "purple";
    }

    /// Advances the stable service timestamp beyond both wall-clock time and the previous emitted marker time.
    [[nodiscard]] std::uint64_t current_time_millis() {
        const auto wall_clock = static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch())
                .count());
        context_.service_timestamp = std::max(wall_clock, context_.service_timestamp + 1U);
        return context_.service_timestamp;
    }

    /// Returns the first listing row address, or zero when the listing has no entries.
    [[nodiscard]] std::string first_address() const {
        return context_.listing_rows.empty()
                   ? "0x0"
                   : context_.address_string(listing_row_address(context_.listing_rows.front()));
    }

    /// Returns the last listing row address, or zero when the listing has no entries.
    [[nodiscard]] std::string last_address() const {
        // PE regions define the mapped image extent even when later rows belong to another address space.
        if (!context_.memory_regions.empty()) {
            const auto last_region = std::ranges::max_element(
                context_.memory_regions, {}, [](const auto& region) { return region.range.end; });
            return context_.address_string(last_region->range.end);
        }
        return context_.listing_rows.empty() ? "0x0"
                                             : context_.address_string(listing_row_address(context_.listing_rows.back()));
    }

    /// Returns every PE section boundary without requiring the caller to page through instruction-heavy rows.
    /// The ordered row lookup keeps this metadata read proportional to the small region catalog rather than the full
    /// listing size, which may contain millions of canonical instruction rows.
    /// @returns Compact section identity, canonical start/end positions, and inclusive mapped address bounds.
    /// @throws RpcError If a projected memory region has no corresponding canonical segment-header row.
    [[nodiscard]] JsonValue::Array listing_segment_metadata() const {
        JsonValue::Array segments;
        segments.reserve(context_.memory_regions.size());
        for (std::size_t region_index{}; region_index < context_.memory_regions.size(); ++region_index) {
            const auto& region = context_.memory_regions[region_index];
            const auto first_row = std::ranges::lower_bound(
                context_.listing_rows, region.range.start, std::ranges::less{},
                [this](const ListingRow& row) { return listing_row_address(row); });
            auto header = first_row;
            for (; header != context_.listing_rows.end(); ++header) {
                if (listing_row_address(*header) != region.range.start)
                    break;
                if (header->memory_region_index == region_index)
                    break;
            }
            if (header == context_.listing_rows.end() || header->memory_region_index != region_index)
                throw RpcError{-32001, "Listing section has no canonical header row"};

            const auto position = logical_position_for_physical(
                static_cast<std::size_t>(header - context_.listing_rows.begin()));
            const auto end_position = listing_position(region.range.end).value_or(position);
            segments.push_back(object({{"id", "segment." + region.id.value()},
                                       {"position", static_cast<std::int64_t>(position)},
                                       {"address", context_.address_string(region.range.start)},
                                       {"endAddress", context_.address_string(region.range.end)},
                                       {"segmentName", region.name},
                                       {"segmentEndPosition", static_cast<std::int64_t>(end_position)}}));
        }
        return segments;
    }

    /// Reads a required non-empty string from listing parameters.
    /// @param value JSON value to encode, validate, or store.
    /// @param key Key identifying the attribute, header, or map entry to access.
    [[nodiscard]] static std::string required_string(const JsonValue& value, std::string_view key) {
        const auto* member = value.find(key);
        if (member == nullptr || !member->is_string() || member->string().empty())
            throw RpcError{-32602, "Missing or invalid parameter: " + std::string(key)};
        return member->string();
    }
};

} // namespace recode::runtime::rpc::service
