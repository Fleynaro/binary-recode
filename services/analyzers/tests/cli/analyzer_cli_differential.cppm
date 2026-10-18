// Module purpose: This module turns a completed native analyzer pass and its Ghidra function oracle into a per-entry
// differential dossier. It keeps full analyzer result objects in memory only for the active pass, writes diagnostic
// Markdown directly to the requested report directory, and correlates optional Java/native JSONL event traces.
module;

#include <nlohmann/json.hpp>

export module analyzer_cli_differential;

import analyzer_cli_oracle;
import analyzer_context;
import analyzer_types;
import std;

export namespace recode::analyzer::cli {

/// Streams one native-side differential event at a time so a large run does not retain an unbounded trace vector.
class DifferentialTraceWriter final {
public:
    /// Opens a fresh JSONL file and starts a monotonic elapsed-time clock.
    /// @param path Destination file; parent directories are created when absent.
    /// @throws std::runtime_error when the trace file cannot be created.
    explicit DifferentialTraceWriter(const std::filesystem::path& path)
        : output_(path, std::ios::binary | std::ios::trunc), started_(std::chrono::steady_clock::now()) {
        if (!output_) {
            throw std::runtime_error("Could not create native differential trace '" + path.string() + "'.");
        }
    }

    /// Writes one JSON object with stable event names shared by Java and native tracing.
    /// @param event Event family such as analyzer_enter, analyzer_exit, function_candidate, or function_mutation.
    /// @param analyzer Analyzer identity or lifecycle source label.
    /// @param address Optional function entry address associated with the event.
    /// @param outcome Stable result category observed at this boundary.
    /// @param reason Concise machine-readable decision or mutation explanation.
    /// @param fields Additional bounded diagnostic fields serialized beside the common event envelope.
    /// @throws std::runtime_error when the output stream reports a write failure.
    void write(std::string_view event, std::string_view analyzer, std::optional<Address> address,
               std::string_view outcome, std::string_view reason, nlohmann::json fields = nlohmann::json::object()) {
        std::scoped_lock lock{mutex_};
        nlohmann::json row{
            {"sequence", ++sequence_},
            {"elapsed_ns", std::chrono::duration_cast<std::chrono::nanoseconds>(
                                std::chrono::steady_clock::now() - started_)
                                .count()},
            {"runtime", "native"},
            {"event", event},
            {"analyzer", analyzer},
            {"outcome", outcome},
            {"reason", reason},
        };
        if (address) {
            std::ostringstream formatted_address;
            formatted_address << "0x" << std::uppercase << std::hex << *address;
            row["address"] = formatted_address.str();
        }
        if (!fields.is_object()) {
            fields = nlohmann::json{{"detail", std::move(fields)}};
        }
        for (auto& [key, value] : fields.items()) {
            row[key] = std::move(value);
        }
        output_ << row.dump() << '\n';
        if (!output_) {
            throw std::runtime_error("Writing the native differential trace failed.");
        }
        if ((sequence_ & 0xffU) == 0U) {
            output_.flush();
        }
    }

