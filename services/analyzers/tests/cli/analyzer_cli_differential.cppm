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

/// Reads an optional textual evidence field while treating JSON null as an absent value.
/// @param object JSON object that owns the field.
/// @param key Field name written by the Ghidra probe.
/// @param fallback Text shown when the probe omitted the field or reported JSON null.
/// @return The stored string when present, otherwise the supplied fallback.
[[nodiscard]] std::string json_string_or(const Json& object, std::string_view key, std::string_view fallback) {
    if (!object.is_object()) return std::string{fallback};
    const auto field = object.find(key);
    return field != object.end() && field->is_string() ? field->get<std::string>() : std::string{fallback};
}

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

/// Compares function display names while separating case-only formatting differences from other spelling changes.
/// @param left Native function name.
/// @param right Ghidra function name.
/// @return True when both names have equal length and differ only by ASCII letter case.
[[nodiscard]] bool names_equal_ignoring_ascii_case(std::string_view left, std::string_view right) noexcept {
    if (left.size() != right.size()) {
        return false;
    }
    const auto lowercase = [](unsigned char value) {
        return value >= 'A' && value <= 'Z' ? static_cast<unsigned char>(value + ('a' - 'A')) : value;
    };
    return std::ranges::equal(left, right, [&](char left_character, char right_character) {
        return lowercase(static_cast<unsigned char>(left_character)) ==
               lowercase(static_cast<unsigned char>(right_character));
    });
}

/// Formats option booleans as readable profile values rather than integer stream output.
/// @param value Effective analyzer setting.
/// @return Lowercase JSON-style `true` or `false` text.
[[nodiscard]] std::string_view boolean_text(bool value) noexcept {
    return value ? "true" : "false";
}

/// Labels the memory-access direction captured on a native incoming edge.
/// @param access Access classification associated with one native reference.
/// @return Stable lowercase text for the differential report.
[[nodiscard]] std::string_view reference_access_label(ReferenceAccess access) noexcept {
    switch (access) {
        case ReferenceAccess::unspecified: return "unspecified";
        case ReferenceAccess::read: return "read";
        case ReferenceAccess::write: return "write";
        case ReferenceAccess::read_write: return "read_write";
    }
    return "unknown";
}

/// Renders a bounded list of incoming source edges without hiding code-unit ownership.
/// @param references JSON rows exported by either the native report adapter or the Ghidra probe.
/// @return Semicolon-separated source, edge type, origin unit, and instruction evidence.
[[nodiscard]] std::string incoming_source_summary(const Json& references) {
    if (!references.is_array() || references.empty()) return "none";
    std::string summary;
    for (const auto& reference : references) {
        if (!summary.empty()) summary.append("; ");
        const std::string address = json_string_or(reference, "from_address", "unknown");
        const std::string type = json_string_or(reference, "type", "unknown");
        const std::string source_kind = json_string_or(reference, "source_kind", "unknown");
        const std::string unit = json_string_or(reference, "origin_unit", "unknown");
        const std::string instruction = json_string_or(reference, "origin_instruction", "none");
        summary.append(address).append(" ").append(type).append("/").append(source_kind).append(" ")
            .append(unit).append(" ").append(instruction);
    }
    return summary;
}

/// Renders address-table provenance for a decoded source target.
/// @param origins JSON rows linking table cells to their pointed-to code addresses.
/// @return Semicolon-separated table, cell, index, and pointer-width facts.
[[nodiscard]] std::string address_table_origin_summary(const Json& origins) {
    if (!origins.is_array() || origins.empty()) return "none";
    std::string summary;
    for (const auto& origin : origins) {
        if (!summary.empty()) summary.append("; ");
        summary.append(json_string_or(origin, "table_start", "unknown"))
            .append(" cell=").append(json_string_or(origin, "cell", "unknown"))
            .append(" index=").append(std::to_string(origin.value("entry_index", 0U)))
            .append(" width=").append(std::to_string(origin.value("entry_size", 0U)));
    }
    return summary;
}

/// Renders the Ghidra instruction neighborhood retained around one reference source.
/// @param instructions Bounded instruction rows exported by the targeted Ghidra probe.
/// @return Ordered instruction addresses, operations, bytes, and flow types.
[[nodiscard]] std::string ghidra_instruction_neighborhood(const Json& instructions) {
    if (!instructions.is_array() || instructions.empty()) return "none";
    std::string summary;
    for (const auto& instruction : instructions) {
        if (!summary.empty()) summary.append("; ");
        summary.append(json_string_or(instruction, "instruction_start", "unknown"))
            .append(" ").append(json_string_or(instruction, "instruction", "unknown"))
            .append(" bytes=").append(json_string_or(instruction, "instruction_bytes", "unknown"))
            .append(" flow=").append(json_string_or(instruction, "instruction_flow", "unknown"));
    }
    return summary;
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

/// Counts actual native Listing instructions whose starts are covered by a function's address body.
/// @param context Final native context containing globally defined instruction records.
/// @param function Function whose body limits the oracle's `Listing.getInstructions(body, true)` query.
/// @return Number of decoded Listing instruction starts inside the function body.
/// @remarks Function::instruction_starts tracks flow evidence used to construct a body; Reference may add global
/// Listing instructions inside an existing one-byte provider body without rebuilding that function's flow evidence.
[[nodiscard]] std::size_t function_listing_instruction_count(const AnalysisContext& context, const Function& function) {
    std::size_t count{};
    const auto& instructions = context.instructions();
    for (const auto& range : function.body_ranges) {
        auto instruction = instructions.lower_bound(range.start);
        while (instruction != instructions.end() && instruction->first <= range.end) {
            ++count;
            ++instruction;
        }
    }
    return count;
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
        case ReferenceKind::parameter: return "parameter";
        case ReferenceKind::indirection: return "indirection";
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
        if (metadata.contains("call_fixup")) {
            const std::string call_fixup = metadata["call_fixup"].is_string()
                                               ? metadata["call_fixup"].get<std::string>()
                                               : std::string{"none"};
            output << "- Call fixup: `" << markdown_cell(call_fixup) << "`\n";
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
        output << "- Native Listing instructions in body: `" << function_listing_instruction_count(context, *actual)
               << "`\n";
        output << "- Function body-builder instruction starts: `" << actual->instruction_starts.size() << "`\n";
        output << "- No return: `" << (actual->no_return ? "true" : "false") << "`\n";
        const auto effective_call_fixup = context.effective_call_fixup_name(*actual);
        output << "- Call fixup: `"
               << (effective_call_fixup ? markdown_cell(*effective_call_fixup) : "none") << "`\n";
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
    std::array<std::size_t, 5> incoming_kinds{};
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
                case ReferenceKind::stack:
                case ReferenceKind::parameter: ++incoming_kinds[2]; break;
                case ReferenceKind::external: ++incoming_kinds[3]; break;
                case ReferenceKind::indirection: ++incoming_kinds[4]; break;
                case ReferenceKind::fallthrough: break;
            }
        }
    }
    output << "- Total native incoming references: `" << valid_incoming << "`\n";
    output << "- CALL references: `" << call_count << "`\n";
    output << "- JUMP references: `" << jump_count << "`\n";
    output << "- Data/scalar/stack references: `" << incoming_kinds[2] << "`\n";
    output << "- External references: `" << incoming_kinds[3] << "`\n";
    output << "- Indirection references: `" << incoming_kinds[4] << "`\n\n";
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

/// Formats bounded mapped-image bytes so terminators, NUL padding, and candidate boundaries are visible.
/// @param bytes Bytes read from the image or retained by an instruction.
/// @param maximum_bytes Maximum number of individual bytes to include.
/// @return Space-separated uppercase hexadecimal bytes with an omission count when truncated.
[[nodiscard]] std::string hex_bytes(std::span<const std::uint8_t> bytes, std::size_t maximum_bytes = 128U) {
    std::ostringstream output;
    const auto displayed = std::min(bytes.size(), maximum_bytes);
    for (std::size_t index = 0U; index < displayed; ++index) {
        if (index != 0U) output << ' ';
        output << "0x" << std::uppercase << std::hex << std::setw(2) << std::setfill('0')
               << static_cast<unsigned int>(bytes[index]);
    }
    if (displayed < bytes.size()) output << " ... (" << std::dec << bytes.size() - displayed << " bytes omitted)";
    return output.str();
}

/// Computes an inclusive end address without allowing malformed rows to wrap around the image.
/// @param start First address in the requested range.
/// @param size Number of bytes in the requested range.
/// @return Inclusive final byte, or no value for an empty or overflowing range.
[[nodiscard]] std::optional<Address> checked_end(Address start, std::uint64_t size) noexcept {
    if (size == 0U || size - 1U > std::numeric_limits<Address>::max() - start) return std::nullopt;
    return start + static_cast<Address>(size - 1U);
}

