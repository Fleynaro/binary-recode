// Module purpose: This module owns backend-side creation of editable runtime-patch sources and snapshot-test adapters.
// It derives output paths from the active project, resolves SDK assets from the backend checkout, and preserves
// user-authored files so the VS Code extension only selects a style and opens the returned artifact.
module;
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#endif

export module recode.runtime.rpc.service.runtime_patch;

import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.observability.telemetry;
import recode.core.symbol;
import std;

export namespace recode::runtime::rpc::service {

namespace telemetry = recode::observability::telemetry;

/// Selects the initial implementation emitted for an editable hook replacement.
enum class RuntimePatchImplementation {
    /// Keeps the recovered behavior and replaces address-backed symbols with lazy SDK references.
    replacement,
    /// Replaces the recovered body with a typed call to the original-function trampoline.
    hook_only,
};

/// Identifies the SDK reference kind for one mapped source occurrence.
enum class RuntimePatchReferenceKind {
    function,
    global,
};

/// Identifies one exact mapped symbol occurrence in the isolated canonical function body.
struct RuntimePatchSourceReference final {
    RuntimePatchReferenceKind kind{RuntimePatchReferenceKind::function};
    std::string entity_id;
    std::string expression;
    std::size_t source_offset{};
    std::size_t source_length{};
    /// Current mapped target symbol, namespace flattened and made safe for use as an identifier.
    std::string target_identifier;
    std::uint64_t target_address{};
    /// Exact function-pointer type rendered from the mapped target's prototype, when this is a function.
    std::string function_pointer_type;
    /// The mapped global is an array whose address must be adapted to the decompiler's pointer lvalue type.
    bool global_is_array{};
};

/// Supplies backend-derived source identity and ABI metadata for one generated function.
struct RuntimePatchFunctionSource final {
    /// Canonical C++ function name declared by the generated header.
    std::string function_name;
    /// Current source-qualified name used when taking the replacement function's address.
    std::string qualified_function_name;
    /// Address-derived function directory and file stem.
    std::string function_stem;
    /// Header include path relative to the generated ReCode source root.
    std::string canonical_header_relative_path;
    /// Canonical generated implementation path relative to the generated ReCode source root.
    std::string canonical_source_relative_path;
    /// Complete generated C++ source used as the initial implementation.
    std::string canonical_source;
    /// Isolated generated declaration for this function, used for its writable build-local header.
    std::string canonical_header_source;
    /// Project-relative directory beneath `recode/` for the editable function pair, ending in `build`.
    std::string editable_relative_directory;
    /// Preferred-image virtual address of this function's entry.
    std::uint64_t entry_address{};
    /// Preferred-image base used to produce stable RVAs.
    std::uint64_t preferred_image_base{};
    /// Main executable module basename embedded in the snapshot identity.
    std::string module_name;
    /// Module-relative entry represented as decimal text for full uint64 precision.
    std::string relative_entry;
    /// Backend-computed prototype and ABI fingerprint.
    std::string prototype_fingerprint;
    /// Recovered C++ return type for a call-through body.
    std::string return_type;
    /// Exact function-pointer type rendered from the selected function's prototype.
    std::string function_pointer_type;
    /// Parameter identifiers in declaration order for a call-through body.
    std::vector<std::string> parameter_names;
    /// Exact source-map occurrences resolved to target-image references.
    std::vector<RuntimePatchSourceReference> source_references;
};

/// Creates editable function sources and isolated snapshot adapters under the active project.
class RuntimePatchArtifactService final {
public:
    /// Creates or completes the project-local Patch SDK and build metadata during first project materialization.
    /// @param project_root Active project directory that owns the generated `recode/` tree.
    /// @param sdk_source_root Backend checkout directory containing the versioned Patch SDK assets.
    /// @return No value; success means the SDK copy and base build file are ready for later patch commands.
    /// @throws RpcError when SDK source assets, project paths, or filesystem operations are invalid.
    static void initialize_project(const std::filesystem::path& project_root,
                                   const std::filesystem::path& sdk_source_root) {
        telemetry::Span span{"runtime_patch.project.initialize", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "runtime_patch"};
        std::string_view failure_stage{"validate_sdk_source"};
        try {
            prepare_sdk(project_root / "recode", sdk_source_root, &failure_stage);
            span.attribute("recode.runtime_patch.initialization.stage", "complete");
            span.result("sdk_ready");
            telemetry::log(
                telemetry::Severity::info, "runtime_patch", "Project-local Patch SDK initialized",
                std::array{telemetry::Field{"recode.runtime_patch.initialization.result", std::string{"sdk_ready"}}});
        } catch (const std::exception&) {
            // Keep local filesystem paths out of telemetry while retaining the stage needed to diagnose setup failures.
            span.attribute("recode.runtime_patch.initialization.failure_stage", std::string{failure_stage});
            span.fail("Project-local Patch SDK initialization failed");
            telemetry::log(telemetry::Severity::error, "runtime_patch", "Project-local Patch SDK initialization failed",
                           std::array{telemetry::Field{"recode.runtime_patch.initialization.failure_stage",
                                                       std::string{failure_stage}}});
            throw;
        }
    }