    /// Flushes completed events before a report reader opens the JSONL file.
    /// @return No value; an I/O failure is surfaced to the CLI caller.
    void flush() {
        std::scoped_lock lock{mutex_};
        output_.flush();
        if (!output_) {
            throw std::runtime_error("Flushing the native differential trace failed.");
        }
    }

private:
    /// Output stream whose lifetime spans only one native analysis pass.
    std::ofstream output_;
    /// Serializes writes in case a future analyzer emits diagnostics from worker callbacks.
    std::mutex mutex_;
    /// Monotonic start used for comparable elapsed event timing.
    std::chrono::steady_clock::time_point started_;
    /// One-based event sequence written in append order.
    std::uint64_t sequence_{};
};

namespace differential_detail {

using Json = nlohmann::json;

/// Returns a normalized unpadded hexadecimal address key suitable for report paths and trace indexing.
/// @param address Program virtual address.
/// @return Uppercase hexadecimal digits without a prefix.
[[nodiscard]] std::string address_key(Address address) {
    std::ostringstream output;
    output << std::uppercase << std::hex << address;
    return output.str();
}

/// Converts an address into the lowercase 0x-prefixed spelling used in the oracle and Markdown.
/// @param address Program virtual address.
/// @return Stable unpadded address text.
[[nodiscard]] std::string address_text(Address address) {
    return "0x" + address_key(address);
}

/// Escapes a value for a Markdown table without changing its diagnostic meaning.
/// @param value Input text from an analyzer or oracle field.
/// @return Text safe for one table cell.
[[nodiscard]] std::string markdown_cell(std::string_view value) {
    std::string result;
    result.reserve(value.size());
    for (const char character : value) {
        if (character == '|') {
            result.append("\\|");
        } else if (character == '\r') {
            continue;
        } else if (character == '\n') {
            result.append("<br>");
        } else {
            result.push_back(character);
        }
    }
    return result;
}

/// Parses a trace address written with or without a 0x prefix.
/// @param value JSON string to parse.
/// @return Parsed address, or no value for a malformed field.
[[nodiscard]] std::optional<Address> parse_trace_address(const Json& value) {
    if (!value.is_string()) {
        return std::nullopt;
    }
    std::string text = value.get<std::string>();
    std::string_view digits{text};
    if (digits.starts_with("0x") || digits.starts_with("0X")) {
        digits.remove_prefix(2U);
    }
    Address address{};
    const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), address, 16);
    if (digits.empty() || error != std::errc{} || end != digits.data() + digits.size()) {
        return std::nullopt;
    }
    return address;
}

/// Formats inclusive ranges consistently on the native and oracle sides.
/// @param ranges Ordered address ranges to render.
/// @return Compact range list such as `[0x140001000-0x140001014]`.
[[nodiscard]] std::string ranges_text(std::span<const AddressRange> ranges) {
    if (ranges.empty()) {
        return "[]";
    }
    std::string result{"["};
    for (std::size_t index = 0; index < ranges.size(); ++index) {
        if (index != 0U) {
            result.append(", ");
        }
        result.append(address_text(ranges[index].start));
        result.push_back('-');
        result.append(address_text(ranges[index].end));
    }
    result.push_back(']');
    return result;
}

/// Subtracts a sorted cover set from one ordered range set without expanding addresses into per-byte nodes.
/// @param source Inclusive source ranges whose uncovered portions are wanted.
/// @param cover Inclusive ranges that mask source bytes.
/// @return Sorted, disjoint inclusive source fragments not covered by any mask range.
[[nodiscard]] std::vector<AddressRange> subtract_ranges(std::span<const AddressRange> source,
                                                        std::span<const AddressRange> cover) {
    std::vector<AddressRange> result;
    for (const auto& range : source) {
        Address cursor = range.start;
        bool exhausted{};
        for (const auto& mask : cover) {
            if (mask.end < cursor || mask.start > range.end) {
                continue;
            }
            if (mask.start > cursor) {
                result.push_back(AddressRange{cursor, std::min(range.end, static_cast<Address>(mask.start - 1U))});
            }
            if (mask.end >= range.end || mask.end == std::numeric_limits<Address>::max()) {
                exhausted = true;
                break;
            }
            cursor = std::max(cursor, static_cast<Address>(mask.end + 1U));
            if (cursor > range.end) {
                exhausted = true;
                break;
            }
        }
        if (!exhausted && cursor <= range.end) {
            result.push_back(AddressRange{cursor, range.end});
        }
    }
    return result;
}