/// Writes one native data object when its range intersects a mismatch candidate.
/// @param output Markdown output receiving the row.
/// @param data Native Listing object considered for overlap.
/// @param candidate_start First byte in the union of native and Ghidra extents.
/// @param candidate_end Last byte in the union of native and Ghidra extents.
/// @return True when a row was emitted.
[[nodiscard]] bool write_overlapping_string_data(std::ostream& output, const DataObject& data,
                                                 Address candidate_start, Address candidate_end) {
    const auto data_end = checked_end(data.address, data.size);
    if (!data_end || *data_end < candidate_start || data.address > candidate_end) return false;
    output << "| " << address_text(data.address) << "-" << address_text(*data_end) << " | "
           << address_text(std::max(data.address, candidate_start)) << "-"
           << address_text(std::min(*data_end, candidate_end)) << " | " << markdown_cell(data.type) << " | "
           << (data.string_data ? "yes" : "no") << " | " << data.size << " | "
           << markdown_cell(data.value.substr(0U, std::min<std::size_t>(data.value.size(), 80U))) << " |\n";
    return true;
}

/// Correlates one Ghidra reference source with native Listing coverage and a one-instruction decode probe.
/// @param context Native analysis state containing the image, current Listing, and owning functions.
/// @param source Ghidra source address whose READ or DATA edge targets a mismatched string range.
/// @return Compact source evidence including exact native decode status and nearby Listing starts.
[[nodiscard]] Json native_reference_source_context(const AnalysisContext& context, Address source) {
    Json result{{"source", address_text(source)}, {"native_exact_instruction", nullptr},
                {"native_standalone_decode", nullptr}, {"native_function", nullptr},
                {"native_incoming_references", Json::array()}, {"native_address_table_origins", Json::array()},
                {"nearby_native_instructions", Json::array()}};
    const auto& instructions = context.instructions();
    if (const auto exact = instructions.find(source); exact != instructions.end()) {
        const auto& instruction = exact->second.instruction;
        result["native_exact_instruction"] = {
            {"length", instruction.length},
            {"text", instruction.mnemonic + " " + instruction.assembly},
            {"bytes", hex_bytes(instruction.bytes, 32U)},
        };
    } else {
        try {
            const auto decoded = context.decode(source);
            if (decoded) {
                const auto bytes = context.image().read_memory(source, decoded->length);
                result["native_standalone_decode"] = {
                    {"status", "succeeds_but_not_in_listing"},
                    {"length", decoded->length},
                    {"bytes", bytes ? hex_bytes(*bytes, 32U) : std::string{"unavailable"}},
                };
            } else {
                result["native_standalone_decode"] = {
                    {"status", "fails"},
                    {"diagnostic", decoded.error().message},
                };
            }
        } catch (const std::exception& error) {
            result["native_standalone_decode"] = {
                {"status", "throws"},
                {"diagnostic", error.what()},
            };
        } catch (...) {
            result["native_standalone_decode"] = {
                {"status", "throws"},
                {"diagnostic", "unknown decoder exception"},
            };
        }
    }
    if (const Function* owner = context.function_containing(source)) {
        result["native_function"] = {
            {"entry", address_text(owner->entry)},
            {"ranges", ranges_text(owner->body_ranges)},
        };
    }
    if (const auto* incoming = context.reference_indices_to(source)) {
        constexpr std::size_t maximum_incoming_rows = 16U;
        const auto& references = context.references();
        for (const std::size_t index : *incoming) {
            if (index >= references.size() || result["native_incoming_references"].size() >= maximum_incoming_rows) {
                continue;
            }
            const auto& reference = references[index];
            result["native_incoming_references"].push_back({
                {"from_address", address_text(reference.source)},
                {"type", reference_kind_label(reference.kind)},
                {"source_kind", reference.analysis_source ? "analysis" : "default"},
                {"access", reference_access_label(reference.access)},
            });
        }
    }
    constexpr std::size_t maximum_table_origins = 16U;
    for (const auto& table : context.address_tables()) {
        for (std::size_t index = 0U; index < table.targets.size(); ++index) {
            if (table.targets[index] != source ||
                result["native_address_table_origins"].size() >= maximum_table_origins) {
                continue;
            }
            result["native_address_table_origins"].push_back({
                {"table_start", address_text(table.address)},
                {"cell", address_text(table.address + static_cast<Address>(index * table.entry_size))},
                {"entry_index", index},
                {"entry_size", table.entry_size},
            });
        }
    }

    constexpr Address neighborhood = 32U;
    auto cursor = instructions.lower_bound(source);
    auto previous = cursor;
    while (previous != instructions.begin()) {
        --previous;
        if (source - previous->first > neighborhood) break;
        const auto& instruction = previous->second.instruction;
        result["nearby_native_instructions"].push_back({
            {"address", address_text(previous->first)},
            {"length", instruction.length},
            {"text", instruction.mnemonic + " " + instruction.assembly},
        });
    }
    for (; cursor != instructions.end() && cursor->first >= source && cursor->first - source <= neighborhood;
         ++cursor) {
        const auto& instruction = cursor->second.instruction;
        result["nearby_native_instructions"].push_back({
            {"address", address_text(cursor->first)},
            {"length", instruction.length},
            {"text", instruction.mnemonic + " " + instruction.assembly},
        });
    }
    return result;
}