    /// Inspects or creates an isolated editable function/header pair without overwriting existing user work.
    /// @param function Backend-derived canonical source, signature, and image identity.
    /// @param project_root Active workspace root that owns the generated ReCode directory.
    /// @param sdk_source_root Patch SDK source tree compiled with the selected backend.
    /// @param implementation Optional first-use choice; absent requests that the UI ask the user.
    /// @param failure_stage Optional caller-owned diagnostic slot updated with bounded stage names before each phase.
    /// @return Status plus the backend-derived editable source and header paths.
    /// @throws RpcError when identity, SDK, filesystem, or generated-path validation fails.
    [[nodiscard]] static JsonValue edit_function(const RuntimePatchFunctionSource& function,
                                                 const std::filesystem::path& project_root,
                                                 const std::filesystem::path& sdk_source_root,
                                                 std::optional<RuntimePatchImplementation> implementation,
                                                 std::string_view* failure_stage = nullptr) {
        set_failure_stage(failure_stage, "validate_function_identity");
        validate_function(function);
        const auto recode_root = project_root / "recode";
        const auto build_directory = function.editable_relative_directory.empty()
                                         ? std::filesystem::path{"functions"} / function.function_stem / "build"
                                         : std::filesystem::path{function.editable_relative_directory};
        const auto source_path = recode_root / build_directory / (function.function_stem + ".cpp");
        const auto header_path = recode_root / build_directory / (function.function_stem + ".h");
        const auto canonical_source_path = recode_root / function.canonical_source_relative_path;
        const auto canonical_header_path = recode_root / function.canonical_header_relative_path;
        set_failure_stage(failure_stage, "validate_editable_source_path");
        reject_symlink_components(recode_root, source_path);
        reject_symlink_components(recode_root, header_path);
        set_failure_stage(failure_stage, "inspect_editable_source");
        std::error_code error;
        const auto source_status = std::filesystem::status(source_path, error);
        bool source_exists = !error && std::filesystem::exists(source_status);
        // A not-yet-created build folder is the normal first-use state, not a filesystem failure.
        if (error == std::errc::no_such_file_or_directory || error == std::errc::not_a_directory) {
            error.clear();
            source_exists = false;
        }
        if (error)
            throw RpcError{-32001, "Unable to inspect the editable function source: " + error.message()};
        if (source_exists && !std::filesystem::is_regular_file(source_status))
            throw RpcError{-32001,
                           "The editable function path exists but is not a regular file: " + source_path.string()};
        if (source_exists)
            set_failure_stage(failure_stage, "inspect_editable_header");
        const auto header_status = std::filesystem::status(header_path, error);
        bool header_exists = !error && std::filesystem::exists(header_status);
        if (error == std::errc::no_such_file_or_directory || error == std::errc::not_a_directory) {
            error.clear();
            header_exists = false;
        }
        if (error)
            throw RpcError{-32001, "Unable to inspect the editable function header: " + error.message()};
        if (header_exists && !std::filesystem::is_regular_file(header_status))
            throw RpcError{-32001, "The editable function header path exists but is not a regular file: " +
                                       header_path.string()};
        if (source_exists && header_exists) {
            set_failure_stage(failure_stage, "complete");
            return object({{"status", "existing"},
                           {"sourcePath", source_path.string()},
                           {"headerPath", header_path.string()},
                           {"canonicalSourcePath", canonical_source_path.string()},
                           {"canonicalHeaderPath", canonical_header_path.string()},
                           {"createdSource", false},
                           {"createdHeader", false}});
        }
        if (!implementation) {
            set_failure_stage(failure_stage, "complete");
            return object({{"status", "implementation-required"},
                           {"sourcePath", source_path.string()},
                           {"headerPath", header_path.string()},
                           {"canonicalSourcePath", canonical_source_path.string()},
                           {"canonicalHeaderPath", canonical_header_path.string()},
                           {"createdSource", false},
                           {"createdHeader", false}});
        }

        prepare_sdk(recode_root, sdk_source_root, failure_stage);
        set_failure_stage(failure_stage, "render_editable_source");
        const auto rendered = transform_function(function, *implementation);
        if (function.canonical_header_source.empty())
            throw RpcError{-32001, "The isolated generated function declaration is unavailable."};
        set_failure_stage(failure_stage, "create_editable_pair_directory");
        std::filesystem::create_directories(
            build_directory.empty() ? source_path.parent_path() : (recode_root / build_directory), error);
        if (error)
            throw RpcError{-32001, "Unable to create the editable function directory: " + error.message()};
        set_failure_stage(failure_stage, "publish_editable_header");
        const bool created_header = write_new_file(header_path, function.canonical_header_source, failure_stage);
        set_failure_stage(failure_stage, "publish_editable_source");
        const bool created_source = source_exists ? false : write_new_file(source_path, rendered, failure_stage);
        if (!created_source) {
            set_failure_stage(failure_stage, "complete");
            return object({{"status", "existing"},
                           {"sourcePath", source_path.string()},
                           {"headerPath", header_path.string()},
                           {"canonicalSourcePath", canonical_source_path.string()},
                           {"canonicalHeaderPath", canonical_header_path.string()},
                           {"createdSource", false},
                           {"createdHeader", created_header}});
        }
        set_failure_stage(failure_stage, "complete");
        return object({{"status", "created"},
                       {"sourcePath", source_path.string()},
                       {"headerPath", header_path.string()},
                       {"canonicalSourcePath", canonical_source_path.string()},
                       {"canonicalHeaderPath", canonical_header_path.string()},
                       {"createdSource", true},
                       {"createdHeader", created_header}});
    }

    /// Creates the replacement source, test adapter, and snapshots directory for one function.
    /// @param function Backend-derived canonical source, signature, and image identity.
    /// @param project_root Active workspace root that owns the generated ReCode directory.
    /// @param sdk_source_root Patch SDK source tree compiled with the selected backend.
    /// @param failure_stage Optional caller-owned diagnostic slot updated with bounded stage names before each phase.
    /// @return Source and adapter paths plus creation outcomes.
    /// @throws RpcError when the SDK is missing or an existing adapter is unsafe.
    [[nodiscard]] static JsonValue create_tests(const RuntimePatchFunctionSource& function,
                                                const std::filesystem::path& project_root,
                                                const std::filesystem::path& sdk_source_root,
                                                std::string_view* failure_stage = nullptr) {
        set_failure_stage(failure_stage, "validate_function_identity");
        validate_function(function);
        const auto recode_root = project_root / "recode";
        prepare_sdk(recode_root, sdk_source_root, failure_stage);
        const auto source_result = edit_function(function, project_root, sdk_source_root,
                                                 RuntimePatchImplementation::replacement, failure_stage);
        const auto source_path = std::filesystem::path{source_result.at("sourcePath").string()};
        // Keep the adapter beside the editable implementation because the generated SDK project is rooted at build/.
        const auto tests_directory = source_path.parent_path() / "tests";
        const auto snapshots_directory = tests_directory / "snapshots";
        const auto adapter_path = tests_directory / (function.function_stem + "_snapshot_tests.cppm");
        const auto runner_path = tests_directory / (function.function_stem + "_snapshot_runner.cppm");
        set_failure_stage(failure_stage, "validate_snapshot_adapter_path");
        reject_symlink_components(recode_root, adapter_path);
        reject_symlink_components(recode_root, runner_path);
        set_failure_stage(failure_stage, "create_snapshot_directories");
        std::error_code error;
        std::filesystem::create_directories(snapshots_directory, error);
        if (error)
            throw RpcError{-32001, "Unable to create the function snapshot directory: " + error.message()};

        bool created_adapter = false;
        bool created_runner = false;
        set_failure_stage(failure_stage, "inspect_snapshot_runner");
        if (!std::filesystem::exists(runner_path, error)) {
            if (error)
                throw RpcError{-32001, "Unable to inspect the snapshot runner path: " + error.message()};
            set_failure_stage(failure_stage, "render_snapshot_runner");
            const auto runner_source = render_snapshot_runner(function);
            set_failure_stage(failure_stage, "publish_snapshot_runner");
            created_runner = write_new_file(runner_path, runner_source, failure_stage);
        } else {
            if (error)
                throw RpcError{-32001, "Unable to inspect the snapshot runner path: " + error.message()};
            const auto status = std::filesystem::symlink_status(runner_path, error);
            if (error || std::filesystem::is_symlink(status) || !std::filesystem::is_regular_file(status))
                throw RpcError{-32001,
                               "The existing snapshot runner must be a regular file inside the function folder."};
        }
        set_failure_stage(failure_stage, "inspect_snapshot_adapter");
        if (!std::filesystem::exists(adapter_path, error)) {
            if (error)
                throw RpcError{-32001, "Unable to inspect the snapshot adapter path: " + error.message()};
            set_failure_stage(failure_stage, "render_snapshot_adapter");
            const auto adapter_source = render_snapshot_adapter(function);
            set_failure_stage(failure_stage, "publish_snapshot_adapter");
            created_adapter = write_new_file(adapter_path, adapter_source, failure_stage);
        } else {
            if (error)
                throw RpcError{-32001, "Unable to inspect the snapshot adapter path: " + error.message()};
            const auto status = std::filesystem::symlink_status(adapter_path, error);
            if (error || std::filesystem::is_symlink(status) || !std::filesystem::is_regular_file(status))
                throw RpcError{-32001,
                               "The existing snapshot adapter must be a regular file inside the function folder."};
            // Existing adapter text may contain user edits, so the backend reports and preserves it.
        }
        set_failure_stage(failure_stage, "complete");
        return object({{"sourcePath", source_path.string()},
                       {"adapterPath", adapter_path.string()},
                       {"runnerPath", runner_path.string()},
                       {"createdSource", source_result.at("createdSource").boolean()},
                       {"createdAdapter", created_adapter},
                       {"createdRunner", created_runner}});
    }

private:
    /// Updates the optional stable stage label before an operation can fail.
    /// @param failure_stage Caller-owned stage slot, or null when stage diagnostics are not requested.
    /// @param stage Bounded compile-time label identifying the operation about to run.
    static void set_failure_stage(std::string_view* failure_stage, std::string_view stage) noexcept {
        if (failure_stage != nullptr)
            *failure_stage = stage;
    }

