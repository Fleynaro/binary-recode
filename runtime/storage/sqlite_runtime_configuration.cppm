// Module purpose: This module resolves independent SQLite mmap and in-memory projection switches from process and
// dotenv configuration. It validates both settings at backend startup so every project session uses one immutable,
// traceable storage policy.
export module recode.runtime.storage.sqlite_runtime_configuration;

import std;

export namespace recode::runtime::storage {

/// Environment variable selecting whether SQLite may memory-map file-backed database pages.
inline constexpr std::string_view sqlite_mmap_enabled_environment_variable{"RECODE_SQLITE_MMAP_ENABLED"};
/// Environment variable selecting an ephemeral, fully in-memory SQLite projection.
inline constexpr std::string_view sqlite_ram_mode_environment_variable{"RECODE_SQLITE_RAM_MODE"};
/// Environment variable selecting whether generated MASM `.ERR` directives should be comments.
inline constexpr std::string_view masm_non_strict_errors_environment_variable{"RECODE_MASM_NON_STRICT_ERRORS"};

/// Identifies where one SQLite setting was resolved from.
enum class SqliteConfigurationSource {
    /// The documented built-in default applies because no override was configured.
    default_value,
    /// The override was supplied directly in the backend process environment.
    process_environment,
    /// The override was read from the `.env` file beside the backend executable.
    executable_dotenv,
    /// The override was read from the backend's current-working-directory `.env` file.
    working_directory_dotenv,
};

/// Carries validated SQLite startup settings and the provenance of each independent switch.
struct SqliteRuntimeConfiguration final {
    /// Whether the materialized SQLite projection should be a process-local in-memory database.
    bool ram_mode{};
    /// Whether file-backed SQLite connections should request memory-mapped database reads; enabled by default.
    bool mmap_enabled{true};
    /// Configuration source selected for the in-memory projection setting.
    SqliteConfigurationSource ram_mode_source{SqliteConfigurationSource::default_value};
    /// Configuration source selected for the mmap setting.
    SqliteConfigurationSource mmap_source{SqliteConfigurationSource::default_value};
    /// True when the selected in-memory projection override was malformed and disk-backed mode was retained.
    bool invalid_ram_mode_override{};
    /// True when the selected mmap override was malformed and mmap's enabled default was retained.
    bool invalid_mmap_override{};
};

/// Returns a bounded source label for startup telemetry.
/// @param source Configuration source selected for one SQLite switch.
/// @return One fixed source name without the configured value.
[[nodiscard]] constexpr std::string_view sqlite_configuration_source_name(
    SqliteConfigurationSource source) noexcept {
    switch (source) {
        case SqliteConfigurationSource::default_value:
            return "default";
        case SqliteConfigurationSource::process_environment:
            return "process_environment";
        case SqliteConfigurationSource::executable_dotenv:
            return "executable_dotenv";
        case SqliteConfigurationSource::working_directory_dotenv:
            return "working_directory_dotenv";
    }
    return "default";
}

/// Trims the ASCII whitespace accepted around dotenv keys and boolean values.
/// @param value Text view whose surrounding spaces, tabs, or carriage returns should be removed.
/// @return A view of the non-whitespace portion, or an empty view when it contains only whitespace.
[[nodiscard]] std::string_view trim_sqlite_setting(std::string_view value) noexcept {
    constexpr std::string_view whitespace{" \t\r\n"};
    const auto first = value.find_first_not_of(whitespace);
    if (first == std::string_view::npos)
        return {};
    const auto last = value.find_last_not_of(whitespace);
    return value.substr(first, last - first + 1U);
}

/// Compares one boolean spelling using ASCII case-insensitive matching.
/// @param value Configured value after whitespace and optional quote removal.
/// @param expected Accepted lowercase spelling.
/// @return True when the input matches the spelling without locale-dependent conversion.
[[nodiscard]] bool equals_sqlite_setting(std::string_view value, std::string_view expected) noexcept {
    if (value.size() != expected.size())
        return false;
    for (std::size_t index = 0U; index < value.size(); ++index) {
        auto character = static_cast<unsigned char>(value[index]);
        if (character >= 'A' && character <= 'Z')
            character = static_cast<unsigned char>(character - 'A' + 'a');
        if (character != static_cast<unsigned char>(expected[index]))
            return false;
    }
    return true;
}

/// Parses the accepted boolean spellings without treating malformed input as enabled.
/// @param value Configured value after dotenv quote removal.
/// @return The selected boolean, or no value for an unsupported spelling.
[[nodiscard]] std::optional<bool> parse_sqlite_boolean(std::string_view value) noexcept {
    value = trim_sqlite_setting(value);
    if (value == "1" || equals_sqlite_setting(value, "true") || equals_sqlite_setting(value, "on"))
        return true;
    if (value == "0" || equals_sqlite_setting(value, "false") || equals_sqlite_setting(value, "off"))
        return false;
    return std::nullopt;
}

/// Finds the final assignment for one key in a dotenv file's contents.
/// @param contents Complete dotenv file contents, which remain owned by the caller.
/// @param key Exact variable name whose last assignment should be returned.
/// @return The final configured value, including an empty view when the key is explicitly blank.
[[nodiscard]] std::optional<std::string_view> dotenv_sqlite_setting(std::string_view contents,
                                                                     std::string_view key) noexcept {
    std::optional<std::string_view> configured_value;
    std::size_t line_start{};
    while (line_start <= contents.size()) {
        const auto line_end = contents.find('\n', line_start);
        auto entry = trim_sqlite_setting(contents.substr(
            line_start, line_end == std::string_view::npos ? contents.size() - line_start : line_end - line_start));
        // Windows-created dotenv files may carry a UTF-8 signature before the first key name.
        if (entry.starts_with("\xEF\xBB\xBF"))
            entry.remove_prefix(3U);
        // Accept the shell-style export prefix already supported by backend-local dotenv configuration.
        if (entry.starts_with("export "))
            entry = trim_sqlite_setting(entry.substr(7U));
        if (!entry.empty() && !entry.starts_with('#')) {
            const auto separator = entry.find('=');
            if (separator != std::string_view::npos && trim_sqlite_setting(entry.substr(0U, separator)) == key) {
                auto value = trim_sqlite_setting(entry.substr(separator + 1U));
                if (value.size() >= 2U &&
                    ((value.front() == '"' && value.back() == '"') ||
                     (value.front() == '\'' && value.back() == '\'')))
                    value = value.substr(1U, value.size() - 2U);
                configured_value = value;
            }
        }
        if (line_end == std::string_view::npos)
            break;
        line_start = line_end + 1U;
    }
    return configured_value;
}

/// Holds the selected boolean and configuration source before applying a setting-specific default.
struct ResolvedSqliteBoolean final {
    /// Parsed setting, or the supplied documented default when absent or invalid.
    bool value{};
    /// Source that supplied the selected or invalid value.
    SqliteConfigurationSource source{SqliteConfigurationSource::default_value};
    /// True only when a present override could not be parsed.
    bool invalid_override{};
};

/// Applies process-environment, executable-dotenv, working-directory-dotenv, then setting-specific default precedence.
/// @param process_override Optional raw process-environment value, which takes precedence when present.
/// @param key Exact dotenv and process variable name used for this setting.
/// @param executable_dotenv Optional contents of the executable-adjacent `.env` file.
/// @param working_directory_dotenv Optional contents of the current-working-directory `.env` file.
/// @param default_value Documented setting value used when no valid override is present.
/// @return Parsed value, source, and whether malformed input fell back to the documented default.
[[nodiscard]] ResolvedSqliteBoolean resolve_sqlite_boolean(
    std::optional<std::string_view> process_override, std::string_view key,
    std::optional<std::string_view> executable_dotenv, std::optional<std::string_view> working_directory_dotenv,
    bool default_value) noexcept {
    auto configured_value = process_override;
    auto source = SqliteConfigurationSource::process_environment;
    // A process value is an explicit launch override; the executable file outranks the working-directory fallback.
    if (!configured_value && executable_dotenv) {
        configured_value = dotenv_sqlite_setting(*executable_dotenv, key);
        source = SqliteConfigurationSource::executable_dotenv;
    }
    if (!configured_value && working_directory_dotenv) {
        configured_value = dotenv_sqlite_setting(*working_directory_dotenv, key);
        source = SqliteConfigurationSource::working_directory_dotenv;
    }
    if (!configured_value)
        return {default_value, SqliteConfigurationSource::default_value, false};

    const auto parsed = parse_sqlite_boolean(*configured_value);
    if (!parsed)
        return {default_value, source, true};
    return {*parsed, source, false};
}

/// Reads one dotenv file as owned text for later setting extraction.
/// @param path File path to open; a missing or unreadable file is treated as no local override.
/// @return The contents when the complete read succeeds, or no value when the file cannot be read.
[[nodiscard]] std::optional<std::string> read_sqlite_dotenv(const std::filesystem::path& path) {
    std::ifstream input{path, std::ios::binary};
    if (!input)
        return std::nullopt;
    std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    if (input.bad())
        return std::nullopt;
    return contents;
}

/// Resolves RAM mode and mmap independently while sharing the documented dotenv precedence.
/// @param ram_mode_process_override Optional process value for `RECODE_SQLITE_RAM_MODE`.
/// @param mmap_process_override Optional process value for `RECODE_SQLITE_MMAP_ENABLED`.
/// @param executable_dotenv Optional executable-adjacent `.env` contents.
/// @param working_directory_dotenv Optional current-working-directory `.env` contents.
/// @return Validated settings; RAM mode defaults off and mmap defaults on.
[[nodiscard]] SqliteRuntimeConfiguration resolve_sqlite_runtime_configuration(
    std::optional<std::string_view> ram_mode_process_override,
    std::optional<std::string_view> mmap_process_override,
    std::optional<std::string_view> executable_dotenv,
    std::optional<std::string_view> working_directory_dotenv) noexcept {
    const auto ram = resolve_sqlite_boolean(ram_mode_process_override, sqlite_ram_mode_environment_variable,
                                            executable_dotenv, working_directory_dotenv, false);
    const auto mmap = resolve_sqlite_boolean(mmap_process_override, sqlite_mmap_enabled_environment_variable,
                                             executable_dotenv, working_directory_dotenv, true);
    return {ram.value, mmap.value, ram.source, mmap.source, ram.invalid_override, mmap.invalid_override};
}

/// Loads both SQLite switches from the backend process and supported dotenv locations.
/// @param preferred_file Executable-adjacent `.env` path, or empty when none is known.
/// @return Validated startup configuration; unreadable or absent files do not define overrides.
[[nodiscard]] SqliteRuntimeConfiguration load_sqlite_runtime_configuration(
    const std::filesystem::path& preferred_file) {
    const char* process_ram_value = std::getenv(sqlite_ram_mode_environment_variable.data());
    const char* process_mmap_value = std::getenv(sqlite_mmap_enabled_environment_variable.data());
    const auto ram_override = process_ram_value == nullptr
                                  ? std::nullopt
                                  : std::optional<std::string_view>{process_ram_value};
    const auto mmap_override = process_mmap_value == nullptr
                                   ? std::nullopt
                                   : std::optional<std::string_view>{process_mmap_value};

    const auto executable_contents = preferred_file.empty() ? std::nullopt : read_sqlite_dotenv(preferred_file);
    std::optional<std::string> working_directory_contents;
    std::error_code current_path_error;
    const auto working_directory = std::filesystem::current_path(current_path_error);
    if (!current_path_error) {
        const auto working_file = working_directory / ".env";
        // Do not parse the same file twice when the backend runs from its output directory.
        if (preferred_file.empty() || preferred_file.lexically_normal() != working_file.lexically_normal())
            working_directory_contents = read_sqlite_dotenv(working_file);
    }

    const auto executable_view = executable_contents ? std::optional<std::string_view>{*executable_contents}
                                                     : std::nullopt;
    const auto working_directory_view = working_directory_contents
                                            ? std::optional<std::string_view>{*working_directory_contents}
                                            : std::nullopt;
    return resolve_sqlite_runtime_configuration(ram_override, mmap_override, executable_view, working_directory_view);
}

/// Applies process, executable-adjacent dotenv, working-directory dotenv, then default precedence for MASM mode.
/// @param process_override Optional process environment value.
/// @param executable_dotenv Optional executable-adjacent `.env` contents.
/// @param working_directory_dotenv Optional current-working-directory `.env` contents.
/// @return Whether `.ERR` directives are comments; defaults to enabled when unset or malformed.
[[nodiscard]] bool resolve_masm_non_strict_errors(std::optional<std::string_view> process_override,
                                                  std::optional<std::string_view> executable_dotenv,
                                                  std::optional<std::string_view> working_directory_dotenv) noexcept {
    return resolve_sqlite_boolean(process_override, masm_non_strict_errors_environment_variable,
                                  executable_dotenv, working_directory_dotenv, true)
        .value;
}

/// Loads the MASM error-directive mode from process, executable-adjacent dotenv, or working-directory dotenv.
/// @param preferred_file Executable-adjacent `.env` path, or empty when none is known.
/// @return Whether `.ERR` directives are comments; defaults to enabled when unset or malformed.
[[nodiscard]] bool load_masm_non_strict_errors(const std::filesystem::path& preferred_file) {
    const char* process_value = std::getenv(masm_non_strict_errors_environment_variable.data());
    const auto process_override = process_value == nullptr
                                      ? std::nullopt
                                      : std::optional<std::string_view>{process_value};
    const auto executable_contents = preferred_file.empty() ? std::nullopt : read_sqlite_dotenv(preferred_file);
    std::optional<std::string> working_directory_contents;
    std::error_code current_path_error;
    const auto working_directory = std::filesystem::current_path(current_path_error);
    if (!current_path_error) {
        const auto working_file = working_directory / ".env";
        if (preferred_file.empty() || preferred_file.lexically_normal() != working_file.lexically_normal())
            working_directory_contents = read_sqlite_dotenv(working_file);
    }
    const auto executable_view = executable_contents ? std::optional<std::string_view>{*executable_contents}
                                                    : std::nullopt;
    const auto working_directory_view = working_directory_contents
                                            ? std::optional<std::string_view>{*working_directory_contents}
                                            : std::nullopt;
    return resolve_masm_non_strict_errors(process_override, executable_view, working_directory_view);
}

} // namespace recode::runtime::storage
