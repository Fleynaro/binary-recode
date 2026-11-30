// Module purpose: This module parses analyzer benchmark command-line arguments and JSON profiles into one validated
// AnalysisOptions snapshot. It keeps profile selection, analyzer enablement, parameter validation, and path resolution
// outside the analysis runner so every benchmark pass starts with the same explicit configuration.
module;

#include <nlohmann/json.hpp>

export module analyzer_cli_config;

// Explicitly import the model providers used by exported option fields so MSVC's Ninja module scan orders their IFCs
// before this profile module is compiled; the target also links ReCode::Core for these public value types.
import recode.core;
import analyzer_types;
import std;

export namespace recode::analyzer::cli {

/// Gives correctness-focused oracle runs time to finish all enabled analyzers before the later performance pass.
inline constexpr std::chrono::milliseconds maximum_analysis_pass_duration{std::chrono::minutes{50}};

/// Allows the manager to return its final aggregate after it has reported that all analyzer stages are complete.
inline constexpr std::chrono::milliseconds analysis_result_finalization_grace_duration{std::chrono::seconds{2}};

/// Limits cleanup time after cooperative cancellation before the watchdog forcefully stops the CLI process.
inline constexpr std::chrono::milliseconds analysis_cancellation_grace_duration{std::chrono::seconds{2}};

/// Holds command-line inputs and the fully resolved settings for one benchmark session.
struct CliConfiguration final {
    /// True when the user requested help instead of starting an analysis.
    bool help_requested{};
    /// Target executable whose mapped image will be analyzed on every repetition.
    std::filesystem::path executable_path;
    /// Directory containing the running CLI binary, used to find shipped profiles.
    std::filesystem::path executable_directory;
    /// User-selected profile alias or JSON path, before profile expansion.
    std::string configuration_identifier{"default"};
    /// Resolved JSON profile path used for the session.
    std::filesystem::path configuration_path;
    /// Stable digest of the parsed profile document, including analyzer selections and detailed parameter values.
    std::string analyzer_cache_configuration_identity;
    /// Name of the effective built-in profile after JSON parsing.
    std::string profile_name{"default"};
    /// Native analyzer toggles and analyzer-specific parameters for each pass.
    AnalysisOptions analysis_options;
    /// Optional oracle file with expected function entries and inclusive body ranges.
    std::filesystem::path oracle_path;
    /// Optional Ghidra before/after inventory used to compare analyzer-produced strings by address and extent.
    std::filesystem::path strings_oracle_path;
    /// Whether oracle verification is active for this session.
    bool oracle_enabled{true};
    /// Whether a pass must match every oracle body exactly and report every missing function.
    bool require_all_functions{true};
    /// Number of fresh-context benchmark passes executed sequentially.
    std::size_t repeat_count{1};
    /// Number of distinct oracle mismatches tolerated per pass before aborting.
    std::size_t allowed_oracle_errors{};
    /// Wall-clock deadline for one pass; zero disables the watchdog for an unbounded correctness run.
    std::chrono::milliseconds analysis_time_limit{maximum_analysis_pass_duration};
    /// File replaced with the most recent detailed progress snapshot.
    std::filesystem::path progress_json_path{"analyzer_progress.json"};
    /// File containing per-pass measurements and aggregate averages at completion.
    std::filesystem::path summary_json_path{"summary.json"};
    /// Optional directory receiving per-function differential Markdown and native event JSONL artifacts.
    std::optional<std::filesystem::path> differential_report_directory;
    /// Optional exact output directory for string mismatch indexes and per-address context dossiers.
    std::optional<std::filesystem::path> strings_differential_report_directory;
    /// Optional Java-side event trace created by the paired Ghidra run.
    std::filesystem::path ghidra_trace_path;
    /// Optional targeted Java Listing snapshots used to explain per-address string differential reports.
    std::filesystem::path ghidra_string_context_path;
    /// Optional instruction or function addresses whose mutation events are copied into progress JSON for diagnosis.
    std::vector<Address> trace_addresses;
    /// Enables the refreshed terminal dashboard when stdout is an interactive console.
    bool dashboard_enabled{true};
    /// Suppresses OTLP providers for benchmark runs whose telemetry collector cannot keep up with event volume.
    bool telemetry_disabled{};
    /// True when the command line explicitly selected or disabled the oracle.
    bool oracle_override{};
    /// Command-line oracle path, retained until JSON settings have been loaded.
    std::optional<std::filesystem::path> oracle_path_override;
    /// Command-line Ghidra string-inventory path, resolved after profile expansion.
    std::optional<std::filesystem::path> strings_oracle_override;
    /// True when the command line explicitly disabled oracle verification.
    bool oracle_disabled_override{};
    /// Explicit command-line repetition count overrides the JSON profile.
    std::optional<std::size_t> repeat_override;
    /// Explicit command-line error limit overrides the JSON profile.
    std::optional<std::size_t> oracle_error_override;
    /// Explicit command-line progress file overrides the JSON profile.
    std::optional<std::filesystem::path> progress_override;
    /// Explicit command-line summary file overrides the JSON profile.
    std::optional<std::filesystem::path> summary_override;
    /// Optional standalone native bookmark inventory used for exact entity comparison with Ghidra.
    std::optional<std::filesystem::path> native_bookmarks_override;
    /// Optional final native stack-variable rows used to diagnose per-function Stack analyzer differences.
    std::optional<std::filesystem::path> stack_variables_override;
    /// Optional native stack reference rows used to compare the exact instruction and stack offset with Ghidra.
    std::optional<std::filesystem::path> stack_references_override;
    /// Explicit command-line differential report directory.
    std::optional<std::filesystem::path> differential_report_override;
    /// Explicit command-line string differential report directory.
    std::optional<std::filesystem::path> strings_differential_report_override;
    /// Explicit command-line Ghidra trace path used to correlate Java events into the report.
    std::optional<std::filesystem::path> ghidra_trace_override;
    /// Explicit command-line path to the targeted Ghidra string Listing context JSON.
    std::optional<std::filesystem::path> ghidra_string_context_override;
};

namespace detail {

using Json = nlohmann::json;

/// Converts profile contents into a stable digest that binds warm checkpoints to the exact JSON settings.
/// @param value Canonical JSON text produced after parsing the selected profile.
/// @return Lowercase hexadecimal FNV-1a digest suitable for cache-key material.
[[nodiscard]] std::string stable_profile_digest(std::string_view value) {
    std::uint64_t digest = 14695981039346656037ULL;
    for (const unsigned char byte : value) {
        digest ^= byte;
        digest *= 1099511628211ULL;
    }
    std::ostringstream output;
    output << std::hex << std::setfill('0') << std::setw(16) << digest;
    return output.str();
}

/// Returns one required option value and advances the argument cursor.
/// @param argc Number of command-line tokens supplied by the process.
/// @param argv Command-line token array, including the executable name at index zero.
/// @param index Current token index; the function advances it to the consumed value.
/// @param option Name of the option used in diagnostics.
/// @return The next token as a non-owning view whose lifetime is bounded by argv.
/// @throws std::runtime_error When the option has no following token.
[[nodiscard]] std::string_view required_value(int argc, char* const argv[], int& index, std::string_view option) {
    if (index + 1 >= argc) {
        throw std::runtime_error(std::string{option} + " requires a value.");
    }
    ++index;
    return argv[index];
}

/// Parses a non-negative integer option without accepting fractions or negative values.
/// @param value Text supplied after an integer-valued command-line switch.
/// @param option Name used to explain malformed or overflowing input.
/// @return Parsed unsigned value.
/// @throws std::runtime_error When the token is not a complete non-negative integer.
[[nodiscard]] std::size_t parse_size(std::string_view value, std::string_view option) {
    std::size_t parsed{};
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), parsed);
    if (error != std::errc{} || end != value.data() + value.size()) {
        throw std::runtime_error(std::string{option} + " must be a non-negative integer.");
    }
    return parsed;
}