    /// Classifies lexical tokens so comments and literals cannot be treated as executable symbol names.
    enum class TokenKind {
        /// A C++ identifier eligible to match a generated function or global symbol.
        identifier,
        /// A punctuation token retained only to recognize expression and declaration boundaries.
        punctuation,
    };

    /// Retains one token spelling and its byte interval in the source string.
    struct Token final {
        /// Whether this token may name a function or global symbol.
        TokenKind kind{TokenKind::punctuation};
        /// Exact token text copied from the source.
        std::string text;
        /// Inclusive start byte offset.
        std::size_t start{};
        /// Exclusive end byte offset.
        std::size_t end{};
    };

    /// Identifies a function definition body inside one tokenized translation unit.
    struct Definition final {
        /// Token index naming the function.
        std::size_t name_index{};
        /// Token index of its opening brace.
        std::size_t open_brace{};
        /// Token index of its matching closing brace.
        std::size_t close_brace{};
    };

    /// Describes an exact source edit collected before offsets are changed.
    struct TextEdit final {
        /// Inclusive beginning of the replaced interval.
        std::size_t start{};
        /// Exclusive end of the replaced interval.
        std::size_t end{};
        /// Replacement text, which may be empty.
        std::string replacement;
    };

    /// Tokenizes identifiers and punctuation while skipping comments and quoted literals.
    /// @param source Complete C++ source text to inspect.
    /// @return Tokens retaining offsets into the unchanged source.
    [[nodiscard]] static std::vector<Token> tokenize(std::string_view source) {
        std::vector<Token> tokens;
        for (std::size_t cursor = 0; cursor < source.size();) {
            const auto current = source[cursor];
            if (std::isspace(static_cast<unsigned char>(current))) {
                ++cursor;
                continue;
            }
            if (current == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                const auto newline = source.find('\n', cursor + 2U);
                if (newline == std::string_view::npos)
                    break;
                cursor = newline + 1U;
                continue;
            }
            if (current == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                const auto close = source.find("*/", cursor + 2U);
                cursor = close == std::string_view::npos ? source.size() : close + 2U;
                continue;
            }
            if (current == '"' || current == '\'') {
                const auto quote = current;
                ++cursor;
                while (cursor < source.size()) {
                    if (source[cursor] == '\\') {
                        cursor = std::min(cursor + 2U, source.size());
                        continue;
                    }
                    if (source[cursor++] == quote)
                        break;
                }
                continue;
            }
            const auto start = cursor;
            if (std::isalpha(static_cast<unsigned char>(current)) || current == '_') {
                ++cursor;
                while (cursor < source.size() &&
                       (std::isalnum(static_cast<unsigned char>(source[cursor])) || source[cursor] == '_'))
                    ++cursor;
                tokens.push_back(
                    Token{TokenKind::identifier, std::string{source.substr(start, cursor - start)}, start, cursor});
            } else {
                ++cursor;
                if (cursor < source.size()) {
                    const auto pair = source.substr(start, 2U);
                    if (pair == "->" || pair == "::" || pair == "&&" || pair == "||" || pair == "++" || pair == "--" ||
                        pair == "==" || pair == "!=" || pair == "<=" || pair == ">=" || pair == "<<" || pair == ">>" ||
                        pair == "+=" || pair == "-=" || pair == "*=" || pair == "/=")
                        ++cursor;
                }
                tokens.push_back(
                    Token{TokenKind::punctuation, std::string{source.substr(start, cursor - start)}, start, cursor});
            }
        }
        return tokens;
    }

    /// Locates the named function by balancing its signature and body.
    /// @param tokens Lexical tokens for one translation unit.
    /// @param name Exact C++ function name to locate.
    /// @return Definition boundaries, or empty when the source has no complete body.
    [[nodiscard]] static std::optional<Definition> find_definition(const std::vector<Token>& tokens,
                                                                   std::string_view name) {
        for (std::size_t index = 0; index + 1U < tokens.size(); ++index) {
            if (tokens[index].kind != TokenKind::identifier || tokens[index].text != name ||
                tokens[index + 1U].text != "(")
                continue;
            int parentheses = 0;
            std::size_t cursor = index + 1U;
            for (; cursor < tokens.size(); ++cursor) {
                if (tokens[cursor].text == "(")
                    ++parentheses;
                else if (tokens[cursor].text == ")" && --parentheses == 0)
                    break;
            }
            if (cursor >= tokens.size())
                return std::nullopt;
            while (++cursor < tokens.size() && tokens[cursor].text != "{" && tokens[cursor].text != ";") {
            }
            if (cursor >= tokens.size() || tokens[cursor].text != "{")
                continue;
            int braces = 0;
            for (std::size_t end = cursor; end < tokens.size(); ++end) {
                if (tokens[end].text == "{")
                    ++braces;
                else if (tokens[end].text == "}" && --braces == 0)
                    return Definition{index, cursor, end};
            }
            return std::nullopt;
        }
        return std::nullopt;
    }

    /// Applies original-offset edits in descending order without invalidating later replacements.
    /// @param source Mutable source buffer.
    /// @param edits Token-aligned edits collected from the unchanged source.
    static void apply_edits(std::string& source, std::vector<TextEdit> edits) {
        std::ranges::sort(edits, std::greater{}, &TextEdit::start);
        for (const auto& edit : edits)
            source.replace(edit.start, edit.end - edit.start, edit.replacement);
    }

