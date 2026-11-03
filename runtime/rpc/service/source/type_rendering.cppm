// Module purpose: This module maps canonical data-type descriptors to source-language declarations so generated headers
// reflect the shared type model.
export module recode.runtime.rpc.service.source.type_rendering;

import recode.core;
import std;

export namespace recode::runtime::rpc::service::source {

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
        const auto name_space = source_namespace_name(type.namespace_name);
        return name_space.empty() ? name : name_space + "::" + name;
    }

    /// Returns the identifier used in generated C++ while preserving imported names in the project model.
    /// @param type Canonical descriptor whose source spelling may differ from its archive display name.
    /// @return A valid source identifier, with GZF scalar names mapped to ReCode's width-explicit aliases.
    [[nodiscard]] static std::string source_name(const core::DataTypeDescriptor& type) {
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
        return source_identifier(type.name);
    }

    /// Sanitizes one archived namespace path for generated C++ declarations without changing saved metadata.
    /// @param name_space Source category or namespace path joined with `::`.
    /// @return Namespace path whose components are legal C++ identifiers, or an empty string for global scope.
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

    /// Converts an arbitrary archived name or namespace component into a valid C++ identifier.
    /// @param value Original identifier or category component from an external type manager.
    /// @return Stable sanitized identifier; C++ keywords receive a suffix so declarations remain parseable.
    [[nodiscard]] static std::string source_identifier(std::string_view value) {
        std::string result;
        result.reserve(value.size() + 1U);
        for (const auto character : value) {
            const auto byte = static_cast<unsigned char>(character);
            result.push_back(std::isalnum(byte) || character == '_' ? character : '_');
        }
        if (result.empty())
            result = "unnamed_type";
        if (std::isdigit(static_cast<unsigned char>(result.front())) != 0)
            result.insert(result.begin(), '_');
        static const std::set<std::string_view> keywords{
            "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor", "bool", "break", "case",
            "catch", "char", "char8_t", "char16_t", "char32_t", "class", "compl", "concept", "const",
            "consteval", "constexpr", "constinit", "const_cast", "continue", "co_await", "co_return", "co_yield",
            "decltype", "default", "delete", "do", "double", "dynamic_cast", "else", "enum", "explicit",
            "export", "extern", "false", "float", "for", "friend", "goto", "if", "inline", "int", "long",
            "mutable", "namespace", "new", "noexcept", "not", "not_eq", "nullptr", "operator", "or", "or_eq",
            "private", "protected", "public", "register", "reinterpret_cast", "requires", "return", "short",
            "signed", "sizeof", "static", "static_assert", "static_cast", "struct", "switch", "template", "this",
            "thread_local", "throw", "true", "try", "typedef", "typeid", "typename", "union", "unsigned", "using",
            "virtual", "void", "volatile", "wchar_t", "while", "xor", "xor_eq"};
        if (keywords.contains(result))
            result += "_recode";
        return result;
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
                return std::string{current_id};
            if (!active.insert(type->id).second)
                return qualified_name(*type);
            std::string result;
            if (type->kind == core::DataTypeKind::pointer && type->source_archive &&
                *type->source_archive == "ghidra.gzf") {
                auto target = resolver(type->element_type);
                if (target && target->kind == core::DataTypeKind::function_definition &&
                    target->source_archive && *target->source_archive == "ghidra.gzf")
                    result = source_declaration(current_id, {}, resolver);
                else
                    result = self(self, type->element_type) + "*";
            } else if (type->kind == core::DataTypeKind::pointer)
                result = self(self, type->element_type) + "*";
            else if (type->kind == core::DataTypeKind::array)
                result = self(self, type->element_type) + "[" + std::to_string(type->element_count) + "]";
            else if (type->kind == core::DataTypeKind::typedef_type && type->source_archive &&
                     *type->source_archive == "ghidra.gzf" &&
                     (type->name == "ulong64" || type->name == "ULONG64"))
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
        const auto declare = [&](const auto& self, std::string_view current_id,
                                 std::string current_declarator) -> std::string {
            const auto type = resolver(current_id);
            if (!type && is_ghidra_null_type_identity(current_id))
                return "void_t " + current_declarator;
            if (!type)
                return std::string{current_id} + " " + current_declarator;
            if (!active.insert(type->id).second)
                return qualified_name(*type) + " " + current_declarator;

            std::string result;
            if (type->kind == core::DataTypeKind::pointer) {
                const auto target = resolver(type->element_type);
                // Parentheses are needed because array binding has higher precedence than pointer binding.
                current_declarator = target && target->kind == core::DataTypeKind::array
                                         ? "(*" + current_declarator + ")"
                                         : "*" + current_declarator;
                result = self(self, type->element_type, std::move(current_declarator));
            } else if (type->kind == core::DataTypeKind::array) {
                current_declarator += "[" + std::to_string(type->element_count) + "]";
                result = self(self, type->element_type, std::move(current_declarator));
            } else if (type->kind == core::DataTypeKind::typedef_type && type->source_archive &&
                       *type->source_archive == "ghidra.gzf" &&
                       (type->name == "ulong64" || type->name == "ULONG64")) {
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
                if (current_declarator.empty()) {
                    result += " ";
                    if (!convention.empty())
                        result += "(" + convention + ")";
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
                    result += self(self, parameter.type_id, parameter.name);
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
                result = qualified_name(*type) + " " + current_declarator;
            }

            active.erase(type->id);
            return result;
        };
        return declare(declare, id, std::move(declarator));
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
                const auto suffix = "[" + std::to_string(type->element_count) + "]";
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
};

} // namespace recode::runtime::rpc::service::source