/// Parses one hexadecimal address used by optional targeted mutation tracing.
/// @param value JSON string containing hexadecimal digits with an optional `0x` prefix.
/// @return Parsed virtual address.
/// @throws std::runtime_error When the value is empty, malformed, or exceeds the address type.
[[nodiscard]] Address parse_trace_address(std::string_view value) {
    if (value.starts_with("0x") || value.starts_with("0X")) {
        value.remove_prefix(2U);
    }
    Address parsed{};
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), parsed, 16);
    if (value.empty() || error != std::errc{} || end != value.data() + value.size()) {
        throw std::runtime_error("'trace_addresses' entries must be hexadecimal addresses such as '0x140001000'.");
    }
    return parsed;
}

/// Returns whether a string selects one of the three shipped analyzer profiles.
/// @param value Candidate profile identifier from the command line or JSON document.
/// @return True for all, default, or minimal.
[[nodiscard]] bool is_profile_name(std::string_view value) noexcept {
    return value == "all" || value == "default" || value == "minimal";
}

/// Sets every feature-backed analyzer option to one common enablement value.
/// @param options Analyzer settings mutated in place.
/// @param enabled True to enable all built-in analyzer families, false to disable them.
/// @remarks This helper intentionally leaves thresholds, file paths, and global safety limits unchanged.
void set_all_analyzers(AnalysisOptions& options, bool enabled) {
    options.aggressive_instruction_finder = enabled;
    options.apply_data_archives = enabled;
    options.ascii_strings = enabled;
    options.call_convention_id = enabled;
    options.call_fixup_installer = enabled;
    options.condense_filler_bytes = enabled;
    options.constant_propagation = enabled;
    options.create_address_tables = enabled;
    options.data_reference = enabled;
    options.decompiler_parameter_id = enabled;
    options.decompiler_switch_analysis = enabled;
    options.demangler_microsoft = enabled;
    options.disassemble_entry_points = enabled;
    options.embedded_media = enabled;
    options.external_entry_references = enabled;
    options.function_id = enabled;
    options.function_start_search = enabled;
    options.function_start_pre_search = enabled;
    options.function_start_after_code = enabled;
    options.function_start_after_data = enabled;
    options.undefined_function_coverage = enabled;
    options.non_returning_functions = enabled;
    options.known_non_returning_functions = enabled;
    options.discovered_non_returning_functions = enabled;
    options.pdb_msdia = enabled;
    options.pdb_universal = enabled;
    options.reference = enabled;
    options.scalar_operand_references = enabled;
    options.shared_return_calls = enabled;
    options.stack = enabled;
    options.subroutine_references = enabled;
    options.variadic_function_signature_override = enabled;
    options.windows_pe_x86_propagate_external_parameters = enabled;
    options.windows_resource_reference = enabled;
    options.x86_constant_reference = enabled;
}

/// Applies the starting option values associated with a named analysis profile.
/// @param options Analyzer settings mutated in place before JSON overrides are applied.
/// @param profile Profile name; supported values are all, default, and minimal.
/// @throws std::runtime_error When the profile name is unsupported.
void apply_profile(AnalysisOptions& options, std::string_view profile) {
    if (profile == "default") {
        options = AnalysisOptions{};
        return;
    }
    if (profile == "all") {
        options = AnalysisOptions{};
        set_all_analyzers(options, true);
        options.maximum_disassembly_instructions = 200000U;
        options.maximum_events = 300000U;
        return;
    }
    if (profile == "minimal") {
        options = AnalysisOptions{};
        set_all_analyzers(options, false);
        // These low-cost phases expose entry points, direct references, and boundaries without running deep analysis.
        options.disassemble_entry_points = true;
        options.function_start_search = true;
        options.reference = true;
        options.subroutine_references = true;
        options.seed_provider_functions = true;
        options.create_analysis_bookmarks = false;
        return;
    }
    throw std::runtime_error("Unsupported analyzer profile '" + std::string{profile} +
                             "'. Choose all, default, or minimal.");
}

/// Assigns a JSON boolean field after validating its type.
/// @param object JSON object containing optional analysis setting fields.
/// @param name Exact AnalysisOptions member name accepted by the configuration schema.
/// @param target Destination boolean option to update when the field is present.
/// @throws std::runtime_error When a present field is not a JSON boolean.
void assign_boolean(const Json& object, std::string_view name, bool& target) {
    const auto iterator = object.find(std::string{name});
    if (iterator == object.end()) {
        return;
    }
    if (!iterator->is_boolean()) {
        throw std::runtime_error("options." + std::string{name} + " must be true or false.");
    }
    target = iterator->get<bool>();
}

/// Assigns a JSON unsigned integer after validating sign and destination width.
/// @tparam Integer Unsigned integral destination type used by AnalysisOptions.
/// @param object JSON object containing optional analysis setting fields.
/// @param name Exact AnalysisOptions member name accepted by the configuration schema.
/// @param target Destination numeric option to update when the field is present.
/// @throws std::runtime_error When the value is negative, non-integral, or outside the destination range.
template <typename Integer>
void assign_unsigned(const Json& object, std::string_view name, Integer& target) {
    const auto iterator = object.find(std::string{name});
    if (iterator == object.end()) {
        return;
    }
    if (!iterator->is_number_integer()) {
        throw std::runtime_error("options." + std::string{name} + " must be a non-negative integer.");
    }
    std::uint64_t parsed{};
    if (iterator->is_number_unsigned()) {
        parsed = iterator->get<std::uint64_t>();
    } else {
        const auto signed_value = iterator->get<std::int64_t>();
        if (signed_value < 0) {
            throw std::runtime_error("options." + std::string{name} + " cannot be negative.");
        }
        parsed = static_cast<std::uint64_t>(signed_value);
    }
    if (parsed > static_cast<std::uint64_t>(std::numeric_limits<Integer>::max())) {
        throw std::runtime_error("options." + std::string{name} + " exceeds its supported numeric range.");
    }
    target = static_cast<Integer>(parsed);
}

/// Assigns an optional filesystem path from a JSON string.
/// @param object JSON object containing optional analysis setting fields.
/// @param name Exact AnalysisOptions member name accepted by the configuration schema.
/// @param target Destination path option to update when the field is present.
/// @throws std::runtime_error When a present field is not a string.
void assign_path(const Json& object, std::string_view name, std::filesystem::path& target) {
    const auto iterator = object.find(std::string{name});
    if (iterator == object.end()) {
        return;
    }
    if (!iterator->is_string()) {
        throw std::runtime_error("options." + std::string{name} + " must be a path string.");
    }
    target = iterator->get<std::string>();
}

