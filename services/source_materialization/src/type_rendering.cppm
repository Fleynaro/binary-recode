// Module purpose: This module maps canonical data-type descriptors to source-language declarations so generated headers
// reflect the shared type model.
export module recode.services.source_materialization.type_rendering;

import recode.core;
import std;

export namespace recode::services::source_materialization {

namespace core = recode::core;

/// One parameter recovered from a generated C function declarator.
struct ParsedSourceParameter final {
    std::string name;
    std::string type_spelling;
};

/// A project type name equivalent to one transient native source type token.
struct ProjectSourceTypeAlias final {
    std::string_view name_space;
    std::string_view name;
};

/// Provides stateless type-name and C++ declarator algorithms over caller-owned canonical descriptors.
/// Resolver callbacks are borrowed only for one call, so the renderer owns no project or cache lifetime.
class TypeRendering final {
public:
    /// Resolves an explicit stable type identity written as a source type token.
    ///
    /// Generated artifacts may contain canonical identities such as `type.pdb.primitive.void_pointer` when the
    /// native type provider cannot render a project spelling. These tokens must be checked through the project's
    /// indexed identity lookup before they are treated as ordinary type names.
    /// @param spelling Normalized source token to inspect.
    /// @param resolve_identity Bounded lookup that returns the canonical identity only when it exists.
    /// @return The existing canonical type ID for a stable identity token, or no value for ordinary/unresolved names.
    template <typename Resolver>
    [[nodiscard]] static std::optional<core::DataTypeId>
    canonical_type_identity_from_source(std::string_view spelling, const Resolver& resolve_identity) {
        if (!spelling.starts_with("type.") && !spelling.starts_with("ghidra.type."))
            return std::nullopt;
        return resolve_identity(spelling);
    }

    /// Maps native source aliases for built-in types to their stable core identities.
    /// @param spelling Normalized source type token emitted by generated C.
    /// @return The canonical builtin identity when the token is a supported alias.
    [[nodiscard]] static std::optional<core::DataTypeId>
    builtin_type_identity_from_source(std::string_view spelling) {
        static constexpr std::array aliases{
            std::pair{std::string_view{"void"}, std::string_view{"type.void"}},
            std::pair{std::string_view{"void_t"}, std::string_view{"type.void"}},
            std::pair{std::string_view{"char"}, std::string_view{"type.int1"}},
            std::pair{std::string_view{"signed char"}, std::string_view{"type.int1"}},
            std::pair{std::string_view{"unsigned char"}, std::string_view{"type.uint1"}},
            std::pair{std::string_view{"int1"}, std::string_view{"type.int1"}},
            std::pair{std::string_view{"int2"}, std::string_view{"type.int2"}},
            std::pair{std::string_view{"int4"}, std::string_view{"type.int4"}},
            std::pair{std::string_view{"int8"}, std::string_view{"type.int8"}},
            std::pair{std::string_view{"uint1"}, std::string_view{"type.uint1"}},
            std::pair{std::string_view{"uint2"}, std::string_view{"type.uint2"}},
            std::pair{std::string_view{"uint4"}, std::string_view{"type.uint4"}},
            std::pair{std::string_view{"uint8"}, std::string_view{"type.uint8"}},
            std::pair{std::string_view{"undefined1"}, std::string_view{"type.undefined1"}},
            std::pair{std::string_view{"undefined2"}, std::string_view{"type.undefined2"}},
            std::pair{std::string_view{"undefined4"}, std::string_view{"type.undefined4"}},
            std::pair{std::string_view{"undefined8"}, std::string_view{"type.undefined8"}},
        };
        for (const auto& [source_name, type_id] : aliases)
            if (source_name == spelling)
                return core::DataTypeId{std::string{type_id}};
        return std::nullopt;
    }

    /// Maps a known native-only type spelling to an equivalent imported project typedef.
    /// @param spelling Normalized type token emitted in native-generated C.
    /// @return Exact project namespace/name pair when the token has a known imported equivalent.
    [[nodiscard]] static std::optional<ProjectSourceTypeAlias>
    project_source_type_alias(std::string_view spelling) noexcept {
        // Native WinAPI prototypes use a compiler-spec placeholder for void pointers. Ghidra's migrated Windows
        // headers expose the same ABI as winnt.h::PVOID, whose canonical descriptor points to void.
        if (spelling == "type.pdb.primitive.void_pointer" || spelling == "void_t*")
            return ProjectSourceTypeAlias{"winnt.h", "PVOID"};
        return std::nullopt;
    }

    /// Identifies imported string types whose data-type kind may remain unknown in the project catalog.
    /// @param type_name Canonical or display type name retained from the source archive.
    /// @return True when the name identifies an ordinary or Unicode string, ignoring character case.
    [[nodiscard]] static bool is_string_type_name(std::string_view type_name) noexcept {
        return contains_ascii_case_insensitive(type_name, "string") ||
               is_unicode_string_type_name(type_name);
    }

    /// Identifies UTF-16-like string names used by Ghidra and imported type archives.
    /// @param type_name Canonical or display type name retained from the source archive.
    /// @return True for Unicode, UTF-16, or wide-string names, ignoring character case.
    [[nodiscard]] static bool is_unicode_string_type_name(std::string_view type_name) noexcept {
        return contains_ascii_case_insensitive(type_name, "unicode") ||
               contains_ascii_case_insensitive(type_name, "utf16") ||
               contains_ascii_case_insensitive(type_name, "utf-16") ||
               contains_ascii_case_insensitive(type_name, "wstring");
    }

