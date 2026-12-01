// This module ports Ghidra's ASCII string analyzer into the shared native listing model. It scans eligible initialized
// memory, applies the recognizer and conflict gates, and records accepted strings through AnalysisContext so memory
// ownership and downstream events remain consistent with other data analyzers.
export module analyzer_ascii_strings;

import analyzer;
import analyzer_ascii_string_model;
import recode.observability.telemetry;
import recode.core;
import std;

// Original Ghidra sources:
// Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java
// Ghidra/Features/Base/src/main/java/ghidra/program/util/string/StringSearcher.java
// Ghidra/Features/Base/src/main/java/ghidra/util/ascii/AsciiCharSetRecognizer.java

/// Finds null-terminated ASCII strings in initialized, accessible PE memory.
export namespace recode::analyzer {

namespace telemetry = recode::observability::telemetry;
class AsciiStringsAnalyzer final : public Analyzer {
public:
    /// Returns the original analyzer name, late data-type priority, and event contract.
    /// @return Descriptor consumed by the shared event-driven analyzer scheduler.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Scans initialized memory and creates accepted string data objects.
    /// @param context Shared PE memory and mutable listing state; accepted strings are committed through this context.
    /// @param events Scheduler event batch; its individual addresses do not narrow this whole-memory scan.
    /// @param cancellation Cooperative stop token checked while scanning each memory region.
    /// @sideeffects Adds accepted strings and reports bounded byte progress and aggregate telemetry.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override;

private:
    /// Remembers a complete scan because later `data_added` events change listing ownership, not immutable PE bytes.
    bool completed_initialized_image_scan_{};
    /// Keeps the parsed model with this analyzer instance so event callbacks do not repeatedly parse its sparse table.
    std::optional<AsciiStringModel> string_model_;
    /// Remembers which requested model was last attempted so unchanged missing/bad paths are not reparsed per event.
    std::string attempted_model_path_;
    /// Retains the failure category needed when subsequent calls report a cached unavailable model.
    std::string model_load_failure_category_;
    /// Remembers a successful load; failed loads retry on later callbacks like Ghidra's failed model session.
    bool model_load_attempted_{};
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace {

/// Returns whether a byte belongs to Ghidra's ASCII recognizer character set.
[[nodiscard]] bool is_ascii_character(std::uint8_t value) noexcept {
    return (value >= static_cast<std::uint8_t>(' ') && value <= static_cast<std::uint8_t>('~')) || value == 0x09U ||
           value == 0x0aU || value == 0x0dU;
}

/// Summarizes Listing data units intersecting a candidate string or its alignment padding.
struct DataOverlapState {
    /// Whether at least one overlapping object is an undefined Listing placeholder.
    bool undefined{};
    /// Whether at least one overlapping object carries a defined interpretation.
    bool defined{};
};

/// Provenance assigned by `LegacyAnalysisAdapter` to this analyzer's durable selected string objects.
constexpr std::string_view ascii_string_data_provenance{"legacy-analysis:13:ASCII Strings"};

/// Merges selected persisted data roots with the local PE-context overlap view using one range cursor.
/// Address order matches the string scan, so this retains only one page and the immediately preceding root.
class PersistedDataObjectOverlapCursor final {
public:
    PersistedDataObjectOverlapCursor(const AnalysisContext& context, recode::core::AddressRange range)
        : query_(context.project_query()), source_(context.project_model_read_source()), range_(std::move(range)) {}

    /// Classifies persisted selected data objects intersecting one ascending scan range.
    [[nodiscard]] std::expected<DataOverlapState, std::string> overlap(Address start, Address end) {
        if (query_ == nullptr && (!source_ || !source_->data_object_range_page))
            return DataOverlapState{};
        if (start > end || !range_.contains(recode::core::Address{ram_space_, start}) ||
            !range_.contains(recode::core::Address{ram_space_, end}))
            return std::unexpected(std::string{"ASCII string data query escaped its mapped memory region"});
        if (!initialized_) {
            if (const auto initialized = initialize_predecessor(); !initialized)
                return std::unexpected(initialized.error());
            initialized_ = true;
        }

        DataOverlapState result;
        for (const auto& previous : predecessors_)
            include_overlap(result, previous, start, end);
        if (previous_)
            include_overlap(result, *previous_, start, end);

        for (;;) {
            if (page_index_ >= page_.size()) {
                if (!page_has_more_)
                    break;
                if (const auto loaded = load_page(); !loaded)
                    return std::unexpected(loaded.error());
                if (page_.empty())
                    break;
            }
            const auto& current = page_[page_index_];
            if (current.start > end)
                break;
            include_overlap(result, current, start, end);
            previous_ = current;
            ++page_index_;
        }
        return result;
    }

private:
    struct CompactDataObject final {
        Address start{};
        Address end{};
        bool undefined{};
        bool defined{};
        bool owned_by_ascii_strings{};
    };

    [[nodiscard]] static CompactDataObject compact(const recode::core::DataObject& object) {
        std::string_view type = object.type.value();
        constexpr std::string_view canonical_prefix{"type."};
        if (type.starts_with(canonical_prefix))
            type.remove_prefix(canonical_prefix.size());
        const bool undefined = type.starts_with("undefined");
        return CompactDataObject{object.range.start.offset, object.range.end.offset, undefined, !undefined,
                                 object.provenance == ascii_string_data_provenance};
    }

    static void include_overlap(DataOverlapState& state, const CompactDataObject& object, Address start,
                                Address end) noexcept {
        if (object.start > end || object.end < start)
            return;
        // A prior selected string from this same analyzer is its previous output, not an external Listing barrier.
        // Treating its alignment padding as defined data makes repeated scans alternate between padded and
        // unpadded extents (for example, 0x1B and 0x1E bytes). Other producer/user objects remain barriers.
        if (object.owned_by_ascii_strings)
            return;
        state.undefined = state.undefined || object.undefined;
        state.defined = state.defined || object.defined;
    }

    [[nodiscard]] std::expected<void, std::string> initialize_predecessor() {
        const std::array probes{range_.start};
        std::expected<std::vector<recode::core::DataObject>, std::string> covering;
        if (query_ != nullptr) {
            auto rows = query_->data_objects_covering_addresses(probes);
            if (!rows)
                return std::unexpected(rows.error().message);
            covering = std::move(*rows);
        } else if (source_ && source_->data_objects_covering_addresses) {
            covering = source_->data_objects_covering_addresses(probes);
        } else {
            covering = std::vector<recode::core::DataObject>{};
        }
        if (!covering)
            return std::unexpected(covering.error());
        if (covering->size() > 1U)
            return std::unexpected(std::string{"Mapped range start has multiple selected covering data objects"});
        for (const auto& object : *covering) {
            if (!object.range.contains(range_.start) || object.selection != recode::core::CandidateSelectionState::selected)
                return std::unexpected(std::string{"Covering data-object query returned an unrelated root"});
            predecessors_.push_back(compact(object));
        }
        page_has_more_ = true;
        return {};
    }

    [[nodiscard]] std::expected<void, std::string> load_page() {
        constexpr std::size_t page_limit =
            recode::core::contracts::maximum_project_model_enumeration_page_size;
        std::expected<recode::core::contracts::ProjectModelDataObjectRangePage, std::string> queried;
        if (query_ != nullptr) {
            auto page = query_->data_objects_in_range_page(range_, page_cursor_, page_limit);
            if (!page)
                return std::unexpected(page.error().message);
            queried = std::move(*page);
        } else {
            queried = source_->data_object_range_page(range_, page_cursor_, page_limit);
        }
        if (!queried)
            return std::unexpected(queried.error());
        auto page = std::move(*queried);
        if (page.objects.size() > page_limit)
            return std::unexpected(std::string{"ASCII string data-object page exceeds its bound"});
        page_.clear();
        page_.reserve(page.objects.size());
        std::optional<recode::core::Address> previous_start = page_cursor_;
        for (const auto& object : page.objects) {
            if (!range_.contains(object.range.start) || object.range.start.space != object.range.end.space ||
                object.range.start.offset > object.range.end.offset ||
                object.selection != recode::core::CandidateSelectionState::selected ||
                (previous_start && object.range.start <= *previous_start))
                return std::unexpected(std::string{"ASCII string data-object page is malformed or unordered"});
            previous_start = object.range.start;
            page_.push_back(compact(object));
        }
        if (page.objects.empty()) {
            if (page.has_more || page.next_cursor)
                return std::unexpected(std::string{"ASCII string data-object page has an invalid empty cursor"});
            page_has_more_ = false;
            page_index_ = 0U;
            return {};
        }
        if (!page.next_cursor || *page.next_cursor != page.objects.back().range.start ||
            (page_cursor_ && page.next_cursor->offset <= page_cursor_->offset))
            return std::unexpected(std::string{"ASCII string data-object page returned an invalid cursor"});
        page_cursor_ = page.next_cursor;
        page_has_more_ = page.has_more;
        page_index_ = 0U;
        return {};
    }

    const recode::core::contracts::IProjectQuery* query_{};
    std::shared_ptr<const ProjectModelReadSource> source_;
    recode::core::AddressSpaceId ram_space_{"ram"};
    recode::core::AddressRange range_;
    std::vector<CompactDataObject> predecessors_;
    std::vector<CompactDataObject> page_;
    std::optional<CompactDataObject> previous_;
    std::optional<recode::core::Address> page_cursor_;
    std::size_t page_index_{};
    bool page_has_more_{};
    bool initialized_{};
};

/// Represents a mapped inclusive span that Ghidra's PE importer owns as typed resource data.
struct ResourcePayloadRange {
    /// First loaded virtual address belonging to one PE resource payload.
    Address start{};
    /// Last loaded virtual address belonging to one PE resource payload.
    Address end{};
};

/// Builds a merged address index for resource bytes that Ghidra imports as defined Listing data.
/// @param context Analysis state whose parsed PE resource leaves provide the importer-owned payloads.
/// @return Sorted, non-overlapping inclusive ranges; invalid or empty payload mappings are omitted.
[[nodiscard]] std::vector<ResourcePayloadRange> imported_resource_ranges(const AnalysisContext& context) {
    std::vector<ResourcePayloadRange> ranges;
    const auto& resources = context.image().resources();
    if (!resources) {
        return ranges;
    }
    ranges.reserve(resources->leaves.size());
    for (const auto& leaf : resources->leaves) {
        if (leaf.size == 0U) {
            // Empty leaves have no Listing extent for Ghidra's importer to protect.
            continue;
        }
        const auto start = context.image().rva_to_va(leaf.data_rva);
        if (!start || static_cast<std::uint64_t>(leaf.size - 1U) >
                          std::numeric_limits<Address>::max() - *start) {
            // Invalid or unrepresentable mappings must not manufacture a barrier outside loaded memory.
            continue;
        }
        ranges.push_back(ResourcePayloadRange{*start, *start + leaf.size - 1U});
    }
    std::ranges::sort(ranges, {}, &ResourcePayloadRange::start);
    std::vector<ResourcePayloadRange> merged;
    merged.reserve(ranges.size());
    for (const auto& range : ranges) {
        // PE resource leaves may alias the same payload; merge overlaps so the end-address lookup remains monotonic.
        if (!merged.empty() && range.start <= merged.back().end) {
            merged.back().end = std::max(merged.back().end, range.end);
        } else {
            merged.push_back(range);
        }
    }
    return merged;
}

/// Tests whether an inclusive candidate intersects any importer-owned resource payload.
/// @param ranges Sorted non-overlapping resource ranges returned by imported_resource_ranges.
/// @param start Inclusive first candidate address.
/// @param end Inclusive final candidate address.
/// @return True when a Ghidra-imported resource data unit would block the candidate.
[[nodiscard]] bool overlaps_resource_payload(std::span<const ResourcePayloadRange> ranges, Address start,
                                             Address end) noexcept {
    const auto candidate = std::lower_bound(ranges.begin(), ranges.end(), start,
                                            [](const ResourcePayloadRange& range, Address address) {
                                                return range.end < address;
                                            });
    return candidate != ranges.end() && candidate->start <= end;
}

/// Finds neighboring Listing objects intersecting an inclusive address range.
/// @param context Listing model whose ordered data index supplies candidate overlaps.
/// @param start Inclusive first address in the candidate range.
/// @param end Inclusive final address in the candidate range.
/// @return Flags distinguishing replaceable undefined placeholders from semantic data conflicts.
[[nodiscard]] DataOverlapState overlapping_data(const AnalysisContext& context, Address start, Address end) {
    DataOverlapState state;
    const auto& data = context.data();
    const auto classify = [&](const auto& entry) {
        if (entry.second.size == 0U || entry.first + entry.second.size - 1U < start) {
            return;
        }
        if (entry.second.type.starts_with("undefined")) {
            state.undefined = true;
        } else {
            state.defined = true;
        }
    };

    // Data objects are non-overlapping and address-ordered, so only the predecessor and starts in-range can intersect.
    auto candidate = data.lower_bound(start);
    if (candidate != data.begin()) {
        classify(*std::prev(candidate));
    }
    for (; candidate != data.end() && candidate->first <= end; ++candidate) {
        classify(*candidate);
    }
    return state;
}

/// Converts one accepted byte sequence into the native string record value.
[[nodiscard]] std::string string_value(std::span<const std::uint8_t> bytes) {
    return std::string(reinterpret_cast<const char*>(bytes.data()), bytes.size());
}

/// Decodes one UTF-16LE candidate whose recognized code units fit Ghidra's ASCII character set.
/// @param bytes Candidate content bytes without the UTF-16 terminator; the length must be even.
/// @return UTF-8 storage value when every code unit is accepted ASCII, or no value for a non-ASCII unit.
[[nodiscard]] std::optional<std::string> utf16_ascii_value(std::span<const std::uint8_t> bytes) {
    if (bytes.size() % 2U != 0U) {
        return std::nullopt;
    }
    std::string value;
    value.reserve(bytes.size() / 2U);
    for (std::size_t offset = 0U; offset < bytes.size(); offset += 2U) {
        const auto code_unit = static_cast<std::uint16_t>(bytes[offset]) |
                               static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes[offset + 1U]) << 8U);
        if (code_unit > 0x7fU || !is_ascii_character(static_cast<std::uint8_t>(code_unit))) {
            return std::nullopt;
        }
        value.push_back(static_cast<char>(code_unit));
    }
    return value;
}

} // namespace