/// Assigns an optional text setting from a JSON string.
/// @param object JSON object containing optional analysis setting fields.
/// @param name Exact AnalysisOptions member name accepted by the configuration schema.
/// @param target Destination string option to update when the field is present.
/// @throws std::runtime_error When a present field is not a string.
void assign_string(const Json& object, std::string_view name, std::string& target) {
    const auto iterator = object.find(std::string{name});
    if (iterator == object.end()) {
        return;
    }
    if (!iterator->is_string()) {
        throw std::runtime_error("options." + std::string{name} + " must be a string.");
    }
    target = iterator->get<std::string>();
}

/// Assigns an array of filesystem paths from a JSON string array.
/// @param object JSON object containing optional analysis setting fields.
/// @param name Exact AnalysisOptions member name accepted by the configuration schema.
/// @param target Destination path list to replace when the field is present.
/// @throws std::runtime_error When the value is not an array of strings.
void assign_path_array(const Json& object, std::string_view name, std::vector<std::filesystem::path>& target) {
    const auto iterator = object.find(std::string{name});
    if (iterator == object.end()) {
        return;
    }
    if (!iterator->is_array()) {
        throw std::runtime_error("options." + std::string{name} + " must be an array of path strings.");
    }
    target.clear();
    for (const auto& value : *iterator) {
        if (!value.is_string()) {
            throw std::runtime_error("Every options." + std::string{name} + " entry must be a path string.");
        }
        target.emplace_back(value.get<std::string>());
    }
}

/// Assigns an array of non-negative 64-bit values from a JSON integer array.
/// @param object JSON object containing optional analysis setting fields.
/// @param name Exact AnalysisOptions member name accepted by the configuration schema.
/// @param target Destination integer list to replace when the field is present.
/// @throws std::runtime_error When the value is not an array of non-negative integers.
void assign_uint64_array(const Json& object, std::string_view name, std::vector<std::uint64_t>& target) {
    const auto iterator = object.find(std::string{name});
    if (iterator == object.end()) {
        return;
    }
    if (!iterator->is_array()) {
        throw std::runtime_error("options." + std::string{name} + " must be an array of non-negative integers.");
    }
    target.clear();
    for (const auto& value : *iterator) {
        if (!value.is_number_integer()) {
            throw std::runtime_error("Every options." + std::string{name} + " entry must be an integer.");
        }
        if (value.is_number_unsigned()) {
            target.push_back(value.get<std::uint64_t>());
        } else {
            const auto signed_value = value.get<std::int64_t>();
            if (signed_value < 0) {
                throw std::runtime_error("Every options." + std::string{name} + " entry must be non-negative.");
            }
            target.push_back(static_cast<std::uint64_t>(signed_value));
        }
    }
}

/// Parses explicit compiler-spec call-fixup target mappings into the analyzer option snapshot.
/// @param object JSON options object that may contain a `call_fixup_rules` array.
/// @param target Destination rule list replaced when the property is present.
/// @throws std::runtime_error When rows omit a required string/boolean, use empty names, or contain unknown fields.
void assign_call_fixup_rules(const Json& object, std::vector<CallFixupRule>& target) {
    const auto iterator = object.find("call_fixup_rules");
    if (iterator == object.end()) {
        return;
    }
    if (!iterator->is_array()) {
        throw std::runtime_error("options.call_fixup_rules must be an array of rule objects.");
    }

    std::vector<CallFixupRule> parsed;
    parsed.reserve(iterator->size());
    for (const Json& row : *iterator) {
        if (!row.is_object()) {
            throw std::runtime_error("Every options.call_fixup_rules entry must be an object.");
        }
        for (const std::string_view field : {"target_name", "fixup_name", "no_return", "fallthrough"}) {
            if (!row.contains(std::string{field})) {
                throw std::runtime_error("Every options.call_fixup_rules entry must contain '" +
                                         std::string{field} + "'.");
            }
        }
        if (!row["target_name"].is_string() || !row["fixup_name"].is_string() ||
            !row["no_return"].is_boolean() || !row["fallthrough"].is_boolean()) {
            throw std::runtime_error(
                "Call-fixup rules require string target_name/fixup_name and boolean no_return/fallthrough fields.");
        }
        CallFixupRule rule{row["target_name"].get<std::string>(), row["fixup_name"].get<std::string>(),
                           row["no_return"].get<bool>(), row["fallthrough"].get<bool>()};
        if (rule.target_name.empty() || rule.fixup_name.empty()) {
            throw std::runtime_error("Call-fixup rule target_name and fixup_name cannot be empty.");
        }
        for (const auto& [field, value] : row.items()) {
            static_cast<void>(value);
            if (field != "target_name" && field != "fixup_name" && field != "no_return" && field != "fallthrough") {
                throw std::runtime_error("Unknown call-fixup rule field '" + field + "'.");
            }
        }
        parsed.push_back(std::move(rule));
    }
    target = std::move(parsed);
}

#define RECODE_BOOLEAN_OPTION_FIELDS(X) \
    X(respect_execute_flag) \
    X(restrict_disassembly_to_execute_memory) \
    X(retain_decoded_pcode) \
    X(disassemble_entry_points) \
    X(function_start_search) \
    X(function_start_pre_search) \
    X(function_start_after_code) \
    X(function_start_after_data) \
    X(subroutine_references) \
    X(reference) \
    X(reference_ascii_strings) \
    X(reference_unicode_strings) \
    X(reference_pointer_references) \
    X(reference_relocation_guide) \
    X(reference_align_strings) \
    X(data_reference) \
    X(scalar_operand_references) \
    X(stack) \
    X(constant_propagation) \
    X(non_returning_functions) \
    X(known_non_returning_functions) \
    X(discovered_non_returning_functions) \
    X(undefined_function_require_entry_reference) \
    X(non_returning_repair_flow_damage) \
    X(create_analysis_bookmarks) \
    X(seed_provider_functions) \
    X(allow_shared_function_body) \
    X(create_only_thunks) \
    X(create_thunks_early) \
    X(create_stack_parameters) \
    X(aggressive_instruction_finder) \
    X(apply_data_archives) \
    X(ascii_strings) \
    X(call_convention_id) \
    X(call_fixup_installer) \
    X(condense_filler_bytes) \
    X(create_address_tables) \
    X(decompiler_parameter_id) \
    X(decompiler_switch_analysis) \
    X(demangler_microsoft) \
    X(embedded_media) \
    X(external_entry_references) \
    X(function_id) \
    X(function_id_always_apply_labels) \
    X(function_id_ignore_database_filters) \
    X(pdb_msdia) \
    X(pdb_universal) \
    X(shared_return_calls) \
    X(shared_return_assume_contiguous_functions_only) \
    X(shared_return_allow_conditional_jumps) \
    X(variadic_function_signature_override) \
    X(windows_pe_x86_propagate_external_parameters) \
    X(windows_resource_reference) \
    X(x86_constant_reference) \
    X(ascii_require_null_termination) \
    X(ascii_allow_middle_references) \
    X(ascii_allow_existing_substrings) \
    X(ascii_search_accessible_memory) \
    X(ascii_force_model_reload) \
    X(ascii_create_one_time) \
    X(filler_auto_detect) \
    X(address_table_create_bookmarks) \
    X(address_table_auto_label) \
    X(address_table_relocation_guide) \
    X(address_table_allow_offcuts) \
    X(apply_source_language_archives) \
    X(demangler_apply_function_signatures) \
    X(demangler_apply_namespaces) \
    X(demangler_error_on_remaining_chars) \
    X(demangler_use_encoded_anonymous_namespace) \
    X(demangler_apply_udt_argument_type_tag)