    /// Identifies C-string types whose byte representation ends at a NUL terminator.
    /// @param type_name Canonical or display type name retained from the source archive.
    /// @return True when the name contains the ASCII spelling `cstring`, ignoring character case.
    [[nodiscard]] static bool is_c_string_type_name(std::string_view type_name) noexcept {
        return contains_ascii_case_insensitive(type_name, "cstring");
    }

    /// Splits and parses a bounded parameter list while respecting nested declarators and array brackets.
    ///
    /// Generated decompiler source includes declarations such as `float4 value` and
    /// `undefined1 (*matrix)[16]`. Splitting on every comma or taking the final whitespace token loses the
    /// latter's parameter name and changes its type. This parser only extracts the name and preserves the
    /// remaining type spelling; semantic type lookup remains the caller's responsibility.
    /// @param parameters Text between a function declaration's outer parentheses.
    /// @return Ordered named parameters, an empty vector for `void`, or no value for malformed declarations.
    [[nodiscard]] static std::optional<std::vector<ParsedSourceParameter>> parse_source_parameters(
        std::string_view parameters) {
        const auto trim_view = [](std::string_view value) {
            const auto first = value.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos)
                return std::string_view{};
            return value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1U);
        };
        const auto parse_parameter = [&](std::string_view declaration, std::size_t ordinal)
            -> std::optional<ParsedSourceParameter> {
            declaration = trim_view(declaration);
            if (declaration.empty())
                return std::nullopt;
            if (declaration == "void")
                return ParsedSourceParameter{};

            // A pointer-to-array declarator puts its identifier inside `(*)`; remove only that identifier so
            // `T (*name)[N]` remains `T (*)[N]` for the native type resolver.
            for (std::size_t open = declaration.find('('); open != std::string_view::npos;
                 open = declaration.find('(', open + 1U)) {
                const auto close = declaration.find(')', open + 1U);
                if (close == std::string_view::npos)
                    return std::nullopt;
                auto inner = trim_view(declaration.substr(open + 1U, close - open - 1U));
                if (inner.empty() || inner.front() != '*')
                    continue;
                auto name_start = std::size_t{1};
                while (name_start < inner.size() && std::isspace(static_cast<unsigned char>(inner[name_start])))
                    ++name_start;
                auto name_end = name_start;
                if (name_end == inner.size() ||
                    !(std::isalpha(static_cast<unsigned char>(inner[name_end])) || inner[name_end] == '_'))
                    continue;
                while (name_end < inner.size() &&
                       (std::isalnum(static_cast<unsigned char>(inner[name_end])) || inner[name_end] == '_'))
                    ++name_end;
                if (!trim_view(inner.substr(name_end)).empty())
                    continue;
                std::string type_spelling;
                type_spelling.reserve(declaration.size() - (name_end - name_start));
                type_spelling.append(declaration.substr(0U, open + 1U));
                type_spelling.append(inner.substr(0U, name_start));
                type_spelling.append(inner.substr(name_end));
                type_spelling.append(declaration.substr(close));
                return ParsedSourceParameter{std::string{inner.substr(name_start, name_end - name_start)},
                                             std::move(type_spelling)};
            }

            // Ordinary source declarations put the parameter identifier last. Accept only a whitespace-delimited
            // trailing identifier, so an unnamed scalar type such as `uint32_t` remains a type spelling.
            auto end = declaration.size();
            while (end > 0U && std::isspace(static_cast<unsigned char>(declaration[end - 1U])))
                --end;
            auto begin = end;
            while (begin > 0U &&
                   (std::isalnum(static_cast<unsigned char>(declaration[begin - 1U])) || declaration[begin - 1U] == '_'))
                --begin;
            const bool pointer_name_is_attached = begin > 0U && end > begin &&
                                                  (declaration[begin - 1U] == '*' || declaration[begin - 1U] == '&');
            if (begin > 0U && end > begin &&
                (std::isspace(static_cast<unsigned char>(declaration[begin - 1U])) || pointer_name_is_attached)) {
                const auto type = trim_view(declaration.substr(0U, begin));
                if (!type.empty())
                    return ParsedSourceParameter{std::string{declaration.substr(begin, end - begin)},
                                                 std::string{type}};
            }
            return ParsedSourceParameter{"param_" + std::to_string(ordinal + 1U), std::string{declaration}};
        };

        std::vector<ParsedSourceParameter> result;
        std::size_t segment_start{};
        std::size_t parentheses{};
        std::size_t brackets{};
        std::size_t braces{};
        const auto append_segment = [&](std::size_t end) -> bool {
            const auto segment = trim_view(parameters.substr(segment_start, end - segment_start));
            if (segment.empty())
                return false;
            auto parsed = parse_parameter(segment, result.size());
            if (!parsed)
                return false;
            if (parsed->type_spelling.empty())
                return true; // The sole `void` parameter means no parameters.
            result.push_back(std::move(*parsed));
            return true;
        };