/// Writes one per-address string mismatch dossier with local native, optional Ghidra phase, and Java source evidence.
/// @param path Markdown output file for the mismatch.
/// @param context Native analysis state with the final local Listing, decoded instructions, and references.
/// @param sample Address-level row retained by StringOracleIndex.
/// @param ghidra_context Optional targeted Ghidra Listing probe row for the same address.
/// @param analyzer_names Exact native analyzer set whose output is being compared.
/// @param options Effective native settings that govern both reference strings and standalone ASCII strings.
/// @throws std::runtime_error when the sample address is invalid or the file cannot be written.
void write_string_dossier(const std::filesystem::path& path, const AnalysisContext& context, const Json& sample,
                          const Json* ghidra_context, std::span<const std::string> analyzer_names,
                          const AnalysisOptions& options) {
    const auto address_field = sample.find("address");
    if (address_field == sample.end()) throw std::runtime_error("String mismatch sample has no address.");
    const auto parsed = parse_trace_address(*address_field);
    if (!parsed) throw std::runtime_error("String mismatch sample has an invalid address.");
    const Address start = *parsed;
    const Json native = sample.value("native", Json::object());
    const Json ghidra = sample.value("ghidra", Json::object());
    const auto native_length = native.value("length", 0U);
    const auto ghidra_length = ghidra.value("length", 0U);
    const auto end_address_text = [](const Json& row) {
        const auto end = row.find("end_address");
        if (end == row.end()) return std::string{"none"};
        if (end->is_string()) return end->get<std::string>();
        // Older progress snapshots encoded singleton addresses as one-element JSON arrays; accept those during replay.
        if (end->is_array() && end->size() == 1U && end->front().is_string()) {
            return end->front().get<std::string>();
        }
        return std::string{"none"};
    };
    const auto compared_size = std::max(native_length, ghidra_length);
    // A bounded window is enough to show terminators and local conflicts without expanding large string data.
    const auto displayed_size = std::min<std::uint32_t>(compared_size, 4096U);
    const auto candidate_end = checked_end(start, std::max<std::uint32_t>(displayed_size, 1U));

    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) throw std::runtime_error("Could not create string differential report '" + path.string() + "'.");
    output << "# String differential at " << address_text(start) << "\n\n";
    output << "## Mismatch\n\n";
    output << "- First native mutation attributed to: "
           << markdown_cell(sample.value("analyzer", std::string{"unknown"})) << "\n";
    output << "- Classification: " << markdown_cell(sample.value("reason", std::string{"unspecified mismatch"})) << "\n";
    output << "- Native: length " << native_length << ", type "
           << markdown_cell(native.value("data_type", std::string{"none"})) << ", end "
           << end_address_text(native)
           << ", value " << markdown_cell(native.value("value_preview", std::string{})) << "\n";
    output << "- Ghidra: length " << ghidra_length << ", type "
           << markdown_cell(ghidra.value("data_type", std::string{"none"})) << ", end "
           << end_address_text(ghidra)
           << ", value " << markdown_cell(ghidra.value("value_preview", std::string{})) << "\n\n";
    output << "> The analyzer label records the first native mutation seen by the live oracle callback. It does not claim "
              "which Ghidra analyzer created the final row. The phase snapshot below is the evidence for Ghidra's "
              "Listing state and targeted callback result.\n\n";
    if (native_length > 0U && ghidra_length > 0U &&
        native.value("value_preview", std::string{}) == ghidra.value("value_preview", std::string{}) &&
        native_length != ghidra_length) {
        output << "> Text previews match but byte extents differ. Compare the bytes, Listing conflicts, and interior "
                  "references below; this is evidence for an extent mismatch, not proof of its cause.\n\n";
    } else if (native_length == 0U || ghidra_length == 0U) {
        output << "> One runtime has no final row at this address. The local Listing and phase evidence below show "
                  "which conflict and reference facts were captured.\n\n";
    }

    output << "## Native mapped bytes and PE region\n\n";
    if (const auto region = context.image().find_memory_region(start, std::max<std::uint32_t>(displayed_size, 1U))) {
        output << "- Region: " << markdown_cell(region->name) << " at " << address_text(region->start)
               << ", size " << region->size << ", readable=" << region->readable << ", writable=" << region->writable
               << ", executable=" << region->executable << ", initialized=" << region->initialized << "\n";
    } else {
        output << "- The complete compared range is not mapped in one native image region.\n";
    }
    if (displayed_size > 0U) {
        if (const auto bytes = context.image().read_memory(start, displayed_size)) {
            output << "- Bytes (first 128): " << hex_bytes(*bytes) << "\n";
        } else {
            output << "- Bytes unavailable: " << markdown_cell(bytes.error().message) << "\n";
        }
    }
    if (compared_size > displayed_size) output << "- " << compared_size - displayed_size << " trailing bytes omitted.\n";
    output << "\n";

    output << "## Native Listing data intersecting the compared range\n\n";
    output << "| Object range | Exact overlap | Type | String | Length | Value preview |\n|---|---|---|---:|---:|---|\n";
    bool found_data{};
    if (candidate_end) {
        const auto& data = context.data();
        auto iterator = data.lower_bound(start);
        if (iterator != data.begin()) --iterator;
        for (; iterator != data.end() && iterator->first <= *candidate_end; ++iterator) {
            found_data = write_overlapping_string_data(output, iterator->second, start, *candidate_end) || found_data;
            // Virtual string fields describe this owner, not separate top-level Listing units or a global scan.
            for (const auto& field : context.string_components_of(iterator->first)) {
                found_data = write_overlapping_string_data(output, field, start, *candidate_end) || found_data;
            }
        }
    }
    if (!found_data) output << "| No intersecting native data object. | | | | | |\n";
    output << "\n";

    output << "## Native decoded instructions near the candidate\n\n";
    output << "| Address | Length | Overlap | Mnemonic / assembly | Bytes |\n|---|---:|---:|---|---|\n";
    const auto& instructions = context.instructions();
    auto instruction = instructions.lower_bound(start);
    // X86 instructions are at most 15 bytes; three preceding and three following rows make boundaries readable.
    for (std::size_t preceding = 0U; preceding < 3U && instruction != instructions.begin(); ++preceding) --instruction;
    const Address instruction_limit = candidate_end && *candidate_end <= std::numeric_limits<Address>::max() - 45U
                                         ? *candidate_end + 45U
                                         : std::numeric_limits<Address>::max();
    std::size_t instruction_count{};
    for (; instruction != instructions.end() && instruction->first <= instruction_limit; ++instruction) {
        const auto& decoded = instruction->second.instruction;
        const auto decoded_end = checked_end(instruction->first, decoded.length);
        const bool overlaps = decoded_end && *decoded_end >= start && (!candidate_end || instruction->first <= *candidate_end);
        output << "| " << address_text(instruction->first) << " | " << decoded.length << " | "
               << (overlaps ? "yes" : "no") << " | " << markdown_cell(decoded.mnemonic + " " + decoded.assembly)
               << " | " << hex_bytes(decoded.bytes, 32U) << " |\n";
        if (++instruction_count >= 24U) {
            output << "\nInstruction context capped at 24 rows.\n";
            break;
        }
    }
    if (instruction_count == 0U) output << "| No decoded native instruction near the candidate. | | | | |\n";
    output << "\n";

    output << "## Native references targeting the compared bytes\n\n";
    output << "The reference kind and access direction are separate facts. A read/data reference does not imply that "
              "the separate Data Reference analyzer ran.\n\n";
    output << "| Target | Offset | Source | Kind | Access | Operand | Source instruction |\n|---|---:|---|---|---|---:|---|\n";
    std::set<std::size_t> reference_indices;
    if (candidate_end) {
        for (Address target = start; target <= *candidate_end; ++target) {
            if (const auto* indices = context.reference_indices_to(target)) {
                reference_indices.insert(indices->begin(), indices->end());
            }
            if (target == std::numeric_limits<Address>::max()) break;
        }
    }
    if (reference_indices.empty()) {
        output << "| No native references target these bytes. | | | | | | |\n";
    } else {
        constexpr std::size_t maximum_reference_rows = 256U;
        std::size_t displayed_references{};
        for (const std::size_t index : reference_indices) {
            if (index >= context.references().size() || displayed_references >= maximum_reference_rows) continue;
            const auto& reference = context.references()[index];
            std::string source_text{"no decoded source instruction"};
            if (const auto source = instructions.find(reference.source); source != instructions.end()) {
                source_text = source->second.instruction.mnemonic + " " + source->second.instruction.assembly;
            }
            const auto access = [&reference]() -> std::string_view {
                switch (reference.access) {
                    case ReferenceAccess::unspecified: return "unspecified";
                    case ReferenceAccess::read: return "read";
                    case ReferenceAccess::write: return "write";
                    case ReferenceAccess::read_write: return "read_write";
                }
                return "unknown";
            }();
            output << "| " << address_text(reference.target) << " | +0x" << std::uppercase << std::hex
                   << reference.target - start << std::dec << " | " << address_text(reference.source) << " | "
                   << reference_kind_label(reference.kind) << (reference.analysis_source ? " (analysis)" : " (default)")
                   << " | " << access << " | "
                   << (reference.operand_index ? std::to_string(*reference.operand_index) : "none") << " | "
                   << markdown_cell(source_text) << " |\n";
            ++displayed_references;
        }
        if (reference_indices.size() > maximum_reference_rows) {
            output << "\nReference context capped at " << maximum_reference_rows << " of " << reference_indices.size()
                   << " rows.\n";
        }
    }
    output << "\n";

    output << "## Native function ownership\n\n";
    if (const Function* owner = context.function_containing(start)) {
        output << "- Function: " << address_text(owner->entry) << " (" << markdown_cell(owner->name) << ")\n";
        output << "- Body: " << ranges_text(owner->body_ranges) << "\n\n";
    } else {
        output << "No native function owns the mismatch start.\n\n";
    }

    output << "## Native Create Address Tables provenance\n\n";
    const Json table_sources = sample.value("native_address_table_sources", Json::array());
    if (table_sources.empty()) {
        output << "No accepted native table cell directly targets this string start. Ordinary instruction references "
                  "and Ghidra-only table sources remain possible.\n\n";
    } else {
        output << "| Table | Cell | Entry index | Width | Relative | Relocation-backed | Split |\n|---|---|---:|---:|---:|---:|---:|\n";
        for (const auto& source : table_sources) {
            output << "| " << source.value("table_start", std::string{"unknown"}) << " | "
                   << source.value("source_address", std::string{"unknown"}) << " | "
                   << source.value("table_entry_index", 0U) << " | " << source.value("entry_size", 0U) << " | "
                   << source.value("relative", false) << " | " << source.value("relocation_backed", false) << " | "
                   << source.value("split", false) << " |\n";
        }
        output << "\n";
    }

    output << "## Ghidra phase snapshot\n\n";
    if (ghidra_context == nullptr) {
        output << "No targeted Ghidra Listing probe was supplied. The final string inventory alone cannot identify "
                  "the code unit or reference that allowed or blocked a candidate.\n\n";
    } else {
        output << "- Probe kind: " << markdown_cell(ghidra_context->value("kind", std::string{"unknown"})) << "\n";
        for (const auto field : {"prerequisite_analyzers", "listing_after_import_before_analysis",
                                 "references_after_import_before_analysis",
                                 "listing_before_ascii_callback", "data_before_ascii_callback",
                                 "listing_after_ascii_callback", "listing_after_replay_callback",
                                 "targeted_ascii_callback",
                                 "replay_ascii_callback_after_clearing_existing_string"}) {
            if (ghidra_context->contains(field)) {
                output << "- " << field << ": " << markdown_cell((*ghidra_context)[field].dump()) << "\n";
            }
        }
        if (ghidra_context->contains("incoming_references") && (*ghidra_context)["incoming_references"].is_array()) {
            output << "\n| Ghidra source | Target | Type | Source kind | Native decoded source | Native edge exists |\n"
                      "|---|---|---|---|---|---:|\n";
            for (const auto& reference : (*ghidra_context)["incoming_references"]) {
                const std::string source_text = reference.value("source", std::string{"unknown"});
                const std::string target_text = reference.value("target", std::string{"unknown"});
                const auto source = parse_trace_address(Json(source_text));
                const auto target = parse_trace_address(Json(target_text));
                std::string native_source{"no instruction at exact source"};
                if (source) {
                    if (const auto decoded = instructions.find(*source); decoded != instructions.end()) {
                        native_source = decoded->second.instruction.mnemonic + " " +
                                        decoded->second.instruction.assembly;
                    }
                }
                bool native_edge_exists{};
                if (source && target) {
                    if (const auto* indices = context.reference_indices_to(*target)) {
                        for (const std::size_t index : *indices) {
                            if (index < context.references().size() &&
                                context.references()[index].source == *source) {
                                native_edge_exists = true;
                                break;
                            }
                        }
                    }
                }
                output << "| " << source_text << " | " << target_text << " | "
                       << reference.value("type", std::string{"unknown"}) << " | "
                       << reference.value("source_kind", std::string{"unknown"}) << " | "
                       << markdown_cell(native_source) << " | " << (native_edge_exists ? "yes" : "no") << " |\n";
            }
            output << "\n### Incoming references to nearby Ghidra instructions\n\n"
                      "A memory-read source can sit several fall-through instructions after the code seed. This bounded "
                      "view checks references to each nearby instruction and correlates those starts with native "
                      "Listing coverage and accepted CTA targets.\n\n"
                      "| Nearby instruction | Ghidra incoming source | Type | Source kind | Native instruction/decode | "
                      "Native incoming refs | Native CTA table origins | Native function owner |\n"
                      "|---|---|---|---|---|---|---|---|\n";
            std::set<Address> reported_neighbor_starts;
            for (const auto& reference : (*ghidra_context)["incoming_references"]) {
                const Json source_context = reference.value("source_context", Json::object());
                const Json nearby_contexts =
                    source_context.value("incoming_references_to_nearby_instructions", Json::array());
                if (!nearby_contexts.is_array()) continue;
                for (const auto& nearby : nearby_contexts) {
                    const std::string start_text = nearby.value("instruction_start", std::string{});
                    const auto nearby_start = parse_trace_address(Json(start_text));
                    if (!nearby_start || !reported_neighbor_starts.insert(*nearby_start).second) continue;

                    // Querying the corresponding native start tests whether Ghidra's local instruction context had
                    // the same Listing owner, incoming seed, or accepted address-table origin in this run.
                    const Json native_context = native_reference_source_context(context, *nearby_start);
                    const Json native_exact = native_context.value("native_exact_instruction", Json{});
                    const Json native_decode = native_context.value("native_standalone_decode", Json{});
                    std::string native_instruction = "not listed";
                    if (native_exact.is_object()) {
                        native_instruction = native_exact.value("text", std::string{"instruction"}) + " bytes=" +
                                             native_exact.value("bytes", std::string{"unavailable"});
                    } else if (native_decode.is_object()) {
                        native_instruction = native_decode.value("status", std::string{"decode unavailable"});
                        if (native_decode.contains("length")) {
                            native_instruction += " length=" +
                                                  std::to_string(native_decode.value("length", 0U));
                        }
                        if (native_decode.contains("bytes")) {
                            native_instruction += " bytes=" + native_decode.value("bytes", std::string{});
                        }
                        if (native_decode.contains("diagnostic")) {
                            native_instruction += " reason=" + native_decode.value("diagnostic", std::string{});
                        }
                    }
                    const std::string native_incoming = incoming_source_summary(
                        native_context.value("native_incoming_references", Json::array()));
                    const std::string native_table_origins = address_table_origin_summary(
                        native_context.value("native_address_table_origins", Json::array()));
                    const Json native_owner = native_context.value("native_function", Json{});
                    const std::string native_owner_text =
                        native_owner.is_object() ? native_owner.value("entry", std::string{"unknown"}) + " " +
                                                       native_owner.value("ranges", std::string{})
                                                 : std::string{"none"};
                    const Json ghidra_incoming = nearby.value("incoming_references", Json::array());
                    const std::string nearby_instruction =
                        nearby.value("instruction", std::string{"unknown"}) + " [" + start_text + "-" +
                        nearby.value("instruction_end", std::string{"unknown"}) + "]";
                    if (ghidra_incoming.empty()) {
                        output << "| " << markdown_cell(nearby_instruction)
                               << " | none | | | " << markdown_cell(native_instruction) << " | "
                               << markdown_cell(native_incoming) << " | " << markdown_cell(native_table_origins)
                               << " | " << markdown_cell(native_owner_text) << " |\n";
                    } else {
                        for (const auto& incoming : ghidra_incoming) {
                            output << "| " << markdown_cell(nearby_instruction) << " | "
                                   << incoming.value("from_address", std::string{"unknown"}) << " | "
                                   << incoming.value("type", std::string{"unknown"}) << " | "
                                   << incoming.value("source_kind", std::string{"unknown"}) << " | "
                                   << markdown_cell(native_instruction) << " | " << markdown_cell(native_incoming)
                                   << " | " << markdown_cell(native_table_origins) << " | "
                                   << markdown_cell(native_owner_text) << " |\n";
                        }
                    }
                }
            }
            output << "\n### How Ghidra reached each reference source\n\n"
                      "This table distinguishes an instruction missing from the native Listing from bytes that also fail "
                      "a standalone native decode. Incoming edges show why Ghidra may have reached that code unit; "
                      "native table origins and references show whether the same seed existed natively.\n\n"
                      "| Source | Ghidra code unit | Ghidra instruction | Ghidra neighbors | Ghidra function | "
                      "Ghidra incoming edges | "
                      "Native exact Listing instruction | Native standalone decode | Native incoming edges | "
                      "Native CTA table origins | Nearby native starts | Native function owner |\n"
                      "|---|---|---|---|---|---|---|---|---|---|---|---|\n";
            std::set<Address> reported_sources;
            for (const auto& reference : (*ghidra_context)["incoming_references"]) {
                const auto source = parse_trace_address(Json(reference.value("source", std::string{})));
                if (!source || !reported_sources.insert(*source).second) continue;
                const Json ghidra_source = reference.value("source_context", Json::object());
                const Json native_source = native_reference_source_context(context, *source);
                const std::string ghidra_listing = json_string_or(ghidra_source, "listing_unit", "none") + " " +
                                                   json_string_or(ghidra_source, "listing_start", "none") + "-" +
                                                   json_string_or(ghidra_source, "listing_end", "none");
                const std::string ghidra_instruction = json_string_or(ghidra_source, "instruction", "none") + " [" +
                                                       json_string_or(ghidra_source, "instruction_start", "none") +
                                                       "-" +
                                                       json_string_or(ghidra_source, "instruction_end", "none") +
                                                       "] bytes=" +
                                                       json_string_or(ghidra_source, "instruction_bytes", "none") +
                                                       " flow=" +
                                                       json_string_or(ghidra_source, "instruction_flow", "none");
                const std::string ghidra_neighborhood = ghidra_instruction_neighborhood(
                    ghidra_source.value("nearby_instructions", Json::array()));
                const Json ghidra_function_row = ghidra_source.value("function_entry", Json{});
                const std::string ghidra_function =
                    ghidra_function_row.is_string()
                        ? ghidra_function_row.get<std::string>() + " " +
                              json_string_or(ghidra_source, "function_name", "")
                        : std::string{"none"};
                const std::string ghidra_incoming = incoming_source_summary(
                    ghidra_source.value("incoming_references_to_source", Json::array()));
                const Json exact = native_source.value("native_exact_instruction", Json{});
                const std::string native_exact =
                    exact.is_object() ? exact.value("text", std::string{"decoded"}) + " bytes=" +
                                            exact.value("bytes", std::string{"unavailable"})
                                      : std::string{"none"};
                const Json standalone = native_source.value("native_standalone_decode", Json{});
                std::string native_decode = "not attempted";
                if (standalone.is_object()) {
                    native_decode = standalone.value("status", std::string{"unknown"});
                    if (standalone.contains("length")) {
                        native_decode += " length=" + std::to_string(standalone.value("length", 0U));
                    }
                    if (standalone.contains("bytes")) {
                        native_decode += " bytes=" + standalone.value("bytes", std::string{});
                    }
                    if (standalone.contains("diagnostic")) {
                        native_decode += " reason=" + standalone.value("diagnostic", std::string{});
                    }
                }
                std::string nearby;
                if (native_source.contains("nearby_native_instructions") &&
                    native_source["nearby_native_instructions"].is_array()) {
                    for (const auto& instruction : native_source["nearby_native_instructions"]) {
                        if (!nearby.empty()) nearby.append("; ");
                        nearby.append(instruction.value("address", std::string{"unknown"}));
                        nearby.push_back(' ');
                        nearby.append(instruction.value("text", std::string{"unknown"}));
                    }
                }
                const Json owner = native_source.value("native_function", Json{});
                const std::string native_owner =
                    owner.is_object() ? owner.value("entry", std::string{"unknown"}) + " " +
                                            owner.value("ranges", std::string{})
                                      : std::string{"none"};
                const std::string native_incoming =
                    incoming_source_summary(native_source.value("native_incoming_references", Json::array()));
                const std::string native_table_origins = address_table_origin_summary(
                    native_source.value("native_address_table_origins", Json::array()));
                output << "| " << address_text(*source) << " | " << markdown_cell(ghidra_listing) << " | "
                       << markdown_cell(ghidra_instruction) << " | " << markdown_cell(ghidra_neighborhood) << " | "
                       << markdown_cell(ghidra_function) << " | " << markdown_cell(ghidra_incoming) << " | "
                       << markdown_cell(native_exact) << " | "
                       << markdown_cell(native_decode) << " | " << markdown_cell(native_incoming) << " | "
                       << markdown_cell(native_table_origins) << " | "
                       << markdown_cell(nearby.empty() ? "none within +/- 32 bytes" : nearby) << " | "
                       << markdown_cell(native_owner) << " |\n";
            }
        }
        if (ghidra_context->contains("range_listing") && (*ghidra_context)["range_listing"].is_array()) {
            output << "\n| Address | Byte | Code unit | Unit range | Defined | Datatype |\n|---|---|---|---|---:|---|\n";
            for (const auto& unit : (*ghidra_context)["range_listing"]) {
                output << "| " << unit.value("address", std::string{"unknown"}) << " | "
                       << unit.value("byte", std::string{"unknown"}) << " | "
                       << markdown_cell(unit.value("unit", std::string{"unknown"})) << " | "
                       << unit.value("unit_start", std::string{"unknown"}) << "-"
                       << unit.value("unit_end", std::string{"unknown"}) << " | "
                       << unit.value("defined", false) << " | "
                       << markdown_cell(unit.value("datatype", std::string{"unknown"})) << " |\n";
            }
        }
        const Json listing_unit_context =
            ghidra_context->value("listing_unit_context_before_ascii_callback", Json::object());
        if (listing_unit_context.is_object() && !listing_unit_context.empty()) {
            output << "\n### Ghidra owner of the candidate address before ASCII callback\n\n"
                   << "- Code unit: " << markdown_cell(listing_unit_context.value("unit", std::string{"none"}))
                   << " " << listing_unit_context.value("unit_start", std::string{"none"}) << "-"
                   << listing_unit_context.value("unit_end", std::string{"none"}) << "\n";
            if (listing_unit_context.contains("instruction") &&
                listing_unit_context["instruction"].is_string()) {
                output << "- Instruction: "
                       << markdown_cell(listing_unit_context.value("instruction", std::string{"unknown"}))
                       << " [" << listing_unit_context.value("instruction_start", std::string{"unknown"}) << "-"
                       << listing_unit_context.value("instruction_end", std::string{"unknown"}) << "] bytes=`"
                       << markdown_cell(listing_unit_context.value("instruction_bytes", std::string{"unknown"}))
                       << "` flow=`"
                       << markdown_cell(listing_unit_context.value("instruction_flow", std::string{"unknown"}))
                       << "`\n";
            }
            if (listing_unit_context.contains("function_entry") &&
                listing_unit_context["function_entry"].is_string()) {
                output << "- Containing function: "
                       << listing_unit_context.value("function_entry", std::string{"unknown"}) << " `"
                       << markdown_cell(listing_unit_context.value("function_name", std::string{"unknown"}))
                       << "`; body ranges=`"
                       << markdown_cell(listing_unit_context.value("function_body_ranges", Json::array()).dump())
                       << "`\n";
            } else {
                output << "- Containing function: none\n";
            }
            const Json unit_references = listing_unit_context.value("incoming_references_to_instruction", Json::array());
            // An ASCII row is data, so only instruction owners have a meaningful incoming-code-edge section here.
            if (listing_unit_context.contains("instruction") && listing_unit_context["instruction"].is_string()) {
                output << "\nIncoming references to any byte in the owning instruction:\n\n"
                       << "| Source | Target | Offset | Type | Source kind | Ghidra source instruction | Ghidra function | "
                          "Native source instruction | Native edge exists | Native function |\n"
                       << "|---|---|---:|---|---|---|---|---|---:|---|\n";
                if (unit_references.is_array() && !unit_references.empty()) {
                    for (const auto& reference : unit_references) {
                    const Json source_context = reference.value("source_context", Json::object());
                    const std::string source_instruction =
                        json_string_or(source_context, "instruction", "no instruction at exact source") + " [" +
                        json_string_or(source_context, "instruction_start", "unknown") + "-" +
                        json_string_or(source_context, "instruction_end", "unknown") + "] bytes=" +
                        json_string_or(source_context, "instruction_bytes", "unknown");
                    const Json source_function_entry = source_context.value("function_entry", Json{});
                    const std::string source_function =
                        source_function_entry.is_string()
                            ? source_function_entry.get<std::string>() + " " +
                                  json_string_or(source_context, "function_name", "")
                            : std::string{"none"};
                    const auto source = parse_trace_address(Json(reference.value("source", std::string{})));
                    const auto target = parse_trace_address(Json(reference.value("target", std::string{})));
                    std::string native_source_instruction{"no instruction at exact source"};
                    if (source) {
                        if (const auto decoded = instructions.find(*source); decoded != instructions.end()) {
                            native_source_instruction = decoded->second.instruction.mnemonic + " " +
                                                        decoded->second.instruction.assembly;
                        }
                    }
                    bool native_edge_exists{};
                    if (source && target) {
                        if (const auto* indices = context.reference_indices_to(*target)) {
                            native_edge_exists = std::ranges::any_of(*indices, [&](std::size_t index) {
                                return index < context.references().size() &&
                                       context.references()[index].source == *source;
                            });
                        }
                    }
                    const Function* native_function = source ? context.function_containing(*source) : nullptr;
                    const std::string native_function_text =
                        native_function == nullptr
                            ? std::string{"none"}
                            : address_text(native_function->entry) + " " + native_function->name;
                    output << "| " << reference.value("source", std::string{"unknown"}) << " | "
                           << reference.value("target", std::string{"unknown"}) << " | "
                           << reference.value("target_offset", std::string{"+0x0"}) << " | "
                           << reference.value("type", std::string{"unknown"}) << " | "
                           << reference.value("source_kind", std::string{"unknown"}) << " | "
                           << markdown_cell(source_instruction) << " | " << markdown_cell(source_function) << " | "
                           << markdown_cell(native_source_instruction) << " | "
                           << (native_edge_exists ? "yes" : "no") << " | "
                           << markdown_cell(native_function_text) << " |\n";
                    }
                } else {
                    output << "| No explicit reference into this instruction was recorded. | | | | | | | | | |\n";
                }
                if (listing_unit_context.value("incoming_reference_count_truncated", false)) {
                    output << "\nIncoming instruction references are capped at 16 rows.\n";
                }
                const Json nearby_instructions = listing_unit_context.value("nearby_instructions", Json::array());
                if (nearby_instructions.is_array() && !nearby_instructions.empty()) {
                    output << "\nNearby Ghidra instructions in Listing order:\n\n"
                           << "| Address | Instruction range | Flow | Bytes | Instruction |\n"
                           << "|---|---|---|---|---|\n";
                    for (const auto& instruction : nearby_instructions) {
                        output << "| " << instruction.value("instruction_start", std::string{"unknown"}) << " | "
                               << instruction.value("instruction_start", std::string{"unknown"}) << "-"
                               << instruction.value("instruction_end", std::string{"unknown"}) << " | "
                               << markdown_cell(instruction.value("instruction_flow", std::string{"unknown"}))
                               << " | `"
                               << markdown_cell(instruction.value("instruction_bytes", std::string{"unknown"}))
                               << "` | "
                               << markdown_cell(instruction.value("instruction", std::string{"unknown"})) << " |\n";
                    }
                }
                const Json nearby_references = listing_unit_context.value(
                    "incoming_references_to_nearby_instructions", Json::array());
                if (nearby_references.is_array() && !nearby_references.empty()) {
                    output << "\nIncoming references to the bounded nearby instruction chain:\n\n"
                           << "The chain includes up to 24 preceding Listing instructions. This exposes an explicit seed "
                              "that may precede a fall-through run containing the candidate bytes.\n\n"
                           << "| Ghidra instruction | Ghidra source → target | Type / source kind | Native source decode | "
                              "Native edge exists | Native CTA origins | Native function owner |\n"
                           << "|---|---|---|---|---:|---|---|\n";
                    bool found_nearby_edge{};
                    for (const auto& nearby : nearby_references) {
                        const Json edges = nearby.value("incoming_references", Json::array());
                        if (!edges.is_array() || edges.empty()) continue;
                        const std::string instruction_start = nearby.value("instruction_start", std::string{"unknown"});
                        for (const auto& edge : edges) {
                            found_nearby_edge = true;
                            const Json source_value = edge.value("from_address", Json{});
                            const Json target_value = edge.value("target_address", Json{});
                            const auto source = parse_trace_address(source_value);
                            const auto target = parse_trace_address(target_value);
                            std::string native_source_instruction{"no exact native instruction"};
                            if (source) {
                                if (const auto exact = instructions.find(*source); exact != instructions.end()) {
                                    native_source_instruction = exact->second.instruction.mnemonic + " " +
                                                                exact->second.instruction.assembly + " bytes=" +
                                                                hex_bytes(exact->second.instruction.bytes, 32U);
                                } else {
                                    const Json native_source = native_reference_source_context(context, *source);
                                    const Json decode = native_source.value("native_standalone_decode", Json{});
                                    if (decode.is_object()) {
                                        native_source_instruction = decode.value("status", std::string{"decode unavailable"});
                                        if (decode.contains("bytes")) {
                                            native_source_instruction += " bytes=" + decode.value("bytes", std::string{});
                                        }
                                    }
                                }
                            }
                            bool native_edge_exists{};
                            if (source && target) {
                                if (const auto* incoming = context.reference_indices_to(*target)) {
                                    const auto& native_references = context.references();
                                    native_edge_exists = std::ranges::any_of(*incoming, [&](std::size_t index) {
                                        return index < native_references.size() &&
                                               native_references[index].source == *source;
                                    });
                                }
                            }
                            Json native_target_context = target
                                                             ? native_reference_source_context(context, *target)
                                                             : Json::object();
                            const std::string table_origins = address_table_origin_summary(
                                native_target_context.value("native_address_table_origins", Json::array()));
                            const Json native_owner = source ? native_target_context.value("native_function", Json{})
                                                             : Json{};
                            const std::string owner_text = native_owner.is_object()
                                                              ? native_owner.value("entry", std::string{"unknown"}) +
                                                                    " " + native_owner.value("ranges", std::string{})
                                                              : std::string{"none"};
                            output << "| " << instruction_start << " `"
                                   << markdown_cell(nearby.value("instruction", std::string{"unknown"})) << "` | "
                                   << edge.value("from_address", std::string{"unknown"}) << " → "
                                   << edge.value("target_address", std::string{"unknown"}) << " | "
                                   << markdown_cell(edge.value("type", std::string{"unknown"}) + "/" +
                                                    edge.value("source_kind", std::string{"unknown"})) << " | "
                                   << markdown_cell(native_source_instruction) << " | "
                                   << (native_edge_exists ? "yes" : "no") << " | " << markdown_cell(table_origins)
                                   << " | " << markdown_cell(owner_text) << " |\n";
                        }
                        if (nearby.value("incoming_reference_count_truncated", false)) {
                            output << "\nIncoming references for " << instruction_start
                                   << " were capped at eight rows.\n\n";
                        }
                    }
                    if (!found_nearby_edge) {
                        output << "| No incoming references were recorded in the bounded nearby instruction chain. | | "
                                  "| | | | |\n";
                    }
                }
            } else {
                output << "\nThe owning Listing unit is data, not an instruction; candidate-address references are "
                          "listed above.\n";
            }
            output << "\n";
        }
        output << "\n> The targeted ASCII callback ran after the listed Ghidra prerequisite analyzers in a disposable project. "
                  "It records the real Listing and references at that point, but does not alter the saved oracle.\n\n";
    }

    output << "## Ghidra Java decision path\n\n";
    const bool reference_enabled = std::ranges::find(analyzer_names, "Reference") != analyzer_names.end();
    const bool ascii_enabled = std::ranges::find(analyzer_names, "ASCII Strings") != analyzer_names.end();
    if (reference_enabled) {
        output << "### Reference analyzer\n\n"
                  "Source: `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java`. "
                  "`addedCore()` processes references that already exist in its callback address set. For ASCII targets, "
                  "`checkForAscii()` asks `desiredDataMemoryContainsReference()` about the candidate byte range before "
                  "checking instruction validity or creating a string. That helper starts at `target + 1` and tests "
                  "whether a stored reference destination lies before the candidate end. When an interior destination "
                  "exists and the candidate is longer than four bytes, Reference treats it as recognized and skips "
                  "string creation. This is an ordinary reference-manager query: `READ`/`DATA` are reference types, "
                  "and neither label means the separate `Data Reference` analyzer ran.\n\n";
        output << "Effective native Reference settings: ASCII string references `"
               << boolean_text(options.reference_ascii_strings) << "`, minimum visible length `"
               << options.reference_minimum_string_length << "`, align strings `"
               << boolean_text(options.reference_align_strings) << "`.\n\n";
    } else {
        output << "Reference was not enabled for this native run; its Java path is not applied to this mismatch.\n\n";
    }
    if (ascii_enabled) {
        output << "### ASCII Strings analyzer\n\n"
                  "Source: `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/StringsAnalyzer.java`. "
                  "`createStringIfValid()` scores the `FoundString`, checks its data range with "
                  "`DataUtilities.isUndefinedRange()`, applies the existing-substring and middle-reference options, "
                  "then creates the string. With null termination enabled, `getStringPadLength()` may extend the "
                  "reported byte extent across zero bytes; `getValidPadLength()` accepts only undefined data units. "
                  "The existing Reference string at the same start can therefore prevent a later padded ASCII result "
                  "if the earlier Reference decision differs.\n\n";
        output << "Effective native ASCII Strings settings: enabled `" << boolean_text(options.ascii_strings)
               << "`, minimum length `"
               << options.ascii_minimum_length << "`, start alignment `" << options.ascii_alignment
               << "`, end alignment `" << options.ascii_end_alignment << "`, null termination `"
               << boolean_text(options.ascii_require_null_termination) << "`, middle references allowed `"
               << boolean_text(options.ascii_allow_middle_references) << "`, existing substring replacement `"
               << boolean_text(options.ascii_allow_existing_substrings) << "`, accessible-memory-only `"
               << boolean_text(options.ascii_search_accessible_memory) << "`.\n\n";
    } else {
        output << "ASCII Strings was not enabled for this native run; its Java path is not applied to this mismatch.\n\n";
    }

    output << "## Ghidra StringSearcher comparison\n\n"
              "The candidate scanner is `StringSearcher.java` plus `AbstractStringSearcher.java`, "
              "`MultiByteCharMatcher.java`, and `MinLengthCharSequenceMatcher.java`. For this Windows x64 program, "
              "the Java constructor always scans UTF-8/ASCII and includes UTF-16 because the program wide-char size is "
              "two bytes; with start alignment one it creates UTF-16 matchers for both byte offsets. The matchers reset "
              "at each loaded-and-initialized address range, accept printable ASCII plus tab/LF/CR, and measure the "
              "minimum using visible characters without counting the NUL terminator. The native scanner uses the same "
              "character set, visible-length rule, termination option, and initialized PE ranges; its UTF-16 loop "
              "slides by one byte when a code unit is invalid and advances by two bytes through an accepted run.\n\n"
              "Both implementations then apply Listing/model gates after candidate discovery. `StringsAnalyzer.java` "
              "calls `createStringIfValid()`, where `DataUtilities.isUndefinedRange()` can reject a candidate because "
              "Ghidra already owns any byte as an instruction or defined data. A byte-valid candidate rejected by this "
              "gate is a Listing-coverage mismatch, not evidence that Java's character scanner rejected the text.\n\n";

    output << "## Evidence-based reading\n\n";
    if (ghidra_context != nullptr && ghidra_context->contains("incoming_references") &&
        (*ghidra_context)["incoming_references"].is_array()) {
        std::size_t ghidra_interior_reads{};
        std::size_t native_missing_interior_reads{};
        std::size_t imported_interior_reads{};
        const auto candidate_last = checked_end(start, std::max<std::uint32_t>(compared_size, 1U));
        for (const auto& reference : (*ghidra_context)["incoming_references"]) {
            const auto target = parse_trace_address(Json(reference.value("target", std::string{})));
            if (!target || *target <= start || (candidate_last && *target > *candidate_last) ||
                reference.value("type", std::string{}) != "READ") {
                continue;
            }
            ++ghidra_interior_reads;
            const auto source = parse_trace_address(Json(reference.value("source", std::string{})));
            bool exact_native_edge{};
            if (source) {
                if (const auto* indices = context.reference_indices_to(*target)) {
                    exact_native_edge = std::ranges::any_of(*indices, [&](std::size_t index) {
                        return index < context.references().size() && context.references()[index].source == *source;
                    });
                }
            }
            native_missing_interior_reads += exact_native_edge ? 0U : 1U;
        }
        if (ghidra_context->contains("references_after_import_before_analysis") &&
            (*ghidra_context)["references_after_import_before_analysis"].is_array()) {
            for (const auto& reference : (*ghidra_context)["references_after_import_before_analysis"]) {
                const auto target = parse_trace_address(Json(reference.value("target", std::string{})));
                if (target && *target > start && (!candidate_last || *target <= *candidate_last) &&
                    reference.value("type", std::string{}) == "READ") {
                    ++imported_interior_reads;
                }
            }
            output << "The import snapshot had " << imported_interior_reads
                   << " interior `READ` reference(s); the prerequisite-phase snapshot had " << ghidra_interior_reads
                   << ". This shows which edges were already available before CTA/Reference ran, though it does not "
                      "timestamp individual Reference decisions. Of the final edges, "
                   << native_missing_interior_reads
                   << " have no exact native source-to-target edge. See the reference/source tables above.\n\n";
        } else {
            output << "The Ghidra probe recorded " << ghidra_interior_reads
                   << " interior `READ` reference(s) in the compared string range after its prerequisite phase; "
                   << native_missing_interior_reads
                   << " have no exact native source-to-target edge. See the reference table above for source "
                      "instruction coverage. A missing native edge is an observed input-state gap for Reference's "
                      "Java pre-check; it is not evidence about the separate Data Reference analyzer.\n\n";
        }
    } else {
        output << "No Ghidra incoming-reference rows were supplied for this candidate, so the report cannot attribute "
                  "a reference-based acceptance or rejection. Compare the Listing and byte evidence above.\n\n";
    }
    if (ghidra_context != nullptr) {
        const Json before_listing = ghidra_context->value("listing_before_ascii_callback", Json::object());
        const Json import_listing =
            ghidra_context->value("listing_after_import_before_analysis", Json::object());
        const std::string code_unit = json_string_or(before_listing, "unit", "none");
        if (code_unit.find("InstructionDB") != std::string::npos) {
            output << "Ghidra's Listing already owns this candidate byte as an instruction before the targeted ASCII "
                      "callback: `"
                   << json_string_or(before_listing, "instruction_start", "unknown") << "-"
                   << json_string_or(before_listing, "instruction_end", "unknown") << " `"
                   << markdown_cell(json_string_or(before_listing, "instruction", "instruction text unavailable"))
                   << "` (`"
                   << markdown_cell(json_string_or(before_listing, "instruction_bytes", "bytes unavailable"))
                   << "`). Java's undefined-range gate rejects creation even if the byte sequence passes "
                      "`AsciiCharSetRecognizer`; this directly explains why native-only text over the same range can "
                      "differ when native has no overlapping instruction in its Listing.\n\n";
        } else if (const Json before_data = ghidra_context->value("data_before_ascii_callback", Json::object());
                   before_data.is_object() && before_data.contains("length") && before_data["length"].is_number() &&
                   before_data["length"].get<std::uint64_t>() > 0U &&
                   json_string_or(before_data, "datatype", "") == "string") {
            const bool imported_string = json_string_or(import_listing, "datatype", "") == "string" &&
                                         import_listing.value("defined", false);
            const Json replay = ghidra_context->value(
                "replay_ascii_callback_after_clearing_existing_string", Json{});
            const bool replay_created_string =
                replay.is_object() && replay.contains("data_length") && replay["data_length"].is_number() &&
                replay.value("data_length", 0U) > 0U && json_string_or(replay, "data_type", "") == "string";
            if (imported_string) {
                output << "Ghidra imported this address as a defined string before any selected analyzer ran. "
                          "The later targeted ASCII callback cannot establish that StringSearcher created the row; "
                          "the importer state is the source to investigate.\n\n";
            } else if (replay.is_object() && !replay_created_string &&
                       ghidra_context->contains("prerequisite_analyzers") &&
                       (*ghidra_context)["prerequisite_analyzers"].is_array() &&
                       (*ghidra_context)["prerequisite_analyzers"].size() == 2U &&
                       (*ghidra_context)["prerequisite_analyzers"][0] == "Create Address Tables" &&
                       (*ghidra_context)["prerequisite_analyzers"][1] == "Reference") {
                output << "Ghidra had no imported string at this address, but it was already defined after the "
                          "selected `Create Address Tables` and `Reference` passes. The probe then cleared only that "
                          "string and reran Ghidra's ASCII callback; it did not recreate the row. This proves the "
                          "string came from the earlier `Reference` phase, not `StringSearcher`.\n\n";
            } else if (ghidra_context->contains("listing_after_import_before_analysis") &&
                       ghidra_context->contains("prerequisite_analyzers") &&
                       (*ghidra_context)["prerequisite_analyzers"].is_array() &&
                       (*ghidra_context)["prerequisite_analyzers"].size() == 2U &&
                       (*ghidra_context)["prerequisite_analyzers"][0] == "Create Address Tables" &&
                       (*ghidra_context)["prerequisite_analyzers"][1] == "Reference") {
                output << "Ghidra had no imported string at this address, but it was already defined after the "
                          "selected `Create Address Tables` and `Reference` passes and before the targeted ASCII "
                          "callback. Create Address Tables does not create strings, so this proves `Reference` "
                          "materialized the row before `StringSearcher` ran. The callback-time references above show "
                          "the facts available to that decision; the separate ASCII-only fixture confirms this exact "
                          "candidate is rejected by Ghidra's Java string scanner.\n\n";
            } else if (ghidra_context->contains("listing_after_import_before_analysis")) {
                output << "Ghidra had no imported string at this address, but it was already defined after the "
                          "selected prerequisite phase and before the targeted ASCII callback. This proves the row "
                          "predates StringSearcher in this probe; inspect the enabled phase list above to identify "
                          "which analyzer materialized it.\n\n";
            } else {
                output << "Ghidra already had a defined string at this address before the targeted ASCII callback, "
                          "but the probe did not record the post-import Listing state. This proves the row predates "
                          "the targeted callback, not whether the importer or a prerequisite analyzer created it.\n\n";
            }
        } else if (sample.value("analyzer", std::string{}) == "Reference" && ghidra_length == 0U) {
            output << "The native row was first materialized by `Reference`, while Ghidra remained undefined after its "
                      "CTA/Reference prerequisite phase. The source-instruction rows above show whether Ghidra had "
                      "interior reads that were absent from the native Listing. This is Reference input-state evidence; "
                      "the final snapshot alone cannot prove the exact instant each edge appeared.\n\n";
        }
    }
    output.flush();
    if (!output) throw std::runtime_error("Writing the string differential report failed for " + address_text(start) + ".");
}

} // namespace differential_detail