#define RECODE_INTEGER_OPTION_FIELDS(X) \
    X(non_return_threshold) \
    X(non_returning_evidence_workers) \
    X(maximum_disassembly_instructions) \
    X(maximum_events) \
    X(aggressive_minimum_functions) \
    X(ascii_minimum_length) \
    X(ascii_alignment) \
    X(ascii_end_alignment) \
    X(reference_minimum_string_length) \
    X(reference_pointer_alignment) \
    X(filler_minimum_length) \
    X(filler_byte) \
    X(address_table_minimum_entries) \
    X(address_table_alignment) \
    X(address_table_pointer_alignment) \
    X(address_table_pointer_shift) \
    X(address_table_minimum_pointer_address) \
    X(address_table_maximum_distance) \
    X(address_table_index_workers) \
    X(function_id_minimum_instructions) \
    X(function_id_maximum_matches)

/// Applies every supported AnalysisOptions field from an options JSON object.
/// @param object JSON object containing exact AnalysisOptions field names.
/// @param options Destination option snapshot mutated in place.
/// @throws std::runtime_error When a field has the wrong JSON type or numeric range.
void apply_analysis_options(const Json& object, AnalysisOptions& options) {
    if (!object.is_object()) {
        throw std::runtime_error("'options' must be a JSON object.");
    }
#define APPLY_BOOLEAN_OPTION(name) assign_boolean(object, #name, options.name);
    RECODE_BOOLEAN_OPTION_FIELDS(APPLY_BOOLEAN_OPTION)
#undef APPLY_BOOLEAN_OPTION
#define APPLY_INTEGER_OPTION(name) assign_unsigned(object, #name, options.name);
    RECODE_INTEGER_OPTION_FIELDS(APPLY_INTEGER_OPTION)
#undef APPLY_INTEGER_OPTION
    if (options.non_returning_evidence_workers == 0U || options.non_returning_evidence_workers > 64U) {
        throw std::runtime_error("'options.non_returning_evidence_workers' must be between 1 and 64.");
    }
    if (options.address_table_index_workers == 0U || options.address_table_index_workers > 2U) {
        throw std::runtime_error("'options.address_table_index_workers' must be between 1 and 2.");
    }
    if (options.reference_pointer_alignment == 0U) {
        throw std::runtime_error("'options.reference_pointer_alignment' must be greater than zero.");
    }
    assign_path(object, "pattern_root", options.pattern_root);
    assign_path(object, "no_return_names_file", options.no_return_names_file);
    assign_path(object, "ascii_model_file", options.ascii_model_file);
    assign_path(object, "pdb_path", options.pdb_path);
    assign_string(object, "source_language", options.source_language);
    assign_path_array(object, "data_archive_paths", options.data_archive_paths);
    assign_path_array(object, "fid_database_paths", options.fid_database_paths);
    assign_uint64_array(object, "pdb_function_rvas", options.pdb_function_rvas);
    assign_call_fixup_rules(object, options.call_fixup_rules);

    std::size_t timeout_ms = static_cast<std::size_t>(options.decompiler_timeout.count());
    assign_unsigned(object, "decompiler_timeout_ms", timeout_ms);
    options.decompiler_timeout = std::chrono::milliseconds{timeout_ms};

    static const std::set<std::string, std::less<>> known{
        "respect_execute_flag", "restrict_disassembly_to_execute_memory", "disassemble_entry_points",
        "function_start_search", "function_start_pre_search", "function_start_after_code",
        "function_start_after_data", "subroutine_references", "reference", "data_reference",
        "scalar_operand_references", "stack", "constant_propagation", "non_returning_functions",
        "known_non_returning_functions", "discovered_non_returning_functions", "non_returning_repair_flow_damage",
        "create_analysis_bookmarks",
        "seed_provider_functions", "allow_shared_function_body", "create_only_thunks", "create_thunks_early",
        "create_stack_parameters",
        "non_return_threshold", "non_returning_evidence_workers", "maximum_disassembly_instructions",
        "retain_decoded_pcode",
        "maximum_events", "pattern_root",
        "no_return_names_file", "aggressive_instruction_finder", "apply_data_archives", "ascii_strings",
        "call_convention_id", "call_fixup_installer", "call_fixup_rules", "condense_filler_bytes", "create_address_tables",
        "decompiler_parameter_id", "decompiler_switch_analysis", "demangler_microsoft", "embedded_media",
        "external_entry_references", "function_id", "function_id_always_apply_labels", "function_id_ignore_database_filters",
        "pdb_msdia", "pdb_universal", "shared_return_calls",
        "shared_return_assume_contiguous_functions_only", "shared_return_allow_conditional_jumps",
        "variadic_function_signature_override", "windows_pe_x86_propagate_external_parameters",
        "windows_resource_reference", "x86_constant_reference", "aggressive_minimum_functions",
        "ascii_minimum_length", "ascii_alignment", "ascii_end_alignment", "reference_minimum_string_length",
        "reference_ascii_strings", "reference_unicode_strings", "reference_pointer_references",
        "reference_relocation_guide", "reference_align_strings", "reference_pointer_alignment",
        "ascii_require_null_termination",
        "ascii_allow_middle_references", "ascii_allow_existing_substrings", "ascii_search_accessible_memory",
        "ascii_force_model_reload", "ascii_model_file", "ascii_create_one_time", "filler_minimum_length",
        "filler_byte", "filler_auto_detect", "address_table_minimum_entries", "address_table_alignment",
        "address_table_pointer_alignment", "address_table_pointer_shift", "address_table_minimum_pointer_address",
        "address_table_maximum_distance", "address_table_index_workers", "address_table_create_bookmarks",
        "address_table_auto_label",
        "address_table_relocation_guide", "address_table_allow_offcuts", "function_id_minimum_instructions",
        "function_id_maximum_matches", "decompiler_timeout_ms", "data_archive_paths", "fid_database_paths",
        "pdb_path", "pdb_function_rvas", "source_language", "apply_source_language_archives",
        "demangler_apply_function_signatures", "demangler_apply_namespaces", "demangler_error_on_remaining_chars",
        "demangler_use_encoded_anonymous_namespace", "demangler_apply_udt_argument_type_tag"};
    for (const auto& [name, value] : object.items()) {
        static_cast<void>(value);
        if (!known.contains(name)) {
            throw std::runtime_error("Unknown analyzer option 'options." + name + "'.");
        }
    }
}

