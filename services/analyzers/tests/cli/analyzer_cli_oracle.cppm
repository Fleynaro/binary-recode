// Module purpose: This module loads Ghidra function reports into an address-indexed oracle and checks function
// mutations synchronously as analyzer events are emitted. It keeps transient body disagreements visible as pending
// candidates and charges them only if they remain after the analyzer queue reaches its final state.
module;

#include <nlohmann/json.hpp>

export module analyzer_cli_oracle;

import analyzer_context;
import analyzer_types;
import std;

export namespace recode::analyzer::cli {

/// Indexes expected function entries and verifies their inclusive body ranges during a live analysis pass.
class OracleIndex final {
public:
    /// Loads a functions.json oracle and establishes mismatch behavior for one analysis pass.
    /// @param oracle_path Ghidra oracle report containing function entries and body ranges.
    /// @param allowed_errors Number of distinct mismatches tolerated before the manager should stop.
    /// @param require_all_functions True to report oracle entries absent from the final analysis context.
    /// @throws std::runtime_error When the report is unreadable, malformed, or internally inconsistent.
    OracleIndex(const std::filesystem::path& oracle_path, std::size_t allowed_errors, bool require_all_functions)
        : allowed_errors_(allowed_errors), require_all_functions_(require_all_functions) {
        load(oracle_path);
    }

    /// Checks one committed function event against the indexed oracle state.
    /// @param context Read-only analysis context after the event's mutation committed.
    /// @param event Event emitted by the context mutation boundary.
    /// @return True while the distinct mismatch count remains within its configured limit.
    /// @remarks Unexpected entries fail immediately. Body-range disagreements remain live candidates because later
    /// analyzers can shrink or rebuild bodies; only candidates that survive final reconciliation count as errors.
    [[nodiscard]] bool observe(const AnalysisContext& context, const AnalysisEvent& event) {
        if (event.removed) {
            // A removed function is no longer a live body mismatch and must not remain in the pending dashboard count.
            for (const Address address : event.addresses) {
                pending_body_mismatches_.erase(address);
            }
            return within_limit();
        }
        if (event.kind != EventKind::function_added && event.kind != EventKind::function_changed) {
            return within_limit();
        }
        for (const Address address : event.addresses) {
            const auto* function = context.function_at(address);
            if (function == nullptr) {
                continue;
            }
            const auto expected = functions_by_entry_.find(address);
            if (expected == functions_by_entry_.end()) {
                record_mismatch("unexpected_entry:" + address_text(address),
                                "Unexpected function entry " + address_text(address) + " was discovered.");
                if (!within_limit()) {
                    return false;
                }
                continue;
            }
            // Exact, growing, or cross-owned ranges are not confirmed body errors; later passes may still refine them.
            if (function->body_ranges == expected->second || function->body_ranges.empty() ||
                ranges_are_subset(function->body_ranges, expected->second) ||
                ranges_are_covered_by_oracle_body(function->body_ranges)) {
                pending_body_mismatches_.erase(address);
            } else {
                // Function mutations are not final: carving and later body rebuilds can repair a temporary overrun.
                pending_body_mismatches_[address] =
                    "Function " + address_text(address) + " currently claims body ranges " +
                    ranges_text(function->body_ranges) + "; oracle expects " + ranges_text(expected->second) + ".";
            }
        }
        return within_limit();
    }

    /// Reconciles every final function entry and body range with the oracle.
    /// @param context Read-only final analysis context for the current pass.
    /// @return True when the number of distinct mismatches is within the allowed limit.
    /// @remarks Reconciliation is capped at the first mismatch beyond the limit to avoid flooding the console with
    /// hundreds of follow-on differences after the run has already failed.
    [[nodiscard]] bool finalize(const AnalysisContext& context) {
        for (const auto& [entry, function] : context.functions()) {
            const auto expected = functions_by_entry_.find(entry);
            if (expected == functions_by_entry_.end()) {
                record_mismatch("unexpected_entry:" + address_text(entry),
                                "Unexpected function entry " + address_text(entry) + " remains in the final context.");
            } else if (function.body_ranges != expected->second) {
                const std::string message = "Function " + address_text(entry) + " finished with body ranges " +
                                            ranges_text(function.body_ranges) + "; oracle expects " +
                                            ranges_text(expected->second) + ".";
                // Keep confirmed mismatches in the live map so final progress output distinguishes them from missing entries.
                pending_body_mismatches_[entry] = message;
                record_mismatch("final_body:" + address_text(entry), message);
            }
            if (!within_limit()) {
                return false;
            }
        }
        if (require_all_functions_) {
            for (const auto& [entry, ranges] : functions_by_entry_) {
                static_cast<void>(ranges);
                if (context.function_at(entry) == nullptr) {
                    record_mismatch("missing_entry:" + address_text(entry),
                                    "Oracle function " + address_text(entry) + " was not discovered.");
                    if (!within_limit()) {
                        return false;
                    }
                }
            }
        }
        return within_limit();
    }