    /// Emits a call-through implementation that invokes the original trampoline.
    /// @param function Backend-derived function and prototype metadata.
    /// @param source Translation unit with the Patch SDK preamble.
    /// @param tokens Source tokens locating the original body.
    /// @param definition Original definition boundaries.
    /// @param rva Preferred-image-relative address of the hook target.
    /// @return Hook-only source with the recovered body replaced and hook registration appended.
    [[nodiscard]] static std::string render_hook_only(const RuntimePatchFunctionSource& function, std::string source,
                                                      const std::vector<Token>& tokens, const Definition& definition,
                                                      std::uint64_t rva) {
        std::string arguments;
        for (std::size_t index = 0; index < function.parameter_names.size(); ++index) {
            if (index != 0U)
                arguments += ", ";
            arguments += function.parameter_names[index];
        }
        const auto result_name = unique_identifier("recode_original_result", tokens);
        const auto body_begin = tokens[definition.open_brace].end;
        const auto body_end = tokens[definition.close_brace].start;
        const auto replacement =
            function.return_type == "void"
                ? "\n    original_" + function.function_name + "(" + arguments + ");\n    return;\n"
                : "\n    decltype(auto) " + result_name + " = original_" + function.function_name + "(" + arguments +
                      ");\n    return " + result_name + ";\n";
        source.replace(body_begin, body_end - body_begin, replacement);
        const auto current_tokens = tokenize(source);
        const auto current_definition = find_definition(current_tokens, function.function_name);
        if (!current_definition)
            throw RpcError{-32001, "The hook-only function declaration could not be located."};
        const auto insertion = line_start(source, current_tokens[current_definition->name_index].start);
        const auto imports = "import std;\nimport recode.patch;\nusing recode::patch::original_reference;\n"
                             "static constexpr auto original_" +
                             function.function_name + " = recode::patch::original_reference<" +
                             (function.function_pointer_type.empty() ? "decltype(&" + function.function_name + ")"
                                                                     : function.function_pointer_type) +
                             ">(" + hex_literal(rva) + ");\n";
        source.insert(insertion, imports);
        if (function.function_pointer_type.empty()) {
            source += "\nRECODE_REGISTER_HOOK_OFFSET(" + function.function_name + ", " + hex_literal(rva) + ");\n";
        } else {
            source += "\nusing recode_patch_replacement_type = " + function.function_pointer_type + ";\n"
                      "static constexpr recode_patch_replacement_type recode_patch_replacement = &" +
                      function.qualified_function_name + ";\n"
                      "namespace { const ::recode::patch::HookRegistration recode_patch_hook_registration{"
                      "::recode::patch::TargetAddress::main_executable(" + hex_literal(rva) + "), "
                      "recode_patch_replacement}; }\n";
        }
        return source;
    }

    /// Finds a non-conflicting local identifier for a generated call-through result.
    /// @param base Preferred result identifier.
    /// @param tokens Identifiers already used by the user's source.
    /// @return The base name or a numbered variant not present in the file.
    [[nodiscard]] static std::string unique_identifier(std::string_view base, const std::vector<Token>& tokens) {
        auto candidate = std::string{base};
        for (std::uint64_t suffix = 1U; std::ranges::any_of(
                 tokens,
                 [&](const auto& token) { return token.kind == TokenKind::identifier && token.text == candidate; });
             ++suffix)
            candidate = std::string{base} + "_" + std::to_string(suffix);
        return candidate;
    }