/// Rejects compact p-code listing mode when a selected analyzer still reads retained instruction p-code directly.
/// @param options Effective analyzer selection and storage policy after profile overrides have been applied.
/// @throws std::runtime_error When a p-code-dependent analyzer cannot honor on-demand reconstruction yet.
void validate_pcode_retention_options(const AnalysisOptions& options) {
    if (options.retain_decoded_pcode) {
        return;
    }
    if (options.constant_propagation || options.variadic_function_signature_override ||
        options.x86_constant_reference) {
        throw std::runtime_error(
            "options.retain_decoded_pcode=false is incompatible with Constant Propagation, "
            "Variadic Function Signature Override, and X86 Constant Reference; disable those analyzers or retain p-code.");
    }
}

/// Enables or disables one built-in analyzer through its AnalysisOptions gate.
/// @param options Analyzer option snapshot to mutate.
/// @param name Stable configuration key for the requested analyzer.
/// @param enabled Whether the analyzer is selected for this profile.
/// @return True when the key maps to a known analyzer or analyzer phase.
[[nodiscard]] bool set_analyzer_enabled(AnalysisOptions& options, std::string_view name, bool enabled) {
    if (name == "aggressive_instruction_finder") options.aggressive_instruction_finder = enabled;
    else if (name == "apply_data_archives") options.apply_data_archives = enabled;
    else if (name == "ascii_strings") options.ascii_strings = enabled;
    else if (name == "call_convention_id") options.call_convention_id = enabled;
    else if (name == "call_fixup_installer") options.call_fixup_installer = enabled;
    else if (name == "condense_filler_bytes") options.condense_filler_bytes = enabled;
    else if (name == "constant_propagation") options.constant_propagation = enabled;
    else if (name == "create_address_tables") options.create_address_tables = enabled;
    else if (name == "data_reference") options.data_reference = enabled;
    else if (name == "decompiler_parameter_id") options.decompiler_parameter_id = enabled;
    else if (name == "decompiler_switch_analysis") options.decompiler_switch_analysis = enabled;
    else if (name == "demangler_microsoft") options.demangler_microsoft = enabled;
    else if (name == "disassemble_entry_points") options.disassemble_entry_points = enabled;
    else if (name == "embedded_media") options.embedded_media = enabled;
    else if (name == "external_entry_references") options.external_entry_references = enabled;
    else if (name == "function_id") options.function_id = enabled;
    else if (name == "function_start_search") options.function_start_search = enabled;
    else if (name == "function_start_pre_search") options.function_start_pre_search = enabled;
    else if (name == "function_start_after_code") options.function_start_after_code = enabled;
    else if (name == "function_start_after_data") options.function_start_after_data = enabled;
    else if (name == "undefined_function_coverage") options.undefined_function_coverage = enabled;
    else if (name == "non_returning_functions_known") {
        options.known_non_returning_functions = enabled;
        if (enabled) {
            // Selecting either split phase must lift the retained compatibility gate unless options override it later.
            options.non_returning_functions = true;
        }
    }
    else if (name == "non_returning_functions_discovered") {
        options.discovered_non_returning_functions = enabled;
        if (enabled) {
            options.non_returning_functions = true;
        }
    }
    else if (name == "pdb_msdia") options.pdb_msdia = enabled;
    else if (name == "pdb_universal") options.pdb_universal = enabled;
    else if (name == "reference") options.reference = enabled;
    else if (name == "scalar_operand_references") options.scalar_operand_references = enabled;
    else if (name == "shared_return_calls") options.shared_return_calls = enabled;
    else if (name == "stack") options.stack = enabled;
    else if (name == "subroutine_references") options.subroutine_references = enabled;
    else if (name == "variadic_function_signature_override") options.variadic_function_signature_override = enabled;
    else if (name == "windows_pe_x86_propagate_external_parameters")
        options.windows_pe_x86_propagate_external_parameters = enabled;
    else if (name == "windows_resource_reference") options.windows_resource_reference = enabled;
    else if (name == "x86_constant_reference") options.x86_constant_reference = enabled;
    else return false;
    return true;
}

/// Applies analyzer selections expressed as an array or a key-to-boolean object.
/// @param value JSON array of selected names or an object mapping names to booleans.
/// @param options Analyzer option snapshot to mutate.
/// @throws std::runtime_error When a key is unknown or a selection value has the wrong type.
void apply_analyzer_selection(const Json& value, AnalysisOptions& options) {
    if (value.is_array()) {
        set_all_analyzers(options, false);
        for (const auto& entry : value) {
            if (!entry.is_string()) {
                throw std::runtime_error("Every 'analyzers' array entry must be a string.");
            }
            const auto name = entry.get<std::string>();
            if (!set_analyzer_enabled(options, name, true)) {
                throw std::runtime_error("Unknown analyzer key '" + name + "'.");
            }
        }
        return;
    }
    if (!value.is_object()) {
        throw std::runtime_error("'analyzers' must be an array or an object of boolean selections.");
    }
    for (const auto& [name, enabled_value] : value.items()) {
        if (!enabled_value.is_boolean()) {
            throw std::runtime_error("'analyzers." + name + "' must be true or false.");
        }
        const bool enabled = enabled_value.get<bool>();
        if (name == "all") {
            set_all_analyzers(options, enabled);
        } else if (!set_analyzer_enabled(options, name, enabled)) {
            throw std::runtime_error("Unknown analyzer key 'analyzers." + name + "'.");
        }
    }
}

/// Reads a JSON object from disk with a path-specific error message.
/// @param path File to read and parse as JSON.
/// @return Parsed JSON value.
/// @throws std::runtime_error When the file cannot be read or contains malformed JSON.
[[nodiscard]] Json read_json_file(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Could not open analyzer configuration '" + path.string() + "'.");
    }
    try {
        return Json::parse(input);
    } catch (const Json::exception& error) {
        throw std::runtime_error("Could not parse analyzer configuration '" + path.string() + "': " + error.what());
    }
}

/// Resolves a user path against the current directory and then the CLI executable directory.
/// @param requested User-provided absolute or relative path.
/// @param executable_directory Directory containing the CLI executable.
/// @return The first existing candidate, or the current-directory candidate when none exist.
[[nodiscard]] std::filesystem::path resolve_user_path(const std::filesystem::path& requested,
                                                      const std::filesystem::path& executable_directory) {
    if (requested.is_absolute()) {
        return requested;
    }
    const auto current_candidate = std::filesystem::current_path() / requested;
    if (std::filesystem::exists(current_candidate)) {
        return current_candidate;
    }
    const auto executable_candidate = executable_directory / requested;
    if (std::filesystem::exists(executable_candidate)) {
        return executable_candidate;
    }
    return current_candidate;
}