/// Returns one stable reference-kind label shared by every per-function dossier.
/// @param kind Native reference category.
/// @return English category name independent of the enum's numeric representation.
[[nodiscard]] std::string_view reference_kind_label(ReferenceKind kind) noexcept {
    switch (kind) {
        case ReferenceKind::fallthrough: return "fallthrough";
        case ReferenceKind::conditional_jump: return "conditional_jump";
        case ReferenceKind::unconditional_jump: return "unconditional_jump";
        case ReferenceKind::conditional_call: return "conditional_call";
        case ReferenceKind::unconditional_call: return "unconditional_call";
        case ReferenceKind::computed_jump: return "computed_jump";
        case ReferenceKind::computed_call: return "computed_call";
        case ReferenceKind::data: return "data";
        case ReferenceKind::scalar: return "scalar";
        case ReferenceKind::stack: return "stack";
        case ReferenceKind::external: return "external";
    }
    return "unknown";
}

/// Reads one JSONL trace and retains only events relevant to the current discrepancy set.
/// @param path Optional source trace from the native runner or instrumented Ghidra.
/// @param relevant_entries Addresses for which per-function events should be kept.
/// @return Address-indexed events and a compact analyzer lifecycle count table.
[[nodiscard]] std::pair<std::map<Address, std::vector<Json>>, std::map<std::string, std::size_t, std::less<>>>
read_trace(const std::filesystem::path& path, const std::set<Address>& relevant_entries) {
    std::map<Address, std::vector<Json>> events_by_address;
    std::map<std::string, std::size_t, std::less<>> lifecycle_counts;
    if (path.empty()) {
        return {std::move(events_by_address), std::move(lifecycle_counts)};
    }
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Could not open differential trace '" + path.string() + "'.");
    }
    std::string line;
    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }
        Json event;
        try {
            event = Json::parse(line);
        } catch (const Json::exception& error) {
            throw std::runtime_error("Malformed JSONL event in '" + path.string() + "': " + error.what());
        }
        const std::string event_name = event.value("event", std::string{});
        if (event_name == "analyzer_enter" || event_name == "analyzer_exit") {
            ++lifecycle_counts[event.value("analyzer", std::string{"unknown"}) + ":" + event_name];
        }
        const auto address = event.find("address");
        if (address == event.end()) {
            continue;
        }
        const auto parsed = parse_trace_address(*address);
        if (parsed && relevant_entries.contains(*parsed)) {
            events_by_address[*parsed].push_back(std::move(event));
        }
    }
    return {std::move(events_by_address), std::move(lifecycle_counts)};
}

/// Counts decoded instruction starts and starts currently assigned to another function for one oracle range.
/// @param context Final native analysis context.
/// @param range One inclusive Ghidra body range.
/// @return Exact local counts and the first different function owner, if one was observed.
[[nodiscard]] Json instruction_range_evidence(const AnalysisContext& context, const AddressRange& range,
                                             Address expected_entry) {
    std::size_t decoded_starts{};
    std::size_t owned_by_other{};
    std::optional<Address> first_other_owner;
    std::optional<Address> first_start;
    std::optional<Address> last_start;
    for (auto current = context.instructions().lower_bound(range.start);
         current != context.instructions().end() && current->first <= range.end; ++current) {
        ++decoded_starts;
        first_start = first_start.value_or(current->first);
        last_start = current->first;
        const Function* owner = context.function_containing(current->first);
        if (owner != nullptr && owner->entry != expected_entry) {
            ++owned_by_other;
            first_other_owner = first_other_owner.value_or(owner->entry);
        }
    }
    // An explicit label distinguishes an address with no alternate owner from missing report data.
    return {
        {"decoded_instruction_starts", decoded_starts},
        {"starts_owned_by_another_function", owned_by_other},
        {"first_decoded_start", first_start ? address_text(*first_start) : std::string{}},
        {"last_decoded_start", last_start ? address_text(*last_start) : std::string{}},
        {"first_other_owner", first_other_owner ? address_text(*first_other_owner) : std::string{"none"}},
    };
}

