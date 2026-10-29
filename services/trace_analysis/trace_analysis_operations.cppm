// Module purpose: Deserializes compact trace-statistics plans, expands file groups, evaluates provider-neutral address
// set expressions, and atomically persists one reusable result. Filesystem selection and JSON interpretation stay in
// the independent trace-analysis service so RPC and VS Code only submit a plan path.
module;

#include <nlohmann/json.hpp>

export module recode.service.trace_analysis_operations;

import std;
import recode.core.trace_analysis;
import recode.core.diagnostics;
import recode.core.contracts.operation;
import recode.service.trace_analysis;
import recode.service.trace_analysis_json;

export namespace recode::services::trace_analysis {

namespace core = recode::core;

/// Selects one merge operation used to combine sparse address sets.
enum class TraceStatisticsSetOperation : std::uint8_t {
    /// Retains addresses present in the left input and absent from the right input.
    difference,
    /// Retains addresses present in every input.
    intersection,
    /// Retains addresses present in at least one input.
    union_set,
};

/// Describes a JSON-file group selected from one directory or one path glob.
struct TraceStatisticsFileGroup final {
    /// Directory scanned by the group when this field is selected.
    std::filesystem::path directory;
    /// Glob applied to relative paths under `directory`, or an absolute/plan-relative glob path.
    std::string pattern;
    /// Whether a directory group descends into child directories.
    bool recursive{};
    /// True when `pattern` is rooted as a path glob rather than a directory-relative file pattern.
    bool absolute_glob{};
};

/// Represents one input file, file group, or recursively nested Boolean operation.
struct TraceStatisticsExpression final {
    /// Selects which expression payload is populated.
    enum class Kind : std::uint8_t {
        /// One statistics JSON file.
        file,
        /// A group of statistics files whose values are unioned.
        files,
        /// A Boolean operation over nested expressions or a file group.
        operation,
    };

