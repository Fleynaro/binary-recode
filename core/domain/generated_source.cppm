// Module purpose: This module defines the durable, file-owned layout model for materialized recovered C++ sources.
export module recode.core.generated_source;

import std;
import recode.core.source_materialization;

export namespace recode::core {

/// Identifies the kind of analysis entity represented by a generated-source file member.
enum class GeneratedSourceEntityKind : std::uint8_t { data_type, global, function };

/// Identifies which source-language role one entity has in a generated file.
enum class GeneratedSourceEntityRole : std::uint8_t { declaration, definition };

/// Identifies the physical C++ source-file role implied by its extension.
enum class GeneratedSourceFileKind : std::uint8_t { header, implementation };

/// Selects whether a file uses its explicit member sequence or a deterministic name sort.
enum class GeneratedSourceOrderMode : std::uint8_t { automatic, manual };

/// Identifies one entity role rendered in a physical generated source file.
struct GeneratedSourceFileMember final {
    /// Analysis entity family; the ID is only unique within this family.
    GeneratedSourceEntityKind entity_kind{GeneratedSourceEntityKind::function};
    /// Stable identity independent of file path and source range.
    std::string entity_id;
    /// Declaration and definition roles may be assigned to different files.
    GeneratedSourceEntityRole role{GeneratedSourceEntityRole::definition};