/// Writes one function discrepancy with complete retained listing and incoming-call evidence.
/// @param path Markdown destination for the entry.
/// @param entry Function entry shared by the native map and oracle index.
/// @param context Final native context with decoded instructions, references, bodies, and candidate evidence.
/// @param oracle Indexed Ghidra function entries and compact metadata.
/// @param categories Stable reasons this address was selected for a discrepancy report.
/// @param expected_ranges Ghidra's inclusive body ranges, empty for a native-only entry.
/// @param actual Native function at the exact entry, or null when missing.
/// @param events Java/native trace events associated with the address.
/// @param analyzer_names Effective native analyzer names used for the pass.
/// @return No value; the file is created or replaced.
/// @throws std::runtime_error when the report file cannot be written.
void write_function_report(const std::filesystem::path& path, Address entry, const AnalysisContext& context,
                           const OracleIndex& oracle, std::span<const std::string> categories,
                           std::span<const AddressRange> expected_ranges, const Function* actual,
                           std::span<const Json> events, std::span<const std::string> analyzer_names) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
        throw std::runtime_error("Could not create function differential report '" + path.string() + "'.");
    }
    const Json& metadata = oracle.expected_metadata(entry);
    output << "# Function " << address_text(entry) << " differential report\n\n";
    output << "**Discrepancy:** " << (categories.empty() ? "unknown" : categories.front());
    for (std::size_t index = 1; index < categories.size(); ++index) {
        output << ", " << categories[index];
    }
    output << "\n\n**Analyzers:** ";
    for (std::size_t index = 0; index < analyzer_names.size(); ++index) {
        if (index != 0U) output << ", ";
        output << '`' << analyzer_names[index] << '`';
    }
    output << "\n\n> Evidence below describes the final states and captured decisions. It is diagnostic context, not a claim of root cause.\n\n";

    if (oracle.expected_functions().contains(entry)) {
        output << "## Ghidra oracle\n\n";
        output << "- Name: `" << metadata.value("name", std::string{}) << "`\n";
        output << "- Function kind: `" << metadata.value("function_kind", std::string{"not recorded"}) << "`\n";
        output << "- Thunk: `" << metadata.value("is_thunk", false) << "`\n";
        if (const auto no_return = oracle.expected_no_return(entry)) {
            output << "- No return: `" << (*no_return ? "true" : "false") << "`\n";
        }
        output << "- Body ranges: `" << ranges_text(expected_ranges) << "`\n";
        output << "- Body address count: `" << metadata.value("body_address_count", 0ULL) << "`\n";
        output << "- Original instruction count: `" << metadata.value("original_instruction_count", 0ULL) << "`\n";
        output << "- Unique called / calling functions: `" << metadata.value("called_function_count", 0ULL)
               << " / " << metadata.value("calling_function_count", 0ULL) << "`\n\n";
    } else {
        output << "## Ghidra oracle\n\nNo function entry exists at this address in the selected Ghidra run.\n\n";
    }

    output << "## Native final state\n\n";
    if (actual == nullptr) {
        output << "- Exact function entry: **missing**\n";
        if (const Function* owner = context.function_containing(entry); owner != nullptr) {
            output << "- Address is covered by another function body: `" << address_text(owner->entry) << "` (`"
                   << markdown_cell(ranges_text(owner->body_ranges)) << "`)\n";
        } else {
            output << "- Address is covered by another function body: **no**\n";
        }
    } else {
        output << "- Exact function entry: **present**\n";
        output << "- Native name: `" << markdown_cell(actual->name) << "`\n";
        output << "- Body ranges: `" << ranges_text(actual->body_ranges) << "`\n";
        output << "- Instruction starts: `" << actual->instruction_starts.size() << "`\n";
        output << "- No return: `" << (actual->no_return ? "true" : "false") << "`\n";
        output << "- Thunk: `" << (actual->thunk ? "true" : "false") << "`\n";
        output << "- Thunk target: `" << (actual->thunk_target ? address_text(*actual->thunk_target) : "none") << "`\n";
        output << "- Provider function seed end: `" << (actual->provider_end ? address_text(*actual->provider_end) : "none")
               << "`\n";
    }

    const auto instruction_at_entry = context.instructions().find(entry);
    output << "- Instruction at entry: `" << (instruction_at_entry == context.instructions().end() ? "absent" : "decoded")
           << "`\n";
    output << "- Executable memory at entry: `" << (context.executable_region(entry) ? "yes" : "no") << "`\n";
    if (instruction_at_entry == context.instructions().end()) {
        const auto owner = context.function_containing(entry);
        output << "- Native owner at entry: `" << (owner == nullptr ? "none" : address_text(owner->entry)) << "`\n";
        try {
            const auto standalone = context.decode(entry);
            if (standalone) {
                output << "- Standalone decode probe: **succeeds**, decoded length `" << standalone->length << "` bytes\n";
            } else {
                output << "- Standalone decode probe: **fails**, diagnostic: `" << markdown_cell(standalone.error().message)
                       << "`\n";
            }
        } catch (const std::exception& error) {
            output << "- Standalone decode probe: **failed**, diagnostic: `" << markdown_cell(error.what()) << "`\n";
        } catch (...) {
            output << "- Standalone decode probe: **failed with an unknown exception**\n";
        }
    }
    output << '\n';

    output << "## Expected body instruction coverage\n\n";
    output << "| Ghidra range | Native decoded starts | Starts owned by another function | First other owner |\n";
    output << "|---|---:|---:|---|\n";
    for (const auto& range : expected_ranges) {
        const Json evidence = instruction_range_evidence(context, range, entry);
        output << "| `" << address_text(range.start) << "-" << address_text(range.end) << "` | `"
               << evidence.value("decoded_instruction_starts", 0U) << "` | `"
               << evidence.value("starts_owned_by_another_function", 0U) << "` | `"
               << evidence.value("first_other_owner", std::string{"none"}) << "` |\n";
    }
    if (expected_ranges.empty()) {
        output << "No Ghidra body ranges exist for this native-only function.\n";
    }
    output << '\n';

    if (actual != nullptr) {
        const auto missing_ranges = subtract_ranges(expected_ranges, actual->body_ranges);
        const auto extra_ranges = subtract_ranges(actual->body_ranges, expected_ranges);
        output << "## Body boundary delta\n\n";
        output << "- Expected bytes not claimed by this native function: `" << ranges_text(missing_ranges) << "`\n";
        output << "- Native bytes outside the Ghidra body: `" << ranges_text(extra_ranges) << "`\n\n";
    }

    output << "## Incoming references to the entry\n\n";
    const auto* incoming = context.reference_indices_to(entry);
    std::array<std::size_t, 4> incoming_kinds{};
    std::size_t valid_incoming{};
    std::size_t call_count{};
    std::size_t jump_count{};
    if (incoming != nullptr) {
        for (const std::size_t index : *incoming) {
            if (index >= context.references().size()) continue;
            ++valid_incoming;
            const auto& reference = context.references()[index];
            switch (reference.kind) {
                case ReferenceKind::conditional_call:
                case ReferenceKind::unconditional_call:
                case ReferenceKind::computed_call: ++call_count; ++incoming_kinds[0]; break;
                case ReferenceKind::conditional_jump:
                case ReferenceKind::unconditional_jump:
                case ReferenceKind::computed_jump: ++jump_count; ++incoming_kinds[1]; break;
                case ReferenceKind::data:
                case ReferenceKind::scalar:
                case ReferenceKind::stack: ++incoming_kinds[2]; break;
                case ReferenceKind::external: ++incoming_kinds[3]; break;
                case ReferenceKind::fallthrough: break;
            }
        }
    }
    output << "- Total native incoming references: `" << valid_incoming << "`\n";
    output << "- CALL references: `" << call_count << "`\n";
    output << "- JUMP references: `" << jump_count << "`\n";
    output << "- Data/scalar/stack references: `" << incoming_kinds[2] << "`\n";
    output << "- External references: `" << incoming_kinds[3] << "`\n\n";
    if (call_count == 0U) {
        output << "No native CALL references target this address in the final reference index.\n\n";
    }
    if (incoming != nullptr && !incoming->empty()) {
        output << "| Source | Type | Operand | Analyzer source |\n|---|---|---:|---|\n";
        constexpr std::size_t incoming_display_limit = 100U;
        std::size_t displayed{};
        for (const std::size_t index : *incoming) {
            if (index >= context.references().size()) continue;
            const auto& reference = context.references()[index];
            if (displayed++ >= incoming_display_limit) break;
            output << "| `" << address_text(reference.source) << "` | `" << reference_kind_label(reference.kind)
                   << "` | `" << (reference.operand_index ? std::to_string(*reference.operand_index) : "none")
                   << "` | `" << (reference.analysis_source ? "analysis" : "listing") << "` |\n";
        }
        if (valid_incoming > incoming_display_limit) {
            output << "\nOnly the first " << incoming_display_limit << " of " << valid_incoming
                   << " incoming references are shown here; the counts include all indexed relations.\n";
        }
    }
    output << '\n';

    std::vector<std::string> candidate_producers;
    for (const auto& [producer, entries] : context.transient_function_candidate_entries_by_producer()) {
        if (entries.contains(entry)) candidate_producers.push_back(producer);
    }
    for (const auto& proposal : context.function_candidate_proposals()) {
        if (proposal.entry == entry && std::ranges::find(candidate_producers, proposal.producer) == candidate_producers.end()) {
            candidate_producers.push_back(proposal.producer);
        }
    }
    output << "## Native function candidate producers\n\n";
    if (candidate_producers.empty()) {
        output << "No complete function-body proposal was retained for this entry. This does not rule out an earlier rejected candidate.\n\n";
    } else {
        for (const auto& producer : candidate_producers) output << "- `" << markdown_cell(producer) << "`\n";
        output << '\n';
    }

    output << "## Differential trace events\n\n";
    if (events.empty()) {
        output << "No address-scoped events for this entry were present in the supplied trace files.\n\n";
    } else {
        output << "```json\n";
        for (const Json& event : events) output << event.dump(2) << '\n';
        output << "```\n\n";
    }
    output.flush();
    if (!output) {
        throw std::runtime_error("Writing function differential report failed for " + address_text(entry) + ".");
    }
}

} // namespace differential_detail