        if (trim_view(parameters).empty())
            return result;
        for (std::size_t index = 0; index < parameters.size(); ++index) {
            switch (parameters[index]) {
                case '(':
                    ++parentheses;
                    break;
                case ')':
                    if (parentheses == 0U)
                        return std::nullopt;
                    --parentheses;
                    break;
                case '[':
                    ++brackets;
                    break;
                case ']':
                    if (brackets == 0U)
                        return std::nullopt;
                    --brackets;
                    break;
                case '{':
                    ++braces;
                    break;
                case '}':
                    if (braces == 0U)
                        return std::nullopt;
                    --braces;
                    break;
                case ',':
                    if (parentheses == 0U && brackets == 0U && braces == 0U) {
                        if (!append_segment(index))
                            return std::nullopt;
                        segment_start = index + 1U;
                    }
                    break;
                default:
                    break;
            }
        }
        if (parentheses != 0U || brackets != 0U || braces != 0U || !append_segment(parameters.size()))
            return std::nullopt;
        return result;
    }

    /// Recognizes Ghidra's reserved NULL_DATATYPE_ID after it leaked into an older persisted GZF reference.
    /// @param id Canonical identity requested by a generated-source renderer.
    /// @return True only for the unsigned spelling of Ghidra's signed -1 null datatype sentinel.
    [[nodiscard]] static bool is_ghidra_null_type_identity(std::string_view id) noexcept {
        return id == "ghidra.type.18446744073709551615";
    }

    /// Returns the C++ name of a declaration with its namespace path attached.
    /// @param type Canonical type descriptor whose namespace and identifier form one source name.
    /// @return Namespace-qualified source name suitable for generated C++.
    [[nodiscard]] static std::string qualified_name(const core::DataTypeDescriptor& type) {
        const auto name = source_name(type);
        // Anonymous GZF function-signature descriptors use an identity-derived alias that is shared across scopes.
        if (uses_synthetic_ghidra_function_type_name(type))
            return name;
        const auto name_space = source_namespace_name(type.namespace_name);
        return name_space.empty() ? name : name_space + "::" + name;
    }

    /// Identifies GZF function descriptors whose archive supplies only a generic placeholder instead of a name.
    /// @param type Canonical type descriptor whose function-type name is inspected.
    /// @return True when a stable generated alias is needed because no meaningful name was imported.
    [[nodiscard]] static bool uses_synthetic_ghidra_function_type_name(const core::DataTypeDescriptor& type) noexcept {
        return type.kind == core::DataTypeKind::function_definition && type.source_archive &&
               *type.source_archive == "ghidra.gzf" &&
               (type.name.empty() || type.name == "_function_type" || type.name == "function_type");
    }

    /// Returns the identifier used in generated C++ while preserving imported names in the project model.
    /// @param type Canonical descriptor whose source spelling may differ from its archive display name.
    /// @return A valid source identifier, with GZF scalar names mapped to ReCode's width-explicit aliases.
    [[nodiscard]] static std::string source_name(const core::DataTypeDescriptor& type) {
        if (uses_synthetic_ghidra_function_type_name(type))
            return "recode_function_type_" + source_identifier(type.id);
        if (type.kind == core::DataTypeKind::boolean)
            return "bool";
        // Built-in keywords are valid C type spellings and must not be escaped as user-defined identifiers.
        // GZF may preserve these descriptors as unknown/typedef nodes, so their semantic name is also authoritative.
        if (type.name == "wchar_t" || type.name == "char8_t" || type.name == "char16_t" ||
            type.name == "char32_t" || type.name == "float" || type.name == "double")
            return type.name;
        if (type.source_archive && *type.source_archive == "ghidra.gzf") {
            if (type.kind == core::DataTypeKind::void_type)
                return "void_t";
            if ((type.kind == core::DataTypeKind::signed_integer ||
                 type.kind == core::DataTypeKind::unsigned_integer) &&
                (type.size == 1U || type.size == 2U || type.size == 4U || type.size == 8U))
                return std::string{type.kind == core::DataTypeKind::signed_integer ? "int" : "uint"} +
                       std::to_string(type.size);
            if (type.kind == core::DataTypeKind::floating_point && (type.size == 4U || type.size == 8U))
                return "float" + std::to_string(type.size);
        }
        // Keep the imported declaration spelling in generated source. Stable IDs remain in the marker comments and
        // source maps, where they provide identity without making the C++ declaration unreadable.
        return source_identifier(type.name);
    }

    /// Converts an optional namespace plus a possibly qualified source name into one valid C++ name.
    /// @param name Source identifier or qualified name as stored in the project model.
    /// @param name_space Explicit namespace metadata, when available.
    /// @return Sanitized namespace components and leaf identifier joined by `::`.
    [[nodiscard]] static std::string source_qualified_name(std::string_view name,
                                                           std::string_view name_space = {}) {
        const auto separator = name.rfind("::");
        auto leaf = separator == std::string_view::npos ? name : name.substr(separator + 2U);
        auto effective_namespace = name_space;
        if (separator != std::string_view::npos) {
            const auto embedded_namespace = name.substr(0U, separator);
            if (effective_namespace.empty() || embedded_namespace == effective_namespace ||
                embedded_namespace.starts_with(std::string{effective_namespace} + "::") ||
                effective_namespace.starts_with(std::string{embedded_namespace} + "::"))
                effective_namespace = embedded_namespace;
        }
        const auto rendered_namespace = source_namespace_name(effective_namespace);
        const auto rendered_leaf = source_identifier(leaf);
        return rendered_namespace.empty() ? rendered_leaf : rendered_namespace + "::" + rendered_leaf;
    }

    /// Builds the source identifier for a global while retaining its stable ID for lookup and mapping elsewhere.
    /// @param name Imported or user-selected display name retained for the global symbol.
    /// @param stable_id Stable project identity of the symbol, independent of its current display name.
    /// @return The valid source identifier derived from the imported or user-selected global name.
    [[nodiscard]] static std::string source_global_identifier(std::string_view name, std::string_view stable_id) {
        static_cast<void>(stable_id);
        return source_identifier(name);
    }

    /// Qualifies a global identifier inside its sanitized imported namespace.
    /// @param name Imported or user-selected display name retained for the global symbol.
    /// @param name_space Archived namespace path whose components are sanitized independently.
    /// @param stable_id Stable project identity of the symbol, independent of its current display name.
    /// @return A namespace-qualified spelling shared by global and function artifacts.
    [[nodiscard]] static std::string source_global_qualified_name(std::string_view name,
                                                                  std::string_view name_space,
                                                                  std::string_view stable_id) {
        const auto separator = name.rfind("::");
        const auto leaf = separator == std::string_view::npos ? name : name.substr(separator + 2U);
        auto effective_namespace = name_space;
        if (separator != std::string_view::npos) {
            const auto embedded_namespace = name.substr(0U, separator);
            if (effective_namespace.empty() || embedded_namespace == effective_namespace ||
                embedded_namespace.starts_with(std::string{effective_namespace} + "::") ||
                effective_namespace.starts_with(std::string{embedded_namespace} + "::"))
                effective_namespace = embedded_namespace;
        }
        const auto rendered_namespace = source_namespace_name(effective_namespace);
        const auto rendered_leaf = source_global_identifier(leaf, stable_id);
        return rendered_namespace.empty() ? rendered_leaf : rendered_namespace + "::" + rendered_leaf;
    }

    /// Converts a function name into its emitted C++ basename without discarding its stored namespace metadata.
    /// @param name Original function name, optionally including namespace qualification.
    /// @return A valid identifier for use inside the function's actual namespace.
    [[nodiscard]] static std::string source_function_identifier(std::string_view name) {
        const auto separator = name.rfind("::");
        const auto leaf = separator == std::string_view::npos ? name : name.substr(separator + 2U);
        return source_identifier(leaf);
    }

    /// Builds the source spelling from a function's preserved namespace path and compilable leaf name.
    /// @param name Original function name, optionally already namespace-qualified.
    /// @param name_space Explicit namespace metadata when available.
    /// @return A namespace-qualified C++ name with the original namespace components retained.
    [[nodiscard]] static std::string source_qualified_function_name(std::string_view name,
                                                                    std::string_view name_space = {}) {
        const auto separator = name.rfind("::");
        auto leaf = separator == std::string_view::npos ? name : name.substr(separator + 2U);
        auto effective_namespace = name_space;
        if (separator != std::string_view::npos) {
            const auto embedded_namespace = name.substr(0U, separator);
            if (effective_namespace.empty() || embedded_namespace == effective_namespace ||
                embedded_namespace.starts_with(std::string{effective_namespace} + "::") ||
                effective_namespace.starts_with(std::string{embedded_namespace} + "::"))
                effective_namespace = embedded_namespace;
        }
        const auto rendered_namespace = source_namespace_name(effective_namespace);
        const auto rendered_leaf = source_identifier(leaf);
        return rendered_namespace.empty() ? rendered_leaf : rendered_namespace + "::" + rendered_leaf;
    }

    /// Selects a method's fully qualified spelling or a free function's basename for its generated declaration.
    /// @param name Original function name, optionally already namespace-qualified.
    /// @param name_space Persisted namespace path.
    /// @param member_function True when the signature has an implicit object parameter and defines a class method.
    /// @return Fully qualified method name or a valid free-function identifier.
    [[nodiscard]] static std::string source_function_declaration_name(std::string_view name,
                                                                      std::string_view name_space,
                                                                      bool member_function) {
        return member_function ? source_qualified_function_name(name, name_space) : source_function_identifier(name);
    }

    /// Opens the actual stored namespace components for a generated free function.
    /// @param name_space Canonical namespace path sanitized by `source_namespace_name`.
    /// @return Nested namespace declarations or an empty string for global scope.
    [[nodiscard]] static std::string open_source_namespace(std::string_view name_space) {
        std::string result;
        std::size_t begin{};
        while (begin < name_space.size()) {
            const auto separator = name_space.find("::", begin);
            const auto end = separator == std::string_view::npos ? name_space.size() : separator;
            result += "namespace " + std::string{name_space.substr(begin, end - begin)} + " {\n";
            if (separator == std::string_view::npos)
                break;
            begin = separator + 2U;
        }
        return result;
    }

    /// Closes actual namespace components opened by `open_source_namespace` in reverse order.
    /// @param name_space Canonical namespace path sanitized by `source_namespace_name`.
    /// @return Namespace closing comments or an empty string for global scope.
    [[nodiscard]] static std::string close_source_namespace(std::string_view name_space) {
        std::vector<std::string_view> components;
        std::size_t begin{};
        while (begin < name_space.size()) {
            const auto separator = name_space.find("::", begin);
            const auto end = separator == std::string_view::npos ? name_space.size() : separator;
            components.push_back(name_space.substr(begin, end - begin));
            if (separator == std::string_view::npos)
                break;
            begin = separator + 2U;
        }
        std::string result;
        for (auto component = components.rbegin(); component != components.rend(); ++component)
            result += "} // namespace " + std::string{*component} + "\n";
        return result;
    }

    /// Maps one archived namespace path to its source namespace without changing saved metadata.
    /// @param name_space Source category or namespace path joined with `::`.
    /// @return Sanitized namespace path, or an empty string for global scope.
    [[nodiscard]] static std::string source_namespace_name(std::string_view name_space) {
        std::string result;
        std::size_t begin{};
        while (begin < name_space.size()) {
            const auto separator = name_space.find("::", begin);
            const auto end = separator == std::string_view::npos ? name_space.size() : separator;
            const auto component = name_space.substr(begin, end - begin);
            if (!component.empty()) {
                if (!result.empty())
                    result += "::";
                result += source_identifier(component);
            }
            if (separator == std::string_view::npos)
                break;
            begin = separator + 2U;
        }
        return result;
    }

    /// Returns the display name shared by type-report titles and uses when an imported descriptor is unnamed.
    /// @param type_name Current unqualified name from the canonical project type model.
    /// @return The current name, or a readable placeholder that does not expose a stable internal ID.
    [[nodiscard]] static std::string report_display_name(std::string_view type_name) {
        return type_name.empty() ? "unnamed_type" : std::string{type_name};
    }

    /// Returns the short portable Markdown filename derived from one current display name.
    ///
    /// Name sanitization is intentionally many-to-one. The report generator groups every descriptor that resolves to
    /// one filename into the same Markdown file, so stable internal identities never lengthen links or filenames.
    /// @param type_name Current type display name.
    /// @return Lowercase safe name such as `int1.md` or `player.md`.
    [[nodiscard]] static std::string report_filename(std::string_view type_name) {
        std::string slug;
        constexpr std::size_t maximum_slug_length{80U};
        slug.reserve(std::min(type_name.size(), maximum_slug_length));
        for (const auto character : report_display_name(type_name)) {
            const auto value = static_cast<unsigned char>(character);
            const bool alpha = (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z');
            const bool safe = alpha || (value >= '0' && value <= '9') || value == '_';
            if (safe && slug.size() < maximum_slug_length) {
                slug.push_back(static_cast<char>(alpha ? std::tolower(value) : value));
            } else if (!safe && !slug.empty() && slug.size() < maximum_slug_length && slug.back() != '_') {
                // Portable lowercase names make case and punctuation collisions deterministic on every platform.
                slug.push_back('_');
            }
        }
        while (!slug.empty() && slug.back() == '_')
            slug.pop_back();
        if (slug.empty())
            slug = "unnamed_type";
        constexpr std::array<std::string_view, 22> reserved_windows_names{
            "aux", "com1", "com2", "com3", "com4", "com5", "com6", "com7", "com8", "com9", "con",
            "lpt1", "lpt2", "lpt3", "lpt4", "lpt5", "lpt6", "lpt7", "lpt8", "lpt9", "nul", "prn"};
        if (std::ranges::find(reserved_windows_names, slug) != reserved_windows_names.end())
            slug += "_type";
        return slug + ".md";
    }

    /// Maps a canonical data type kind to the stable frontend wire category.
    /// @param kind Data-type category represented by the wire spelling.
    [[nodiscard]] static std::string wire_kind(core::DataTypeKind kind) {
        switch (kind) {
            case core::DataTypeKind::void_type:
            case core::DataTypeKind::boolean:
            case core::DataTypeKind::signed_integer:
            case core::DataTypeKind::unsigned_integer:
            case core::DataTypeKind::floating_point:
                return "primitive";
            case core::DataTypeKind::pointer:
                return "pointer";
            case core::DataTypeKind::array:
                return "array";
            case core::DataTypeKind::structure:
                return "struct";
            case core::DataTypeKind::union_type:
                return "union";
            case core::DataTypeKind::typedef_type:
                return "typedef";
            case core::DataTypeKind::enumeration:
                return "enum";
            case core::DataTypeKind::function_definition:
                return "function-signature";
            case core::DataTypeKind::unknown:
                return "unknown";
        }
        return "unknown";
    }

    /// Parses a frontend wire spelling and returns no value for unsupported categories.
    /// @param value Frontend wire spelling of a data-type category.
    [[nodiscard]] static std::optional<core::DataTypeKind> parse_wire_kind(std::string_view value) {
        static const std::map<std::string_view, core::DataTypeKind> kinds{
            {"primitive", core::DataTypeKind::unsigned_integer},
            {"unknown", core::DataTypeKind::unknown},
            {"void", core::DataTypeKind::void_type},
            {"boolean", core::DataTypeKind::boolean},
            {"signed_integer", core::DataTypeKind::signed_integer},
            {"unsigned_integer", core::DataTypeKind::unsigned_integer},
            {"floating_point", core::DataTypeKind::floating_point},
            {"pointer", core::DataTypeKind::pointer},
            {"array", core::DataTypeKind::array},
            {"struct", core::DataTypeKind::structure},
            {"structure", core::DataTypeKind::structure},
            {"union", core::DataTypeKind::union_type},
            {"typedef", core::DataTypeKind::typedef_type},
            {"enum", core::DataTypeKind::enumeration},
            {"enumeration", core::DataTypeKind::enumeration},
            {"function-signature", core::DataTypeKind::function_definition},
            {"function_definition", core::DataTypeKind::function_definition},
        };
        const auto iterator = kinds.find(value);
        return iterator == kinds.end() ? std::nullopt : std::optional{iterator->second};
    }

    /// Finds a whole identifier token so generated-source maps never select a substring of a larger name.
    /// @param line Source line or log line to search.
    /// @param token Exact identifier spelling to find as a standalone token.
    /// @param start First source offset to include in the search.
    /// @return Offset of the first whole-token match, or no value when none exists.
    [[nodiscard]] static std::optional<std::size_t> find_identifier(std::string_view line, std::string_view token,
                                                                    std::size_t start = 0U) {
        if (token.empty())
            return std::nullopt;
        const auto is_identifier_character = [](char value) {
            return std::isalnum(static_cast<unsigned char>(value)) || value == '_';
        };
        for (auto position = line.find(token, start); position != std::string_view::npos;
             position = line.find(token, position + 1U)) {
            const bool starts_identifier = position == 0U || !is_identifier_character(line[position - 1U]);
            const auto end = position + token.size();
            const bool ends_identifier = end == line.size() || !is_identifier_character(line[end]);
            if (starts_identifier && ends_identifier)
                return position;
        }
        return std::nullopt;
    }

    /// Converts an archived name or namespace component into a short, readable C++ identifier.
    /// @param value Original identifier or category component from an external type manager.
    /// @return The original spelling when valid, otherwise a normalized spelling with unsafe punctuation replaced.
    [[nodiscard]] static std::string source_identifier(std::string_view value) {
        const auto ascii_alpha = [](unsigned char character) {
            return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z');
        };
        const auto ascii_digit = [](unsigned char character) { return character >= '0' && character <= '9'; };
        static const std::set<std::string_view> keywords{
            "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor", "bool", "break", "case",
            "catch", "char", "char8_t", "char16_t", "char32_t", "class", "compl", "concept", "const",
            "consteval", "constexpr", "constinit", "const_cast", "continue", "co_await", "co_return", "co_yield",
            "decltype", "default", "delete", "do", "double", "dynamic_cast", "else", "enum", "explicit",
            "export", "extern", "false", "float", "for", "friend", "goto", "if", "import", "inline", "int",
            "long", "mutable", "module", "namespace", "new", "noexcept", "not", "not_eq", "nullptr", "operator",
            "or", "or_eq", "private", "protected", "public", "register", "reinterpret_cast", "requires", "return",
            "short", "signed", "sizeof", "static", "static_assert", "static_cast", "struct", "switch", "template",
            "this", "thread_local", "throw", "true", "try", "typedef", "typeid", "typename", "union", "unsigned",
            "using", "virtual", "void", "volatile", "wchar_t", "while", "xor", "xor_eq"};

        std::string identifier;
        identifier.reserve(value.size() + 2U);
        bool previous_was_replacement{};
        for (const auto character : value) {
            const auto byte = static_cast<unsigned char>(character);
            if (ascii_alpha(byte) || ascii_digit(byte) || character == '_') {
                identifier.push_back(character);
                previous_was_replacement = false;
            } else if (character == '$' || character == '\'' || character == static_cast<char>(0x60)) {
                // Demangler adornments do not carry useful information in generated C++ identifiers.
                continue;
            } else if (!previous_was_replacement) {
                // Collapse punctuation runs into one separator instead of expanding them into long encoded tokens.
                identifier.push_back('_');
                previous_was_replacement = true;
            }
        }

        if (identifier.empty())
            identifier = "unnamed";
        if (ascii_digit(static_cast<unsigned char>(identifier.front())))
            identifier.insert(0U, "n_");
        if (keywords.contains(identifier))
            identifier.push_back('_');
        return identifier;
    }
    /// Computes a stable short suffix from a canonical type identity for readable generated type names.
    /// @param identity Stable project or archive identity of one data type.
    /// @return A deterministic sixteen-digit lowercase hexadecimal suffix.
    [[nodiscard]] static std::string stable_identity_suffix(std::string_view identity) noexcept {
        std::uint64_t hash = 14695981039346656037ULL;
        for (const auto character : identity) {
            hash ^= static_cast<unsigned char>(character);
            hash *= 1099511628211ULL;
        }
        static constexpr char hex_digits[] = "0123456789abcdef";
        std::string result(16U, '0');
        for (auto index = result.size(); index > 0U; --index) {
            result[index - 1U] = hex_digits[hash & 0x0fU];
            hash >>= 4U;
        }
        return result;
    }

    /// Returns a deterministic preprocessor guard for one generated type declaration identity.
    /// @param identity Stable project or archive identity of a data type.
    /// @return A collision-resistant macro spelling shared by duplicate cyclic-header bundles.
    [[nodiscard]] static std::string source_identity_macro(std::string_view identity) {
        return "RECODE_TYPE_DECL_" + stable_identity_suffix(identity);
    }

    /// Resolves an ID to a readable source spelling, expanding GZF scalar aliases and pointer/array wrappers.
    /// @param id Stable type identity to resolve.
    /// @param resolver Borrowed lookup that returns a descriptor copy or no value for an unknown ID.
    /// @return The base spelling and wrapper suffixes used by generated declarations.
    template <typename Resolver>
    [[nodiscard]] static std::string source_spelling(std::string_view id, const Resolver& resolver) {
        std::map<std::string, std::string, std::less<>> resolved_spellings;
        return source_spelling(id, resolver, resolved_spellings);
    }

    /// Resolves a type spelling while reusing wrapper results across a batch of related type identities.
    /// @param id Stable type identity to resolve.
    /// @param resolver Borrowed lookup that returns a descriptor copy or no value for an unknown ID.
    /// @param resolved_spellings Batch-local memo, keyed by the canonical stable type identity.
    /// @return The base spelling and wrapper suffixes used by generated declarations.
    template <typename Resolver, typename SpellingCache>
    [[nodiscard]] static std::string source_spelling(std::string_view id, const Resolver& resolver,
                                                      SpellingCache& resolved_spellings) {
        std::set<std::string> active;
        const auto spelling = [&](const auto& self, std::string_view current_id) -> std::string {
            if (const auto cached = resolved_spellings.find(current_id); cached != resolved_spellings.end())
                return cached->second;
            const auto type = resolver(current_id);
            if (!type && is_ghidra_null_type_identity(current_id))
                return "void_t";
            if (!type)
                return "std::uint8_t";
            if (!active.insert(type->id).second)
                return qualified_name(*type);
            std::string result;
            if (type->kind == core::DataTypeKind::pointer && type->source_archive &&
                *type->source_archive == "ghidra.gzf") {
                auto target = resolver(type->element_type);
                if (target && target->kind == core::DataTypeKind::function_definition &&
                    target->source_archive && *target->source_archive == "ghidra.gzf")
                    // The generated GZF function-definition alias is itself a function-pointer alias.
                    result = qualified_name(*target);
                else
                    result = self(self, type->element_type) + "*";
            } else if (type->kind == core::DataTypeKind::pointer) {
                const auto target = resolver(type->element_type);
                // Function-definition aliases are emitted as function-pointer aliases. The first pointer wrapper
                // represents that pointer already; only additional pointer levels need another `*`.
                result = target && target->kind == core::DataTypeKind::function_definition
                             ? self(self, type->element_type)
                             : self(self, type->element_type) + "*";
            } else if (type->kind == core::DataTypeKind::array)
                result = self(self, type->element_type) +
                         (type->element_count == 0U ? "[]" : "[" + std::to_string(type->element_count) + "]");
            else if (type->kind == core::DataTypeKind::typedef_type && type->source_archive &&
                     *type->source_archive == "ghidra.gzf" &&
                     (type->name == "ulong64" || type->name == "ULONG64" || type->name == "long64" ||
                      type->name == "LONG64"))
                result = self(self, type->element_type);
            else
                result = qualified_name(*type);
            active.erase(type->id);
            resolved_spellings.try_emplace(type->id, result);
            return result;
        };
        return spelling(spelling, id);
    }

    /// Produces a C++ declarator while respecting pointer/array precedence and recursive type graphs.
    /// @param id Stable type identity to resolve.
    /// @param declarator Name or abstract declarator inserted into the C++ declaration.
    /// @param resolver Borrowed lookup that returns a descriptor copy or no value for an unknown ID.
    /// @return A C++ declaration such as `uint32_t values[4]`, `uint32_t (*pointer)[4]`, or a typed function pointer.
    template <typename Resolver>
    [[nodiscard]] static std::string source_declaration(std::string_view id, std::string declarator,
                                                        const Resolver& resolver) {
        std::set<std::string> active;
        const auto append_declarator = [](std::string base, std::string_view current_declarator) {
            if (current_declarator.empty())
                return base;
            base.push_back(' ');
            base.append(current_declarator);
            return base;
        };
        const auto declare = [&](const auto& self, std::string_view current_id,
                                 std::string current_declarator) -> std::string {
            const auto type = resolver(current_id);
            if (!type && is_ghidra_null_type_identity(current_id))
                return append_declarator("void_t", current_declarator);
            if (!type)
                return append_declarator("std::uint8_t", current_declarator);
            if (!active.insert(type->id).second)
                return append_declarator(qualified_name(*type), current_declarator);

            std::string result;
            if (type->kind == core::DataTypeKind::pointer) {
                const auto target = resolver(type->element_type);
                // Parentheses are needed because array binding has higher precedence than pointer binding.
                if (target && target->kind == core::DataTypeKind::function_definition &&
                    (!target->source_archive || *target->source_archive != "ghidra.gzf")) {
                    // The function-definition spelling is already an alias for a function pointer.
                } else {
                    current_declarator = target && target->kind == core::DataTypeKind::array
                                             ? "(*" + current_declarator + ")"
                                             : "*" + current_declarator;
                }
                result = self(self, type->element_type, std::move(current_declarator));
            } else if (type->kind == core::DataTypeKind::array) {
                current_declarator += type->element_count == 0U
                                          ? "[]"
                                          : "[" + std::to_string(type->element_count) + "]";
                result = self(self, type->element_type, std::move(current_declarator));
            } else if (type->kind == core::DataTypeKind::typedef_type && type->source_archive &&
                       *type->source_archive == "ghidra.gzf" &&
                       (type->name == "ulong64" || type->name == "ULONG64" || type->name == "long64" ||
                        type->name == "LONG64")) {
                result = self(self, type->element_type, std::move(current_declarator));
            } else if (type->kind == core::DataTypeKind::function_definition && type->function_signature &&
                       type->source_archive && *type->source_archive == "ghidra.gzf") {
                const auto& signature = *type->function_signature;
                auto convention = signature.calling_convention;
                if (convention == "cdecl" || convention == "stdcall" || convention == "fastcall" ||
                    convention == "thiscall" || convention == "vectorcall")
                    convention = "__" + convention;
                if (convention != "__cdecl" && convention != "__stdcall" && convention != "__fastcall" &&
                    convention != "__thiscall" && convention != "__vectorcall")
                    convention.clear();

                result = source_spelling(signature.return_type, resolver);
                // A function returning a function pointer cannot be assembled by concatenating two inline
                // declarators. Name the already-emitted function type alias at the return edge instead.
                std::string function_pointer_return;
                auto return_id = std::string_view{signature.return_type};
                std::size_t pointer_depth{};
                std::set<std::string> return_path;
                while (!return_id.empty() && return_path.emplace(return_id).second) {
                    const auto return_type = resolver(return_id);
                    if (!return_type)
                        break;
                    if (return_type->kind == core::DataTypeKind::pointer) {
                        ++pointer_depth;
                        return_id = return_type->element_type;
                        continue;
                    }
                    if (return_type->kind == core::DataTypeKind::function_definition) {
                        function_pointer_return = qualified_name(*return_type);
                        function_pointer_return.append(pointer_depth, '*');
                    }
                    break;
                }
                if (!function_pointer_return.empty())
                    result = std::move(function_pointer_return);
                if (current_declarator.empty()) {
                    result += " ";
                    if (!convention.empty())
                        result += convention + " ";
                    result += "(";
                } else {
                    result += " (";
                    if (!convention.empty())
                        result += convention + " ";
                    result += current_declarator + ")(";
                }
                for (std::size_t index{}; index < signature.parameters.size(); ++index) {
                    if (index != 0U)
                        result += ", ";
                    const auto& parameter = signature.parameters[index];
                    // Names belong to function declarations. These are abstract type-id declarators (including
                    // nested function pointers), where parameter names are ill-formed or target-dependent.
                    result += self(self, parameter.type_id, {});
                }
                if (signature.variadic) {
                    if (!signature.parameters.empty())
                        result += ", ";
                    result += "...";
                } else if (signature.parameters.empty()) {
                    result += "void";
                }
                result += ")";
            } else {
                result = append_declarator(qualified_name(*type), current_declarator);
            }

            active.erase(type->id);
            return result;
        };
        return declare(declare, id, std::move(declarator));
    }

    /// Resolves the natural byte size of the emitted C++ object represented by one type descriptor.
    ///
    /// Imported pointer and array wrappers sometimes have no declared size even though the target architecture and
    /// element graph determine their C++ extent. Using this result avoids an unnecessary byte overlay while retaining
    /// the recovered field extent as the authority when the two sizes differ.
    /// @param id Stable type identity to resolve.
    /// @param resolver Borrowed lookup for canonical descriptors.
    /// @param target_pointer_size Target pointer width, or zero when it is unknown.
    /// @param target_wchar_size Target compiler wchar_t width, or zero when it is unknown.
    /// @return Natural target-side C++ object size when it can be determined safely.
    template <typename Resolver>
    [[nodiscard]] static std::optional<std::uint32_t> source_object_size(std::string_view id,
                                                                         const Resolver& resolver,
                                                                         std::uint32_t target_pointer_size,
                                                                         std::uint32_t target_wchar_size) {
        std::set<std::string> active;
        const auto object_size = [&](const auto& self, std::string_view current_id)
            -> std::optional<std::uint32_t> {
            const auto* type = resolver(current_id);
            if (type == nullptr || !active.emplace(type->id).second)
                return std::nullopt;

            std::optional<std::uint32_t> result;
            // GZF may record wchar_t as one byte even when ReCode emits the compiler's native wchar_t keyword.
            // Use the project's compiler ABI for that declaration; an unknown compiler keeps the archive size.
            if (type->name == "wchar_t" && target_wchar_size != 0U)
                result = target_wchar_size;
            else {
                switch (type->kind) {
                    case core::DataTypeKind::pointer:
                        if (target_pointer_size != 0U)
                            result = target_pointer_size;
                        else if (type->size != 0U)
                            result = type->size;
                        break;
                    case core::DataTypeKind::array:
                        if (type->element_count != 0U) {
                            if (const auto element_size = self(self, type->element_type);
                                element_size &&
                                *element_size <= std::numeric_limits<std::uint32_t>::max() / type->element_count)
                                result = *element_size * type->element_count;
                        }
                        if (!result && type->size != 0U)
                            result = type->size;
                        break;
                    case core::DataTypeKind::typedef_type:
                        result = self(self, type->element_type);
                        if (!result && type->size != 0U)
                            result = type->size;
                        break;
                    case core::DataTypeKind::function_definition:
                        if (type->source_archive && *type->source_archive == "ghidra.gzf" &&
                            target_pointer_size != 0U)
                            result = target_pointer_size; // GZF function definitions are emitted as function pointers.
                        else if (type->size != 0U)
                            result = type->size;
                        break;
                    default:
                        if (type->size != 0U)
                            result = type->size;
                        break;
                }
            }
            active.erase(type->id);
            return result;
        };
        return object_size(object_size, id);
    }

    /// Resolves an ID to the complete display spelling and preserves pointer/array kinds for precedence.
    /// @param id Stable type identity to resolve.
    /// @param resolver Borrowed lookup that returns a descriptor copy or no value for an unknown ID.
    /// @return The complete user-facing spelling, or the input ID when resolution fails.
    template <typename Resolver>
    [[nodiscard]] static std::string display_name(std::string_view id, const Resolver& resolver) {
        std::set<std::string> active;
        const auto spelling = [&](const auto& self,
                                  std::string_view current_id) -> std::pair<std::string, core::DataTypeKind> {
            const auto type = resolver(current_id);
            if (!type && is_ghidra_null_type_identity(current_id))
                return {"void_t", core::DataTypeKind::void_type};
            if (!type)
                return {std::string{current_id}, core::DataTypeKind::unknown};
            if (!active.insert(type->id).second)
                return {qualified_name(*type), type->kind};
            std::pair<std::string, core::DataTypeKind> result;
            if (type->kind == core::DataTypeKind::pointer) {
                const auto target = self(self, type->element_type);
                result = {target.second == core::DataTypeKind::array ? "(" + target.first + ")*" : target.first + "*",
                          type->kind};
            } else if (type->kind == core::DataTypeKind::array) {
                const auto element = self(self, type->element_type);
                const auto suffix = type->element_count == 0U ? "[]" : "[" + std::to_string(type->element_count) + "]";
                result = {element.second == core::DataTypeKind::pointer ? "(" + element.first + ")" + suffix
                                                                        : element.first + suffix,
                          type->kind};
            } else {
                result = {qualified_name(*type), type->kind};
            }
            active.erase(type->id);
            return result;
        };
        return spelling(spelling, id).first;
    }

private:
    /// Compares imported type names without allocating a normalized copy for each displayed data row.
    /// @param value Type name scanned for a string marker.
    /// @param marker ASCII marker compared case-insensitively.
    /// @return True when the marker appears in the type name, or false for a shorter or nonmatching name.
    [[nodiscard]] static bool contains_ascii_case_insensitive(std::string_view value,
                                                               std::string_view marker) noexcept {
        if (marker.empty() || value.size() < marker.size())
            return false;
        for (std::size_t offset{}; offset <= value.size() - marker.size(); ++offset) {
            bool matches = true;
            for (std::size_t index{}; index < marker.size(); ++index) {
                auto character = value[offset + index];
                if (character >= 'A' && character <= 'Z')
                    character = static_cast<char>(character + ('a' - 'A'));
                if (character != marker[index]) {
                    matches = false;
                    break;
                }
            }
            if (matches)
                return true;
        }
        return false;
    }
};

} // namespace recode::runtime::rpc::service::source