    /// Transforms a recovered function body and adds SDK references for functions and globals.
    /// @param function Backend-derived source and address metadata.
    /// @param implementation Selected initial edit style.
    /// @return Standalone source code for the editable hook replacement.
    /// @throws RpcError when the original definition or an address mapping is unavailable.
    [[nodiscard]] static std::string transform_function(const RuntimePatchFunctionSource& function,
                                                        RuntimePatchImplementation implementation) {
        auto source = std::string{"// ReCode runtime patch transformation\n#include <recode/patch.hpp>\n"} +
                      function.canonical_source;
        auto tokens = tokenize(source);
        const auto definition = find_definition(tokens, function.function_name);
        if (!definition)
            throw RpcError{-32001, "The generated function definition could not be located for " +
                                       function.function_name + "."};
        if (function.preferred_image_base == 0U || function.entry_address < function.preferred_image_base)
            throw RpcError{-32001, "The selected function has no valid preferred image base for SDK RVA references."};
        const auto rva = function.entry_address - function.preferred_image_base;
        if (implementation == RuntimePatchImplementation::hook_only)
            return render_hook_only(function, std::move(source), tokens, *definition, rva);

        struct Alias final {
            RuntimePatchReferenceKind kind{RuntimePatchReferenceKind::function};
            std::string expression;
            std::uint64_t rva{};
            std::string identifier;
            std::string target_identifier;
            std::string function_pointer_type;
        };
        using AliasKey = std::tuple<RuntimePatchReferenceKind, std::string, std::uint64_t, bool>;
        std::map<AliasKey, Alias> aliases;
        std::vector<TextEdit> edits;
        std::set<std::string, std::less<>> generated_identifiers;
        std::map<std::pair<std::size_t, std::size_t>, AliasKey> mapped_ranges;
        const auto transformed_source_offset = std::string_view{"// ReCode runtime patch transformation\n#include <recode/patch.hpp>\n"}.size();
        const auto is_discarded_call_statement = [&](std::size_t first, std::size_t last) {
            auto expression_begin = first;
            while (expression_begin >= definition->open_brace + 3U &&
                   tokens[expression_begin - 1U].text == "::" &&
                   tokens[expression_begin - 2U].kind == TokenKind::identifier)
                expression_begin -= 2U;
            if (expression_begin == 0U)
                return false;
            const auto& preceding = tokens[expression_begin - 1U].text;
            if (preceding != ";" && preceding != "{" && preceding != "}")
                return false;
            auto open = last + 1U;
            if (open >= definition->close_brace || tokens[open].text != "(")
                return false;
            std::size_t depth{};
            for (auto cursor = open; cursor < definition->close_brace; ++cursor) {
                if (tokens[cursor].text == "(")
                    ++depth;
                else if (tokens[cursor].text == ")") {
                    if (depth == 0U)
                        return false;
                    --depth;
                    if (depth == 0U)
                        return cursor + 1U < definition->close_brace && tokens[cursor + 1U].text == ";";
                }
            }
            return false;
        };
        const auto void_return_pointer_type = [](std::string_view function_pointer_type) {
            for (const auto convention : {std::string_view{"(__cdecl *)"}, std::string_view{"(__stdcall *)"},
                                          std::string_view{"(__fastcall *)"},
                                          std::string_view{"(__thiscall *)"},
                                          std::string_view{"(__vectorcall *)"}, std::string_view{"(*)"}}) {
                if (const auto declarator = function_pointer_type.find(convention);
                    declarator != std::string_view::npos)
                    return std::string{"void "} + std::string{function_pointer_type.substr(declarator)};
            }
            return std::string{};
        };
        for (const auto& reference : function.source_references) {
            if (reference.source_length == 0U || reference.source_offset > function.canonical_source.size() ||
                reference.source_length > function.canonical_source.size() - reference.source_offset ||
                function.canonical_source.substr(reference.source_offset, reference.source_length) !=
                    reference.expression)
                throw RpcError{-32001, "A mapped runtime-patch reference no longer matches its isolated source range."};
            if (reference.target_address < function.preferred_image_base)
                throw RpcError{-32001, "A mapped runtime-patch target is below the preferred image base."};
            const auto start = transformed_source_offset + reference.source_offset;
            const auto end = start + reference.source_length;
            const auto first_token = std::ranges::find_if(tokens, [&](const auto& token) {
                return token.start == start;
            });
            const auto last_token = std::ranges::find_if(tokens, [&](const auto& token) {
                return token.end == end;
            });
            if (first_token == tokens.end() || last_token == tokens.end() || first_token > last_token)
                throw RpcError{-32001, "A mapped runtime-patch range is not aligned to C++ identifier tokens."};
            bool expect_identifier = true;
            for (auto token = first_token; token <= last_token; ++token) {
                if (expect_identifier ? token->kind != TokenKind::identifier : token->text != "::")
                    throw RpcError{-32001, "A mapped runtime-patch range is not a qualified C++ identifier."};
                expect_identifier = !expect_identifier;
            }
            if (expect_identifier)
                throw RpcError{-32001, "A mapped runtime-patch range ends inside a qualified identifier."};
            const auto token_index = static_cast<std::size_t>(first_token - tokens.begin());
            const auto last_token_index = static_cast<std::size_t>(last_token - tokens.begin());
            if (token_index <= definition->open_brace || last_token_index >= definition->close_brace)
                throw RpcError{-32001, "A mapped runtime-patch reference is outside the selected function body."};
            const auto discarded_call = reference.kind == RuntimePatchReferenceKind::function &&
                                        is_discarded_call_statement(token_index, last_token_index);
            const auto key = AliasKey{reference.kind, reference.entity_id,
                                      reference.target_address - function.preferred_image_base, discarded_call};
            if (const auto existing_range = mapped_ranges.find({start, end}); existing_range != mapped_ranges.end()) {
                if (existing_range->second != key)
                    throw RpcError{-32001, "Overlapping source-map identities claim one runtime-patch reference."};
                continue;
            }

            auto alias = aliases.find(key);
            if (alias == aliases.end()) {
                const auto symbol_identifier = reference.target_identifier.empty()
                                                   ? recode::core::source_symbol_identifier(reference.expression)
                                                   : reference.target_identifier;
                const auto base = symbol_identifier + "_reference";
                auto identifier = base;
                for (std::uint64_t suffix = 1U;
                     generated_identifiers.contains(identifier) ||
                     std::ranges::any_of(tokens, [&](const auto& current) {
                         return current.kind == TokenKind::identifier && current.text == identifier;
                     });
                     ++suffix)
                    identifier = base + "_" + std::to_string(suffix);
                generated_identifiers.emplace(identifier);
                auto function_pointer_type = reference.function_pointer_type;
                if (discarded_call && !function_pointer_type.empty()) {
                    if (auto void_pointer_type = void_return_pointer_type(function_pointer_type);
                        !void_pointer_type.empty())
                        function_pointer_type = std::move(void_pointer_type);
                }
                alias = aliases.emplace(key, Alias{reference.kind, reference.expression,
                                                   reference.target_address - function.preferred_image_base,
                                                   std::move(identifier), symbol_identifier,
                                                   std::move(function_pointer_type)})
                            .first;
            }
            mapped_ranges.emplace(std::pair{start, end}, key);
            auto replacement = alias->second.identifier;
            if (reference.kind == RuntimePatchReferenceKind::global) {
                replacement += ".get()";
                if (reference.global_is_array) {
                    std::optional<std::size_t> assignment_index;
                    for (auto index = token_index; index > definition->open_brace; --index) {
                        const auto& previous = tokens[index - 1U];
                        if (previous.text == "=") {
                            assignment_index = index - 1U;
                            break;
                        }
                        if (previous.text == ";" || previous.text == "{" || previous.text == "}")
                            break;
                    }
                    if (assignment_index && *assignment_index > definition->open_brace + 1U) {
                        auto lhs_begin = *assignment_index;
                        while (lhs_begin > definition->open_brace + 1U && tokens[lhs_begin - 1U].text != ";" &&
                               tokens[lhs_begin - 1U].text != "{" && tokens[lhs_begin - 1U].text != "}")
                            --lhs_begin;
                        if (lhs_begin < *assignment_index) {
                            const auto lhs_start = tokens[lhs_begin].start;
                            const auto lhs_end = tokens[*assignment_index - 1U].end;
                            const auto lhs = std::string_view{source}.substr(lhs_start, lhs_end - lhs_start);
                            replacement = "reinterpret_cast<std::remove_reference_t<decltype((" +
                                          std::string{lhs} + "))>>(" + replacement + ")";
                        }
                    }
                }
            }
            edits.push_back(TextEdit{start, end, std::move(replacement)});
        }
        for (std::size_t index = definition->name_index; index > 0U; --index) {
            const auto& token = tokens[index - 1U];
            if (token.kind == TokenKind::identifier && token.text == "default") {
                edits.push_back(TextEdit{token.start, tokens[definition->name_index].start, {}});
                break;
            }
            if (token.text == ";" || token.text == "}" || token.text == "{")
                break;
        }
        apply_edits(source, std::move(edits));
        tokens = tokenize(source);
        const auto rewritten = find_definition(tokens, function.function_name);
        if (!rewritten)
            throw RpcError{-32001, "The transformed function declaration could not be located."};
        // The recovered function body stays unchanged; snapshot mode relocates its observed code-pointer slots.
        tokens = tokenize(source);
        const auto final_definition = find_definition(tokens, function.function_name);
        if (!final_definition)
            throw RpcError{-32001, "The transformed function body could not be located."};

        std::string imports{"import std;\nimport recode.patch;\n"};
        if (!aliases.empty())
            imports += "using recode::patch::function_reference;\nusing recode::patch::data_reference;\n";
        imports += "using recode::patch::original_reference;\n";
        std::string declarations;
        for (const auto& [key, alias] : aliases) {
            static_cast<void>(key);
            declarations += "// " + alias.target_identifier + " mapped from " + alias.expression + "\n";
            if (alias.kind == RuntimePatchReferenceKind::function) {
                const auto function_type = alias.function_pointer_type.empty()
                                               ? "decltype(&" + alias.expression + ")"
                                               : alias.function_pointer_type;
                declarations += "static constexpr auto " + alias.identifier +
                                " = recode::patch::function_reference<" + function_type + ">(" +
                                hex_literal(alias.rva) + ");\n";
            } else {
                declarations += "static auto " + alias.identifier +
                                " = recode::patch::data_reference<decltype(" + alias.expression + ")>(" +
                                hex_literal(alias.rva) + ");\n";
            }
        }
        const auto insertion = line_start(source, tokens[final_definition->name_index].start);
        source.insert(insertion, imports + declarations);
        if (function.function_pointer_type.empty()) {
            source += "\nRECODE_REGISTER_HOOK_OFFSET(" + function.function_name + ", " + hex_literal(rva) + ");\n";
        } else {
            source += "\nusing recode_patch_replacement_type = " + function.function_pointer_type + ";\n"
                      "static constexpr recode_patch_replacement_type recode_patch_replacement = &" +
                      function.qualified_function_name + ";\n"
                      "namespace { const ::recode::patch::HookRegistration recode_patch_hook_registration{"
                      "::recode::patch::TargetAddress::main_executable(" + hex_literal(rva) + "), "
                      "recode_patch_replacement}; }\n";
        }
        return source;
    }

