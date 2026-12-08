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
    using SourceNamespaceNameRenderer = std::function<std::string(std::string_view)>;
    using SourceTypeNameRenderer = std::function<std::string(const core::DataTypeDescriptor&)>;

    /// Host SDK declarations with a competing ABI or DLL-import contract must not capture
    /// references to recovered definitions from the original image. Keep the recovered names in
    /// an independent C++ namespace; both MASM and C++ consume the same emitted-name policy.
    enum class HostCrtDeclaration { none, doserrno, msize_base };
    [[nodiscard]] static HostCrtDeclaration host_crt_declaration(std::string_view name,
                                                               std::string_view name_space) noexcept {
        if (!name_space.empty()) return HostCrtDeclaration::none;
        if (name == "__doserrno") return HostCrtDeclaration::doserrno;
        if (name == "_msize_base") return HostCrtDeclaration::msize_base;
        return HostCrtDeclaration::none;
    }

    /// Shared fallback for a global whose type descriptor does not describe usable object storage.
    /// A zero extent is represented by the same one-byte array used by C++ declaration materialization.
    struct GlobalStorageFallback final {
        std::string base_type;
        std::vector<std::uint64_t> array_extents;
    };
    [[nodiscard]] static GlobalStorageFallback global_storage_fallback(std::uint32_t size,
                                                                       bool primitive_aliases = true) {
        const auto unsigned_type = [primitive_aliases](std::uint32_t width) {
            return primitive_aliases ? "uint" + std::to_string(width)
                                     : "std::uint" + std::to_string(width * 8U) + "_t";
        };
        if (size == 1U || size == 2U || size == 4U || size == 8U)
            return {unsigned_type(size), {}};
        return {unsigned_type(1U), {std::max(1U, size)}};
    }

    /// Reports whether a GZF pointer's unknown pointee is emitted as `void_t*` for the target ABI.
    /// C++ declaration rendering and ABI name encoding share this rule so a missing imported pointee
    /// contract cannot turn into a different linker type than the declaration that was actually emitted.
    [[nodiscard]] static bool emits_opaque_ghidra_pointer_as_void(
        const core::DataTypeDescriptor& pointer, const core::DataTypeDescriptor* pointee,
        std::uint32_t target_pointer_size) noexcept {
        if (pointer.kind != core::DataTypeKind::pointer || !pointer.source_archive ||
            *pointer.source_archive != "ghidra.gzf" ||
            (pointer.size != 0U && target_pointer_size != 0U && pointer.size != target_pointer_size))
            return false;
        return (!pointee && !is_ghidra_null_type_identity(pointer.element_type)) ||
               (pointee && pointee->kind == core::DataTypeKind::unknown &&
                !has_intrinsic_source_spelling(*pointee));
    }

    /// Returns the source spelling selected for one stable type identity.
    /// @param type Canonical descriptor whose source name is emitted.
    /// @param render_type_name Optional project-wide collision resolver.
    /// @return A collision-free spelling when the current source project indexed one, otherwise the default name.
    [[nodiscard]] static std::string source_name(const core::DataTypeDescriptor& type,
                                                 const SourceTypeNameRenderer& render_type_name) {
        return render_type_name ? render_type_name(type) : source_name(type);
    }

    /// Reports a collision against the spelling that generated C++ actually emits for a type.
    /// @param type Canonical descriptor whose emitted name is checked.
    /// @param resolve_owner_id Indexed lookup by namespace and emitted source spelling.
    /// @return True when another project type owns the emitted spelling.
    template <typename ResolveOwnerId>
    [[nodiscard]] static bool has_duplicate_source_name(const core::DataTypeDescriptor& type,
                                                        const ResolveOwnerId& resolve_owner_id) {
        const auto emitted_name = source_name(type);
        const auto owner_id = resolve_owner_id(type.namespace_name, emitted_name);
        return owner_id.has_value() && *owner_id != type.id;
    }

    /// Assigns sparse source aliases for host-reserved names and duplicate emitted C++ names.
    ///
    /// Project names are normalized within their persisted namespace. Generated type catalogs can merge declarations
    /// from multiple Ghidra archive paths into the global C++ namespace, so this renderer also resolves any remaining
    /// emitted-name collisions without changing the persisted names. Natural names are reserved before aliases are
    /// chosen so an alias cannot shadow another project type.
    /// @param types Canonical descriptors visible to the same source project.
    /// @return Sparse identity-to-source-name overrides for declarations and all references to those declarations.
    [[nodiscard]] static std::unordered_map<std::string, std::string>
    index_source_type_names(std::span<const core::DataTypeDescriptor> types) {
        using TypeNameGroup = std::pair<std::string, std::string>;
        std::map<TypeNameGroup, std::vector<const core::DataTypeDescriptor*>> groups;
        std::map<std::string, std::set<std::string>, std::less<>> occupied_names;
        std::unordered_set<std::string> seen_type_ids;
        seen_type_ids.reserve(types.size());

        for (const auto& type : types) {
            if (type.id.empty() || type.kind == core::DataTypeKind::pointer ||
                type.kind == core::DataTypeKind::array || !seen_type_ids.emplace(type.id).second)
                continue;
            const auto scope = source_namespace_name(type.namespace_name);
            const auto name = source_name(type);
            groups[{scope, name}].push_back(std::addressof(type));
            occupied_names[scope].emplace(name);
        }

        std::unordered_map<std::string, std::string> renamed;
        for (auto& [key, members] : groups) {
            auto& [scope, base_name] = key;
            const auto canonical_builtin = builtin_type_identity_from_source(base_name);
            const auto canonical_builtin_id = canonical_builtin ? canonical_builtin->value() : std::string{};
            std::ranges::sort(members, [&canonical_builtin_id](const auto* left, const auto* right) {
                const bool left_canonical = !canonical_builtin_id.empty() && left->id == canonical_builtin_id;
                const bool right_canonical = !canonical_builtin_id.empty() && right->id == canonical_builtin_id;
                if (left_canonical != right_canonical)
                    return left_canonical;
                // Native decompiler text uses canonical primitive spellings such as `int4` and `uint8` directly.
                // Keep those stable aliases unsuffixed when imported GZF typedefs repeat the same display name.
                const bool left_builtin = left->id.starts_with("type.");
                const bool right_builtin = right->id.starts_with("type.");
                if (left_builtin != right_builtin)
                    return left_builtin;
                return left->id < right->id;
            });
            const bool host_reserved = scope.empty() && is_host_global_type_name(base_name);
            const bool canonical_builtin_collision = canonical_builtin &&
                std::ranges::any_of(members, [&canonical_builtin_id](const auto* member) {
                    return member->id == canonical_builtin_id;
                });
            if (members.empty() || (!host_reserved && members.size() < 2U) ||
                (!host_reserved && canonical_builtin_collision))
                continue;
            std::uint32_t suffix{1U};
            const std::size_t first_member_to_alias = host_reserved ? 0U : 1U;
            for (std::size_t index = first_member_to_alias; index < members.size(); ++index) {
                std::string candidate;
                do {
                    candidate = core::source_symbol_collision_identifier(base_name, suffix++);
                } while (occupied_names[scope].contains(candidate));
                occupied_names[scope].emplace(candidate);
                renamed.emplace(members[index]->id, std::move(candidate));
            }
        }
        return renamed;
    }

    /// Checks names known to the MSVC CRT and Windows SDK before those headers can be included by a caller.
    [[nodiscard]] static bool is_host_global_type_name(std::string_view name) {
        if (core::is_host_global_source_identifier(name))
            return true;
        // Imported declarations often gain a trailing underscore when their archive name is a host-reserved
        // identifier (for example CLIENT_ID -> CLIENT_ID_). Keep that spelling protected as well so a generated
        // type cannot collide with the archive's own escaped declaration.
        return name.ends_with('_') && core::is_host_global_source_identifier(name.substr(0U, name.size() - 1U));
    }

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
    [[nodiscard]] static std::optional<core::DataTypeId> builtin_type_identity_from_source(std::string_view spelling) {
        static constexpr std::array aliases{
            std::pair{std::string_view{"void"}, std::string_view{"type.void"}},
            std::pair{std::string_view{"void_t"}, std::string_view{"type.void"}},
            std::pair{std::string_view{"char"}, std::string_view{"type.int1"}},
            std::pair{std::string_view{"signed char"}, std::string_view{"type.int1"}},
            std::pair{std::string_view{"__int8"}, std::string_view{"type.int1"}},
            std::pair{std::string_view{"unsigned char"}, std::string_view{"type.uint1"}},
            std::pair{std::string_view{"unsigned __int8"}, std::string_view{"type.uint1"}},
            std::pair{std::string_view{"int1"}, std::string_view{"type.int1"}},
            std::pair{std::string_view{"int1_"}, std::string_view{"type.int1"}},
            std::pair{std::string_view{"__int16"}, std::string_view{"type.int2"}},
            std::pair{std::string_view{"unsigned __int16"}, std::string_view{"type.uint2"}},
            std::pair{std::string_view{"int2"}, std::string_view{"type.int2"}},
            std::pair{std::string_view{"int2_"}, std::string_view{"type.int2"}},
            std::pair{std::string_view{"__int32"}, std::string_view{"type.int4"}},
            std::pair{std::string_view{"unsigned __int32"}, std::string_view{"type.uint4"}},
            std::pair{std::string_view{"int4"}, std::string_view{"type.int4"}},
            std::pair{std::string_view{"int4_"}, std::string_view{"type.int4"}},
            std::pair{std::string_view{"__int64"}, std::string_view{"type.int8"}},
            std::pair{std::string_view{"unsigned __int64"}, std::string_view{"type.uint8"}},
            std::pair{std::string_view{"int8"}, std::string_view{"type.int8"}},
            std::pair{std::string_view{"int8_"}, std::string_view{"type.int8"}},
            std::pair{std::string_view{"float4"}, std::string_view{"type.float4"}},
            std::pair{std::string_view{"float8"}, std::string_view{"type.float8"}},
            std::pair{std::string_view{"uint1"}, std::string_view{"type.uint1"}},
            std::pair{std::string_view{"uint1_"}, std::string_view{"type.uint1"}},
            std::pair{std::string_view{"uint2"}, std::string_view{"type.uint2"}},
            std::pair{std::string_view{"uint2_"}, std::string_view{"type.uint2"}},
            std::pair{std::string_view{"uint4"}, std::string_view{"type.uint4"}},
            std::pair{std::string_view{"uint4_"}, std::string_view{"type.uint4"}},
            std::pair{std::string_view{"uint8"}, std::string_view{"type.uint8"}},
            std::pair{std::string_view{"uint8_"}, std::string_view{"type.uint8"}},
            std::pair{std::string_view{"uint32_t"}, std::string_view{"type.uint32"}},
            std::pair{std::string_view{"uint64_t"}, std::string_view{"type.uint64"}},
            std::pair{std::string_view{"undefined"}, std::string_view{"type.undefined"}},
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
        return contains_ascii_case_insensitive(type_name, "string") || is_unicode_string_type_name(type_name);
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
    [[nodiscard]] static std::optional<std::vector<ParsedSourceParameter>>
    parse_source_parameters(std::string_view parameters) {
        const auto trim_view = [](std::string_view value) {
            const auto first = value.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos)
                return std::string_view{};
            return value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1U);
        };
        const auto parse_parameter = [&](std::string_view declaration,
                                         std::size_t ordinal) -> std::optional<ParsedSourceParameter> {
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
            while (begin > 0U && (std::isalnum(static_cast<unsigned char>(declaration[begin - 1U])) ||
                                  declaration[begin - 1U] == '_'))
                --begin;
            const bool pointer_name_is_attached =
                begin > 0U && end > begin && (declaration[begin - 1U] == '*' || declaration[begin - 1U] == '&');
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
        std::size_t template_arguments{};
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
                case '<':
                    ++template_arguments;
                    break;
                case '>':
                    if (template_arguments > 0U)
                        --template_arguments;
                    break;
                case ',':
                    if (parentheses == 0U && brackets == 0U && braces == 0U && template_arguments == 0U) {
                        if (!append_segment(index))
                            return std::nullopt;
                        segment_start = index + 1U;
                    }
                    break;
                default:
                    break;
            }
        }
        if (parentheses != 0U || brackets != 0U || braces != 0U || template_arguments != 0U ||
            !append_segment(parameters.size()))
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
    /// @return Globally rooted namespace-qualified source name suitable for generated C++.
    [[nodiscard]] static std::string qualified_name(const core::DataTypeDescriptor& type,
                                                    const SourceNamespaceNameRenderer& render_namespace = {},
                                                    const SourceTypeNameRenderer& render_type_name = {}) {
        const auto name = source_name(type, render_type_name);
        // Anonymous GZF function-signature descriptors use an identity-derived alias that is shared across scopes.
        if (uses_synthetic_ghidra_function_type_name(type))
            return name;
        // A caller may substitute an absolute standard-library spelling when an include-cycle edge was removed;
        // such a name must stay rooted instead of being captured by the recovered type's namespace.
        if (name.starts_with("::"))
            return name;
        const auto name_space =
            render_namespace ? render_namespace(type.namespace_name) : source_namespace_name(type.namespace_name);
        if (name_space.empty()) {
            // A global type may share its name with a namespace enclosing the generated declaration. Root named
            // types so that, for example, the global enum `begin_thread_init_policy` is not parsed as the nested
            // namespace of that name. Fundamental C++ type keywords cannot be globally qualified.
            if (name == "bool" || name == "char" || name == "signed char" || name == "unsigned char" ||
                name == "char8_t" || name == "char16_t" ||
                name == "char32_t" || name == "wchar_t" || name == "short" || name == "int" ||
                name == "short int" || name == "unsigned short" || name == "unsigned short int" ||
                name == "long" || name == "long int" || name == "unsigned long" ||
                name == "unsigned long int" || name == "long long" || name == "long long int" ||
                name == "unsigned long long" || name == "unsigned long long int" ||
                name == "signed" || name == "unsigned" || name == "float" || name == "long double" ||
                name == "double" || name == "void" || name == "void_t" || name == "int1" ||
                name == "uint1" || name == "int2" || name == "uint2" || name == "int4" ||
                name == "uint4" || name == "int8" || name == "uint8" || name == "float4" ||
                name == "float8" || name == "int8_t" || name == "uint8_t" || name == "int16_t" ||
                name == "uint16_t" || name == "int32_t" || name == "uint32_t" || name == "int64_t" ||
                name == "uint64_t")
                return name;
            return "::" + name;
        }
        // A relative qualifier can bind to a child namespace of the declaration's current scope. Root imported
        // names so, for example, `IMAGE::RESOURCE::T` inside `PE::IMAGE::RESOURCE` refers to global `IMAGE`.
        return name_space.starts_with("::") ? name_space + "::" + name : "::" + name_space + "::" + name;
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
        const auto recovered_name = type.source_name.empty() ? std::string_view{type.name}
                                                              : std::string_view{type.source_name};
        // Built-in keywords are valid C type spellings and must not be escaped as user-defined identifiers.
        // GZF may preserve these descriptors as unknown/typedef nodes, so their semantic name is also authoritative.
        if (recovered_name == "wchar_t" || recovered_name == "wchar_t_" || recovered_name == "char8_t" ||
            recovered_name == "char16_t" ||
            recovered_name == "char32_t" || recovered_name == "float" || recovered_name == "double")
            return std::string{recovered_name};
        // MSVC treats these spellings as intrinsic type keywords, so they cannot be redeclared as using-aliases.
        // Keep imported typedef identities navigable under safe source names while native spellings resolve to the
        // matching width-explicit built-ins above.
        if (recovered_name == "__int8")
            return "recode_int8";
        if (recovered_name == "__int16")
            return "recode_int16";
        if (recovered_name == "__int32")
            return "recode_int32";
        if (recovered_name == "__int64")
            return "recode_int64";
        if (type.source_archive && *type.source_archive == "ghidra.gzf") {
            if (type.kind == core::DataTypeKind::void_type)
                return "void_t";
            // Preserve the Windows ABI's distinct C++ `unsigned long` type. Normalizing it to uint4 makes
            // declarations such as `__doserrno` conflict with the CRT prototype despite both types being four bytes.
            if (type.kind == core::DataTypeKind::unsigned_integer && recovered_name == "ulong")
                return "unsigned long";
            if (type.kind == core::DataTypeKind::signed_integer && recovered_name == "long")
                return "long";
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

    /// Reports whether an imported descriptor's source spelling is a C++ fundamental type name.
    /// Fundamental types need no generated declaration even when the archive represents them as `unknown`.
    [[nodiscard]] static bool has_intrinsic_source_spelling(const core::DataTypeDescriptor& type) noexcept {
        const auto recovered_name = type.source_name.empty() ? std::string_view{type.name}
                                                              : std::string_view{type.source_name};
        return recovered_name == "wchar_t" || recovered_name == "wchar_t_" || recovered_name == "char8_t" ||
               recovered_name == "char16_t" ||
               recovered_name == "char32_t" || recovered_name == "float" || recovered_name == "double";
    }

    /// Converts an optional namespace plus a possibly qualified source name into one valid C++ name.
    /// @param name Source identifier or qualified name as stored in the project model.
    /// @param name_space Explicit namespace metadata, when available.
    /// @return Sanitized namespace components and leaf identifier joined by `::`.
    [[nodiscard]] static std::string source_qualified_name(std::string_view name, std::string_view name_space = {},
                                                           const SourceNamespaceNameRenderer& render_namespace = {}) {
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
        const auto rendered_namespace =
            render_namespace ? render_namespace(effective_namespace) : source_namespace_name(effective_namespace);
        const auto rendered_leaf = source_identifier(leaf);
        return rendered_namespace.empty() ? rendered_leaf : rendered_namespace + "::" + rendered_leaf;
    }

    /// Builds the source identifier for a global while retaining its stable ID for lookup and mapping elsewhere.
    /// @param name Imported or user-selected display name retained for the global symbol.
    /// @param stable_id Stable project identity of the symbol, independent of its current display name.
    /// @return The valid source identifier derived from the imported or user-selected global name.
    [[nodiscard]] static std::string source_global_identifier(std::string_view name, std::string_view stable_id) {
        static_cast<void>(stable_id);
        // MSVC treats this exact identifier as a compiler-known /GS runtime symbol and emits an undecorated
        // reference even when source declares a recovered image global with the same name. Give the recovered
        // object a distinct C++ spelling so MASM can keep referring to its ordinary decorated data symbol.
        if (name == "__security_cookie")
            return "recode_global___security_cookie";
        return source_identifier(name);
    }

    /// Disambiguates a global only when its emitted display name collides with another declaration.
    /// @param name Imported or user-selected display name retained for the global symbol.
    /// @param stable_id Stable project identity of the symbol, independent of its current display name.
    /// @return A valid identifier with a stable suffix for one colliding global.
    [[nodiscard]] static std::string source_global_disambiguated_identifier(std::string_view name,
                                                                            std::string_view stable_id) {
        auto identifier = source_identifier(name);
        if (stable_id.empty())
            return identifier;
        const auto stable_suffix = stable_identity_suffix(stable_id);
        if (identifier.size() > stable_suffix.size() + 2U &&
            identifier.ends_with("__" + stable_suffix))
            return identifier;
        identifier += "__";
        identifier += stable_suffix;
        return identifier;
    }

    /// Qualifies a global identifier inside its sanitized imported namespace.
    /// @param name Imported or user-selected display name retained for the global symbol.
    /// @param name_space Archived namespace path whose components are sanitized independently.
    /// @param stable_id Stable project identity of the symbol, independent of its current display name.
    /// @return A namespace-qualified spelling shared by global and function artifacts.
    [[nodiscard]] static std::string
    source_global_qualified_name(std::string_view name, std::string_view name_space, std::string_view stable_id,
                                 const SourceNamespaceNameRenderer& render_namespace = {}) {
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
        const auto rendered_namespace =
            render_namespace ? render_namespace(effective_namespace) : source_namespace_name(effective_namespace);
        const auto rendered_leaf = stable_id.starts_with("global.ram.")
                                       ? source_global_disambiguated_identifier(leaf, stable_id)
                                       : source_global_identifier(leaf, stable_id);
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

    /// Returns the named base type of a simple native pointer declarator with no canonical descriptor.
    [[nodiscard]] static std::optional<std::string_view> native_pointer_pointee_name(std::string_view spelling) {
        const auto trim = [](std::string_view value) {
            const auto first = value.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos)
                return std::string_view{};
            return value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1U);
        };
        spelling = trim(spelling);
        if (!spelling.ends_with('*'))
            return std::nullopt;
        while (spelling.ends_with('*'))
            spelling = trim(spelling.substr(0U, spelling.size() - 1U));
        for (;;) {
            const auto separator = spelling.find_first_of(" \t\r\n");
            const auto word = spelling.substr(0U, separator);
            if (separator == std::string_view::npos ||
                (word != "const" && word != "volatile" && word != "struct" && word != "class" && word != "union"))
                break;
            spelling = trim(spelling.substr(separator));
        }
        if (spelling.starts_with("::"))
            spelling.remove_prefix(2U);
        for (auto part = spelling; ;) {
            const auto separator = part.find("::");
            const auto component = part.substr(0U, separator);
            if (component.empty() || std::isdigit(static_cast<unsigned char>(component.front())) != 0 ||
                !std::ranges::all_of(component, [](unsigned char value) {
                    return std::isalnum(value) != 0 || value == '_';
                }))
                return std::nullopt;
            if (separator == std::string_view::npos)
                return spelling;
            part.remove_prefix(separator + 2U);
        }
    }

    /// Reports host C runtime functions whose declarations use C language linkage in the MSVC/UCRT headers.
    /// @param name Unqualified function name from the project model.
    /// @return True for CRT declarations that must remain compatible with their host header declarations.
    [[nodiscard]] static bool requires_host_c_linkage(std::string_view name) noexcept {
        return name == "abort" || name == "_free_base" || name == "_malloc_base";
    }

    /// Builds the source spelling from a function's preserved namespace path and compilable leaf name.
    /// @param name Original function name, optionally already namespace-qualified.
    /// @param name_space Explicit namespace metadata when available.
    /// @return A namespace-qualified C++ name with the original namespace components retained.
    [[nodiscard]] static std::string
    source_qualified_function_name(std::string_view name, std::string_view name_space = {},
                                   const SourceNamespaceNameRenderer& render_namespace = {}) {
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
        auto rendered_namespace =
            render_namespace ? render_namespace(effective_namespace) : source_namespace_name(effective_namespace);
        // These recovered CRT implementations are ordinary project functions, not imported host CRT symbols.
        // A global host declaration marked dllimport would otherwise make callers emit an unavailable __imp_
        // reference even when the original function body is present in the same reconstructed program.
        if (host_crt_declaration(leaf, effective_namespace) != HostCrtDeclaration::none)
            rendered_namespace = "recode_recovered_crt";
        const auto rendered_leaf = source_identifier(leaf);
        return rendered_namespace.empty() ? rendered_leaf : rendered_namespace + "::" + rendered_leaf;
    }

    /// Selects a method's fully qualified spelling or a free function's basename for its generated declaration.
    /// @param name Original function name, optionally already namespace-qualified.
    /// @param name_space Persisted namespace path.
    /// @param member_function True when the signature has an implicit object parameter and defines a class method.
    /// @return Fully qualified method name or a valid free-function identifier.
    [[nodiscard]] static std::string
    source_function_declaration_name(std::string_view name, std::string_view name_space, bool member_function,
                                     const SourceNamespaceNameRenderer& render_namespace = {}) {
        return member_function ? source_qualified_function_name(name, name_space, render_namespace)
                               : source_function_identifier(name);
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
        return core::source_namespace_identifier_path(name_space);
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
            "aux",  "com1", "com2", "com3", "com4", "com5", "com6", "com7", "com8", "com9", "con",
            "lpt1", "lpt2", "lpt3", "lpt4", "lpt5", "lpt6", "lpt7", "lpt8", "lpt9", "nul",  "prn"};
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

    /// Finds the first namespace component attached to a source-mapped type-name leaf.
    /// @param source Exact emitted C++ bytes containing the already-resolved leaf token.
    /// @param leaf_start Byte offset of that token's first character.
    /// @return Start of the contiguous `component::` chain, excluding a leading global `::` operator.
    [[nodiscard]] static std::size_t qualified_source_name_start(std::string_view source,
                                                                  std::size_t leaf_start) noexcept {
        if (leaf_start > source.size())
            return leaf_start;
        const auto is_identifier_character = [](char character) noexcept {
            const auto value = static_cast<unsigned char>(character);
            return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') ||
                   (value >= '0' && value <= '9') || character == '_';
        };
        auto qualified_start = leaf_start;
        while (qualified_start >= 2U && source[qualified_start - 2U] == ':' && source[qualified_start - 1U] == ':') {
            auto component_start = qualified_start - 2U;
            while (component_start > 0U && is_identifier_character(source[component_start - 1U]))
                --component_start;
            if (component_start == qualified_start - 2U ||
                (source[component_start] >= '0' && source[component_start] <= '9'))
                break;
            qualified_start = component_start;
        }
        return qualified_start;
    }

    /// Converts an archived name or namespace component into a short, readable C++ identifier.
    /// @param value Original identifier or category component from an external type manager.
    /// @return The original spelling when valid, otherwise a normalized spelling with unsafe punctuation replaced.
    [[nodiscard]] static std::string source_identifier(std::string_view value) {
        return core::source_symbol_identifier(value);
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

    /// Resolves a typedef chain to an aggregate type that can safely be named through a forward declaration.
    /// Pointer declarations use this when a named alias appears later in the same generated header.
    template <typename Resolver>
    [[nodiscard]] static std::optional<std::string>
    forward_declarable_aggregate_target(std::string_view type_id, const Resolver& resolver) {
        std::set<std::string> visited;
        auto current_id = std::string{type_id};
        while (visited.emplace(current_id).second) {
            const auto type = resolver(current_id);
            if (!type)
                return std::nullopt;
            if (type->kind != core::DataTypeKind::typedef_type)
                return type->kind == core::DataTypeKind::structure ||
                               type->kind == core::DataTypeKind::union_type ||
                               type->kind == core::DataTypeKind::enumeration
                           ? std::optional<std::string>{current_id}
                           : std::nullopt;
            if (type->element_type.empty())
                return std::nullopt;
            current_id = type->element_type;
        }
        return std::nullopt;
    }

    /// Resolves an ID to a readable source spelling, expanding GZF scalar aliases and pointer/array wrappers.
    /// @param id Stable type identity to resolve.
    /// @param resolver Borrowed lookup that returns a descriptor copy or no value for an unknown ID.
    /// @return The base spelling and wrapper suffixes used by generated declarations.
    template <typename Resolver>
    [[nodiscard]] static std::string source_spelling(std::string_view id, const Resolver& resolver,
                                                     const SourceNamespaceNameRenderer& render_namespace = {},
                                                     const SourceTypeNameRenderer& render_type_name = {},
                                                     std::uint32_t target_pointer_size = 0U) {
        std::map<std::string, std::string, std::less<>> resolved_spellings;
        return source_spelling(id, resolver, resolved_spellings, render_namespace, render_type_name,
                               target_pointer_size);
    }

    /// Resolves a type spelling while reusing wrapper results across a batch of related type identities.
    /// @param id Stable type identity to resolve.
    /// @param resolver Borrowed lookup that returns a descriptor copy or no value for an unknown ID.
    /// @param resolved_spellings Batch-local memo, keyed by the canonical stable type identity.
    /// @return The base spelling and wrapper suffixes used by generated declarations.
    template <typename Resolver, typename SpellingCache>
        requires requires(SpellingCache& cache, std::string_view key, std::string value) {
            cache.find(key);
            cache.end();
            cache.try_emplace(std::string{key}, std::move(value));
        }
    [[nodiscard]] static std::string source_spelling(std::string_view id, const Resolver& resolver,
                                                     SpellingCache& resolved_spellings,
                                                     const SourceNamespaceNameRenderer& render_namespace = {},
                                                     const SourceTypeNameRenderer& render_type_name = {},
                                                     std::uint32_t target_pointer_size = 0U) {
        std::set<std::string> active;
        using ResolvedType = std::remove_cvref_t<decltype(resolver(std::string_view{}))>;
        std::map<std::string, ResolvedType, std::less<>> resolved_types;
        const auto resolve_type = [&resolver, &resolved_types](std::string_view type_id) -> ResolvedType {
            if (const auto cached = resolved_types.find(type_id); cached != resolved_types.end())
                return cached->second;
            auto resolved = resolver(type_id);
            resolved_types.emplace(std::string{type_id}, resolved);
            return resolved;
        };
        const auto spelling = [&](const auto& self, std::string_view current_id) -> std::string {
            if (const auto cached = resolved_spellings.find(current_id); cached != resolved_spellings.end())
                return cached->second;
            const auto type = resolve_type(current_id);
            if (!type && is_ghidra_null_type_identity(current_id))
                return "void_t";
            if (!type) {
                if (current_id == "type.pdb.primitive.void_pointer")
                    return "void_t*";
                if (const auto array_pointer = unresolved_pointer_to_array(current_id))
                    return std::string{array_pointer->first} + " (*)[" + std::string{array_pointer->second} + "]";
                if (const auto native = unresolved_source_type(current_id))
                    return std::string{native->base} + std::string(native->pointer_depth, '*');
                // An unresolved imported identity carries no evidence that its storage is an unsigned byte.
                // Keep that uncertainty visible in generated source instead of inventing a scalar type.
                return "::re::unknown_bytes<1U>";
            }
            if (!active.insert(type->id).second)
                return qualified_name(*type, render_namespace, render_type_name);
            std::string result;
            if (type->kind == core::DataTypeKind::pointer && type->size != 0U && target_pointer_size != 0U &&
                type->size != target_pointer_size) {
                result = fixed_width_unsigned_spelling(type->size);
            } else if (type->kind == core::DataTypeKind::pointer && type->source_archive &&
                       *type->source_archive == "ghidra.gzf") {
                auto target = resolve_type(type->element_type);
                if (target && target->kind == core::DataTypeKind::function_definition && target->source_archive &&
                    *target->source_archive == "ghidra.gzf")
                    // A GZF function definition is a function type; only its explicit pointer wrapper adds `*`.
                    result = qualified_name(*target, render_namespace, render_type_name) + "*";
                else if (emits_opaque_ghidra_pointer_as_void(
                             *type, target ? std::addressof(*target) : nullptr, target_pointer_size))
                    // A pointer to an absent or opaque GZF element has no recoverable pointee contract. Keep the
                    // pointer usable without inventing an object type; named typedefs such as wchar16 are retained.
                    result = "void_t*";
                else if (const auto aggregate_target =
                             forward_declarable_aggregate_target(type->element_type, resolve_type))
                    // A pointer can name a forward-declared aggregate directly when its typedef alias appears later.
                    result = self(self, *aggregate_target) + "*";
                else
                    result = self(self, type->element_type) + "*";
            } else if (type->kind == core::DataTypeKind::pointer) {
                const auto target = resolve_type(type->element_type);
                // Non-GZF function definitions are kept as pointer aliases. GZF definitions retain the function
                // signature itself, so their pointer wrapper must remain visible in the declarator.
                if (target && target->kind == core::DataTypeKind::function_definition &&
                    (!target->source_archive || *target->source_archive != "ghidra.gzf"))
                    result = self(self, type->element_type);
                else if (const auto aggregate_target =
                             forward_declarable_aggregate_target(type->element_type, resolve_type))
                    result = self(self, *aggregate_target) + "*";
                else
                    result = self(self, type->element_type) + "*";
            } else if (type->kind == core::DataTypeKind::array)
                result = self(self, type->element_type) +
                         (type->element_count == 0U ? "[]" : "[" + std::to_string(type->element_count) + "]");
            else if (type->kind == core::DataTypeKind::typedef_type && type->source_archive &&
                     *type->source_archive == "ghidra.gzf" &&
                     (type->name == "ulong64" || type->name == "ULONG64" || type->name == "long64" ||
                      type->name == "LONG64"))
                result = self(self, type->element_type);
            else
                result = qualified_name(*type, render_namespace, render_type_name);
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
                                                        const Resolver& resolver,
                                                        const SourceNamespaceNameRenderer& render_namespace = {},
                                                         const SourceTypeNameRenderer& render_type_name = {},
                                                         std::uint32_t target_pointer_size = 0U) {
        std::set<std::string> active;
        const auto append_declarator = [](std::string base, std::string_view current_declarator) {
            if (current_declarator.empty())
                return base;
            base.push_back(' ');
            base.append(current_declarator);
            return base;
        };
        const auto resolve_imported_signature_typedef = [&resolver](std::string_view type_id) {
            std::set<std::string> visited;
            auto resolved = std::string{type_id};
            while (visited.emplace(resolved).second) {
                const auto type = resolver(resolved);
                if (!type || type->kind != core::DataTypeKind::typedef_type || type->element_type.empty() ||
                    !type->source_archive || *type->source_archive != "ghidra.gzf")
                    break;
                resolved = type->element_type;
            }
            return resolved;
        };
        const auto declare = [&](const auto& self, std::string_view current_id,
                                 std::string current_declarator) -> std::string {
            const auto type = resolver(current_id);
            if (!type && is_ghidra_null_type_identity(current_id))
                return append_declarator("void_t", current_declarator);
            if (!type) {
                if (current_id == "type.pdb.primitive.void_pointer")
                    return append_declarator("void_t*", current_declarator);
                if (const auto array_pointer = unresolved_pointer_to_array(current_id))
                    return std::string{array_pointer->first} + " (*" + current_declarator + ")[" +
                           std::string{array_pointer->second} + "]";
                if (const auto native = unresolved_source_type(current_id)) {
                    std::string result{native->base};
                    if (native->pointer_depth != 0U) {
                        result.push_back(' ');
                        result.append(native->pointer_depth, '*');
                    }
                    if (!current_declarator.empty()) {
                        if (native->pointer_depth == 0U)
                            result.push_back(' ');
                        result += current_declarator;
                    }
                    return result;
                }
                // Match source_spelling: unresolved imported identities must remain explicitly unknown.
                return append_declarator("::re::unknown_bytes<1U>", current_declarator);
            }
            if (!active.insert(type->id).second)
                return append_declarator(qualified_name(*type, render_namespace, render_type_name), current_declarator);

            std::string result;
            if (type->kind == core::DataTypeKind::pointer) {
                if (type->size != 0U && target_pointer_size != 0U && type->size != target_pointer_size) {
                    result = append_declarator(fixed_width_unsigned_spelling(type->size), current_declarator);
                    active.erase(type->id);
                    return result;
                }
                const auto target = resolver(type->element_type);
                if (emits_opaque_ghidra_pointer_as_void(
                        *type, target ? std::addressof(*target) : nullptr, target_pointer_size)) {
                    // A pointer to an absent or opaque GZF element has no recoverable pointee contract. Keep the
                    // pointer usable without inventing an object type; named typedefs such as wchar16 are retained.
                    result = append_declarator("void_t*", current_declarator);
                    active.erase(type->id);
                    return result;
                }
                // Parentheses are needed because array binding has higher precedence than pointer binding.
                if (target && target->kind == core::DataTypeKind::function_definition &&
                    (!target->source_archive || *target->source_archive != "ghidra.gzf")) {
                    // The function-definition spelling is already an alias for a function pointer.
                } else {
                    current_declarator = target && target->kind == core::DataTypeKind::array
                                             ? "(*" + current_declarator + ")"
                                             : "*" + current_declarator;
                }
                const auto aggregate_target =
                    forward_declarable_aggregate_target(type->element_type, resolver);
                result = self(self, aggregate_target.value_or(type->element_type), std::move(current_declarator));
            } else if (type->kind == core::DataTypeKind::array) {
                current_declarator +=
                    type->element_count == 0U ? "[]" : "[" + std::to_string(type->element_count) + "]";
                result = self(self, type->element_type, std::move(current_declarator));
            } else if (type->kind == core::DataTypeKind::typedef_type && type->source_archive &&
                       *type->source_archive == "ghidra.gzf" &&
                       (type->name == "ulong64" || type->name == "ULONG64" || type->name == "long64" ||
                        type->name == "LONG64")) {
                result = self(self, type->element_type, std::move(current_declarator));
            } else if (type->kind == core::DataTypeKind::function_definition && type->function_signature &&
                       type->source_archive && *type->source_archive == "ghidra.gzf") {
                const auto& signature = *type->function_signature;
                // Named top-level aliases preserve editable parameter names; nested function type-ids remain
                // abstract so declarator recursion does not inject names into a different signature.
                const bool include_parameter_names = current_id == id && current_declarator == "*";
                auto convention = signature.calling_convention;
                if (convention == "cdecl" || convention == "stdcall" || convention == "fastcall" ||
                    convention == "thiscall" || convention == "vectorcall")
                    convention = "__" + convention;
                if (convention != "__cdecl" && convention != "__stdcall" && convention != "__fastcall" &&
                    convention != "__thiscall" && convention != "__vectorcall")
                    convention.clear();

                result = source_spelling(resolve_imported_signature_typedef(signature.return_type), resolver,
                                         render_namespace, render_type_name);
                // A function returning a function pointer cannot be assembled by concatenating two inline
                // declarators. Name the already-emitted function type alias at the return edge instead.
                std::string function_pointer_return;
                const auto resolved_return_id = resolve_imported_signature_typedef(signature.return_type);
                auto return_id = std::string_view{resolved_return_id};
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
                        function_pointer_return = qualified_name(*return_type, render_namespace, render_type_name);
                        function_pointer_return.append(pointer_depth, '*');
                    }
                    break;
                }
                if (!function_pointer_return.empty()) {
                    // Inline a function-pointer return into the enclosing abstract declarator. Depending on a
                    // separately named function alias here creates cross-header cycles between large recovered
                    // type shards and can leave the alias unavailable after a cycle edge is removed. The same
                    // declarator works for a named declaration and for an unnamed function-type alias.
                    std::string nested_declarator{"("};
                    if (!convention.empty())
                        nested_declarator += convention + " ";
                    nested_declarator += current_declarator + ")( ";
                    for (std::size_t index{}; index < signature.parameters.size(); ++index) {
                        if (index != 0U)
                            nested_declarator += ", ";
                        const auto& parameter = signature.parameters[index];
                        const auto parameter_name = include_parameter_names ? source_identifier(parameter.name) : "";
                    nested_declarator += self(self, resolve_imported_signature_typedef(parameter.type_id),
                                              parameter_name);
                    }
                    if (signature.variadic) {
                        if (!signature.parameters.empty())
                            nested_declarator += ", ";
                        nested_declarator += "...";
                    } else if (signature.parameters.empty()) {
                        nested_declarator += "void";
                    }
                    nested_declarator += ")";
                    result = self(self, resolve_imported_signature_typedef(signature.return_type),
                                  std::move(nested_declarator));
                    active.erase(type->id);
                    return result;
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
                    const auto parameter_name = include_parameter_names ? source_identifier(parameter.name) : "";
                    result += self(self, resolve_imported_signature_typedef(parameter.type_id), parameter_name);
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
                result =
                    append_declarator(qualified_name(*type, render_namespace, render_type_name), current_declarator);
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
    [[nodiscard]] static std::optional<std::uint32_t> source_object_size(std::string_view id, const Resolver& resolver,
                                                                         std::uint32_t target_pointer_size,
                                                                         std::uint32_t target_wchar_size) {
        std::set<std::string> active;
        const auto object_size = [&](const auto& self, std::string_view current_id) -> std::optional<std::uint32_t> {
            const auto* type = resolver(current_id);
            if (type == nullptr || !active.emplace(type->id).second)
                return std::nullopt;

            std::optional<std::uint32_t> result;
            // GZF may record wchar_t as one byte even when ReCode emits the compiler's native wchar_t keyword.
            // Use the project's compiler ABI for that declaration; an unknown compiler keeps the archive size.
            if ((type->name == "wchar_t" || type->source_name == "wchar_t") && target_wchar_size != 0U)
                result = target_wchar_size;
            else {
                switch (type->kind) {
                    case core::DataTypeKind::pointer:
                        if (type->size != 0U)
                            result = type->size;
                        else if (target_pointer_size != 0U)
                            result = target_pointer_size;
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
                        if (type->source_archive && *type->source_archive == "ghidra.gzf" && target_pointer_size != 0U)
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
    [[nodiscard]] static std::string display_name(std::string_view id, const Resolver& resolver,
                                                  const SourceNamespaceNameRenderer& render_namespace = {}) {
        std::set<std::string> active;
        const auto spelling = [&](const auto& self,
                                  std::string_view current_id) -> std::pair<std::string, core::DataTypeKind> {
            const auto type = resolver(current_id);
            if (!type && is_ghidra_null_type_identity(current_id))
                return {"void_t", core::DataTypeKind::void_type};
            if (!type)
                return {std::string{current_id}, core::DataTypeKind::unknown};
            if (!active.insert(type->id).second)
                return {qualified_name(*type, render_namespace), type->kind};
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
                result = {qualified_name(*type, render_namespace), type->kind};
            }
            active.erase(type->id);
            return result;
        };
        return spelling(spelling, id).first;
    }

    static constexpr std::size_t maximum_wrapped_byte_array_extent = 64U;

    /// Returns the extent of a native pointer to one fixed decompiler byte array.
    /// This is the ABI form shared with the materializer's assignable local byte arrays.
    template <typename Resolver>
    [[nodiscard]] static std::optional<std::size_t>
    fixed_byte_array_pointer_extent(std::string_view id, const Resolver& resolve) {
        const auto is_byte_spelling = [](std::string_view name) {
            if (name.starts_with("::"))
                name.remove_prefix(2U);
            return name == "undefined1";
        };
        if (const auto* pointer = resolve(id)) {
            if (pointer->kind != core::DataTypeKind::pointer)
                return std::nullopt;
            const auto* array = resolve(pointer->element_type);
            if (!array || array->kind != core::DataTypeKind::array ||
                array->element_count == 0U || array->element_count > maximum_wrapped_byte_array_extent)
                return std::nullopt;
            const auto* element = resolve(array->element_type);
            if (array->element_type == "type.undefined1" ||
                (element && element->size == 1U && is_byte_spelling(element->name)))
                return static_cast<std::size_t>(array->element_count);
            return std::nullopt;
        }
        const auto native = unresolved_pointer_to_array(id);
        if (!native || !is_byte_spelling(native->first))
            return std::nullopt;
        std::size_t extent{};
        std::from_chars(native->second.data(), native->second.data() + native->second.size(), extent);
        return extent <= maximum_wrapped_byte_array_extent ? std::optional{extent} : std::nullopt;
    }

private:
    /// Uses an integer spelling for pointer-shaped storage that cannot be a native pointer on the target.
    [[nodiscard]] static std::string fixed_width_unsigned_spelling(std::uint32_t width) {
        switch (width) {
        case 1U: return "uint1";
        case 2U: return "uint2";
        case 4U: return "uint4";
        case 8U: return "uint8";
        default: return "::re::unknown_bytes<" + std::to_string(width) + "U>";
        }
    }

    /// Mirrors the bounded transient pointer-to-array identity accepted by signature recovery.
    [[nodiscard]] static std::optional<std::pair<std::string_view, std::string_view>>
    unresolved_pointer_to_array(std::string_view identity) {
        constexpr std::string_view marker{"(*)["};
        const auto marker_start = identity.find(marker);
        if (marker_start == std::string_view::npos || marker_start == 0U || !identity.ends_with(']'))
            return std::nullopt;
        const auto element = identity.substr(0U, marker_start);
        if (!unresolved_source_type(element))
            return std::nullopt;
        const auto extent = identity.substr(marker_start + marker.size(),
                                            identity.size() - marker_start - marker.size() - 1U);
        std::size_t count{};
        const auto [end, error] = std::from_chars(extent.data(), extent.data() + extent.size(), count);
        if (error != std::errc{} || end != extent.data() + extent.size() || count == 0U || count > 1'048'576U ||
            extent.starts_with('0'))
            return std::nullopt;
        return std::pair{element, extent};
    }

    struct UnresolvedSourceType final {
        std::string_view base;
        std::size_t pointer_depth{};
    };

    /// Recognizes a source type spelling retained as a type identity when no catalog descriptor exists.
    ///
    /// Generated prototypes can preserve ABI types such as `undefined8*` as transient spellings. Treating those as
    /// missing IDs and replacing them with a byte loses pointer semantics in every declaration and call. Accept only
    /// a bounded base-type grammar plus trailing pointer operators; stable IDs and more complex unsupported syntax
    /// keep using the existing byte fallback rather than being copied into C++ unchecked.
    /// @param identity Stable type ID or an unresolved native source spelling.
    /// @return The source base spelling and pointer depth for simple native declarators.
    [[nodiscard]] static std::optional<UnresolvedSourceType> unresolved_source_type(std::string_view identity) {
        const auto trim = [](std::string_view value) {
            const auto first = value.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos)
                return std::string_view{};
            const auto last = value.find_last_not_of(" \t\r\n");
            return value.substr(first, last - first + 1U);
        };
        identity = trim(identity);
        if (identity.empty() || identity.find('.') != std::string_view::npos)
            return std::nullopt;

        std::size_t pointer_depth{};
        while (!identity.empty()) {
            identity = trim(identity);
            if (identity.empty() || identity.back() != '*')
                break;
            ++pointer_depth;
            identity.remove_suffix(1U);
        }
        const auto base = trim(identity);
        if (base.empty())
            return std::nullopt;

        const auto is_identifier = [](std::string_view token) {
            if (token.empty())
                return false;
            const auto first = static_cast<unsigned char>(token.front());
            if (std::isalpha(first) == 0 && token.front() != '_')
                return false;
            return std::ranges::all_of(token.substr(1U), [](char character) {
                const auto value = static_cast<unsigned char>(character);
                return std::isalnum(value) != 0 || character == '_';
            });
        };
        const auto is_qualified_identifier = [&](std::string_view token) {
            if (token.starts_with("::"))
                token.remove_prefix(2U);
            while (!token.empty()) {
                const auto separator = token.find("::");
                const auto component = token.substr(0U, separator);
                if (!is_identifier(component))
                    return false;
                if (separator == std::string_view::npos)
                    return true;
                token.remove_prefix(separator + 2U);
            }
            return false;
        };

        // A qualified user-defined name is one token. Whitespace is accepted only for C/C++ built-in type words
        // and elaborated type specifiers such as `const struct module::Record`.
        std::vector<std::string_view> words;
        for (std::size_t cursor{}; cursor < base.size();) {
            cursor = base.find_first_not_of(" \t\r\n", cursor);
            if (cursor == std::string_view::npos)
                break;
            const auto end = base.find_first_of(" \t\r\n", cursor);
            words.push_back(base.substr(cursor, end == std::string_view::npos ? base.size() - cursor : end - cursor));
            if (end == std::string_view::npos)
                break;
            cursor = end + 1U;
        }
        if (words.empty())
            return std::nullopt;

        std::size_t first_name{};
        while (first_name < words.size() &&
               (words[first_name] == "const" || words[first_name] == "volatile" ||
                words[first_name] == "struct" || words[first_name] == "union" ||
                words[first_name] == "class" || words[first_name] == "enum"))
            ++first_name;
        if (first_name == words.size())
            return std::nullopt;
        if (words.size() - first_name == 1U && is_qualified_identifier(words[first_name]))
            return UnresolvedSourceType{base, pointer_depth};

        static constexpr std::array builtin_words{
            std::string_view{"signed"}, std::string_view{"unsigned"}, std::string_view{"short"},
            std::string_view{"long"}, std::string_view{"int"}, std::string_view{"char"},
            std::string_view{"wchar_t"}, std::string_view{"char8_t"}, std::string_view{"char16_t"},
            std::string_view{"char32_t"}, std::string_view{"bool"}, std::string_view{"void"},
            std::string_view{"float"}, std::string_view{"double"}, std::string_view{"__int8"},
            std::string_view{"__int16"}, std::string_view{"__int32"}, std::string_view{"__int64"},
            std::string_view{"undefined"}, std::string_view{"undefined1"}, std::string_view{"undefined2"},
            std::string_view{"undefined4"}, std::string_view{"undefined8"}, std::string_view{"int1"},
            std::string_view{"int2"}, std::string_view{"int4"}, std::string_view{"int8"},
            std::string_view{"uint1"}, std::string_view{"uint2"}, std::string_view{"uint4"},
            std::string_view{"uint8"}, std::string_view{"float4"}, std::string_view{"float8"}};
        if (std::ranges::all_of(words.begin() + static_cast<std::ptrdiff_t>(first_name), words.end(),
                                [&](std::string_view word) {
                                    return std::ranges::find(builtin_words, word) != builtin_words.end();
                                }))
            return UnresolvedSourceType{base, pointer_depth};
        return std::nullopt;
    }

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

} // namespace recode::services::source_materialization