    /// Reports the number of functions indexed from the oracle.
    /// @return Number of unique expected function entries.
    [[nodiscard]] std::size_t expected_count() const noexcept {
        return functions_by_entry_.size();
    }

    /// Reports the configured mismatch allowance.
    /// @return Number of distinct oracle mismatches tolerated for the current pass.
    [[nodiscard]] std::size_t allowed_errors() const noexcept {
        return allowed_errors_;
    }

    /// Reports the number of distinct mismatches observed so far.
    /// @return Number of unique mismatch keys collected during callbacks and final reconciliation.
    [[nodiscard]] std::size_t error_count() const noexcept {
        return errors_.size();
    }

    /// Reports whether final reconciliation checks for all missing oracle entries.
    /// @return True when absent expected functions are included in mismatch accounting.
    [[nodiscard]] bool requires_all_functions() const noexcept {
        return require_all_functions_;
    }

    /// Returns detailed mismatch diagnostics accumulated for this pass.
    /// @return Stable diagnostic messages in first-detection order.
    [[nodiscard]] const std::vector<std::string>& errors() const noexcept {
        return errors_;
    }

    /// Returns body-range candidates that have not yet been confirmed by pass-end reconciliation.
    /// @return Address-indexed live diagnostics; entries can be removed when later analyzer events repair their bodies.
    [[nodiscard]] const std::map<Address, std::string>& pending_body_mismatches() const noexcept {
        return pending_body_mismatches_;
    }

