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
    /// Instruction locations indexed for listing lookup.
    const std::vector<std::size_t>& instruction_positions;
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
    std::function<JsonValue(const core::Instruction&, const core::FunctionSnapshot*)> instruction_value;
    /// Callback that pulls a bounded page from the active chunk-candidate stream.
    std::function<core::Result<core::contracts::ListingQueryPage>(
        std::size_t, std::size_t, core::contracts::ListingQueryDirection, std::stop_token)> listing_candidate_page;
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
    /// Callback that synchronizes a static address with the debugger listing.
    std::function<void(std::string_view, bool, std::optional<std::string_view>, bool)> synchronize_listing_address;

    /// Binds query/state references and callbacks for one request protected by the backend request lock.
    /// @param active_functions Projected functions used to build the listing response.
    /// @param active_instructions Decoded instructions used to build the listing response.
    /// @param active_symbols Projected symbols used to build the listing response.
    /// @param active_memory_regions Projected PE regions used to build segment headers and image bounds.
    /// @param active_rows Listing rows captured for the active project revision.
    /// @param active_unknown_spans Mapped byte gaps retained as compact descriptors for bounded lazy page reads.
    /// @param active_instruction_positions Index from instruction addresses to listing positions.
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
        const std::vector<std::size_t>& active_instruction_positions,
        const std::string& active_image_id, const std::uint64_t& active_listing_version,
        JsonValue::Array& active_bookmarks, JsonValue::Array& active_breakpoints, JsonValue& active_settings,
        std::uint64_t& active_marker_sequence, std::uint64_t& active_service_timestamp,
        std::function<void(const JsonValue&)> image_validator,
        std::function<core::Address(std::string_view)> address_parser,
        std::function<std::string(const core::Address&)> address_formatter,
        std::function<JsonValue(const core::FunctionSnapshot&)> function_formatter,
        std::function<JsonValue(const core::Instruction&, const core::FunctionSnapshot*)> instruction_formatter,
        std::function<core::Result<core::contracts::ListingQueryPage>(
            std::size_t, std::size_t, core::contracts::ListingQueryDirection, std::stop_token)> candidate_page,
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
        std::function<core::Result<core::Bytes>(core::Address, std::size_t)> image_reader = {})
        : functions(active_functions), instructions(active_instructions), symbols(active_symbols),
          memory_regions(active_memory_regions),
          listing_rows(active_rows), unknown_spans(active_unknown_spans), instruction_positions(active_instruction_positions),
          image_id(active_image_id),
          listing_version(active_listing_version), bookmarks(active_bookmarks), breakpoints(active_breakpoints),
          settings(active_settings), marker_sequence(active_marker_sequence),
          service_timestamp(active_service_timestamp), validate_image(std::move(image_validator)),
          parse_address(std::move(address_parser)), address_string(std::move(address_formatter)),
          listing_function(std::move(function_formatter)), instruction_value(std::move(instruction_formatter)),
          listing_candidate_page(std::move(candidate_page)), listing_candidate_range(std::move(candidate_range)),
          listing_candidate_address(std::move(candidate_address)),
          reference_page_from(std::move(source_reference_page)), reference_page_to(std::move(target_reference_page)),
          reference_pages_to(std::move(target_reference_pages)),
          reference_pages_from(std::move(source_reference_pages)),
          read_primary_image(std::move(image_reader)),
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

    /// Resolves a run-relative byte offset while keeping the retained span descriptor compact.
    /// @param span Unknown-byte run whose mapped region supplies the base address.
    /// @return Absolute offset in the run's address space.
    [[nodiscard]] std::uint64_t unknown_span_start_offset(const ListingUnknownSpan& span) const noexcept {
        return context_.memory_regions[span.memory_region_index].range.start.offset + span.start_delta;
    }

    /// Returns the current logical row count while retaining only compact byte-run descriptors in memory.
    [[nodiscard]] std::size_t logical_entry_count() const noexcept {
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

    /// Resolves an exact row or containing instruction without scanning every listing entry.
    /// @param address Address whose listing position is requested; function-entry instructions remain selectable.
    /// @return The exact data/instruction row, containing instruction, or standalone function header position; empty if
    /// no listing row owns the address.
    [[nodiscard]] std::optional<std::size_t> listing_position(const core::Address& address) const {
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
        if (instruction_index >= context_.instructions.size() ||
            instruction_index >= context_.instruction_positions.size())
            return std::nullopt;
        const auto& instruction = context_.instructions[instruction_index];
        const auto start = instruction.key.address.offset;
        const auto length = std::max<std::uint64_t>(instruction.length, 1U);
        const auto position = context_.instruction_positions[instruction_index];
        if (instruction.key.address.space == address.space && address.offset >= start &&
            address.offset - start < length && position < logical_entry_count())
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
    [[nodiscard]] JsonValue xref_value(const core::Reference& reference, std::string_view target_id) const {
        if (!reference.target)
            throw RpcError{-32001, "Address XREF page contains a reference without a destination"};
        auto fields = object({{"id", "xref." + reference.id.value()},
                              {"sourceId", reference_source_id(reference.source)},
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

    /// Builds a bounded incoming XREF list from a preloaded range page or one indexed SQLite lookup.
    /// @param target Exact address rendered by the current Listing row.
    /// @param target_id Stable identity of the destination Listing entry.
    /// @param prefetched Address-to-page map prepared once for the complete Listing range, if available.
    /// @return At most eight typed XREF DTOs and the total matching reference count.
    /// @throws RpcError If the reference query fails or an indexed row violates the destination invariant.
    [[nodiscard]] std::pair<JsonValue::Array, std::size_t> incoming_xrefs(const core::Address& target,
                                                                          std::string_view target_id,
                                                                          const std::map<core::Address,
                                                                                         core::ReferencePage>* prefetched =
                                                                              nullptr) const {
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
            xrefs.push_back(xref_value(reference, target_id));
        return {std::move(xrefs), page->total_count};
    }

    /// Converts one indexed listing row into the complete frontend entry DTO.
    /// @param row Database row or projected listing row to decode.
    /// @param position Replay or source position at which the operation begins.
    /// @param prefetched Address-to-reference pages prepared once for the complete Listing range, when available.
    /// @param indexed_owner_rows Aggregate counter for constant-time ownership lookups.
    /// @param fallback_owner_scans Aggregate counter for directly constructed legacy rows.
    /// @return Complete JSON DTO with bounded destination-side references for navigable rows.
    /// @throws RpcError If an indexed row points outside its captured listing snapshots.
    [[nodiscard]] JsonValue listing_row_value(const ListingRow& row, std::size_t position,
                                             const std::map<core::Address, core::ReferencePage>* prefetched =
                                                 nullptr,
                                             std::size_t* indexed_owner_rows = nullptr,
                                             std::size_t* fallback_owner_scans = nullptr) const {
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
            auto [xrefs, xref_count] =
                incoming_xrefs(function.key.entry, "header." + function.key.entity.value(), prefetched);
            function_value["xrefs"] = std::move(xrefs);
            function_value["xrefCount"] = static_cast<std::int64_t>(xref_count);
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
            auto [xrefs, xref_count] = incoming_xrefs(*symbol.address, entry_id, prefetched);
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
                           {"xrefs", std::move(xrefs)},
                           {"xrefCount", static_cast<std::int64_t>(xref_count)},
                           {"xrefsTruncated", xref_count > 8U},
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
        if (row.function_owner_indexed) {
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
        auto result = context_.instruction_value(instruction, owner).object();
        result.emplace("id", "entry." + context_.address_string(instruction.key.address));
        result.emplace("position", static_cast<std::int64_t>(position));
        result.emplace("byteLength", static_cast<std::int64_t>(instruction.length));
        result.emplace("region", "CODE");
        const auto entry_id = "entry." + context_.address_string(instruction.key.address);
        auto [xrefs, xref_count] = incoming_xrefs(instruction.key.address, entry_id, prefetched);
        result.emplace("xrefs", std::move(xrefs));
        result.emplace("xrefCount", static_cast<std::int64_t>(xref_count));
        result.emplace("xrefsTruncated", xref_count > 8U);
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
                unique_targets.insert(context_.instructions[row.instruction_index].key.address);
            }
        }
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
                entry = listing_row_value(context_.listing_rows[*physical], position, &prefetched,
                                          &indexed_owner_rows, &fallback_owner_scans);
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

    /// Returns bounded control-flow edges selected from the unified source and destination reference indexes.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @return A versioned edge page limited by the request range and reference scan budget.
    [[nodiscard]] JsonValue listing_edges(const JsonValue& params) const {
        telemetry::Span span{"rpc.listing.edges", telemetry::current_operation_id(), telemetry::SpanKind::server,
                             "rpc"};
        context_.validate_image(params);
        const auto* start = params.find("startPosition");
        const auto* end = params.find("endPosition");
        if (start == nullptr || end == nullptr || !start->is_number() || !end->is_number())
            throw RpcError{-32602, "listing edges require startPosition and endPosition"};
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
            if (source_index >= context_.instructions.size() || source_index >= context_.instruction_positions.size())
                return;
            const auto source_position = context_.instruction_positions[source_index];
            const auto target_position = listing_position(*reference.target);
            if (!target_position || (source_position < range_start && *target_position < range_start) ||
                (source_position >= range_end && *target_position >= range_end))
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
                                    {"sourcePosition", static_cast<std::int64_t>(source_position)},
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
        collect_indexed(source_addresses, context_.reference_pages_from, "source");
        if (!reference_error && scanned_reference_count < reference_scan_budget && edges.size() < candidate_limit)
            collect_indexed(target_addresses, context_.reference_pages_to, "target");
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

    /// Returns persisted process-local bookmarks.
    [[nodiscard]] JsonValue listing_bookmarks() const {
        return context_.bookmarks;
    }

    /// Creates a validated process-local bookmark for a real listing row.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue bookmark_create(const JsonValue& params) {
        const auto entry = required_string(params, "entryId");
        const auto address = required_string(params, "address");
        validate_entry(entry, address);
        const auto color = required_string(params, "color");
        if (!valid_color(color))
            throw RpcError{-32602, "Invalid bookmark color"};
        const auto comment = required_string(params, "comment");
        const auto id = "bookmark." + std::to_string(++context_.marker_sequence);
        const auto last_modified = current_time_millis();
        auto bookmark = object({{"id", id},
                                {"entryId", entry},
                                {"address", address},
                                {"color", color},
                                {"comment", comment},
                                {"lastModified", static_cast<std::int64_t>(last_modified)}});
        context_.bookmarks.push_back(bookmark);
        return bookmark;
    }

    /// Updates one bookmark by stable ID.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue bookmark_update(const JsonValue& params) {
        const auto id = required_string(params, "bookmarkId");
        for (auto& bookmark : context_.bookmarks) {
            if (bookmark.at("id").string() != id)
                continue;
            const auto color = required_string(params, "color");
            if (!valid_color(color))
                throw RpcError{-32602, "Invalid bookmark color"};
            bookmark.object()["color"] = color;
            bookmark.object()["comment"] = required_string(params, "comment");
            bookmark.object()["lastModified"] = static_cast<std::int64_t>(current_time_millis());
            return bookmark;
        }
        throw RpcError{-32602, "Unknown bookmark"};
    }

    /// Deletes one bookmark by stable ID.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue bookmark_delete(const JsonValue& params) {
        const auto id = required_string(params, "bookmarkId");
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
                                         {"instruction", context_.instruction_value(record.instruction, nullptr)}}));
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