    friend auto operator<=>(const GeneratedSourceFileMember&, const GeneratedSourceFileMember&) = default;
};

/// Stores settings and ordered membership for one managed generated `.h` or `.cpp` file.
struct GeneratedSourceFile final {
    /// Stable identity of this physical generated file record.
    std::string id;
    /// Normalized project-relative path below the managed generated-source root.
    std::string relative_path;
    /// Header or implementation role, validated against the extension.
    GeneratedSourceFileKind kind{GeneratedSourceFileKind::header};
    /// Automatic files are rendered by `sort_key`; manual files use the `members` vector order.
    GeneratedSourceOrderMode order_mode{GeneratedSourceOrderMode::automatic};
    /// Deterministic automatic member sort key; initially only `name` is supported.
    std::string sort_key{"name"};
    /// Whether namespaces are rendered in contiguous grouped blocks.
    bool group_by_namespace{};
    /// Whether an implementation file has a generated MASM companion. Populated files need a function-definition
    /// member; unset keeps the `.cpp` default enabled until membership is known and disables it for `.h` files.
    std::optional<bool> generate_masm;
    /// Explicit order of namespace blocks when present; unlisted namespaces use lexical order.
    std::vector<std::string> namespace_order;
    /// Membership and manual order for all entity families sharing this physical file.
    std::vector<GeneratedSourceFileMember> members;
    /// Monotonic revision used to fence concurrent file-layout and membership changes.
    std::uint64_t revision{};
};

/// Creates the stable identity used by every entity sharing one generated physical source file.
/// @param relative_path Normalized project-relative `.h` or `.cpp` path.
/// @return The generic path-based identity used by generated-source layouts.
[[nodiscard]] inline SourceFileIdentity generated_source_file_identity(std::string_view relative_path) {
    return {"generated-source:" + std::string{relative_path}};
}

/// Resolves whether a generated implementation has a MASM companion.
[[nodiscard]] inline bool generated_source_file_generates_masm(const GeneratedSourceFile& file) noexcept {
    if (file.kind != GeneratedSourceFileKind::implementation)
        return false;
    const bool has_function_definition = std::ranges::any_of(file.members, [](const GeneratedSourceFileMember& member) {
        return member.entity_kind == GeneratedSourceEntityKind::function &&
               member.role == GeneratedSourceEntityRole::definition;
    });
    // Empty membership is also used while a function file is being prepared. Preserve its enabled default until
    // membership is known; a populated globals-only implementation never receives a MASM companion.
    if (!has_function_definition && !file.members.empty())
        return false;
    return file.generate_masm.value_or(true);
}

/// Maps one global declaration header to its default implementation path.
/// @param declaration_relative_path Project-relative generated `.h` path with normalized components.
/// @return The `.cpp` path beside the declaration header.
[[nodiscard]] inline std::filesystem::path generated_global_definition_relative_path(
    std::string_view declaration_relative_path) {
    auto declaration_path = std::filesystem::path{declaration_relative_path};
    if (declaration_path.extension() != ".h")
        return {};
    if (declaration_path.is_absolute() || declaration_path.has_root_name())
        return {};
    const auto raw_path = declaration_path.generic_string();
    if (declaration_relative_path.find('\\') != std::string_view::npos)
        return {};
    std::size_t component_start{};
    while (component_start <= raw_path.size()) {
        const auto component_end = raw_path.find('/', component_start);
        const auto component = std::string_view{raw_path}.substr(
            component_start, component_end == std::string::npos ? std::string::npos : component_end - component_start);
        if (component.empty() || component == "." || component == "..")
            return {};
        if (component_end == std::string::npos)
            break;
        component_start = component_end + 1U;
    }
    const auto normalized = declaration_path.lexically_normal();
    const auto normalized_text = normalized.generic_string();
    if (normalized_text != raw_path)
        return {};
    if (normalized.empty() || normalized.is_absolute() || normalized.has_root_name())
        return {};
    auto result = normalized;
    result.replace_extension(".cpp");
    return result.lexically_normal();
}

/// Identifies a function-signature type and the declaration type that uses it.
/// These edges are captured from recovered aggregate fields before generated headers are published.
struct GeneratedTypeFunctionOwner final {
    /// Aggregate or other source-declared type that uses the signature.
    std::string owner_type_id;
    /// Function-definition type used by the owner.
    std::string function_type_id;
};

/// Normalizes one namespace component into a portable, bounded generated-source directory name.
/// Valid C++ identifiers retain their spelling; altered, reserved, or overlong names receive a stable hash suffix.
/// @param value One namespace/category component, without `::` separators.
/// @return A Windows- and POSIX-safe path component of at most 48 bytes.
[[nodiscard]] inline std::string generated_source_path_component(std::string_view value) {
    std::string component;
    component.reserve(std::min<std::size_t>(value.size(), 48U));
    for (const unsigned char character : value) {
        if ((character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
            (character >= '0' && character <= '9') || character == '_' || character == '-' || character == '.')
            component.push_back(static_cast<char>(character));
        else
            component.push_back('_');
    }
    while (!component.empty() && (component.back() == '.' || component.back() == ' '))
        component.pop_back();
    if (component.empty() || component == "." || component == "..")
        component = "unnamed";

    std::string folded;
    folded.reserve(component.size());
    for (const unsigned char character : component)
        folded.push_back(static_cast<char>(character >= 'A' && character <= 'Z' ? character - 'A' + 'a' : character));
    static constexpr std::array<std::string_view, 22U> reserved_names{
        "con", "prn", "aux", "nul", "com1", "com2", "com3", "com4", "com5", "com6", "com7", "com8",
        "com9", "lpt1", "lpt2", "lpt3", "lpt4", "lpt5", "lpt6", "lpt7", "lpt8", "lpt9"};
    const bool reserved = std::ranges::find(reserved_names, folded) != reserved_names.end();
    const bool changed = component != value || reserved || value.size() > 48U;
    if (!changed)
        return component;

    std::uint64_t hash{14695981039346656037ULL};
    for (const unsigned char character : value) {
        hash ^= character;
        hash *= 1099511628211ULL;
    }
    std::array<char, 16U> digits{};
    const auto [end, error] = std::to_chars(digits.data(), digits.data() + digits.size(), hash, 16);
    const auto hash_text = error == std::errc{} ? std::string{digits.data(), end} : std::string{"00000000"};
    const auto suffix = "__" + hash_text.substr(hash_text.size() > 8U ? hash_text.size() - 8U : 0U);
    if (reserved)
        component.insert(component.begin(), '_');
    const auto maximum_prefix = 48U - suffix.size();
    if (component.size() > maximum_prefix)
        component.resize(maximum_prefix);
    component += suffix;
    return component;
}

/// Splits a canonical namespace into portable path components for generated type headers.
/// @param name_space Namespace spelling separated by `::`; empty denotes global scope.
/// @return Directory components preserving valid identifier spelling, or `_global` for global scope.
[[nodiscard]] inline std::vector<std::string> generated_source_namespace_path(std::string_view name_space) {
    if (name_space.empty())
        return {"_global"};
    std::vector<std::string> components;
    std::size_t begin{};
    while (begin < name_space.size()) {
        const auto separator = name_space.find("::", begin);
        const auto end = separator == std::string_view::npos ? name_space.size() : separator;
        components.push_back(generated_source_path_component(name_space.substr(begin, end - begin)));
        if (separator == std::string_view::npos)
            break;
        begin = separator + 2U;
    }
    if (components.empty())
        components.emplace_back("_global");
    return components;
}

/// Bounds one namespace-aligned generated source path before it reaches the filesystem.
/// Ordinary namespace hierarchies keep their readable directories. A hierarchy that exceeds the relative-path
/// budget retains its supplied suffix below a stable hashed namespace directory, while the C++ declaration keeps
/// its original namespace. The limit includes the complete suffix path, not only the directory prefix.
/// @param source_root Relative generated-source root such as `types/ghidra`, `types/pdb`, or `functions`.
/// @param namespace_components Sanitized namespace components in source order.
/// @param suffix Relative generated path after the namespace directories (a file or a bounded subdirectory/file path).
/// @param stable_namespace_identity Stable source namespace/shard identity used for the fallback directory.
/// @return A normalized relative generated path no longer than the bounded-path policy.
/// @throws std::length_error if even the short fallback cannot fit the configured path budget.
[[nodiscard]] inline std::filesystem::path generated_source_namespaced_relative_path(
    std::string_view source_root, std::span<const std::string> namespace_components,
    const std::filesystem::path& suffix, std::string_view stable_namespace_identity) {
    // Leave room for a typical project root and the `recode` directory in a Windows MAX_PATH output path.
    constexpr std::size_t maximum_relative_header_path_bytes{150U};
    auto path = std::filesystem::path{source_root};
    for (const auto& component : namespace_components)
        path /= component;
    path /= suffix;
    if (path.generic_string().size() <= maximum_relative_header_path_bytes)
        return path;

    std::uint64_t hash{14695981039346656037ULL};
    for (const unsigned char character : stable_namespace_identity) {
        hash ^= character;
        hash *= 1099511628211ULL;
    }
    std::array<char, 16U> digits{};
    const auto [end, error] = std::to_chars(digits.data(), digits.data() + digits.size(), hash, 16);
    const auto hash_text = error == std::errc{} ? std::string{digits.data(), end} : std::string{"0000000000000000"};
    auto shortened = std::filesystem::path{source_root} / ("_nested_" + hash_text) / suffix;
    if (shortened.generic_string().size() > maximum_relative_header_path_bytes)
        throw std::length_error{"Generated source suffix exceeds the bounded relative-path length"};
    return shortened;
}

/// Bounds one namespace-aligned generated type header path before it reaches the filesystem.
/// @param source_root Relative generated-source root such as `types/ghidra` or `types/pdb`.
/// @param namespace_components Sanitized namespace components in source order.
/// @param header_file_name Header filename including its extension.
/// @param stable_namespace_identity Stable source namespace/shard identity used for the fallback directory.
/// @return A normalized relative header path no longer than the bounded-path policy.
[[nodiscard]] inline std::filesystem::path generated_source_type_header_relative_path(
    std::string_view source_root, std::span<const std::string> namespace_components,
    std::string_view header_file_name, std::string_view stable_namespace_identity) {
    return generated_source_namespaced_relative_path(source_root, namespace_components,
                                                      std::filesystem::path{header_file_name},
                                                      stable_namespace_identity);
}

/// Builds a section- and namespace-aligned header path for recovered globals.
/// PE section names commonly include a leading dot; that marker is removed before the section becomes a directory.
/// The same namespace sanitation and bounded-path policy used by generated type headers applies below that root.
/// @param section_name PE section or mapped-region name containing the global.
/// @param name_space Canonical C++ namespace of the global; empty selects `_global`.
/// @param header_file_name Stable shard filename including its extension.
/// @param stable_namespace_identity Stable namespace identity used by the bounded-path fallback.
/// @return Portable path such as `globals/data/engine/Player/default.h`.
[[nodiscard]] inline std::filesystem::path generated_source_global_header_relative_path(
    std::string_view section_name, std::string_view name_space, std::string_view header_file_name,
    std::string_view stable_namespace_identity) {
    while (section_name.starts_with('.'))
        section_name.remove_prefix(1U);
    if (section_name.empty())
        section_name = "_unmapped";
    const auto section_component = generated_source_path_component(section_name);
    const auto source_root = (std::filesystem::path{"globals"} / section_component).generic_string();
    const auto namespace_components = generated_source_namespace_path(name_space);
    return generated_source_type_header_relative_path(source_root, namespace_components, header_file_name,
                                                      stable_namespace_identity);
}

/// Moves a function-definition declaration into the only generated type header that uses it, immediately before its
/// owner. Shared signatures and signatures without an emitted owner keep their original file assignment and order.
/// Empty headers remain in the namespace plan so import progress and planned file identities stay deterministic.
/// @param function_type_ids Identities known to represent function-definition types.
/// @param owners Direct owner-to-signature relationships captured from type descriptors.
inline void localize_unique_generated_function_types(std::vector<GeneratedSourceFile>& files,
                                                      std::span<const std::string> function_type_ids,
                                                      std::span<const GeneratedTypeFunctionOwner> owners) {
    if (files.empty() || function_type_ids.empty() || owners.empty())
        return;

    std::unordered_set<std::string_view> function_types;
    function_types.reserve(function_type_ids.size());
    for (const auto& type_id : function_type_ids)
        function_types.emplace(type_id);

    std::unordered_map<std::string_view, std::unordered_set<std::string_view>> owners_by_function;
    owners_by_function.reserve(owners.size());
    for (const auto& owner : owners)
        if (function_types.contains(owner.function_type_id))
            owners_by_function[owner.function_type_id].emplace(owner.owner_type_id);

    std::unordered_map<std::string, GeneratedSourceFileMember> function_members;
    std::unordered_map<std::string_view, GeneratedSourceFileMember> owner_members;
    function_members.reserve(function_types.size());
    for (const auto& file : files)
        for (const auto& member : file.members)
            if (member.entity_kind == GeneratedSourceEntityKind::data_type &&
                member.role == GeneratedSourceEntityRole::declaration) {
                if (function_types.contains(member.entity_id))
                    function_members.try_emplace(member.entity_id, member);
                else
                    owner_members.try_emplace(member.entity_id, member);
            }

    std::unordered_map<std::string_view, std::vector<std::string_view>> functions_by_owner;
    std::unordered_set<std::string_view> localized_functions;
    for (const auto& [function_id, function_owners] : owners_by_function) {
        if (function_owners.size() != 1U || !function_members.contains(std::string{function_id}))
            continue;
        const auto owner_id = *function_owners.begin();
        if (!owner_members.contains(owner_id))
            continue;
        functions_by_owner[owner_id].push_back(function_id);
        localized_functions.emplace(function_id);
    }
    if (localized_functions.empty())
        return;

    // Preserve the signature membership's preexisting sequence when an owner has multiple private callbacks.
    std::unordered_map<std::string_view, std::size_t> original_order;
    std::size_t next_order{};
    for (const auto& file : files)
        for (const auto& member : file.members)
            if (localized_functions.contains(member.entity_id))
                original_order.try_emplace(member.entity_id, next_order++);
    for (auto& [unused_owner, function_ids] : functions_by_owner) {
        static_cast<void>(unused_owner);
        std::ranges::stable_sort(function_ids, [&](std::string_view left, std::string_view right) {
            return original_order[left] < original_order[right];
        });
    }

    for (auto& file : files)
        std::erase_if(file.members, [&](const auto& member) {
            return member.entity_kind == GeneratedSourceEntityKind::data_type &&
                   member.role == GeneratedSourceEntityRole::declaration && localized_functions.contains(member.entity_id);
        });

    for (auto& file : files) {
        std::vector<GeneratedSourceFileMember> ordered;
        std::size_t localized_member_count{};
        for (const auto& member : file.members)
            if (member.entity_kind == GeneratedSourceEntityKind::data_type &&
                member.role == GeneratedSourceEntityRole::declaration)
                if (const auto local = functions_by_owner.find(member.entity_id); local != functions_by_owner.end())
                    localized_member_count += local->second.size();
        ordered.reserve(file.members.size() + localized_member_count);
        for (const auto& member : file.members) {
            if (member.entity_kind == GeneratedSourceEntityKind::data_type &&
                member.role == GeneratedSourceEntityRole::declaration) {
                if (const auto local = functions_by_owner.find(member.entity_id); local != functions_by_owner.end())
                    for (const auto function_id : local->second)
                        ordered.push_back(function_members.at(std::string{function_id}));
            }
            ordered.push_back(member);
        }
        file.members = std::move(ordered);
    }
}

/// Returns the canonical event spelling for one generated-source entity kind.
[[nodiscard]] constexpr std::string_view generated_source_entity_kind_name(GeneratedSourceEntityKind kind) noexcept {
    switch (kind) {
    case GeneratedSourceEntityKind::data_type:
        return "type";
    case GeneratedSourceEntityKind::global:
        return "global";
    case GeneratedSourceEntityKind::function:
        return "function";
    }
    return "function";
}

/// Parses a generated-source entity kind from its canonical event spelling.
[[nodiscard]] constexpr std::optional<GeneratedSourceEntityKind>
generated_source_entity_kind_from_name(std::string_view name) noexcept {
    if (name == "type")
        return GeneratedSourceEntityKind::data_type;
    if (name == "global")
        return GeneratedSourceEntityKind::global;
    if (name == "function")
        return GeneratedSourceEntityKind::function;
    return std::nullopt;
}

/// Returns the canonical event spelling for one generated-source entity role.
[[nodiscard]] constexpr std::string_view generated_source_entity_role_name(GeneratedSourceEntityRole role) noexcept {
    return role == GeneratedSourceEntityRole::declaration ? "declaration" : "definition";
}

/// Parses a generated-source entity role from its canonical event spelling.
[[nodiscard]] constexpr std::optional<GeneratedSourceEntityRole>
generated_source_entity_role_from_name(std::string_view name) noexcept {
    if (name == "declaration")
        return GeneratedSourceEntityRole::declaration;
    if (name == "definition")
        return GeneratedSourceEntityRole::definition;
    return std::nullopt;
}

/// Validates one layout snapshot before it is persisted or materialized.
/// @param file Generated physical file and all of its role memberships.
/// @return A diagnostic string when identity, path, extension, layout, or membership is invalid.
[[nodiscard]] inline std::optional<std::string> validate_generated_source_file(const GeneratedSourceFile& file) {
    if (file.id.empty() || file.id.size() > 4096U)
        return "Generated-source file identity must contain between 1 and 4096 bytes";
    if (file.relative_path.empty() || file.relative_path.size() > 4096U || file.relative_path.find('\0') != std::string::npos)
        return "Generated-source file path must contain between 1 and 4096 bytes and no NUL";
    if (file.relative_path.front() == '/' || file.relative_path.front() == '\\' ||
        (file.relative_path.size() >= 2U && std::isalpha(static_cast<unsigned char>(file.relative_path[0])) &&
         file.relative_path[1] == ':'))
        return "Generated-source file path must be relative to the managed source root";
    if (file.relative_path.find('\\') != std::string::npos)
        return "Generated-source file path must use normalized forward slashes";
    std::size_t segment_start{};
    while (segment_start <= file.relative_path.size()) {
        const auto segment_end = file.relative_path.find('/', segment_start);
        const auto segment = std::string_view{file.relative_path}.substr(
            segment_start, segment_end == std::string::npos ? std::string::npos : segment_end - segment_start);
        if (segment.empty() || segment == "." || segment == "..")
            return "Generated-source file path contains an empty or escaping path segment";
        if (segment_end == std::string::npos)
            break;
        segment_start = segment_end + 1U;
    }
    const bool header_extension = file.relative_path.ends_with(".h");
    const bool implementation_extension = file.relative_path.ends_with(".cpp");
    if ((file.kind == GeneratedSourceFileKind::header && !header_extension) ||
        (file.kind == GeneratedSourceFileKind::implementation && !implementation_extension))
        return "Generated-source file extension does not match its header or implementation role";
    if (file.kind == GeneratedSourceFileKind::header && generated_source_file_generates_masm(file))
        return "Generated headers cannot enable MASM companion generation";
    if (file.sort_key != "name")
        return "Generated-source automatic sort key is unsupported";
    std::set<GeneratedSourceFileMember> members;
    for (const auto& member : file.members) {
        if (member.entity_id.empty() || member.entity_id.size() > 4096U)
            return "Generated-source membership contains an invalid entity identity";
        if (!members.emplace(member).second)
            return "Generated-source file contains a duplicate entity role";
        if ((file.kind == GeneratedSourceFileKind::header &&
             member.role != GeneratedSourceEntityRole::declaration) ||
            (file.kind == GeneratedSourceFileKind::implementation &&
             member.role != GeneratedSourceEntityRole::definition))
            return "Entity declaration and definition roles must match the physical .h or .cpp file role";
    }
    std::set<std::string> namespaces;
    for (const auto& name : file.namespace_order) {
        if (name.empty() || name.size() > 4096U || !namespaces.emplace(name).second)
            return "Generated-source namespace order contains an invalid or duplicate namespace";
    }
    return std::nullopt;
}

} // namespace recode::core