    /// Renders a GoogleTest module that delegates execution to a separate function-only runner module.
    /// @param function Function identity, canonical header, and prototype fingerprint.
    /// @return One-module source file containing a single snapshot replay test.
    [[nodiscard]] static std::string render_snapshot_adapter(const RuntimePatchFunctionSource& function) {
        const auto suffix = module_identifier(function.function_stem);
        return "// Module purpose: This generated test module replays every recorded invocation of " +
               function.function_name + " through the isolated Patch SDK runner.\nmodule;\n"
               "#include <gtest/gtest.h>\nexport module recode.generated.snapshot_tests." + suffix +
               ";\nimport std;\nimport recode.generated.snapshot_runner." + suffix + ";\n\n"
               "/// Reports the first semantic mismatch from the generated standalone replay helper.\n"
               "TEST(" + suffix + ", MatchesRecordedExecutions) {\n    try {\n"
               "        EXPECT_GT(run_snapshot_tests(), 0U);\n"
               "    } catch (const std::exception& error) {\n        FAIL() << error.what();\n    }\n}\n";
    }

    /// Renders the snapshot runner without GTest includes to isolate recovered CRT-like declarations.
    /// @param function Function identity, canonical header, and prototype fingerprint.
    /// @return Module that resolves the exact function overload and replays its snapshots.
    [[nodiscard]] static std::string render_snapshot_runner(const RuntimePatchFunctionSource& function) {
        const auto rva = function.entry_address - function.preferred_image_base;
        const auto suffix = module_identifier(function.function_stem);
        if (function.function_pointer_type.empty())
            throw RpcError{-32001, "The selected function has no exact prototype for snapshot replay."};
        return "// Module purpose: This generated module selects and replays only the editable function " +
               function.function_name + ".\nmodule;\n#include \"" + function.canonical_header_relative_path +
               "\"\nexport module recode.generated.snapshot_runner." + suffix +
               ";\nimport std;\nimport recode.patch;\nimport recode.patch.snapshot_test_runtime;\n\n"
               "using recode_snapshot_target_type = " + function.function_pointer_type + ";\n"
               "static constexpr recode_snapshot_target_type recode_snapshot_target = &" +
               function.qualified_function_name + ";\n\n"
               "/// Runs all portable snapshot invocations; change this one mode to enable per-mock validation.\n"
               "export [[nodiscard]] std::size_t run_snapshot_tests() {\n"
               "    constexpr auto validation_mode = recode::patch::SnapshotValidationMode::non_strict;\n"
               "    return recode::patch::test::run_all_snapshots<recode_snapshot_target>(\n"
               "        std::filesystem::path{__FILE__}.parent_path() / \"snapshots\",\n"
               "        recode::patch::SnapshotFunctionIdentity{" + cpp_string(function.module_name) + ", " +
               hex_literal(rva) + "}, " + cpp_string(function.prototype_fingerprint) +
               ", validation_mode);\n}\n";
    }

    /// Copies missing SDK files and prepares the shared editable-patch/read-only-source CMake project.
    /// @param recode_root Active generated-source root receiving the editable SDK copy.
    /// @param sdk_source_root Backend build's SDK source directory.
    /// @param failure_stage Optional caller-owned diagnostic slot updated with bounded stage names before each phase.
    /// @throws RpcError for missing source assets, unsafe symlinks, or failed filesystem operations.
    static void prepare_sdk(const std::filesystem::path& recode_root, const std::filesystem::path& sdk_source_root,
                            std::string_view* failure_stage) {
        set_failure_stage(failure_stage, "validate_sdk_source");
        std::error_code error;
        if (!std::filesystem::is_regular_file(sdk_source_root / "VERSION", error) || error)
            throw RpcError{-32001, "The Patch SDK for this backend build is unavailable. Rebuild the backend from a "
                                   "complete source checkout."};
        const auto sdk_target = recode_root / "sdk" / "patch";
        set_failure_stage(failure_stage, "validate_sdk_target_path");
        reject_symlink_components(recode_root, sdk_target);
        set_failure_stage(failure_stage, "create_sdk_target_directory");
        std::filesystem::create_directories(sdk_target, error);
        if (error)
            throw RpcError{-32001, "Unable to create the generated Patch SDK directory: " + error.message()};
        // Keep one bounded stage for the copy batch rather than emitting per-asset telemetry.
        set_failure_stage(failure_stage, "copy_sdk_assets");
        for (const auto& entry : std::filesystem::recursive_directory_iterator(sdk_source_root)) {
            const auto relative = std::filesystem::relative(entry.path(), sdk_source_root, error);
            if (error)
                throw RpcError{-32001, "Unable to resolve a Patch SDK asset path: " + error.message()};
            const auto destination = sdk_target / relative;
            reject_symlink_components(recode_root, destination);
            if (entry.is_symlink(error))
                throw RpcError{-32001, "The backend Patch SDK contains an unsupported symbolic link."};
            if (entry.is_directory(error)) {
                std::filesystem::create_directories(destination, error);
                if (error)
                    throw RpcError{-32001, "Unable to create a generated Patch SDK folder: " + error.message()};
            } else if (entry.is_regular_file(error) && !std::filesystem::exists(destination, error)) {
                std::filesystem::copy_file(entry.path(), destination, std::filesystem::copy_options::none, error);
                if (error && error != std::errc::file_exists)
                    throw RpcError{-32001, "Unable to copy Patch SDK asset " + relative.generic_string() + ": " +
                                               error.message()};
                error.clear();
            }
        }
        set_failure_stage(failure_stage, "verify_sdk_copy");
        if (!std::filesystem::is_regular_file(sdk_target / "VERSION", error) || error)
            throw RpcError{-32001, "The generated Patch SDK copy is incomplete because VERSION is missing."};
        const auto project_template = sdk_target / "runtime_patch_project.cmake.in";
        const auto build_cmake = recode_root / "build" / "CMakeLists.txt";
        set_failure_stage(failure_stage, "validate_runtime_patch_build_path");
        reject_symlink_components(recode_root, build_cmake);
        set_failure_stage(failure_stage, "create_runtime_patch_build_directory");
        std::filesystem::create_directories(build_cmake.parent_path(), error);
        if (error)
            throw RpcError{-32001, "Unable to create runtime-patch build metadata directory: " + error.message()};
        set_failure_stage(failure_stage, "publish_runtime_patch_build_metadata");
        if (!std::filesystem::exists(build_cmake, error)) {
            std::filesystem::copy_file(project_template, build_cmake, std::filesystem::copy_options::none, error);
            if (error && error != std::errc::file_exists)
                throw RpcError{-32001, "Unable to create runtime-patch CMake project metadata: " + error.message()};
        }
        ensure_materialized_source_build(build_cmake, recode_root, sdk_target, failure_stage);
    }

