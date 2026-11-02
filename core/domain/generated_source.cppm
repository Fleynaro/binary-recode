// Module purpose: This module defines the durable, file-owned layout model for materialized recovered C++ sources.
export module recode.core.generated_source;

import std;

export namespace recode::core {

/// Identifies the kind of analysis entity represented by a generated-source file member.
enum class GeneratedSourceEntityKind : std::uint8_t { data_type, global, function };

/// Identifies which source-language role one entity has in a generated file.
enum class GeneratedSourceEntityRole : std::uint8_t { declaration, definition };

/// Identifies the language-file role implied by a generated C++ extension.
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

/// Stores the settings and ordered membership owned by one managed generated `.h` or `.cpp` file.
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
    /// Explicit order of namespace blocks when present; unlisted namespaces use lexical order.
    std::vector<std::string> namespace_order;
    /// Membership and manual order for all entity families sharing this physical file.
    std::vector<GeneratedSourceFileMember> members;
    /// Monotonic revision used to fence concurrent file-layout and membership changes.
    std::uint64_t revision{};
};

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
    if (file.sort_key != "name")
        return "Generated-source automatic sort key is unsupported";
    std::set<GeneratedSourceFileMember> members;
    for (const auto& member : file.members) {
        if (member.entity_id.empty() || member.entity_id.size() > 4096U)
            return "Generated-source membership contains an invalid entity identity";
        if (!members.emplace(member).second)
            return "Generated-source file contains a duplicate entity role";
        if (member.entity_kind == GeneratedSourceEntityKind::function &&
            ((file.kind == GeneratedSourceFileKind::header && member.role != GeneratedSourceEntityRole::declaration) ||
             (file.kind == GeneratedSourceFileKind::implementation &&
              member.role != GeneratedSourceEntityRole::definition)))
            return "Function declaration and definition roles must be assigned to .h and .cpp files respectively";
    }
    std::set<std::string> namespaces;
    for (const auto& name : file.namespace_order) {
        if (name.empty() || name.size() > 4096U || !namespaces.emplace(name).second)
            return "Generated-source namespace order contains an invalid or duplicate namespace";
    }
    return std::nullopt;
}

} // namespace recode::core