    /// Computes current exact, provisional, mismatched, and missing-entry counts for progress output.
    /// @param context Current read-only analysis context.
    /// @return Counts ordered as exact, provisional, pending body mismatches, and not-yet-seen oracle entries.
    [[nodiscard]] std::array<std::size_t, 4> progress_counts(const AnalysisContext& context) const {
        std::size_t exact{};
        std::size_t provisional{};
        std::size_t mismatched{};
        for (const auto& [entry, function] : context.functions()) {
            const auto expected = functions_by_entry_.find(entry);
            if (expected == functions_by_entry_.end()) {
                continue;
            }
            if (function.body_ranges == expected->second) {
                ++exact;
            } else if (ranges_are_subset(function.body_ranges, expected->second) ||
                       ranges_are_covered_by_oracle_body(function.body_ranges)) {
                ++provisional;
            } else if (pending_body_mismatches_.contains(entry)) {
                ++mismatched;
            }
        }
        const auto missing = functions_by_entry_.size() > exact + provisional + mismatched
                                 ? functions_by_entry_.size() - exact - provisional - mismatched
                                 : 0U;
        return {exact, provisional, mismatched, missing};
    }

private:
    /// Parses one hexadecimal address from the oracle's 0x-prefixed string representation.
    /// @param value JSON address value to parse.
    /// @param field JSON field name used in diagnostics.
    /// @return Parsed 64-bit program address.
    /// @throws std::runtime_error When the value is malformed or outside the address width.
    [[nodiscard]] static Address parse_address(const nlohmann::json& value, std::string_view field) {
        if (!value.is_string()) {
            throw std::runtime_error("Oracle field '" + std::string{field} + "' must be a hexadecimal string.");
        }
        std::string text = value.get<std::string>();
        std::string_view digits{text};
        if (digits.starts_with("0x") || digits.starts_with("0X")) {
            digits.remove_prefix(2);
        }
        Address address{};
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), address, 16);
        if (digits.empty() || error != std::errc{} || end != digits.data() + digits.size()) {
            throw std::runtime_error("Oracle field '" + std::string{field} + "' has invalid address '" + text + "'.");
        }
        return address;
    }

    /// Loads and validates all expected function entries from functions.json.
    /// @param oracle_path Report path selected by the user or repository default.
    /// @throws std::runtime_error When required schema members or function ranges are invalid.
    void load(const std::filesystem::path& oracle_path) {
        std::ifstream input(oracle_path, std::ios::binary);
        if (!input) {
            throw std::runtime_error("Could not open function oracle '" + oracle_path.string() + "'.");
        }
        nlohmann::json document;
        try {
            document = nlohmann::json::parse(input);
        } catch (const nlohmann::json::exception& error) {
            throw std::runtime_error("Could not parse function oracle '" + oracle_path.string() + "': " + error.what());
        }
        if (!document.is_object() || !document.contains("functions") || !document["functions"].is_array()) {
            throw std::runtime_error("Function oracle must contain a top-level functions array.");
        }
        for (const auto& row : document["functions"]) {
            if (!row.is_object() || !row.contains("entry_address") || !row.contains("body_ranges") ||
                !row["body_ranges"].is_array()) {
                throw std::runtime_error("Every oracle function must contain entry_address and a body_ranges array.");
            }
            const Address entry = parse_address(row["entry_address"], "entry_address");
            std::vector<AddressRange> ranges;
            ranges.reserve(row["body_ranges"].size());
            for (const auto& range : row["body_ranges"]) {
                if (!range.is_object() || !range.contains("start") || !range.contains("end")) {
                    throw std::runtime_error("Oracle body ranges must contain hexadecimal start and end fields.");
                }
                const Address start = parse_address(range["start"], "body_ranges.start");
                const Address end = parse_address(range["end"], "body_ranges.end");
                if (start > end) {
                    throw std::runtime_error("Oracle body range start exceeds end for function " + address_text(entry) +
                                             ".");
                }
                ranges.push_back(AddressRange{start, end});
            }
            std::ranges::sort(ranges, {}, &AddressRange::start);
            if (!functions_by_entry_.emplace(entry, std::move(ranges)).second) {
                throw std::runtime_error("Function oracle contains duplicate entry " + address_text(entry) + ".");
            }
        }
        if (document.contains("function_count") && document["function_count"].is_number_integer()) {
            const auto declared = document["function_count"].get<std::size_t>();
            if (declared != functions_by_entry_.size()) {
                throw std::runtime_error("Function oracle function_count does not match its functions array.");
            }
        }
        build_body_coverage_index();
    }

    /// Builds a merged coverage index used to distinguish temporary ownership overlap from bytes absent in the oracle.
    /// @remarks Final per-entry equality remains authoritative; this index only avoids aborting before a known future
    /// function entry can reclaim its expected bytes from a provisional owner.
    void build_body_coverage_index() {
        for (const auto& [entry, ranges] : functions_by_entry_) {
            static_cast<void>(entry);
            oracle_body_coverage_.insert(oracle_body_coverage_.end(), ranges.begin(), ranges.end());
        }
        std::ranges::sort(oracle_body_coverage_, [](const AddressRange& left, const AddressRange& right) {
            if (left.start != right.start) {
                return left.start < right.start;
            }
            return left.end < right.end;
        });
        std::vector<AddressRange> merged;
        merged.reserve(oracle_body_coverage_.size());
        for (const auto& range : oracle_body_coverage_) {
            if (merged.empty()) {
                merged.push_back(range);
                continue;
            }
            auto& previous = merged.back();
            const bool adjacent = previous.end != std::numeric_limits<Address>::max() &&
                                  range.start == previous.end + 1U;
            // Inclusive adjacent ranges form one byte-complete coverage span even when they belong to separate funcs.
            if (range.start <= previous.end || adjacent) {
                previous.end = std::max(previous.end, range.end);
            } else {
                merged.push_back(range);
            }
        }
        oracle_body_coverage_ = std::move(merged);
    }

    /// Formats an address as a lowercase hexadecimal string with a stable 0x prefix.
    /// @param address Program address to format.
    /// @return Hexadecimal address suitable for console diagnostics and JSON strings.
    [[nodiscard]] static std::string address_text(Address address) {
        std::ostringstream output;
        output << "0x" << std::hex << std::nouppercase << address;
        return output.str();
    }

    /// Formats address ranges for an actionable oracle mismatch message.
    /// @param ranges Inclusive ranges to format in ascending order.
    /// @return Compact comma-separated range list.
    [[nodiscard]] static std::string ranges_text(std::span<const AddressRange> ranges) {
        if (ranges.empty()) {
            return "[]";
        }
        std::string result{"["};
        for (std::size_t index = 0; index < ranges.size(); ++index) {
            if (index != 0U) {
                result.append(", ");
            }
            result.append(address_text(ranges[index].start));
            result.append("-");
            result.append(address_text(ranges[index].end));
        }
        result.push_back(']');
        return result;
    }

    /// Checks whether every currently claimed range is contained by one oracle range.
    /// @param current Function ranges visible during a live callback.
    /// @param expected Final inclusive ranges supplied by the oracle.
    /// @return True when current analysis has not claimed bytes beyond the final oracle body.
    [[nodiscard]] static bool ranges_are_subset(std::span<const AddressRange> current,
                                                std::span<const AddressRange> expected) noexcept {
        for (const auto& actual : current) {
            const bool contained = std::ranges::any_of(expected, [&](const AddressRange& oracle_range) {
                return actual.start >= oracle_range.start && actual.end <= oracle_range.end;
            });
            if (!contained) {
                return false;
            }
        }
        return true;
    }

    /// Checks whether each currently claimed byte belongs to at least one expected oracle function body.
    /// @param current Function ranges visible during a live callback.
    /// @return True when any extra ownership is attributable to an expected function that may be discovered later.
    /// @remarks The final per-entry check still rejects persistent overlap after all expected entries are analyzed.
    [[nodiscard]] bool ranges_are_covered_by_oracle_body(std::span<const AddressRange> current) const noexcept {
        for (const auto& actual : current) {
            Address cursor = actual.start;
            while (cursor <= actual.end) {
                // Binary search for the merged oracle span containing the next unchecked byte; a gap is unowned.
                const auto after_cursor =
                    std::ranges::upper_bound(oracle_body_coverage_, cursor, {}, &AddressRange::start);
                if (after_cursor == oracle_body_coverage_.begin()) {
                    return false;
                }
                const auto& coverage = *std::prev(after_cursor);
                if (cursor > coverage.end) {
                    return false;
                }
                if (coverage.end >= actual.end) {
                    break;
                }
                if (coverage.end == std::numeric_limits<Address>::max()) {
                    break;
                }
                cursor = coverage.end + 1U;
            }
        }
        return true;
    }

    /// Stores a mismatch once and keeps diagnostics bounded to the first failure beyond the allowance.
    /// @param key Stable identity used to suppress repeated reports from later function-change events.
    /// @param message User-facing mismatch explanation with address and expected/actual details.
    void record_mismatch(std::string key, std::string message) {
        if (!reported_error_keys_.insert(std::move(key)).second) {
            return;
        }
        if (errors_.size() <= allowed_errors_) {
            errors_.push_back(std::move(message));
        }
    }

    /// Returns whether the current mismatch count has not exceeded the configured allowance.
    /// @return True while analysis may continue without violating the oracle error budget.
    [[nodiscard]] bool within_limit() const noexcept {
        return errors_.size() <= allowed_errors_;
    }

    /// Fast lookup from a function entry to its sorted expected inclusive ranges.
    std::unordered_map<Address, std::vector<AddressRange>> functions_by_entry_;
    /// Merged oracle-owned address coverage used to classify partial bodies and temporary cross-function ownership.
    std::vector<AddressRange> oracle_body_coverage_;
    /// Current body disagreements, including confirmed pass-end mismatches retained for final progress output.
    std::map<Address, std::string> pending_body_mismatches_;
    /// Mismatch keys suppress repeated callback reports for the same kind of failure at one entry.
    std::set<std::string, std::less<>> reported_error_keys_;
    /// User-facing mismatch explanations accumulated in first-detection order.
    std::vector<std::string> errors_;
    /// Number of distinct errors tolerated before the runner cancels the current pass.
    std::size_t allowed_errors_{};
    /// Whether absent oracle entries are part of final mismatch accounting.
    bool require_all_functions_{};
};

} // namespace recode::analyzer::cli