    /// Adds the read-only executable target to known generated CMake projects without replacing user CMake files.
    /// @param build_cmake Shared `recode/build/CMakeLists.txt` path.
    /// @param recode_root Generated source root containing functions, headers, and the copied SDK.
    /// @param sdk_target Project-local Patch SDK containing the target helper and batch template.
    /// @param failure_stage Optional caller-owned diagnostic stage.
    /// @throws RpcError when a generated helper cannot be published.
    static void ensure_materialized_source_build(const std::filesystem::path& build_cmake,
                                                 const std::filesystem::path& recode_root,
                                                 const std::filesystem::path& sdk_target,
                                                 std::string_view* failure_stage) {
        set_failure_stage(failure_stage, "prepare_readonly_source_cmake_target");
        std::ifstream input{build_cmake, std::ios::binary};
        if (!input)
            throw RpcError{-32001, "Unable to inspect the generated CMake project for the read-only source target."};
        std::string cmake_source{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
        constexpr std::string_view target_marker{"# ReCode managed read-only source executable"};
        constexpr std::string_view readonly_target_include{
            "include(\"${CMAKE_CURRENT_LIST_DIR}/../sdk/patch/recode_materialized_sources.cmake\")"};
        constexpr std::string_view patch_anchor{
            "# Generated snapshot tests need the JSON runtime but not the SDK's independent fixture executables."};
        if (cmake_source.find(target_marker) == std::string::npos) {
            const auto existing_include = cmake_source.find(readonly_target_include);
            if (existing_include != std::string::npos) {
                cmake_source.insert(existing_include, std::string{target_marker} + "\n");
                std::ofstream output{build_cmake, std::ios::binary | std::ios::trunc};
                if (!output)
                    throw RpcError{
                        -32001, "Unable to mark the existing read-only source target in the generated CMake project."};
                output.write(cmake_source.data(), static_cast<std::streamsize>(cmake_source.size()));
                output.close();
                if (!output)
                    throw RpcError{-32001,
                                   "Unable to write the read-only source marker to the generated CMake project."};
            }
        }
        if (cmake_source.find(target_marker) == std::string::npos &&
            cmake_source.find("add_library(ReCodePatch SHARED") != std::string::npos) {
            auto anchor = cmake_source.find(patch_anchor);
            if (anchor == std::string::npos) {
                constexpr std::string_view sdk_subdirectory_anchor{
                    "add_subdirectory(\"${CMAKE_CURRENT_LIST_DIR}/../sdk/patch\""};
                anchor = cmake_source.find(sdk_subdirectory_anchor);
            }
            if (anchor == std::string::npos)
                anchor = cmake_source.find("add_library(ReCodePatch SHARED");
            if (anchor != std::string::npos) {
                cmake_source.insert(anchor, "if(NOT RECODE_BUILD_READONLY_SOURCES_ONLY)\n");
                cmake_source +=
                    "\nendif()\n\n"
                    "# ReCode managed read-only source executable\n"
                    "if(RECODE_BUILD_READONLY_SOURCES_ONLY)\n"
                    "    include(\"${CMAKE_CURRENT_LIST_DIR}/../sdk/patch/recode_materialized_sources.cmake\")\n"
                    "endif()\n";
                std::ofstream output{build_cmake, std::ios::binary | std::ios::trunc};
                if (!output)
                    throw RpcError{-32001, "Unable to add the read-only source target to the generated CMake project."};
                output.write(cmake_source.data(), static_cast<std::streamsize>(cmake_source.size()));
                output.close();
                if (!output)
                    throw RpcError{-32001,
                                   "Unable to write the read-only source target to the generated CMake project."};
            }
        }

        std::error_code error;
        set_failure_stage(failure_stage, "publish_readonly_source_selection_config");
        const auto selection_template = sdk_target / "materialized_sources.json.in";
        const auto selection_config = build_cmake.parent_path() / "materialized_sources.json";
        reject_symlink_components(recode_root, selection_config);
        if (!std::filesystem::is_regular_file(selection_template, error) || error)
            throw RpcError{-32001, "The Patch SDK is missing the default materialized-source selection config."};
        std::filesystem::copy_file(selection_template, selection_config, std::filesystem::copy_options::none, error);
        if (error && error != std::errc::file_exists)
            throw RpcError{-32001, "Unable to create the materialized-source selection config: " + error.message()};

        set_failure_stage(failure_stage, "publish_readonly_source_build_script");
        const auto script_template = sdk_target / "build_materialized_sources.bat.in";
        const auto build_script = recode_root / "build" / "build_materialized_sources.bat";
        reject_symlink_components(recode_root, build_script);
        if (!std::filesystem::is_regular_file(script_template, error) || error)
            throw RpcError{-32001, "The Patch SDK is missing its read-only source build script template."};
        std::filesystem::copy_file(script_template, build_script, std::filesystem::copy_options::none, error);
        if (error && error != std::errc::file_exists)
            throw RpcError{-32001, "Unable to create the read-only source build script: " + error.message()};
    }

    /// Verifies that function and snapshot identity fields are safe for generated C++ and project paths.
    /// @param function Backend-derived function source and ABI metadata.
    /// @throws RpcError when a name, RVA, include path, or parameter cannot be represented safely.
    static void validate_function(const RuntimePatchFunctionSource& function) {
        if (!std::regex_match(function.function_name, std::regex{"[A-Za-z_][A-Za-z0-9_]*"}) ||
            !std::regex_match(function.function_stem, std::regex{"FUN_[0-9A-Fa-f]+"}))
            throw RpcError{-32602, "The selected function has no supported address-backed generated C++ identity."};
        if (function.entry_address < function.preferred_image_base)
            throw RpcError{-32602, "The function entry is below the preferred image base."};
        if (function.module_name.empty() || function.prototype_fingerprint.empty())
            throw RpcError{-32602, "The backend did not provide stable snapshot function identity metadata."};
        const auto header = std::filesystem::path{function.canonical_header_relative_path};
        const auto canonical_source = std::filesystem::path{function.canonical_source_relative_path};
        const auto editable_directory = std::filesystem::path{function.editable_relative_directory};
        if (header.empty() || header.is_absolute() || header.generic_string().starts_with("../") ||
            header.generic_string().find("/../") != std::string::npos)
            throw RpcError{-32602, "The canonical generated header path is not a safe project-relative include."};
        if (!function.canonical_source_relative_path.empty() &&
            (canonical_source.is_absolute() || canonical_source.generic_string().starts_with("../") ||
             canonical_source.generic_string().find("/../") != std::string::npos ||
             canonical_source.extension() != ".cpp"))
            throw RpcError{-32602,
                           "The canonical generated implementation path is not a safe project-relative source."};
        if (!function.editable_relative_directory.empty() &&
            (editable_directory.is_absolute() || editable_directory.generic_string().starts_with("../") ||
             editable_directory.generic_string().find("/../") != std::string::npos ||
             editable_directory.generic_string().find('\\') != std::string::npos ||
             !editable_directory.generic_string().ends_with("/build")))
            throw RpcError{-32602, "The editable function directory is not a safe generated build path."};
        if (function.canonical_header_source.find(function.function_name) == std::string::npos &&
            !function.canonical_header_source.empty())
            throw RpcError{-32602, "The isolated generated header does not declare the selected function."};
        for (std::size_t index = 0; index < function.parameter_names.size(); ++index) {
            const auto& parameter = function.parameter_names[index];
            if (!std::regex_match(parameter, std::regex{"[A-Za-z_][A-Za-z0-9_]*"}))
                throw RpcError{-32602, "Function prototype parameter " + std::to_string(index) + " ('" + parameter +
                                           "') is not a valid C++ identifier."};
        }
    }

    /// Rejects symbolic links and path escapes under the active generated-source root.
    /// @param root ReCode source root owned by the current project.
    /// @param destination Backend-derived function or SDK destination.
    /// @throws RpcError when a path escapes root or an existing component is a symbolic link.
    static void reject_symlink_components(const std::filesystem::path& root, const std::filesystem::path& destination) {
        std::error_code error;
        const auto normalized_root = std::filesystem::weakly_canonical(root, error);
        if (error)
            throw RpcError{-32001, "Unable to resolve active generated-source root: " + error.message()};
        const auto normalized_destination = std::filesystem::absolute(destination).lexically_normal();
        // Windows treats drive-letter case as insignificant, while lexically_relative compares root names exactly.
        // Align only the root-name spelling so normal component checks still reject paths outside this project root.
        auto destination_for_relative = normalized_destination;
#if defined(_WIN32)
        const auto destination_root_name = normalized_destination.root_name().native();
        const auto root_name = normalized_root.root_name().native();
        if (destination_root_name.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()) &&
            root_name.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()) &&
            CompareStringOrdinal(destination_root_name.data(), static_cast<int>(destination_root_name.size()),
                                 root_name.data(), static_cast<int>(root_name.size()), TRUE) == CSTR_EQUAL) {
            auto component = normalized_destination.begin();
            if (component != normalized_destination.end())
                ++component; // Skip the drive or UNC root name now that the canonical spelling is substituted.
            destination_for_relative = normalized_root.root_name();
            if (component != normalized_destination.end() && *component == normalized_destination.root_directory()) {
                destination_for_relative /= *component;
                ++component;
            }
            for (; component != normalized_destination.end(); ++component)
                destination_for_relative /= *component;
        }
#endif
        const auto relative = destination_for_relative.lexically_relative(normalized_root);
        if (relative.empty() || relative.is_absolute() || *relative.begin() == "..")
            throw RpcError{-32001, "The generated runtime-patch path escapes the active ReCode source root."};
        auto current = normalized_root;
        for (const auto& component : relative) {
            current /= component;
            const auto status = std::filesystem::symlink_status(current, error);
            if (error == std::errc::no_such_file_or_directory) {
                error.clear();
                break;
            }
            if (error)
                throw RpcError{-32001, "Unable to inspect a generated runtime-patch path: " + error.message()};
            if (std::filesystem::is_symlink(status))
                throw RpcError{-32001,
                               "A generated runtime-patch path contains a symbolic link; remove it before retrying."};
        }
    }