/// Resolves the repository-default oracle by checking the working directory and executable ancestors.
/// @param executable_directory Directory containing the running CLI executable.
/// @return Existing default oracle file, or an absolute candidate path for a useful validation error.
[[nodiscard]] std::filesystem::path resolve_default_oracle(const std::filesystem::path& executable_directory) {
    const std::filesystem::path relative =
        "tests/ghidra_analysis_oracle/data/report/ghidra_mcp/functions.json";
    auto current = std::filesystem::current_path();
    for (std::size_t depth = 0; depth < 8U; ++depth) {
        const auto candidate = current / relative;
        if (std::filesystem::is_regular_file(candidate)) {
            return candidate;
        }
        if (!current.has_parent_path() || current.parent_path() == current) {
            break;
        }
        current = current.parent_path();
    }
    current = executable_directory;
    for (std::size_t depth = 0; depth < 8U; ++depth) {
        const auto candidate = current / relative;
        if (std::filesystem::is_regular_file(candidate)) {
            return candidate;
        }
        if (!current.has_parent_path() || current.parent_path() == current) {
            break;
        }
        current = current.parent_path();
    }
    return std::filesystem::absolute(executable_directory / relative);
}

/// Reads and validates a non-negative integer member in a profile document.
/// @param object JSON object containing the optional member.
/// @param name Member name used in the profile schema and diagnostics.
/// @param target Destination value to update when the member exists.
/// @throws std::runtime_error When a present value is negative or not an integer.
void assign_profile_size(const Json& object, std::string_view name, std::size_t& target) {
    const auto iterator = object.find(std::string{name});
    if (iterator == object.end()) {
        return;
    }
    if (!iterator->is_number_integer()) {
        throw std::runtime_error("'" + std::string{name} + "' must be a non-negative integer.");
    }
    if (iterator->is_number_unsigned()) {
        const auto parsed = iterator->get<std::uint64_t>();
        if (parsed > std::numeric_limits<std::size_t>::max()) {
            throw std::runtime_error("'" + std::string{name} + "' is outside the supported range.");
        }
        target = static_cast<std::size_t>(parsed);
        return;
    }
    const auto parsed = iterator->get<std::int64_t>();
    if (parsed < 0) {
        throw std::runtime_error("'" + std::string{name} + "' cannot be negative.");
    }
    target = static_cast<std::size_t>(parsed);
}

/// Reads and validates an optional boolean member in a profile document.
/// @param object JSON object containing the optional member.
/// @param name Member name used in the profile schema and diagnostics.
/// @param target Destination value to update when the member exists.
/// @throws std::runtime_error When a present value is not a JSON boolean.
void assign_profile_bool(const Json& object, std::string_view name, bool& target) {
    const auto iterator = object.find(std::string{name});
    if (iterator == object.end()) {
        return;
    }
    if (!iterator->is_boolean()) {
        throw std::runtime_error("'" + std::string{name} + "' must be true or false.");
    }
    target = iterator->get<bool>();
}

/// Parses command-line tokens into a session seed and explicit overrides.
/// @param argc Number of process arguments.
/// @param argv Process argument array, including the executable path at index zero.
/// @return Parsed benchmark settings and command-line override values.
/// @throws std::runtime_error When required values are absent or an option is malformed.
[[nodiscard]] CliConfiguration parse_command_line_impl(int argc, char* const argv[]) {
    CliConfiguration configuration;
    if (argc > 0 && argv[0] != nullptr) {
        configuration.executable_directory = std::filesystem::absolute(argv[0]).parent_path();
    } else {
        configuration.executable_directory = std::filesystem::current_path();
    }
    bool executable_was_set = false;
    bool configuration_was_set = false;
    for (int index = 1; index < argc; ++index) {
        const std::string_view argument{argv[index]};
        if (argument == "--help" || argument == "-h" || argument == "/?") {
            configuration.help_requested = true;
            continue;
        }
        if (argument == "--exe" || argument == "-e") {
            configuration.executable_path = required_value(argc, argv, index, argument);
            executable_was_set = true;
            continue;
        }
        if (argument == "--config" || argument == "--profile" || argument == "-c") {
            configuration.configuration_identifier = required_value(argc, argv, index, argument);
            configuration_was_set = true;
            continue;
        }
        if (argument == "--oracle") {
            const auto value = required_value(argc, argv, index, argument);
            configuration.oracle_override = true;
            if (value == "none" || value == "off") {
                configuration.oracle_disabled_override = true;
                configuration.oracle_path_override.reset();
            } else {
                configuration.oracle_disabled_override = false;
                configuration.oracle_path_override = std::filesystem::path{value};
            }
            continue;
        }
        if (argument == "--no-oracle") {
            configuration.oracle_override = true;
            configuration.oracle_disabled_override = true;
            configuration.oracle_path_override.reset();
            continue;
        }
        if (argument == "--strings-oracle") {
            configuration.strings_oracle_override =
                std::filesystem::path{required_value(argc, argv, index, argument)};
            continue;
        }
        if (argument == "--repeat" || argument == "--repeat-count") {
            configuration.repeat_override = parse_size(required_value(argc, argv, index, argument), argument);
            continue;
        }
        if (argument == "--allowed-errors" || argument == "--max-errors") {
            configuration.oracle_error_override = parse_size(required_value(argc, argv, index, argument), argument);
            continue;
        }
        if (argument == "--progress-json") {
            configuration.progress_override =
                std::filesystem::path{required_value(argc, argv, index, argument)};
            continue;
        }
        if (argument == "--summary-json") {
            configuration.summary_override =
                std::filesystem::path{required_value(argc, argv, index, argument)};
            continue;
        }
        if (argument == "--native-bookmarks-json") {
            configuration.native_bookmarks_override =
                std::filesystem::path{required_value(argc, argv, index, argument)};
            continue;
        }
        if (argument == "--stack-variables-json") {
            configuration.stack_variables_override =
                std::filesystem::path{required_value(argc, argv, index, argument)};
            continue;
        }
        if (argument == "--stack-references-json") {
            configuration.stack_references_override =
                std::filesystem::path{required_value(argc, argv, index, argument)};
            continue;
        }
        if (argument == "--differential-report") {
            configuration.differential_report_override =
                std::filesystem::path{required_value(argc, argv, index, argument)};
            continue;
        }
        if (argument == "--strings-differential-report") {
            configuration.strings_differential_report_override =
                std::filesystem::path{required_value(argc, argv, index, argument)};
            continue;
        }
        if (argument == "--ghidra-trace") {
            configuration.ghidra_trace_override =
                std::filesystem::path{required_value(argc, argv, index, argument)};
            continue;
        }
        if (argument == "--ghidra-string-context") {
            configuration.ghidra_string_context_override =
                std::filesystem::path{required_value(argc, argv, index, argument)};
            continue;
        }
        if (argument == "--no-dashboard") {
            configuration.dashboard_enabled = false;
            continue;
        }
        if (argument == "--no-time-limit") {
            // A correctness run can explicitly opt out of the watchdog while keeping live progress reporting active.
            configuration.analysis_time_limit = std::chrono::milliseconds::zero();
            continue;
        }
        if (argument == "--no-telemetry") {
            // main() observes this before provider initialization; the parser retains it for CLI reporting.
            configuration.telemetry_disabled = true;
            continue;
        }
        if (!argument.empty() && argument.front() == '-') {
            throw std::runtime_error("Unknown CLI option '" + std::string{argument} + "'. Use --help for usage.");
        }
        if (!executable_was_set) {
            configuration.executable_path = argument;
            executable_was_set = true;
        } else if (!configuration_was_set) {
            configuration.configuration_identifier = argument;
            configuration_was_set = true;
        } else {
            throw std::runtime_error("Unexpected positional argument '" + std::string{argument} +
                                     "'. Use --help for usage.");
        }
    }
    if (!configuration.help_requested && !executable_was_set) {
        throw std::runtime_error("A target .exe is required. Use --exe <target.exe>.");
    }
    if (!configuration.executable_path.empty()) {
        configuration.executable_path = resolve_user_path(configuration.executable_path,
                                                           configuration.executable_directory);
        if (configuration.executable_path.extension() != ".exe" &&
            configuration.executable_path.extension() != ".EXE") {
            throw std::runtime_error("Target input must be a Windows .exe file: '" +
                                     configuration.executable_path.string() + "'.");
        }
        if (!std::filesystem::is_regular_file(configuration.executable_path)) {
            throw std::runtime_error("Target executable does not exist: '" +
                                     configuration.executable_path.string() + "'.");
        }
    }
    return configuration;
}