/// Generates an index and one context dossier for each sampled string-oracle mismatch.
/// @param context Native analysis state used to expose overlapping code, data, functions, and references.
/// @param comparison Final compact string-oracle counts and bounded mismatch rows.
/// @param report_directory Exact directory that receives index.md and one file per sampled mismatch.
/// @param analyzer_names Effective display names of analyzers used in this pass.
/// @param ghidra_context_path Optional Ghidra phase-probe JSON containing targeted Listing rows.
/// @return Number of per-address Markdown dossiers written.
/// @throws std::runtime_error when the optional context file or report outputs are malformed or unavailable.
export [[nodiscard]] std::size_t write_string_differential_report(
    const AnalysisContext& context, const nlohmann::json& comparison,
    const std::filesystem::path& report_directory, std::span<const std::string> analyzer_names,
    const AnalysisOptions& options, const std::filesystem::path& ghidra_context_path = {}) {
    using namespace differential_detail;
    const auto& string_directory = report_directory;
    std::filesystem::create_directories(string_directory);
    Json ghidra_root = Json::object();
    Json ghidra_targets = Json::object();
    if (!ghidra_context_path.empty()) {
        std::ifstream input(ghidra_context_path, std::ios::binary);
        if (!input) throw std::runtime_error("Could not open Ghidra string context '" + ghidra_context_path.string() + "'.");
        try {
            input >> ghidra_root;
        } catch (const Json::exception& error) {
            throw std::runtime_error("Malformed Ghidra string context: " + std::string{error.what()});
        }
        if (ghidra_root.contains("targets") && ghidra_root["targets"].is_array()) {
            for (const auto& target : ghidra_root["targets"]) {
                if (target.is_object() && target.contains("address") && target["address"].is_string()) {
                    ghidra_targets[target["address"].get<std::string>()] = target;
                }
            }
        }
    }
    const Json samples = comparison.value("mismatch_samples", Json::array());
    std::ofstream index(string_directory / "index.md", std::ios::binary | std::ios::trunc);
    if (!index) throw std::runtime_error("Could not create string differential index in '" + string_directory.string() + "'.");
    index << "# Analyzer string differential report\n\n## Analyzers used\n\n";
    for (const auto& analyzer : analyzer_names) index << "- " << markdown_cell(analyzer) << "\n";
    index << "\n## Effective string settings\n\n| Analyzer | Setting | Value |\n|---|---|---|\n";
    if (std::ranges::find(analyzer_names, "Reference") != analyzer_names.end()) {
        index << "| Reference | ASCII string references | " << boolean_text(options.reference_ascii_strings) << " |\n"
              << "| Reference | minimum visible length | " << options.reference_minimum_string_length << " |\n"
              << "| Reference | align strings | " << boolean_text(options.reference_align_strings) << " |\n";
    }
    if (std::ranges::find(analyzer_names, "ASCII Strings") != analyzer_names.end()) {
        index << "| ASCII Strings | minimum length | " << options.ascii_minimum_length << " |\n"
              << "| ASCII Strings | start alignment | " << options.ascii_alignment << " |\n"
              << "| ASCII Strings | end alignment | " << options.ascii_end_alignment << " |\n"
              << "| ASCII Strings | require null termination | "
              << boolean_text(options.ascii_require_null_termination) << " |\n"
              << "| ASCII Strings | allow middle references | "
              << boolean_text(options.ascii_allow_middle_references) << " |\n"
              << "| ASCII Strings | allow existing substring | "
              << boolean_text(options.ascii_allow_existing_substrings) << " |\n"
              << "| ASCII Strings | accessible memory only | "
              << boolean_text(options.ascii_search_accessible_memory) << " |\n";
    }
    index << "\n## Counts\n\n";
    for (const auto name : {"expected_added_strings", "expected_changed_strings", "matched_added_or_changed_strings",
                            "missing_or_mismatched_expected_strings", "native_only_strings", "mismatch_count"}) {
        if (comparison.contains(name)) index << "- " << name << ": " << comparison[name] << "\n";
    }
    if (comparison.contains("final_inventory")) {
        const Json& final = comparison["final_inventory"];
        for (const auto name : {"native_defined_strings", "ghidra_defined_strings", "matched_rows",
                                "missing_native_rows", "native_only_rows", "field_mismatch_rows",
                                "baseline_mismatch_count", "analyzer_output_mismatch_count"}) {
            if (final.contains(name)) index << "- final_inventory." << name << ": " << final[name] << "\n";
        }
    }
    index << "- Sampled mismatch dossiers: " << (samples.is_array() ? samples.size() : 0U) << "\n";
    index << "- Ghidra targeted context: "
          << (ghidra_context_path.empty() ? "not supplied" : markdown_cell(ghidra_context_path.generic_string())) << "\n";
    if (ghidra_root.contains("input")) index << "- Ghidra probe input: " << ghidra_root["input"] << "\n";
    if (ghidra_root.contains("analyzers_before_targeted_ascii_probes")) {
        index << "- Ghidra phases before targeted probes: "
              << markdown_cell(ghidra_root["analyzers_before_targeted_ascii_probes"].dump()) << "\n";
    }
    if (ghidra_root.contains("analyzer_parameters_before_targeted_ascii_probes")) {
        index << "\n### Ghidra prerequisite analyzer parameters\n\n```json\n"
              << ghidra_root["analyzer_parameters_before_targeted_ascii_probes"].dump(2)
              << "\n```\n";
    }
    if (ghidra_root.contains("ascii_strings_parameters_for_targeted_callback")) {
        index << "\n### Ghidra ASCII Strings targeted callback parameters\n\n```json\n"
              << ghidra_root["ascii_strings_parameters_for_targeted_callback"].dump(2)
              << "\n```\n";
    }
    index << "\n> Reports distinguish captured evidence from interpretation. A missing Ghidra phase snapshot is not "
             "treated as proof of why a candidate was rejected.\n\n";
    index << "| Address | First native mutation | Difference | Native value / length | Ghidra value / length | Dossier |\n"
             "|---|---|---|---|---|---|\n";
    std::size_t dossier_count{};
    if (samples.is_array()) {
        for (const auto& sample : samples) {
            if (!sample.is_object() || !sample.contains("address") || !sample["address"].is_string()) continue;
            const auto parsed = parse_trace_address(sample["address"]);
            if (!parsed) continue;
            const std::string address = sample["address"].get<std::string>();
            const auto ghidra = ghidra_targets.find(address);
            const Json* ghidra_context = ghidra == ghidra_targets.end() ? nullptr : &ghidra.value();
            const std::string filename = "STR_" + address_key(*parsed) + ".md";
            write_string_dossier(string_directory / filename, context, sample, ghidra_context, analyzer_names, options);
            const Json native = sample.value("native", Json::object());
            const Json oracle = sample.value("ghidra", Json::object());
            index << "| " << address_text(*parsed) << " | "
                  << markdown_cell(sample.value("analyzer", std::string{"unknown"})) << " | "
                  << markdown_cell(sample.value("reason", std::string{"unspecified mismatch"})) << " | "
                  << markdown_cell(native.value("value_preview", std::string{})) << " / "
                  << native.value("length", 0U) << " | "
                  << markdown_cell(oracle.value("value_preview", std::string{})) << " / "
                  << oracle.value("length", 0U) << " | [" << filename << "](" << filename << ") |\n";
            ++dossier_count;
        }
    }
    if (dossier_count == 0U) index << "| — | — | No string mismatch samples were retained. | — | — | — |\n";
    index.flush();
    if (!index) throw std::runtime_error("Writing the string differential index failed.");
    return dossier_count;
}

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
        const Json& metadata = oracle.expected_metadata(entry);
        if (metadata.contains("name") && metadata["name"].is_string()) {
            const std::string expected_name = metadata["name"].get<std::string>();
            if (actual->name != expected_name) {
                discrepancies[entry].push_back(names_equal_ignoring_ascii_case(actual->name, expected_name)
                                                   ? "function_name_case_differs"
                                                   : "function_name_differs");
            }
        }
        if (actual->body_ranges != expected->second) discrepancies[entry].push_back("body_ranges_differ");
        if (const auto expected_no_return = oracle.expected_no_return(entry);
            expected_no_return && actual->no_return != *expected_no_return) {
            discrepancies[entry].push_back("no_return_differs");
        }
        if (metadata.contains("call_fixup")) {
            const std::string expected_call_fixup =
                metadata["call_fixup"].is_string() ? metadata["call_fixup"].get<std::string>() : std::string{};
            if (context.effective_call_fixup_name(*actual).value_or(std::string{}) != expected_call_fixup) {
                discrepancies[entry].push_back("call_fixup_differs");
            }
        }
        if (metadata.contains("is_thunk") && metadata["is_thunk"].is_boolean() &&
            actual->thunk != metadata["is_thunk"].get<bool>()) {
            discrepancies[entry].push_back("thunk_status_differs");
        }
        if (metadata.contains("original_instruction_count") && metadata["original_instruction_count"].is_number_unsigned() &&
            function_listing_instruction_count(context, *actual) !=
                metadata["original_instruction_count"].get<std::size_t>()) {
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
    index << "| `create_thunks_early` | `" << (options.create_thunks_early ? "true" : "false") << "` |\n";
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
    index << "- Function entries with reported differences: `" << discrepancies.size() << "`\n";
    std::map<std::string, std::size_t, std::less<>> discrepancy_counts;
    for (const auto& [entry, categories] : discrepancies) {
        static_cast<void>(entry);
        for (const auto& category : categories) {
            ++discrepancy_counts[category];
        }
    }
    index << "- Function name differences (case only): `"
          << discrepancy_counts["function_name_case_differs"] << "`\n";
    index << "- Function name differences (other spelling): `"
          << discrepancy_counts["function_name_differs"] << "`\n";
    index << "- Function body-range differences: `" << discrepancy_counts["body_ranges_differ"] << "`\n";
    index << "- Function instruction-count differences: `" << discrepancy_counts["instruction_count_differs"] << "`\n";
    index << "- Call-fixup differences: `" << discrepancy_counts["call_fixup_differs"] << "`\n";
    index << "- Thunk-status differences: `" << discrepancy_counts["thunk_status_differs"] << "`\n";
    index << "- No-return differences: `" << discrepancy_counts["no_return_differs"] << "`\n";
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