    /// Publishes a complete file only if no prior user-owned file exists at the destination.
    /// @param path Backend-derived output path.
    /// @param contents Complete UTF-8 file contents.
    /// @param failure_stage Optional caller-owned diagnostic slot updated with bounded publication stages.
    /// @return True when newly created, false when an existing file must be preserved.
    /// @throws RpcError when staging or publication fails.
    [[nodiscard]] static bool write_new_file(const std::filesystem::path& path, std::string_view contents,
                                             std::string_view* failure_stage = nullptr) {
        set_failure_stage(failure_stage, "inspect_output_file");
        std::error_code error;
        if (std::filesystem::exists(path, error))
            return false;
        if (error)
            throw RpcError{-32001, "Unable to inspect generated runtime-patch file: " + error.message()};
        const auto temporary = path.string() + ".recode-tmp";
        set_failure_stage(failure_stage, "open_staged_output_file");
        std::ofstream staged(temporary, std::ios::binary | std::ios::out | std::ios::trunc);
        if (!staged)
            throw RpcError{-32001, "Unable to stage generated runtime-patch file: " + temporary};
        set_failure_stage(failure_stage, "write_staged_output_file");
        staged.write(contents.data(), static_cast<std::streamsize>(contents.size()));
        staged.close();
        if (!staged) {
            std::filesystem::remove(temporary, error);
            throw RpcError{-32001, "Unable to write generated runtime-patch file: " + temporary};
        }
        set_failure_stage(failure_stage, "rename_staged_output_file");
        std::filesystem::rename(temporary, path, error);
        if (error) {
            const auto message = error.message();
            std::filesystem::remove(temporary, error);
            if (std::filesystem::exists(path))
                return false;
            throw RpcError{-32001, "Unable to publish generated runtime-patch file: " + message};
        }
        return true;
    }

    /// Produces a stable hexadecimal C++ literal for an image-relative address.
    /// @param value Full-width address to render.
    /// @return Lowercase hexadecimal value with an unsigned-long-long suffix.
    [[nodiscard]] static std::string hex_literal(std::uint64_t value) {
        std::ostringstream text;
        text << "0x" << std::hex << std::nouppercase << value << "ULL";
        return text.str();
    }

    /// Sanitizes an address-derived filename for use in an exported module name.
    /// @param stem Function source stem.
    /// @return Module suffix containing only C++ identifier characters.
    [[nodiscard]] static std::string module_identifier(std::string_view stem) {
        std::string result;
        for (const auto character : stem)
            result.push_back(std::isalnum(static_cast<unsigned char>(character)) || character == '_' ? character : '_');
        return result;
    }

    /// Escapes a value for use in an ordinary C++ string literal.
    /// @param value UTF-8 string embedded in generated test code.
    /// @return Quoted C++ literal with control and quote characters escaped.
    [[nodiscard]] static std::string cpp_string(std::string_view value) {
        std::string result{"\""};
        for (const auto character : value) {
            if (character == '\\' || character == '"')
                result.push_back('\\');
            if (character == '\n') {
                result += "\\n";
                continue;
            }
            if (character == '\r') {
                result += "\\r";
                continue;
            }
            result.push_back(character);
        }
        result.push_back('"');
        return result;
    }

    /// Locates the declaration line for import and alias insertion.
    /// @param source Full generated translation unit.
    /// @param offset Token byte offset.
    /// @return Byte offset immediately after the preceding newline, or zero at file start.
    [[nodiscard]] static std::size_t line_start(std::string_view source, std::size_t offset) {
        const auto newline = source.rfind('\n', offset);
        return newline == std::string_view::npos ? 0U : newline + 1U;
    }
};

} // namespace recode::runtime::rpc::service