/// Resolves a profile alias or user path to an existing JSON configuration.
/// @param identifier Profile alias or file path supplied by the user.
/// @param executable_directory Directory containing the CLI binary and its copied profile files.
/// @return Existing JSON file path.
/// @throws std::runtime_error When no matching file can be found.
[[nodiscard]] std::filesystem::path resolve_profile_path(std::string_view identifier,
                                                          const std::filesystem::path& executable_directory) {
    std::filesystem::path requested{identifier};
    if (is_profile_name(identifier)) {
        requested = executable_directory / (std::string{identifier} + ".json");
    } else if (requested.extension().empty() && !std::filesystem::exists(requested)) {
        requested += ".json";
    }
    auto resolved = resolve_user_path(requested, executable_directory);
    if (std::filesystem::is_regular_file(resolved)) {
        return resolved;
    }
    if (is_profile_name(identifier)) {
        const auto beside_executable = executable_directory / (std::string{identifier} + ".json");
        if (std::filesystem::is_regular_file(beside_executable)) {
            return beside_executable;
        }
    }
    throw std::runtime_error("Analyzer configuration does not exist: '" + resolved.string() + "'.");
}

/// Reads and validates the profile JSON, applies command-line overrides, and resolves default paths.
/// @param configuration Parsed command-line settings updated in place with effective settings.
/// @throws std::runtime_error When configuration content or resolved paths are invalid.
void load_profile_configuration_impl(CliConfiguration& configuration) {
    configuration.configuration_path =
        resolve_profile_path(configuration.configuration_identifier, configuration.executable_directory);
    const Json document = read_json_file(configuration.configuration_path);
    if (!document.is_object()) {
        throw std::runtime_error("Analyzer configuration root must be a JSON object.");
    }
    const auto profile_iterator = document.find("profile");
    if (profile_iterator == document.end() || !profile_iterator->is_string()) {
        throw std::runtime_error("Analyzer configuration must contain a string 'profile' field.");
    }
    configuration.profile_name = profile_iterator->get<std::string>();
    apply_profile(configuration.analysis_options, configuration.profile_name);

    assign_profile_size(document, "repeat_count", configuration.repeat_count);
    assign_profile_size(document, "allowed_oracle_errors", configuration.allowed_oracle_errors);
    assign_profile_bool(document, "require_all_functions", configuration.require_all_functions);
    if (const auto oracle = document.find("oracle_path"); oracle != document.end()) {
        if (!oracle->is_string()) {
            throw std::runtime_error("'oracle_path' must be a path string or 'none'.");
        }
        const std::string value = oracle->get<std::string>();
        configuration.oracle_enabled = value != "none" && value != "off";
        configuration.oracle_path = configuration.oracle_enabled
                                        ? resolve_user_path(value, configuration.executable_directory)
                                        : std::filesystem::path{};
    }
    if (const auto progress = document.find("progress_json"); progress != document.end()) {
        if (!progress->is_string()) {
            throw std::runtime_error("'progress_json' must be a path string.");
        }
        configuration.progress_json_path = progress->get<std::string>();
    }
    if (const auto summary = document.find("summary_json"); summary != document.end()) {
        if (!summary->is_string()) {
            throw std::runtime_error("'summary_json' must be a path string.");
        }
        configuration.summary_json_path = summary->get<std::string>();
    }
    if (const auto trace_addresses = document.find("trace_addresses"); trace_addresses != document.end()) {
        if (!trace_addresses->is_array()) {
            throw std::runtime_error("'trace_addresses' must be an array of hexadecimal address strings.");
        }
        configuration.trace_addresses.clear();
        for (const auto& trace_address : *trace_addresses) {
            if (!trace_address.is_string()) {
                throw std::runtime_error("Every 'trace_addresses' entry must be a hexadecimal string.");
            }
            const Address address = parse_trace_address(trace_address.get_ref<const std::string&>());
            if (std::ranges::find(configuration.trace_addresses, address) == configuration.trace_addresses.end()) {
                configuration.trace_addresses.push_back(address);
            }
        }
    }
    if (const auto analyzers = document.find("analyzers"); analyzers != document.end()) {
        apply_analyzer_selection(*analyzers, configuration.analysis_options);
    }
    if (const auto options = document.find("options"); options != document.end()) {
        apply_analysis_options(*options, configuration.analysis_options);
    }
    validate_pcode_retention_options(configuration.analysis_options);
    configuration.analyzer_cache_configuration_identity = stable_profile_digest(document.dump());

    if (configuration.oracle_override) {
        if (configuration.oracle_disabled_override) {
            configuration.oracle_enabled = false;
            configuration.oracle_path.clear();
        } else if (configuration.oracle_path_override) {
            configuration.oracle_enabled = true;
            configuration.oracle_path =
                resolve_user_path(*configuration.oracle_path_override, configuration.executable_directory);
        }
    } else if (configuration.oracle_enabled && configuration.oracle_path.empty()) {
        configuration.oracle_path = resolve_default_oracle(configuration.executable_directory);
    }
    if (!configuration.oracle_enabled) {
        configuration.oracle_path.clear();
    } else if (!std::filesystem::is_regular_file(configuration.oracle_path)) {
        throw std::runtime_error("Function oracle file does not exist: '" + configuration.oracle_path.string() +
                                 "'. Pass --oracle <functions.json> or --no-oracle.");
    }
    if (configuration.strings_oracle_override) {
        configuration.strings_oracle_path =
            resolve_user_path(*configuration.strings_oracle_override, configuration.executable_directory);
        if (!std::filesystem::is_regular_file(configuration.strings_oracle_path)) {
            throw std::runtime_error("String oracle file does not exist: '" +
                                     configuration.strings_oracle_path.string() + "'. Pass --strings-oracle <strings.json>.");
        }
    }
    if (configuration.repeat_override) {
        configuration.repeat_count = *configuration.repeat_override;
    }
    if (configuration.oracle_error_override) {
        configuration.allowed_oracle_errors = *configuration.oracle_error_override;
    }
    if (configuration.progress_override) {
        configuration.progress_json_path = *configuration.progress_override;
    }
    if (configuration.summary_override) {
        configuration.summary_json_path = *configuration.summary_override;
    }
    if (configuration.native_bookmarks_override && configuration.native_bookmarks_override->is_relative()) {
        configuration.native_bookmarks_override = std::filesystem::absolute(
            std::filesystem::current_path() / *configuration.native_bookmarks_override);
    }
    if (configuration.stack_variables_override && configuration.stack_variables_override->is_relative()) {
        configuration.stack_variables_override = std::filesystem::absolute(
            std::filesystem::current_path() / *configuration.stack_variables_override);
    }
    if (configuration.stack_references_override && configuration.stack_references_override->is_relative()) {
        configuration.stack_references_override = std::filesystem::absolute(
            std::filesystem::current_path() / *configuration.stack_references_override);
    }
    if (configuration.differential_report_override) {
        configuration.differential_report_directory = *configuration.differential_report_override;
    }
    if (configuration.strings_differential_report_override) {
        configuration.strings_differential_report_directory = *configuration.strings_differential_report_override;
    }
    if (configuration.ghidra_trace_override) {
        configuration.ghidra_trace_path = *configuration.ghidra_trace_override;
    }
    if (configuration.ghidra_string_context_override) {
        configuration.ghidra_string_context_path = *configuration.ghidra_string_context_override;
    }
    if (configuration.repeat_count == 0U || configuration.repeat_count > 1000U) {
        throw std::runtime_error("'repeat_count' must be between 1 and 1000.");
    }
    if (configuration.progress_json_path.is_relative()) {
        configuration.progress_json_path =
            std::filesystem::absolute(std::filesystem::current_path() / configuration.progress_json_path);
    }
    if (configuration.summary_json_path.is_relative()) {
        configuration.summary_json_path =
            std::filesystem::absolute(std::filesystem::current_path() / configuration.summary_json_path);
    }
    if (configuration.differential_report_directory &&
        configuration.differential_report_directory->is_relative()) {
        configuration.differential_report_directory = std::filesystem::absolute(
            std::filesystem::current_path() / *configuration.differential_report_directory);
    }
    if (configuration.strings_differential_report_directory &&
        configuration.strings_differential_report_directory->is_relative()) {
        configuration.strings_differential_report_directory = std::filesystem::absolute(
            std::filesystem::current_path() / *configuration.strings_differential_report_directory);
    }
    if (!configuration.ghidra_trace_path.empty() && configuration.ghidra_trace_path.is_relative()) {
        configuration.ghidra_trace_path =
            std::filesystem::absolute(std::filesystem::current_path() / configuration.ghidra_trace_path);
    }
    if (!configuration.ghidra_string_context_path.empty() &&
        configuration.ghidra_string_context_path.is_relative()) {
        configuration.ghidra_string_context_path =
            std::filesystem::absolute(std::filesystem::current_path() / configuration.ghidra_string_context_path);
    }
    if (configuration.differential_report_directory && !configuration.oracle_enabled) {
        throw std::runtime_error("--differential-report requires an enabled --oracle so function differences can be identified.");
    }
    if (configuration.strings_differential_report_directory && configuration.strings_oracle_path.empty()) {
        throw std::runtime_error("--strings-differential-report requires --strings-oracle.");
    }
    if (!configuration.ghidra_trace_path.empty() &&
        !std::filesystem::is_regular_file(configuration.ghidra_trace_path)) {
        throw std::runtime_error("Ghidra differential trace does not exist: '" + configuration.ghidra_trace_path.string() + "'.");
    }
    if (!configuration.ghidra_string_context_path.empty() &&
        !std::filesystem::is_regular_file(configuration.ghidra_string_context_path)) {
        throw std::runtime_error("Ghidra string context does not exist: '" +
                                 configuration.ghidra_string_context_path.string() + "'.");
    }
    if (!configuration.ghidra_string_context_path.empty() &&
        ((!configuration.differential_report_directory &&
          !configuration.strings_differential_report_directory) || configuration.strings_oracle_path.empty())) {
        throw std::runtime_error(
            "--ghidra-string-context requires a differential report directory and --strings-oracle.");
    }
}