    /// Expression payload discriminator.
    Kind kind{Kind::file};
    /// Absolute or AST-relative statistics input path for a file leaf.
    std::filesystem::path file;
    /// Directory or glob definition for a grouped leaf or grouped operation.
    TraceStatisticsFileGroup group;
    /// Operation used when `kind` is `operation`.
    TraceStatisticsSetOperation operation{TraceStatisticsSetOperation::union_set};
    /// Child expressions for a variadic union/intersection or binary difference.
    std::vector<TraceStatisticsExpression> arguments;
};

/// Holds the deserialized top-level plan and its resolved file locations.
struct TraceStatisticsPlan final {
    /// Canonical path of the plan document; relative inputs and outputs resolve from its parent.
    std::filesystem::path source_path;
    /// Optional absolute result path; omission selects a generated sibling filename.
    std::optional<std::filesystem::path> output_path;
    /// Root Boolean expression evaluated by the operation service.
    TraceStatisticsExpression expression;
};

namespace trace_operation_detail {

/// Maximum plan-document size retained by the JSON DOM parser.
inline constexpr std::size_t maximum_plan_bytes = 1024U * 1024U;
/// Maximum nested expression depth accepted before recursive descent can consume unbounded stack.
inline constexpr std::size_t maximum_expression_depth = 128U;
/// Maximum AST nodes accepted in one plan.
inline constexpr std::size_t maximum_expression_nodes = 10'000U;
/// Maximum matching files retained while sorting deterministic group expansion results.
inline constexpr std::size_t maximum_group_files = 100'000U;
/// Maximum raw path spelling accepted from one plan field.
inline constexpr std::size_t maximum_path_bytes = 32U * 1024U;
/// Plan format discriminator supported by this service.
inline constexpr std::uint64_t plan_version = 1U;

/// Creates a parse diagnostic that identifies the plan grammar without including document contents.
/// @param message Short structural reason that the plan could not be accepted.
/// @return Structured JSON parse error safe to cross the RPC boundary.
[[nodiscard]] inline core::Error parse_error(std::string message) {
    return core::Error::make(core::DiagnosticCode::parse_failure,
                             "Invalid trace-statistics plan: " + std::move(message));
}

/// Rejects deeply nested JSON before the third-party DOM parser descends through it.
/// @param source Complete bounded plan document.
/// @return Success for balanced string-aware nesting within the supported limit.
[[nodiscard]] inline core::Result<void> validate_document_nesting(std::string_view source) {
    std::size_t depth{};
    bool in_string{};
    bool escaped{};
    for (const char character : source) {
        if (in_string) {
            if (escaped)
                escaped = false;
            else if (character == '\\')
                escaped = true;
            else if (character == '"')
                in_string = false;
            continue;
        }
        if (character == '"')
            in_string = true;
        else if (character == '{' || character == '[') {
            if (++depth > maximum_expression_depth + 16U)
                return std::unexpected(parse_error("JSON nesting exceeds the supported depth of 144"));
        } else if (character == '}' || character == ']') {
            if (depth == 0U)
                return std::unexpected(parse_error("closing delimiter has no matching opener"));
            --depth;
        }
    }
    if (in_string || depth != 0U)
        return std::unexpected(parse_error("document ends inside a string or an open JSON container"));
    return {};
}

/// Converts one untrusted UTF-8 path field and optionally resolves it against the plan directory.
/// @param spelling JSON string containing a filesystem path.
/// @param plan_directory Absolute parent directory of the plan document.
/// @return Normalized absolute path, or a parse error for an empty/oversized path.
[[nodiscard]] inline core::Result<std::filesystem::path> resolve_plan_path(std::string_view spelling,
                                                                           const std::filesystem::path& plan_directory) {
    if (spelling.empty() || spelling.size() > maximum_path_bytes)
        return std::unexpected(parse_error("path values must contain between 1 and 32768 UTF-8 bytes"));
    auto path = std::filesystem::u8path(spelling);
    if (!path.is_absolute())
        path = plan_directory / path;
    return path.lexically_normal();
}

/// Reads a required JSON string member and validates the UTF-8 path-sized bound.
/// @param object JSON object containing the selected member.
/// @param key Required property name.
/// @return Non-empty string value, or a plan parse diagnostic.
[[nodiscard]] inline core::Result<std::string> required_string(const nlohmann::json& object, std::string_view key) {
    const auto found = object.find(std::string{key});
    if (found == object.end() || !found->is_string())
        return std::unexpected(parse_error("'" + std::string{key} + "' must be a string"));
    const auto value = found->get<std::string>();
    if (value.empty() || value.size() > maximum_path_bytes)
        return std::unexpected(parse_error("'" + std::string{key} + "' has an invalid length"));
    return value;
}

/// Converts a relative file-group selector into an absolute normalized selection descriptor.
/// @param value JSON directory/glob object from the plan.
/// @param plan_directory Absolute parent directory of the AST document.
/// @return Validated group selector, or a structural/path diagnostic.
[[nodiscard]] inline core::Result<TraceStatisticsFileGroup> parse_group(const nlohmann::json& value,
                                                                        const std::filesystem::path& plan_directory) {
    if (!value.is_object())
        return std::unexpected(parse_error("'files' must be an object with 'dir' or 'glob'"));
    const bool has_directory = value.contains("dir");
    const bool has_glob = value.contains("glob");
    if (has_directory == has_glob)
        return std::unexpected(parse_error("a file group must contain exactly one of 'dir' and 'glob'"));
    TraceStatisticsFileGroup result;
    if (const auto recursive = value.find("recursive"); recursive != value.end()) {
        if (!recursive->is_boolean())
            return std::unexpected(parse_error("file-group 'recursive' must be boolean"));
        result.recursive = recursive->get<bool>();
    }
    if (has_directory) {
        auto spelling = required_string(value, "dir");
        if (!spelling)
            return std::unexpected(spelling.error());
        auto directory = resolve_plan_path(*spelling, plan_directory);
        if (!directory)
            return std::unexpected(directory.error());
        result.directory = std::move(*directory);
        result.pattern = "*.json";
        if (const auto pattern = value.find("pattern"); pattern != value.end()) {
            if (!pattern->is_string())
                return std::unexpected(parse_error("directory-group 'pattern' must be a string"));
            result.pattern = pattern->get<std::string>();
            if (result.pattern.empty() || result.pattern.size() > maximum_path_bytes ||
                std::filesystem::u8path(result.pattern).is_absolute())
                return std::unexpected(parse_error("directory-group 'pattern' must be a relative path glob"));
        }
    } else {
        auto spelling = required_string(value, "glob");
        if (!spelling)
            return std::unexpected(spelling.error());
        result.pattern = std::move(*spelling);
        result.recursive = result.recursive || result.pattern.find("**") != std::string::npos;
        auto glob_path = resolve_plan_path(result.pattern, plan_directory);
        if (!glob_path)
            return std::unexpected(glob_path.error());
        result.directory = std::move(*glob_path);
        result.absolute_glob = true;
    }
    return result;
}

/// Deserializes one JSON expression while bounding recursion and accepted node count.
/// @param value Current expression JSON value.
/// @param plan_directory Parent directory used to resolve relative file selectors.
/// @param depth Current nesting depth, beginning at zero for the root expression.
/// @param node_count Shared AST size counter.
/// @return Typed expression tree, or a parse diagnostic for unsupported/ambiguous shapes.
[[nodiscard]] inline core::Result<TraceStatisticsExpression>
parse_expression(const nlohmann::json& value, const std::filesystem::path& plan_directory,
                 std::size_t depth, std::size_t& node_count) {
    if (depth > maximum_expression_depth || ++node_count > maximum_expression_nodes)
        return std::unexpected(parse_error("expression nesting or node count exceeds its supported bound"));
    if (!value.is_object())
        return std::unexpected(parse_error("every expression must be a JSON object"));
    if (value.contains("file")) {
        if (value.size() != 1U)
            return std::unexpected(parse_error("a file expression may contain only the 'file' member"));
        auto spelling = required_string(value, "file");
        if (!spelling)
            return std::unexpected(spelling.error());
        auto path = resolve_plan_path(*spelling, plan_directory);
        if (!path)
            return std::unexpected(path.error());
        TraceStatisticsExpression result;
        result.kind = TraceStatisticsExpression::Kind::file;
        result.file = std::move(*path);
        return result;
    }
    if (value.contains("files") && !value.contains("op")) {
        if (value.size() != 1U)
            return std::unexpected(parse_error("a file-group expression may contain only the 'files' member"));
        auto group = parse_group(value.at("files"), plan_directory);
        if (!group)
            return std::unexpected(group.error());
        TraceStatisticsExpression result;
        result.kind = TraceStatisticsExpression::Kind::files;
        result.group = std::move(*group);
        return result;
    }
    if (!value.contains("op") || value.size() != 2U)
        return std::unexpected(parse_error("an operation must contain exactly 'op' and 'args' or 'files'"));
    auto operation_name = value.at("op");
    if (!operation_name.is_string())
        return std::unexpected(parse_error("operation 'op' must be a string"));
    TraceStatisticsExpression result;
    result.kind = TraceStatisticsExpression::Kind::operation;
    const auto spelling = operation_name.get<std::string>();
    if (spelling == "diff")
        result.operation = TraceStatisticsSetOperation::difference;
    else if (spelling == "intersect")
        result.operation = TraceStatisticsSetOperation::intersection;
    else if (spelling == "union")
        result.operation = TraceStatisticsSetOperation::union_set;
    else
        return std::unexpected(parse_error("'op' must be 'diff', 'intersect', or 'union'"));

    if (value.contains("files")) {
        if (result.operation == TraceStatisticsSetOperation::difference)
            return std::unexpected(parse_error("'diff' requires exactly two 'args'; use intersect/union for 'files'"));
        auto group = parse_group(value.at("files"), plan_directory);
        if (!group)
            return std::unexpected(group.error());
        result.group = std::move(*group);
        return result;
    }
    const auto& arguments = value.at("args");
    if (!arguments.is_array() || arguments.empty())
        return std::unexpected(parse_error("operation 'args' must be a non-empty array"));
    if (result.operation == TraceStatisticsSetOperation::difference && arguments.size() != 2U)
        return std::unexpected(parse_error("'diff' requires exactly two arguments"));
    if (result.operation == TraceStatisticsSetOperation::intersection && arguments.size() == 1U)
        return std::unexpected(parse_error("'intersect' requires at least two arguments"));
    result.arguments.reserve(arguments.size());
    for (const auto& argument : arguments) {
        auto child = parse_expression(argument, plan_directory, depth + 1U, node_count);
        if (!child)
            return std::unexpected(child.error());
        result.arguments.push_back(std::move(*child));
    }
    return result;
}

/// Matches a normalized relative path against `*`, `?`, and `**` without backtracking explosion.
/// @param pattern Glob spelling using forward slash separators.
/// @param path Candidate relative path using forward slash separators.
/// @return True when the complete path is selected by the complete glob.
[[nodiscard]] inline bool glob_matches(std::string_view pattern, std::string_view path) {
    // Keep only two rows of the pattern/path dynamic program; a full memo table would grow as 1 GiB for two 32-KiB
    // inputs even though the plan parser intentionally permits long paths and patterns.
    std::vector<std::uint8_t> previous(path.size() + 1U);
    std::vector<std::uint8_t> current(path.size() + 1U);
    previous[0U] = 1U;
    for (std::size_t pattern_index{}; pattern_index < pattern.size();) {
        std::ranges::fill(current, std::uint8_t{});
        const bool star = pattern[pattern_index] == '*';
        const bool double_star = star && pattern_index + 1U < pattern.size() &&
                                 pattern[pattern_index + 1U] == '*';
        const bool recursive_directory = double_star && pattern_index + 2U < pattern.size() &&
                                         pattern[pattern_index + 2U] == '/';
        if (recursive_directory) {
            current[0U] = previous[0U];
            bool prefix_reachable = previous[0U] != 0U;
            for (std::size_t path_index = 1U; path_index <= path.size(); ++path_index) {
                // A recursive directory wildcard may skip all directory segments, or consume a prefix ending at '/'.
                current[path_index] = static_cast<std::uint8_t>(
                    previous[path_index] != 0U || (path[path_index - 1U] == '/' && prefix_reachable));
                prefix_reachable = prefix_reachable || previous[path_index] != 0U;
            }
            pattern_index += 3U;
        } else if (star) {
            const auto token_width = double_star ? 2U : 1U;
            current[0U] = previous[0U];
            for (std::size_t path_index = 1U; path_index <= path.size(); ++path_index) {
                const bool may_consume = double_star || path[path_index - 1U] != '/';
                current[path_index] = static_cast<std::uint8_t>(
                    previous[path_index] != 0U || (may_consume && current[path_index - 1U] != 0U));
            }
            pattern_index += token_width;
        } else {
            for (std::size_t path_index = 1U; path_index <= path.size(); ++path_index) {
                const bool matches = pattern[pattern_index] == '?'
                                         ? path[path_index - 1U] != '/'
                                         : pattern[pattern_index] == path[path_index - 1U];
                current[path_index] = static_cast<std::uint8_t>(matches && previous[path_index - 1U] != 0U);
            }
            ++pattern_index;
        }
        previous.swap(current);
    }
    return previous[path.size()] != 0U;
}

/// Returns one portable UTF-8 path spelling for deterministic glob matching and ordering.
/// @param path Native filesystem path selected during group expansion.
/// @return Generic path using forward slashes and Windows case folding where applicable.
[[nodiscard]] inline std::string generic_path(const std::filesystem::path& path) {
    const auto encoded = path.generic_u8string();
    std::string result{reinterpret_cast<const char*>(encoded.data()), encoded.size()};
#if defined(_WIN32)
    std::ranges::transform(result, result.begin(), [](unsigned char character) {
        return static_cast<char>(character >= 'A' && character <= 'Z' ? character - 'A' + 'a' : character);
    });
#endif
    return result;
}

/// Enumerates, filters, bounds, and sorts the concrete statistics files selected by a group.
/// @param group Parsed directory or absolute-path glob.
/// @return Canonical matching paths or an I/O/limit diagnostic; an empty match is an error at evaluation time.
[[nodiscard]] inline core::Result<std::vector<std::filesystem::path>> expand_group(const TraceStatisticsFileGroup& group) {
    std::error_code error;
    std::filesystem::path root = group.directory;
    std::string pattern = group.pattern;
    if (group.absolute_glob) {
        const auto normalized_pattern = generic_path(group.directory);
        const auto wildcard = normalized_pattern.find_first_of("*?");
        if (wildcard == std::string::npos) {
            root = group.directory.parent_path();
            pattern = group.directory.filename().generic_string();
        } else {
            const auto fixed_prefix = std::filesystem::u8path(normalized_pattern.substr(0U, wildcard));
            root = normalized_pattern[wildcard - 1U] == '/' ? fixed_prefix : fixed_prefix.parent_path();
            const auto relative_pattern = std::filesystem::u8path(normalized_pattern).lexically_relative(root);
            pattern = generic_path(relative_pattern);
        }
    }
    const auto status = std::filesystem::symlink_status(root, error);
    if (error || std::filesystem::is_symlink(status) || !std::filesystem::is_directory(status))
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Trace-statistics file group directory is missing or not a regular directory"));

    std::vector<std::filesystem::path> result;
    const auto consider = [&](const std::filesystem::directory_entry& entry) -> core::Result<void> {
        const auto entry_status = entry.symlink_status(error);
        if (error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Could not inspect a trace-statistics group entry"));
        if (std::filesystem::is_symlink(entry_status) || !std::filesystem::is_regular_file(entry_status))
            return {};
        const auto relative_path = entry.path().lexically_relative(root);
        if (!glob_matches(pattern, generic_path(relative_path)))
            return {};
        if (result.size() >= maximum_group_files)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Trace-statistics group exceeds the 100000-file safety limit"));
        result.push_back(entry.path());
        return {};
    };
    if (group.recursive) {
        std::filesystem::recursive_directory_iterator iterator{root, std::filesystem::directory_options::skip_permission_denied,
                                                               error};
        const std::filesystem::recursive_directory_iterator end;
        for (; !error && iterator != end; iterator.increment(error)) {
            const auto selected = consider(*iterator);
            if (!selected)
                return std::unexpected(selected.error());
        }
    } else {
        std::filesystem::directory_iterator iterator{root, std::filesystem::directory_options::skip_permission_denied,
                                                     error};
        const std::filesystem::directory_iterator end;
        for (; !error && iterator != end; iterator.increment(error)) {
            const auto selected = consider(*iterator);
            if (!selected)
                return std::unexpected(selected.error());
        }
    }
    if (error)
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Could not enumerate the trace-statistics file group"));
    std::ranges::sort(result, {}, [](const auto& path) { return generic_path(path); });
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}

/// Loads one streamed sparse-statistics document and preserves its shared address-set representation.
/// @param path Existing compact statistics JSON path.
/// @return Parsed canonical address set or the JSON/I/O diagnostic produced by the statistics codec.
[[nodiscard]] inline core::Result<core::TraceInvocationStatistics> read_statistics(const std::filesystem::path& path) {
    std::ifstream input{path, std::ios::binary};
    if (!input.is_open())
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Could not open trace-statistics input: " + path.string()));
    return read_invocation_statistics(input);
}

/// Combines an already address-sorted accumulator with one validated sparse input.
/// @param accumulator Current result retaining the left-side count for surviving addresses.
/// @param next Next file's rows; its SHA-256 must match the accumulator image.
/// @param operation Merge operation selected by the AST node.
/// @return Canonical merged set or an identity/canonical-order diagnostic.
[[nodiscard]] inline core::Result<core::TraceInvocationStatistics>
merge(core::TraceInvocationStatistics accumulator, const core::TraceInvocationStatistics& next,
      TraceStatisticsSetOperation operation) {
    switch (operation) {
        case TraceStatisticsSetOperation::difference:
            return difference(accumulator, next);
        case TraceStatisticsSetOperation::intersection:
            return intersection(accumulator, next);
        case TraceStatisticsSetOperation::union_set:
            return set_union(accumulator, next);
    }
    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                             "Unknown trace-statistics set operation"));
}

/// Reduces a deterministic group of files with the selected associative operation.
/// @param group File selection normalized by the AST parser.
/// @param operation Union or intersection reduction applied in sorted path order.
/// @return One combined set, or an I/O, parse, image-identity, or empty-group diagnostic.
[[nodiscard]] inline core::Result<core::TraceInvocationStatistics>
evaluate_group(const TraceStatisticsFileGroup& group, TraceStatisticsSetOperation operation,
               const recode::core::contracts::OperationContext& context) {
    auto files = expand_group(group);
    if (!files)
        return std::unexpected(files.error());
    if (files->empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Trace-statistics file group matched no files"));
    auto accumulator = read_statistics(files->front());
    if (!accumulator)
        return std::unexpected(accumulator.error());
    for (std::size_t index = 1U; index < files->size(); ++index) {
        if (context.cancellation.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Trace-statistics group evaluation was cancelled between files"));
        auto next = read_statistics((*files)[index]);
        if (!next)
            return std::unexpected(next.error());
        accumulator = merge(std::move(*accumulator), *next, operation);
        if (!accumulator)
            return std::unexpected(accumulator.error());
    }
    return accumulator;
}

/// Evaluates one typed AST node without materializing all of its child input sets simultaneously.
/// @param expression Deserialized expression selected from the plan.
/// @return Result address set or the first nested file, parse, or algebra diagnostic.
[[nodiscard]] inline core::Result<core::TraceInvocationStatistics>
evaluate_expression(const TraceStatisticsExpression& expression,
                    const recode::core::contracts::OperationContext& context) {
    if (context.cancellation.stop_requested())
        return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                 "Trace-statistics plan evaluation was cancelled"));
    if (expression.kind == TraceStatisticsExpression::Kind::file)
        return read_statistics(expression.file);
    if (expression.kind == TraceStatisticsExpression::Kind::files)
        return evaluate_group(expression.group, TraceStatisticsSetOperation::union_set, context);
    if (expression.operation != TraceStatisticsSetOperation::difference && !expression.group.directory.empty())
        return evaluate_group(expression.group, expression.operation, context);
    if (expression.arguments.empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Trace-statistics operation has no operands"));
    auto accumulator = evaluate_expression(expression.arguments.front(), context);
    if (!accumulator)
        return std::unexpected(accumulator.error());
    for (std::size_t index = 1U; index < expression.arguments.size(); ++index) {
        auto next = evaluate_expression(expression.arguments[index], context);
        if (!next)
            return std::unexpected(next.error());
        accumulator = merge(std::move(*accumulator), *next, expression.operation);
        if (!accumulator)
            return std::unexpected(accumulator.error());
    }
    return accumulator;
}

/// Commits one complete output document through a sibling temporary file and atomic rename.
/// @param destination Requested output file; parent directories are not created implicitly.
/// @param statistics Canonical address set to serialize.
/// @return Success after rename, or an I/O/serialization diagnostic with temporary-file cleanup.
[[nodiscard]] inline core::Result<void> write_atomically(const std::filesystem::path& destination,
                                                         const core::TraceInvocationStatistics& statistics) {
    static std::atomic<std::uint64_t> next_temporary_id{1U};
    auto temporary = destination;
    temporary += ".tmp." + std::to_string(next_temporary_id.fetch_add(1U, std::memory_order_relaxed));
    {
        std::ofstream output{temporary, std::ios::binary | std::ios::trunc};
        if (!output.is_open())
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Could not create the trace-statistics output file"));
        const auto written = write_invocation_statistics(output, statistics);
        output.flush();
        if (!written || !output.good()) {
            output.close();
            std::error_code cleanup_error;
            std::filesystem::remove(temporary, cleanup_error);
            return std::unexpected(written ? core::Error::make(core::DiagnosticCode::io_failure,
                                                               "Could not finish writing trace statistics")
                                           : written.error());
        }
    }
    std::error_code error;
    std::filesystem::rename(temporary, destination, error);
    if (error && std::filesystem::exists(destination)) {
        // MSVC's filesystem rename cannot replace an existing destination; retain a restorable sibling while swapping.
        auto backup = destination;
        backup += ".previous." + std::to_string(next_temporary_id.fetch_add(1U, std::memory_order_relaxed));
        error.clear();
        std::filesystem::rename(destination, backup, error);
        if (!error) {
            std::filesystem::rename(temporary, destination, error);
            if (error) {
                std::error_code restore_error;
                std::filesystem::rename(backup, destination, restore_error);
            } else {
                std::error_code cleanup_error;
                std::filesystem::remove(backup, cleanup_error);
            }
        }
    }
    if (error) {
        std::error_code cleanup_error;
        std::filesystem::remove(temporary, cleanup_error);
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Could not atomically publish trace statistics"));
    }
    return {};
}

} // namespace trace_operation_detail

/// Owns trace-statistics operation-plan deserialization, file expansion, set evaluation, and result persistence.
class TraceStatisticsOperationService final {
public:
    /// Serializes one generic address/count set to a compact statistics JSON file and atomically publishes it.
    /// @param output_path Destination for the standalone invocation-set document.
    /// @param statistics Sorted address/count rows returned by collection or Boolean set algebra.
    /// @return Success after the output is committed, or a structured serialization/filesystem error.
    [[nodiscard]] static core::Result<void> write_statistics(
        const std::filesystem::path& output_path, const core::TraceInvocationStatistics& statistics) {
        return trace_operation_detail::write_atomically(output_path, statistics);
    }