/// Returns the one-time BYTE trigger and StringsAnalyzer priority: DATA_TYPE_PROPOGATION after five steps is 905.
AnalyzerDescriptor AsciiStringsAnalyzer::descriptor() const {
    AnalyzerDescriptor descriptor{"ASCII Strings", 905, {EventKind::memory_added, EventKind::external_added}, {}};
    descriptor.one_time = true;
    return descriptor;
}

/// Implements the StringSearcher null, alignment, minimum-length, and conflict gates.
/// @param context Shared PE memory and mutable listing state; accepted strings are committed through this context.
/// @param events Scheduler event batch; its individual addresses do not narrow this whole-memory scan.
/// @param cancellation Cooperative stop token checked while scanning each memory region.
/// @sideeffects Adds accepted strings, emits aggregate telemetry, and publishes bounded byte-scan checkpoints.
void AsciiStringsAnalyzer::analyze(AnalysisContext& context, [[maybe_unused]] std::span<const AnalysisEvent> events,
                                   CancellationToken& cancellation) {
    // Ghidra's sparse StringModel is mandatory for candidate decisions; failure must leave the Listing unchanged.
    telemetry::Span span{"analyzer.ascii_strings", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().ascii_strings);
    span.attribute("recode.analyzer.minimum_length",
                   static_cast<std::int64_t>(std::max<std::uint32_t>(4U, context.options().ascii_minimum_length)));
    span.attribute("recode.analyzer.start_alignment",
                   static_cast<std::int64_t>(context.options().ascii_alignment));
    span.attribute("recode.analyzer.end_alignment",
                   static_cast<std::int64_t>(context.options().ascii_end_alignment));
    span.attribute("recode.analyzer.search_accessible_memory",
                   context.options().ascii_search_accessible_memory);
    span.attribute("recode.analyzer.require_null_termination",
                   context.options().ascii_require_null_termination);
    std::size_t eligible_regions = 0;
    std::size_t searchable_bytes = 0;
    std::uint64_t total_searchable_bytes = 0U;
    std::size_t read_failures = 0;
    std::size_t candidate_runs = 0;
    std::size_t utf16_candidate_runs = 0;
    std::size_t too_short = 0;
    std::size_t missing_terminator = 0;
    std::size_t non_text = 0;
    std::size_t instruction_overlap_checks = 0;
    std::size_t instruction_overlaps = 0;
    std::size_t data_overlaps = 0;
    std::size_t resource_payload_candidate_overlaps = 0;
    std::size_t alignment_padding_candidates = 0;
    std::size_t alignment_padding_added = 0;
    std::size_t alignment_padding_bytes_added = 0;
    std::size_t alignment_padding_zero_run_short = 0;
    std::size_t alignment_padding_instruction_blocked = 0;
    std::size_t alignment_padding_defined_data_blocked = 0;
    std::size_t alignment_padding_resource_blocked = 0;
    std::size_t alignment_padding_undefined_data_seen = 0;
    std::size_t alignment_padding_missing_data_seen = 0;
    std::size_t middle_references = 0;
    std::size_t model_rejections = 0;
    std::size_t strings_added = 0;
    std::size_t contained_strings_replaced = 0;
    std::size_t duplicate_strings = 0;
    bool project_data_query_failed = false;
    std::string project_data_query_error;
    std::vector<std::string> address_samples;
    constexpr std::size_t maximum_address_samples = 16U;
    if (!context.options().ascii_strings) {
        span.result("disabled");
        telemetry::log(telemetry::Severity::debug, "analyzer", "ASCII string discovery is disabled",
                       std::array{telemetry::Field{"recode.analyzer.result", std::string{"disabled"}}});
        return;
    }
    const auto requested_model = context.options().ascii_model_file.string();
    const auto model_path_changed = requested_model != attempted_model_path_;
    const auto force_model_reload = context.options().ascii_force_model_reload &&
                                    !completed_initialized_image_scan_;
    if (!model_load_attempted_ || model_path_changed || force_model_reload) {
        string_model_.reset();
        model_load_failure_category_.clear();
        try {
            const char* install_directory = std::getenv("GHIDRA_INSTALL_DIR");
            string_model_ = AsciiStringModel::load(requested_model,
                                                   install_directory == nullptr ? std::string_view{}
                                                                                : std::string_view{install_directory});
            if (!string_model_) {
                model_load_failure_category_ = requested_model.empty() ? "not_configured" : "not_found";
            }
        } catch (const std::exception&) {
            // Do not disclose the requested path or untrusted file content; expose a bounded failure category instead.
            model_load_failure_category_ = "unreadable_or_invalid";
        }
        attempted_model_path_ = requested_model;
        model_load_attempted_ = string_model_.has_value();
    }
    span.attribute("recode.analyzer.ngram_model_available", string_model_.has_value());
    if (!string_model_) {
        if (model_load_failure_category_.empty()) {
            model_load_failure_category_ = "not_found";
        }
        span.attribute("recode.analyzer.model_load_failure_category", model_load_failure_category_);
        span.attribute("recode.analyzer.strings_added", static_cast<std::int64_t>(0));
        span.result("model_unavailable");
        telemetry::log(telemetry::Severity::warning, "analyzer",
                       "ASCII string analysis stopped because the Ghidra scoring model is unavailable",
                       std::array{telemetry::Field{"recode.analyzer.result", std::string{"model_unavailable"}},
                                  telemetry::Field{"recode.analyzer.model_load_failure_category",
                                                   model_load_failure_category_},
                                  telemetry::Field{"recode.analyzer.listing_mutated", false}});
        return;
    }
    const auto minimum = std::max<std::uint32_t>(4U, context.options().ascii_minimum_length);
    const auto alignment = context.options().ascii_alignment == 1U || context.options().ascii_alignment == 2U ||
                                   context.options().ascii_alignment == 4U
                               ? context.options().ascii_alignment
                               : 1U;
    // Java clamps non-positive end alignment to one before padding arithmetic; zero must never reach modulo.
    const auto end_alignment = std::max<std::uint32_t>(1U, context.options().ascii_end_alignment);
    // Ghidra does not categorically exclude PE header bytes; accessibility is controlled only by the user option.
    const auto is_searchable_region = [&](const pe::MemoryRegion& region) noexcept {
        return region.initialized &&
               (!context.options().ascii_search_accessible_memory || region.readable || region.writable ||
                region.executable);
    };
    const auto saturated_add = [](std::uint64_t left, std::uint64_t right) noexcept {
        return right > std::numeric_limits<std::uint64_t>::max() - left
                   ? std::numeric_limits<std::uint64_t>::max()
                   : left + right;
    };
    for (const auto& region : context.image().memory_regions()) {
        if (is_searchable_region(region)) {
            total_searchable_bytes = saturated_add(total_searchable_bytes, region.size);
        }
    }
    if (completed_initialized_image_scan_) {
        // The PE image's initialized regions cannot gain bytes during analysis. A completed full scan already
        // examined every string candidate; later data events only describe accepted strings or other listing units.
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "ASCII Strings",
            .phase = "reusing completed initialized string scan",
            .completed = total_searchable_bytes,
            .total = total_searchable_bytes,
        });
        span.attribute("recode.analyzer.completed_image_scan_reused", true);
        span.result("reused_completed_scan");
        telemetry::log(telemetry::Severity::debug, "analyzer", "ASCII string scan reused completed image results",
                       std::array{telemetry::Field{"recode.analyzer.searchable_bytes",
                                                   static_cast<std::int64_t>(total_searchable_bytes)}});
        return;
    }
    // The shared context imports Ghidra's typed PE header Data; resource payloads remain indexed locally.
    const auto resource_ranges = imported_resource_ranges(context);
    const auto project_data_overlap = [&](PersistedDataObjectOverlapCursor& cursor, Address start,
                                          Address end) -> std::expected<DataOverlapState, std::string> {
        auto result = overlapping_data(context, start, end);
        const auto persisted = cursor.overlap(start, end);
        if (!persisted)
            return std::unexpected(persisted.error());
        result.undefined = result.undefined || persisted->undefined;
        result.defined = result.defined || persisted->defined;
        return result;
    };
    constexpr std::uint64_t progress_interval = 4U * 1024U * 1024U;
    std::uint64_t completed_searchable_bytes = 0U;
    std::uint64_t last_reported_searchable_bytes = 0U;
    const auto publish_progress = [&](std::uint64_t completed) {
        const auto bounded_completed = std::min(completed, total_searchable_bytes);
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "ASCII Strings",
            .phase = "scanning initialized string regions",
            .completed = bounded_completed,
            .total = total_searchable_bytes,
        });
        last_reported_searchable_bytes = bounded_completed;
    };
    const auto publish_progress_if_due = [&](std::uint64_t region_offset) {
        const auto absolute_completed =
            std::min(saturated_add(completed_searchable_bytes, region_offset), total_searchable_bytes);
        if (absolute_completed >= last_reported_searchable_bytes &&
            absolute_completed - last_reported_searchable_bytes >= progress_interval) {
            publish_progress(absolute_completed);
        }
    };
    publish_progress(0U);
    for (const auto& region : context.image().memory_regions()) {
        if (cancellation.is_cancelled()) {
            // Leave the scan through the summary path so partial progress is still observable.
            break;
        }
        if (!is_searchable_region(region)) {
            continue;
        }
        ++eligible_regions;
        searchable_bytes += static_cast<std::size_t>(std::min<std::uint64_t>(
            region.size, std::numeric_limits<std::size_t>::max() - searchable_bytes));
        const auto region_progress_base = completed_searchable_bytes;
        const auto bytes = context.image().read_memory(region.start, region.size);
        if (!bytes) {
            ++read_failures;
            publish_progress_if_due(region.size);
            completed_searchable_bytes = saturated_add(region_progress_base, region.size);
            continue;
        }
        if (region.size == 0U || region.size - 1U > std::numeric_limits<Address>::max() - region.start) {
            project_data_query_failed = true;
            project_data_query_error = "ASCII string scan received an invalid mapped memory range";
            break;
        }
        const Address region_end = region.start + region.size - 1U;
        const recode::core::AddressSpaceId ram_space{"ram"};
        const recode::core::AddressRange project_range{recode::core::Address{ram_space, region.start},
                                                       recode::core::Address{ram_space, region_end}};
        PersistedDataObjectOverlapCursor ascii_data_cursor{context, project_range};
        std::size_t offset = 0;
        while (offset < bytes->size()) {
            if (cancellation.is_cancelled()) {
                // Preserve aggregate counters collected before cancellation for the final span and log.
                break;
            }
            if (bytes->at(offset) == 0U || !is_ascii_character(bytes->at(offset)) ||
                (region.start + offset) % alignment != 0) {
                ++offset;
                if ((offset % progress_interval) == 0U) {
                    publish_progress_if_due(static_cast<std::uint64_t>(offset));
                }
                continue;
            }
            const auto candidate_start = offset;
            while (offset < bytes->size() && bytes->at(offset) != 0U && is_ascii_character(bytes->at(offset))) {
                ++offset;
                if ((offset % progress_interval) == 0U) {
                    publish_progress_if_due(static_cast<std::uint64_t>(offset));
                }
            }
            const auto character_count = offset - candidate_start;
            ++candidate_runs;
            const bool terminated = offset < bytes->size() && bytes->at(offset) == 0U;
            if (character_count < minimum) {
                ++too_short;
                continue;
            }
            if (context.options().ascii_require_null_termination && !terminated) {
                ++missing_terminator;
                continue;
            }
            const auto start = region.start + candidate_start;
            const std::uint64_t unpadded_size = static_cast<std::uint64_t>(character_count) + (terminated ? 1U : 0U);
            if (overlaps_resource_payload(resource_ranges, start, start + unpadded_size - 1U)) {
                // Ghidra imported this PE payload as defined data, which its undefined-range gate will preserve.
                ++resource_payload_candidate_overlaps;
                continue;
            }
            const auto candidate_data_result =
                project_data_overlap(ascii_data_cursor, start, start + unpadded_size - 1U);
            if (!candidate_data_result) {
                project_data_query_failed = true;
                project_data_query_error = candidate_data_result.error();
                break;
            }
            const auto candidate_data = *candidate_data_result;
            std::uint64_t size = unpadded_size;
            if (terminated && context.options().ascii_require_null_termination && end_alignment > 1U) {
                const auto remainder = (start + size) % end_alignment;
                const auto padding = remainder == 0U ? 0U : end_alignment - remainder;
                std::uint64_t zero_padding = 0U;
                while (zero_padding < padding && candidate_start + size + zero_padding < bytes->size() &&
                       bytes->at(candidate_start + size + zero_padding) == 0U) {
                    ++zero_padding;
                }
                if (padding != 0U) {
                    if (zero_padding != padding) {
                        ++alignment_padding_zero_run_short;
                    } else {
                        ++alignment_padding_candidates;
                        const Address padding_start = start + size;
                        const Address padding_end = padding_start + padding - 1U;
                        // Ghidra virtualizes unowned mapped bytes as undefined Data, so absent native data entries are
                        // valid padding; explicit defined data, instructions, and imported resources remain barriers.
                        const bool instruction_blocked =
                            context.instruction_range_overlaps(padding_start, padding_end);
                        const auto data_overlap_result =
                            project_data_overlap(ascii_data_cursor, padding_start, padding_end);
                        if (!data_overlap_result) {
                            project_data_query_failed = true;
                            project_data_query_error = data_overlap_result.error();
                            break;
                        }
                        const auto data_overlap = *data_overlap_result;
                        const bool resource_blocked =
                            overlaps_resource_payload(resource_ranges, padding_start, padding_end);
                        alignment_padding_instruction_blocked += instruction_blocked ? 1U : 0U;
                        alignment_padding_defined_data_blocked +=
                            data_overlap.defined || resource_blocked ? 1U : 0U;
                        alignment_padding_resource_blocked += resource_blocked ? 1U : 0U;
                        if (!instruction_blocked && !data_overlap.defined && !resource_blocked) {
                            alignment_padding_undefined_data_seen += data_overlap.undefined ? 1U : 0U;
                            alignment_padding_missing_data_seen += data_overlap.undefined ? 0U : 1U;
                            size += padding;
                            ++alignment_padding_added;
                            alignment_padding_bytes_added += static_cast<std::size_t>(padding);
                        }
                    }
                }
            }
            const auto end = start + size - 1U;
            ++instruction_overlap_checks;
            if (context.instruction_range_overlaps(start, end)) {
                ++instruction_overlaps;
                continue;
            }
            if (!context.options().ascii_allow_existing_substrings && candidate_data.defined) {
                ++data_overlaps;
                continue;
            }
            if (!context.options().ascii_allow_middle_references &&
                std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
                    return reference.target > start && reference.target <= end;
                })) {
                ++middle_references;
                continue;
            }
            const auto value =
                string_value(std::span<const std::uint8_t>(bytes->data() + candidate_start, character_count));
            const auto replaceable_contained_string_end = context.options().ascii_allow_existing_substrings
                                                              ? std::optional<Address>{start + unpadded_size - 1U}
                                                              : std::nullopt;
            if (!string_model_->accepts(value)) {
                ++model_rejections;
                if (terminated) {
                    ++offset;
                }
                continue;
            }
            const auto previous_string_count = context.strings().size();
            if (context.add_string(StringRecord{start, static_cast<std::uint32_t>(size), 1U, value, "string",
                                                terminated, alignment == 1U || start % alignment == 0U, false},
                                   replaceable_contained_string_end)) {
                ++strings_added;
                contained_strings_replaced += context.strings().size() == previous_string_count ? 1U : 0U;
                if (address_samples.size() < maximum_address_samples) {
                    std::ostringstream sample;
                    sample << "0x" << std::hex << std::nouppercase << start << ':' << std::dec << size;
                    address_samples.push_back(sample.str());
                }
            } else {
                ++duplicate_strings;
            }
            if (terminated) {
                ++offset;
            }
        }

        if (project_data_query_failed) {
            break;
        }

        // Windows PE programs use a two-byte wide-character ABI, so Ghidra's default StringSearcher also runs
        // UTF-16 matchers even when its optional all-character-widths setting is disabled.
        PersistedDataObjectOverlapCursor wide_data_cursor{context, project_range};
        std::size_t wide_offset = 0U;
        while (wide_offset + 1U < bytes->size()) {
            if (cancellation.is_cancelled()) {
                // Keep UTF-16 discovery cooperative because wide scans share the full-image watchdog.
                break;
            }
            const Address wide_address = region.start + wide_offset;
            if (wide_address % alignment != 0U) {
                ++wide_offset;
                continue;
            }
            const auto read_code_unit = [&](std::size_t byte_offset) noexcept {
                return static_cast<std::uint16_t>(bytes->at(byte_offset)) |
                       static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes->at(byte_offset + 1U)) << 8U);
            };
            const auto first_code_unit = read_code_unit(wide_offset);
            if (first_code_unit == 0U || first_code_unit > 0x7fU ||
                !is_ascii_character(static_cast<std::uint8_t>(first_code_unit))) {
                ++wide_offset;
                continue;
            }
            const auto candidate_start = wide_offset;
            while (wide_offset + 1U < bytes->size()) {
                const auto code_unit = read_code_unit(wide_offset);
                if (code_unit == 0U || code_unit > 0x7fU ||
                    !is_ascii_character(static_cast<std::uint8_t>(code_unit))) {
                    break;
                }
                wide_offset += 2U;
                if ((wide_offset % progress_interval) == 0U) {
                    publish_progress_if_due(static_cast<std::uint64_t>(wide_offset));
                }
            }
            const auto byte_count = wide_offset - candidate_start;
            const auto character_count = byte_count / 2U;
            ++utf16_candidate_runs;
            const bool terminated = wide_offset + 1U < bytes->size() && read_code_unit(wide_offset) == 0U;
            if (character_count < minimum) {
                ++too_short;
                if (terminated) {
                    wide_offset += 2U;
                }
                continue;
            }
            if (context.options().ascii_require_null_termination && !terminated) {
                ++missing_terminator;
                continue;
            }
            const auto value = utf16_ascii_value(
                std::span<const std::uint8_t>(bytes->data() + candidate_start, byte_count));
            if (!value.has_value()) {
                ++non_text;
                continue;
            }

            const Address start = region.start + candidate_start;
            const std::uint64_t unpadded_size = static_cast<std::uint64_t>(byte_count) + (terminated ? 2U : 0U);
            if (overlaps_resource_payload(resource_ranges, start, start + unpadded_size - 1U)) {
                // Resource ownership applies equally to wide strings even when their bytes resemble valid UTF-16.
                ++resource_payload_candidate_overlaps;
                if (terminated) {
                    wide_offset += 2U;
                }
                continue;
            }
            const auto candidate_data_result =
                project_data_overlap(wide_data_cursor, start, start + unpadded_size - 1U);
            if (!candidate_data_result) {
                project_data_query_failed = true;
                project_data_query_error = candidate_data_result.error();
                break;
            }
            const auto candidate_data = *candidate_data_result;
            std::uint64_t size = unpadded_size;
            if (terminated && context.options().ascii_require_null_termination && end_alignment > 1U) {
                const auto remainder = (start + size) % end_alignment;
                const auto padding = remainder == 0U ? 0U : end_alignment - remainder;
                std::uint64_t valid_padding = 0U;
                while (valid_padding < padding && candidate_start + size + valid_padding < bytes->size() &&
                       bytes->at(candidate_start + size + valid_padding) == 0U) {
                    ++valid_padding;
                }
                if (padding != 0U) {
                    if (valid_padding != padding) {
                        ++alignment_padding_zero_run_short;
                    } else {
                        ++alignment_padding_candidates;
                        const Address padding_start = start + size;
                        const Address padding_end = padding_start + padding - 1U;
                        // The same Listing gate applies to two-byte strings; keep its aggregate reason counts shared
                        // with ASCII so one analyzer span explains both candidate families.
                        const bool instruction_blocked =
                            context.instruction_range_overlaps(padding_start, padding_end);
                        const auto data_overlap_result =
                            project_data_overlap(wide_data_cursor, padding_start, padding_end);
                        if (!data_overlap_result) {
                            project_data_query_failed = true;
                            project_data_query_error = data_overlap_result.error();
                            break;
                        }
                        const auto data_overlap = *data_overlap_result;
                        const bool resource_blocked =
                            overlaps_resource_payload(resource_ranges, padding_start, padding_end);
                        alignment_padding_instruction_blocked += instruction_blocked ? 1U : 0U;
                        alignment_padding_defined_data_blocked +=
                            data_overlap.defined || resource_blocked ? 1U : 0U;
                        alignment_padding_resource_blocked += resource_blocked ? 1U : 0U;
                        if (!instruction_blocked && !data_overlap.defined && !resource_blocked) {
                            alignment_padding_undefined_data_seen += data_overlap.undefined ? 1U : 0U;
                            alignment_padding_missing_data_seen += data_overlap.undefined ? 0U : 1U;
                            size += padding;
                            ++alignment_padding_added;
                            alignment_padding_bytes_added += static_cast<std::size_t>(padding);
                        }
                    }
                }
            }
            if (size > std::numeric_limits<std::uint32_t>::max()) {
                ++non_text;
                if (terminated) {
                    wide_offset += 2U;
                }
                continue;
            }
            const Address end = start + size - 1U;
            ++instruction_overlap_checks;
            if (context.instruction_range_overlaps(start, end)) {
                ++instruction_overlaps;
                if (terminated) {
                    wide_offset += 2U;
                }
                continue;
            }
            if (!context.options().ascii_allow_existing_substrings && candidate_data.defined) {
                ++data_overlaps;
                if (terminated) {
                    wide_offset += 2U;
                }
                continue;
            }
            if (!context.options().ascii_allow_middle_references &&
                std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
                    return reference.target > start && reference.target <= end;
                })) {
                ++middle_references;
                if (terminated) {
                    wide_offset += 2U;
                }
                continue;
            }
            if (!string_model_->accepts(*value)) {
                ++model_rejections;
                if (terminated) {
                    wide_offset += 2U;
                }
                continue;
            }
            const auto replaceable_contained_string_end = context.options().ascii_allow_existing_substrings
                                                              ? std::optional<Address>{start + unpadded_size - 1U}
                                                              : std::nullopt;
            const auto previous_string_count = context.strings().size();
            if (context.add_string(StringRecord{start, static_cast<std::uint32_t>(size), 2U, *value, "unicode",
                                                terminated, alignment == 1U || start % alignment == 0U, false},
                                   replaceable_contained_string_end)) {
                ++strings_added;
                contained_strings_replaced += context.strings().size() == previous_string_count ? 1U : 0U;
                if (address_samples.size() < maximum_address_samples) {
                    std::ostringstream sample;
                    sample << "0x" << std::hex << std::nouppercase << start << ':' << std::dec << size;
                    address_samples.push_back(sample.str());
                }
            } else {
                ++duplicate_strings;
            }
            if (terminated) {
                wide_offset += 2U;
            }
        }
        if (project_data_query_failed) {
            break;
        }
        publish_progress_if_due(static_cast<std::uint64_t>(offset));
        completed_searchable_bytes = saturated_add(region_progress_base, static_cast<std::uint64_t>(offset));
    }
    publish_progress(completed_searchable_bytes);
    // Cache only a complete readable pass. If cancellation or a read failure left a region unchecked, a later
    // scheduler callback must be allowed to retry instead of treating partial results as final.
    completed_initialized_image_scan_ = !cancellation.is_cancelled() && read_failures == 0U &&
                                        !project_data_query_failed;
    if (project_data_query_failed) {
        const FunctionCandidateDecisionFacts facts{{"error", project_data_query_error}};
        context.report_analyzer_diagnostic("ascii_strings.project_data_query", facts);
        telemetry::log(telemetry::Severity::error, "analyzer",
                       "ASCII string analysis stopped because persisted Listing data could not be read",
                       std::array{telemetry::Field{"recode.analyzer.error", project_data_query_error}});
    }
    span.attribute("recode.analyzer.eligible_region_count", static_cast<std::int64_t>(eligible_regions));
    span.attribute("recode.analyzer.searchable_bytes", static_cast<std::int64_t>(searchable_bytes));
    span.attribute("recode.analyzer.read_failures", static_cast<std::int64_t>(read_failures));
    span.attribute("recode.analyzer.candidate_runs", static_cast<std::int64_t>(candidate_runs));
    span.attribute("recode.analyzer.utf16_candidate_runs", static_cast<std::int64_t>(utf16_candidate_runs));
    span.attribute("recode.analyzer.too_short", static_cast<std::int64_t>(too_short));
    span.attribute("recode.analyzer.missing_terminator", static_cast<std::int64_t>(missing_terminator));
    span.attribute("recode.analyzer.non_text", static_cast<std::int64_t>(non_text));
    span.attribute("recode.analyzer.instruction_overlap_checks",
                   static_cast<std::int64_t>(instruction_overlap_checks));
    span.attribute("recode.analyzer.instruction_overlaps", static_cast<std::int64_t>(instruction_overlaps));
    span.attribute("recode.analyzer.data_overlaps", static_cast<std::int64_t>(data_overlaps));
    span.attribute("recode.analyzer.resource_payload_range_count",
                   static_cast<std::int64_t>(resource_ranges.size()));
    span.attribute("recode.analyzer.resource_payload_candidate_overlaps",
                   static_cast<std::int64_t>(resource_payload_candidate_overlaps));
    // End-alignment outcomes are aggregate-only so GTA5 mismatches can be attributed without per-string telemetry.
    span.attribute("recode.analyzer.alignment_padding_candidates",
                   static_cast<std::int64_t>(alignment_padding_candidates));
    span.attribute("recode.analyzer.alignment_padding_added",
                   static_cast<std::int64_t>(alignment_padding_added));
    span.attribute("recode.analyzer.alignment_padding_bytes_added",
                   static_cast<std::int64_t>(alignment_padding_bytes_added));
    span.attribute("recode.analyzer.alignment_padding_zero_run_short",
                   static_cast<std::int64_t>(alignment_padding_zero_run_short));
    span.attribute("recode.analyzer.alignment_padding_instruction_blocked",
                   static_cast<std::int64_t>(alignment_padding_instruction_blocked));
    span.attribute("recode.analyzer.alignment_padding_defined_data_blocked",
                   static_cast<std::int64_t>(alignment_padding_defined_data_blocked));
    span.attribute("recode.analyzer.alignment_padding_resource_blocked",
                   static_cast<std::int64_t>(alignment_padding_resource_blocked));
    span.attribute("recode.analyzer.alignment_padding_undefined_data_seen",
                   static_cast<std::int64_t>(alignment_padding_undefined_data_seen));
    span.attribute("recode.analyzer.alignment_padding_missing_data_seen",
                   static_cast<std::int64_t>(alignment_padding_missing_data_seen));
    span.attribute("recode.analyzer.middle_reference_rejections", static_cast<std::int64_t>(middle_references));
    span.attribute("recode.analyzer.ngram_model_rejections", static_cast<std::int64_t>(model_rejections));
    span.attribute("recode.analyzer.strings_added", static_cast<std::int64_t>(strings_added));
    span.attribute("recode.analyzer.contained_strings_replaced",
                   static_cast<std::int64_t>(contained_strings_replaced));
    span.attribute("recode.analyzer.duplicate_string_noops", static_cast<std::int64_t>(duplicate_strings));
    span.attribute("recode.analyzer.cancelled", cancellation.is_cancelled());
    const auto outcome = project_data_query_failed ? "project_data_query_failed"
                          : cancellation.is_cancelled() ? "cancelled"
                          : strings_added != 0U ? "strings_added"
                                                : "no_match";
    span.result(outcome);
    if (cancellation.is_cancelled()) {
        telemetry::log(telemetry::Severity::warning, "analyzer", "ASCII string scan was cancelled",
                       std::array{telemetry::Field{"recode.analyzer.strings_added",
                                                   static_cast<std::int64_t>(strings_added)},
                                  telemetry::Field{"recode.analyzer.contained_strings_replaced",
                                                   static_cast<std::int64_t>(contained_strings_replaced)},
                                  telemetry::Field{"recode.analyzer.searchable_bytes",
                                                   static_cast<std::int64_t>(searchable_bytes)},
                                  telemetry::Field{"recode.analyzer.resource_payload_candidate_overlaps",
                                                   static_cast<std::int64_t>(resource_payload_candidate_overlaps)}});
    } else if (strings_added != 0U) {
        telemetry::log(telemetry::Severity::info, "analyzer", "ASCII strings were materialized",
                       std::array{telemetry::Field{"recode.analyzer.strings_added",
                                                   static_cast<std::int64_t>(strings_added)},
                                  telemetry::Field{"recode.analyzer.contained_strings_replaced",
                                                   static_cast<std::int64_t>(contained_strings_replaced)},
                                  telemetry::Field{"recode.analyzer.searchable_bytes",
                                                   static_cast<std::int64_t>(searchable_bytes)},
                                  telemetry::Field{"recode.analyzer.resource_payload_candidate_overlaps",
                                                   static_cast<std::int64_t>(resource_payload_candidate_overlaps)}});
    } else if (read_failures != 0U) {
        telemetry::log(telemetry::Severity::warning, "analyzer", "ASCII string scan could not read eligible regions",
                       std::array{telemetry::Field{"recode.analyzer.read_failures",
                                                   static_cast<std::int64_t>(read_failures)}});
    } else {
        telemetry::log(telemetry::Severity::debug, "analyzer", "ASCII string scan found no matches",
                       std::array{telemetry::Field{"recode.analyzer.candidate_runs",
                                                   static_cast<std::int64_t>(candidate_runs)},
                                  telemetry::Field{"recode.analyzer.resource_payload_candidate_overlaps",
                                                   static_cast<std::int64_t>(resource_payload_candidate_overlaps)}});
    }
    if (telemetry::enabled(telemetry::Severity::trace, "analyzer")) {
        std::string samples;
        for (const auto& sample : address_samples) {
            if (!samples.empty()) samples.push_back(',');
            samples.append(sample);
        }
        const std::size_t samples_suppressed = strings_added > address_samples.size()
                                                   ? strings_added - address_samples.size()
                                                   : 0U;
        telemetry::log(telemetry::Severity::trace, "analyzer", "ASCII string address/length samples",
                       std::array{telemetry::Field{"recode.analyzer.address_length_samples", std::move(samples)},
                                  telemetry::Field{"recode.analyzer.samples_suppressed",
                                                   static_cast<std::int64_t>(samples_suppressed)}});
    }
}

} // namespace recode::analyzer