/// Returns concise command-line usage text for both the console and the README.
/// @return Stable usage text describing target, profile, oracle, benchmark, and output arguments.
[[nodiscard]] std::string_view usage_text_impl() noexcept {
    return R"(Analyzer benchmark CLI

Usage:
  analyzer_cli <target.exe> [all|default|minimal|config.json] [options]
  analyzer_cli --exe <target.exe> --config <profile|config.json> [options]

Options:
  -e, --exe <path>              Target Windows executable to analyze.
  -c, --config <name|path>      Profile name or JSON configuration; default: default.
      --oracle <path|none>      functions.json oracle; default: repository oracle.
      --no-oracle               Disable oracle verification.
      --strings-oracle <path>   Compare native string mutations with Ghidra strings.json.
      --repeat <count>          Run fresh analysis passes sequentially; default: 1.
      --allowed-errors <count>  Oracle mismatches tolerated per pass; default: 0.
      --progress-json <path>    Detailed live progress file; default: analyzer_progress.json.
      --summary-json <path>     Final per-run and averaged report; default: summary.json.
      --native-bookmarks-json <path> Export final native bookmark rows for address/category comparison.
      --stack-variables-json <path> Export final native stack-variable rows for per-function comparison.
      --stack-references-json <path> Export native stack references with instruction addresses and offsets.
      --differential-report <dir> Write function and, with --strings-oracle, string differential dossiers.
      --strings-differential-report <dir> Write string mismatch dossiers without requiring a function oracle.
      --ghidra-trace <path>     Correlate Java-side differential events from the paired Ghidra run.
      --ghidra-string-context <path> Add targeted Ghidra Listing evidence to string mismatch dossiers.
      --no-dashboard            Disable the refreshed terminal dashboard.
      --no-time-limit           Disable the per-pass watchdog; progress reporting remains active.
      --no-telemetry             Disable OTLP spans, logs, and metrics for this process.
  The analysis limit defaults to 50 minutes; --no-time-limit disables it. Bounded runs retain a two-second cancellation grace.
  -h, --help                    Show this help.
)";
}

} // namespace detail

/// Parses command-line arguments into a validated session seed.
/// @param argc Number of process arguments.
/// @param argv Process argument array, including the executable path at index zero.
/// @return Parsed benchmark settings and command-line override values.
/// @throws std::runtime_error When the command line contains malformed or missing values.
export CliConfiguration parse_command_line(int argc, char* const argv[]) {
    return detail::parse_command_line_impl(argc, argv);
}

/// Expands the selected JSON profile and applies command-line overrides.
/// @param configuration Parsed command-line settings updated in place with effective settings.
/// @throws std::runtime_error When configuration content or resolved paths are invalid.
export void load_profile_configuration(CliConfiguration& configuration) {
    detail::load_profile_configuration_impl(configuration);
}

/// Returns CLI usage text.
/// @return Help text printed by the executable.
export [[nodiscard]] std::string_view usage_text() noexcept {
    return detail::usage_text_impl();
}

} // namespace recode::analyzer::cli