    /// Deserializes a plan file into the provider-neutral typed expression tree.
    /// @param plan_path Absolute or caller-relative path to the plan JSON document.
    /// @return Validated plan with absolute source, input, and optional output paths.
    [[nodiscard]] static core::Result<TraceStatisticsPlan> deserialize_plan(const std::filesystem::path& plan_path) {
        if (plan_path.empty())
            return std::unexpected(trace_operation_detail::parse_error("plan path is empty"));
        std::error_code error;
        const auto canonical = std::filesystem::canonical(plan_path, error);
        if (error || !std::filesystem::is_regular_file(canonical))
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Trace-statistics plan must be an existing regular file"));
        const auto canonical_status = std::filesystem::symlink_status(canonical, error);
        if (error || std::filesystem::is_symlink(canonical_status) ||
            !std::filesystem::is_regular_file(canonical_status))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Trace-statistics plan must not be a symbolic link"));
        std::ifstream input{canonical, std::ios::binary};
        if (!input.is_open())
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Could not open trace-statistics plan JSON"));
        input.seekg(0, std::ios::end);
        const auto length = input.tellg();
        if (length < 0 || static_cast<std::uint64_t>(length) > trace_operation_detail::maximum_plan_bytes)
            return std::unexpected(trace_operation_detail::parse_error("plan document exceeds the 1 MiB limit"));
        input.seekg(0, std::ios::beg);
        std::string document(static_cast<std::size_t>(length), '\0');
        if (!document.empty())
            input.read(document.data(), static_cast<std::streamsize>(document.size()));
        if (!input && !input.eof())
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Could not read the complete trace-statistics plan"));
        if (const auto nesting = trace_operation_detail::validate_document_nesting(document); !nesting)
            return std::unexpected(nesting.error());
        nlohmann::json root;
        try {
            root = nlohmann::json::parse(document);
        } catch (const nlohmann::json::exception& exception) {
            return std::unexpected(trace_operation_detail::parse_error(exception.what()));
        }
        if (!root.is_object() || !root.contains("v") || !root.at("v").is_number_unsigned() ||
            root.at("v").get<std::uint64_t>() != trace_operation_detail::plan_version || !root.contains("expr") ||
            (root.size() != 2U && root.size() != 3U) || (root.size() == 3U && !root.contains("out")))
            return std::unexpected(trace_operation_detail::parse_error("root must be {\"v\":1,\"expr\":...} with optional 'out'"));
        const auto plan_directory = canonical.parent_path();
        TraceStatisticsPlan plan;
        plan.source_path = canonical;
        if (const auto output = root.find("out"); output != root.end()) {
            if (!output->is_string())
                return std::unexpected(trace_operation_detail::parse_error("'out' must be a path string"));
            const auto output_spelling = output->get<std::string>();
            auto output_path = trace_operation_detail::resolve_plan_path(output_spelling, plan_directory);
            if (!output_path)
                return std::unexpected(output_path.error());
            plan.output_path = std::move(*output_path);
        }
        std::size_t node_count{};
        auto expression = trace_operation_detail::parse_expression(root.at("expr"), plan_directory, 0U, node_count);
        if (!expression)
            return std::unexpected(expression.error());
        plan.expression = std::move(*expression);
        return plan;
    }

    /// Executes one JSON plan and publishes its compact generic address-set result.
    /// @param plan_path Existing plan document path selected by a caller.
    /// @return Absolute result path and statistics, or a plan/input/algebra/output error.
    [[nodiscard]] static core::Result<std::pair<std::filesystem::path, core::TraceInvocationStatistics>>
    execute(const std::filesystem::path& plan_path, const core::contracts::OperationContext& context = {}) {
        auto plan = deserialize_plan(plan_path);
        if (!plan)
            return std::unexpected(plan.error());
        auto statistics = trace_operation_detail::evaluate_expression(plan->expression, context);
        if (!statistics)
            return std::unexpected(statistics.error());
        auto output_path = plan->output_path.value_or(
            plan->source_path.parent_path() / ("stats-result-" + plan->source_path.stem().string() + ".json"));
        if (const auto written = trace_operation_detail::write_atomically(output_path, *statistics); !written)
            return std::unexpected(written.error());
        return std::pair{std::move(output_path), std::move(*statistics)};
    }
};

} // namespace recode::services::trace_analysis