/// Generates an index and one Markdown dossier for every mismatched function entry/body/return/thunk fact.
/// @param context Completed or partially completed native analysis context.
/// @param oracle Ghidra oracle index used for real-time and final verification.
/// @param report_directory Destination directory for index.md and functions/FUN_<address>.md files.
/// @param analyzer_names Exact native analyzer names enabled for this pass.
/// @param options Effective native option snapshot so the run's boundaries can be compared with Ghidra's summary.
/// @param native_trace Optional native JSONL lifecycle, decision, and mutation events.
/// @param ghidra_trace Optional Java JSONL lifecycle, decision, and mutation events.
/// @return Total number of per-function discrepancy files written.
/// @throws std::runtime_error when required directories or Markdown reports cannot be written.
export [[nodiscard]] std::size_t write_differential_report(
    const AnalysisContext& context, const OracleIndex& oracle, const std::filesystem::path& report_directory,
    std::span<const std::string> analyzer_names, const AnalysisOptions& options,
    const std::filesystem::path& native_trace,
    const std::filesystem::path& ghidra_trace) {
    using namespace differential_detail;
    std::filesystem::create_directories(report_directory / "functions");
    std::set<Address> all_entries;
    for (const auto& [entry, ranges] : oracle.expected_functions()) {
        static_cast<void>(ranges);
        all_entries.insert(entry);
    }
    for (const auto& [entry, function] : context.functions()) {
        static_cast<void>(function);
        all_entries.insert(entry);
    }

    std::map<Address, std::vector<std::string>> discrepancies;
    for (const Address entry : all_entries) {
        const auto expected = oracle.expected_functions().find(entry);
        const Function* actual = context.function_at(entry);
        if (expected == oracle.expected_functions().end()) {
            discrepancies[entry].push_back("native_only_entry");
            continue;
        }
        if (actual == nullptr) {
            discrepancies[entry].push_back("missing_native_entry");
            continue;
        }
        if (actual->body_ranges != expected->second) discrepancies[entry].push_back("body_ranges_differ");
        if (const auto expected_no_return = oracle.expected_no_return(entry);
            expected_no_return && actual->no_return != *expected_no_return) {
            discrepancies[entry].push_back("no_return_differs");
        }
        const Json& metadata = oracle.expected_metadata(entry);
        if (metadata.contains("is_thunk") && metadata["is_thunk"].is_boolean() &&
            actual->thunk != metadata["is_thunk"].get<bool>()) {
            discrepancies[entry].push_back("thunk_status_differs");
        }
        if (metadata.contains("original_instruction_count") && metadata["original_instruction_count"].is_number_unsigned() &&
            actual->instruction_starts.size() != metadata["original_instruction_count"].get<std::size_t>()) {
            discrepancies[entry].push_back("instruction_count_differs");
        }
    }

    std::set<Address> mismatch_entries;
    for (const auto& [entry, reasons] : discrepancies) {
        static_cast<void>(reasons);
        mismatch_entries.insert(entry);
    }
    auto [native_events, native_lifecycle] = read_trace(native_trace, mismatch_entries);
    auto [ghidra_events, ghidra_lifecycle] = read_trace(ghidra_trace, mismatch_entries);

    std::ofstream index(report_directory / "index.md", std::ios::binary | std::ios::trunc);
    if (!index) {
        throw std::runtime_error("Could not create differential report index in '" + report_directory.string() + "'.");
    }
    index << "# Analyzer function differential report\n\n";
    index << "## Analyzers used\n\n";
    for (const auto& analyzer : analyzer_names) index << "- `" << markdown_cell(analyzer) << "`\n";
    index << "\n## Native run parameters\n\n";
    index << "| Setting | Effective value |\n|---|---|\n";
    index << "| `respect_execute_flag` | `" << (options.respect_execute_flag ? "true" : "false") << "` |\n";
    index << "| `restrict_disassembly_to_execute_memory` | `"
          << (options.restrict_disassembly_to_execute_memory ? "true" : "false") << "` |\n";
    index << "| `seed_provider_functions` | `" << (options.seed_provider_functions ? "true" : "false") << "` |\n";
    index << "| `create_analysis_bookmarks` | `" << (options.create_analysis_bookmarks ? "true" : "false") << "` |\n";
    index << "| `allow_shared_function_body` | `" << (options.allow_shared_function_body ? "true" : "false") << "` |\n";
    index << "| `create_only_thunks` | `" << (options.create_only_thunks ? "true" : "false") << "` |\n";
    index << "| `function_start_after_code` | `" << (options.function_start_after_code ? "true" : "false") << "` |\n";
    index << "| `function_start_after_data` | `" << (options.function_start_after_data ? "true" : "false") << "` |\n";
    index << "| `maximum_disassembly_instructions` | `" << options.maximum_disassembly_instructions << "` |\n";
    index << "| `maximum_events` | `" << options.maximum_events << "` |\n";
    index << "| `pattern_root` | `" << markdown_cell(options.pattern_root.empty()
                                                        ? "feature default pattern corpus"
                                                        : options.pattern_root.string())
           << "` |\n";
    index << "\n## Counts\n\n";
    index << "- Ghidra oracle entries: `" << oracle.expected_functions().size() << "`\n";
    index << "- Native entries: `" << context.functions().size() << "`\n";
    index << "- Function discrepancies: `" << discrepancies.size() << "`\n";
    index << "- Ghidra trace: `" << (ghidra_trace.empty() ? "not supplied" : ghidra_trace.string()) << "`\n";
    const auto ghidra_summary = ghidra_trace.empty() ? std::filesystem::path{}
                                                     : ghidra_trace.parent_path() / "SUMMARY.md";
    if (!ghidra_summary.empty() && std::filesystem::is_regular_file(ghidra_summary)) {
        // The paired Ghidra output can live on another Windows volume, where a relative link may resolve to an empty path.
        const auto report_summary = report_directory / "ghidra-summary.md";
        std::error_code copy_error;
        std::filesystem::copy_file(ghidra_summary, report_summary,
                                   std::filesystem::copy_options::overwrite_existing, copy_error);
        if (copy_error) {
            index << "- Ghidra configuration and timing summary: `" << markdown_cell(ghidra_summary.generic_string())
                  << "` (could not copy into this report: `" << markdown_cell(copy_error.message()) << "`)\n";
        } else {
            index << "- Ghidra configuration and timing summary: [`ghidra-summary.md`](ghidra-summary.md)\n";
        }
    }
    index << "- Native trace: `" << (native_trace.empty() ? "not supplied" : native_trace.string()) << "`\n\n";
    index << "> Each dossier records final evidence and captured runtime decisions. Evidence is descriptive and does not assert a root cause.\n\n";
    index << "| Entry | Discrepancy | Ghidra body | Native body | Function dossier |\n|---|---|---|---|---|\n";

    for (const auto& [entry, categories] : discrepancies) {
        const auto expected = oracle.expected_functions().find(entry);
        const Function* actual = context.function_at(entry);
        const std::span<const AddressRange> expected_ranges = expected == oracle.expected_functions().end()
                                                                   ? std::span<const AddressRange>{}
                                                                   : std::span<const AddressRange>{expected->second};
        const auto trace_events_for_entry = [&entry](const auto& trace) -> std::span<const Json> {
            const auto found = trace.find(entry);
            return found == trace.end() ? std::span<const Json>{} : std::span<const Json>{found->second};
        };
        std::vector<Json> events;
        for (const auto& event : trace_events_for_entry(native_events)) events.push_back(event);
        for (const auto& event : trace_events_for_entry(ghidra_events)) events.push_back(event);
        std::ranges::sort(events, [](const Json& left, const Json& right) {
            return left.value("runtime", std::string{}) < right.value("runtime", std::string{});
        });
        const std::string filename = "FUN_" + address_key(entry) + ".md";
        write_function_report(report_directory / "functions" / filename, entry, context, oracle, categories,
                              expected_ranges, actual, events, analyzer_names);
        const std::string expected_text = expected == oracle.expected_functions().end() ? "none"
                                                                                         : ranges_text(expected->second);
        const std::string actual_text = actual == nullptr ? "missing" : ranges_text(actual->body_ranges);
        std::string category_text;
        for (const auto& category : categories) {
            if (!category_text.empty()) category_text.append(", ");
            category_text.append(category);
        }
        index << "| `" << address_text(entry) << "` | " << markdown_cell(category_text) << " | `"
              << markdown_cell(expected_text) << "` | `" << markdown_cell(actual_text) << "` | ["
              << filename << "](functions/" << filename << ") |\n";
    }

    index << "\n## Analyzer lifecycle events\n\n";
    index << "| Runtime / analyzer / event | Count |\n|---|---:|\n";
    for (const auto& [name, count] : native_lifecycle) index << "| `native / " << markdown_cell(name) << "` | " << count << " |\n";
    for (const auto& [name, count] : ghidra_lifecycle) index << "| `ghidra / " << markdown_cell(name) << "` | " << count << " |\n";
    if (native_lifecycle.empty() && ghidra_lifecycle.empty()) index << "No analyzer lifecycle JSONL events were supplied.\n";
    index.flush();
    if (!index) {
        throw std::runtime_error("Writing the differential report index failed.");
    }
    return discrepancies.size();
}

} // namespace recode::analyzer::cli
