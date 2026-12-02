// Module purpose: This module defines the stable vocabulary used by source generation and source navigation.
// It keeps materialization identities and source coordinates independent of RPC serialization.
export module recode.core.source_materialization;

import std;
import recode.core.identifiers;
import recode.core.symbol;

export namespace recode::core {

/// Names one physical generated source file in the shared file layout and dependency indexes.
struct SourceFileIdentity final {
    /// Stable identity of the file record; mutable paths are resolved separately.
    std::string id;
    /// Compares stable file identities for bounded deduplication and keyset ordering.
    auto operator<=>(const SourceFileIdentity&) const = default;
};

/// Linker identity attached to one generated function in the same source generation.
/// Failed identities retain a diagnostic and are never replaced by an address-derived public symbol.
struct SourceMaterializationFunctionLinkage final {
    /// Stable function identity matching the generated-file member.
    std::string function_id;
    /// Exact qualified identifier emitted into C++.
    std::string qualified_name;
    /// Exact COFF linker symbol used by MASM references and definitions.
    std::string link_name;
    /// Whether the C++ definition has C language linkage.
    bool c_linkage{};
    /// Why the linker identity could not be produced; empty when link_name is valid.
    std::string diagnostic;
};

/// Linker identity for a generated global definition, paired with the same physical source generation.
struct SourceMaterializationGlobalLinkage final {
    /// Stable global identity matching the generated-file member.
    std::string global_id;
    /// Exact qualified C++ identifier emitted by the source renderer.
    std::string qualified_name;
    /// Exact COFF linker symbol used by MASM references and data sections.
    std::string link_name;
    /// Why the linker identity could not be produced; empty when link_name is valid.
    std::string diagnostic;
};

/// Optional bounded metadata for a generated source artifact that owns a byte range of a project memory region.
/// The generic source-file index persists this with the file state so background refreshes can recover an artifact's
/// owner and compare its previous range with a newly planned range without a separate artifact index.
struct SourceFileArtifactMetadata final {
    /// Stable artifact family spelling, such as `masm_data_section_part`.
    std::string kind;
    /// Stable project owner identity, such as the mapped memory-region ID.
    std::string owner_id;
    /// Name used to address sibling artifacts, such as the root assembler filename stem.
    std::string artifact_name;
    /// Address-space name containing the owned region.
    std::string address_space;
    /// Start address of the full owner region.
    std::uint64_t owner_start_offset{};
    /// Half-open owner-relative range represented by this file.
    std::uint64_t range_begin_offset{};
    /// Exclusive end of the half-open owner-relative range represented by this file.
    std::uint64_t range_end_offset{};
    /// One-based artifact part index.
    std::uint32_t part_index{};
    /// Number of parts in the owner's current generation.
    std::uint32_t part_count{};
};

/// Identifies a semantic project entity kind shared by source files and native dependency extraction.
enum class SourceDependencyEntityKind : std::uint8_t {
    function, ///< A function identity whose declaration or generated body is used by this file.
    global_symbol, ///< A global symbol identity used by a declaration or generated body.
    data_type, ///< A data type identity appearing in this file's declaration or type closure.
    structure_field, ///< A stable structure field identity rendered or referenced by this file.
    enum_value, ///< A stable enumerator identity rendered or referenced by this file.
    function_parameter, ///< A stable parameter identity in a generated function declaration or body.
    function_return, ///< A function identity whose return-type facet is rendered by this file.
    memory_region, ///< A stable memory-region key used by a native function represented in this file.
    call_target, ///< A resolved or unresolved call target used by a native function represented in this file.
    other, ///< A future semantic category retained conservatively for source fan-out.
    namespace_id, ///< A stable namespace identity used by a declaration or generated implementation.
};

/// Records whether all supported semantic inputs to one generated source file were captured.
enum class SourceDependencyCoverage : std::uint8_t {
    complete, ///< Every supported structured and native dependency class was accounted for.
    partial, ///< Some dependencies are known, but at least one relevant input was unresolved.
    unknown, ///< No trustworthy dependency extraction result is available for this file.
};

/// Bounded indexed facts the materialization service needs to plan a data-type source refresh.
struct SourceMaterializationTypeRefreshContext final {
    /// True when the stable type identity exists in the current project projection.
    bool type_exists{};
    /// Current generated declaration owner, when this type already belongs to a materialized header.
    std::optional<SourceFileIdentity> generated_header_owner;
    /// Coverage of the persisted reverse dependency index at the current project revision.
    SourceDependencyCoverage dependency_coverage{SourceDependencyCoverage::unknown};
};

/// Revision-pinned indexed namespace facts needed to plan the bounded refresh after a namespace rename.
struct SourceMaterializationNamespaceRefreshContext final {
    /// Whether the requested stable identity currently owns the supplied current path.
    bool namespace_exists{};
    /// Current path resolved through the namespace identity index.
    std::string current_path;
    /// The namespace and its bounded current descendants, used as stable dependency seeds.
    std::vector<NamespaceId> affected_namespace_ids;
    /// Project revision observed by the same pinned query used to resolve the namespace IDs.
    std::uint64_t project_revision{};
    /// Completeness of the persisted reverse dependency index at the pinned project revision.
    SourceDependencyCoverage dependency_coverage{SourceDependencyCoverage::unknown};
};

/// Names one stable semantic entity used by a materialized source file.
struct SourceEntityDependency final {
    /// Semantic entity kind persisted in the reverse source-file index.
    SourceDependencyEntityKind entity_kind{SourceDependencyEntityKind::other};
    /// Stable entity identity; display names are not sufficient for reverse lookup.
    std::string entity_id;
    /// Optional entity facet; empty means any source-level use of this entity.
    std::string facet;
    /// Compares source dependency keys so repeated structured uses collapse into one file edge.
    auto operator<=>(const SourceEntityDependency&) const = default;
};

/// Carries one function's durable semantic dependencies into bounded file materialization.
struct SourceFunctionDependencySnapshot final {
    /// Function identity that owns the native dependency rows.
    std::string function_id;
    /// Extraction certainty for this function's current durable artifact.
    SourceDependencyCoverage coverage{SourceDependencyCoverage::unknown};
    /// Semantic keys extracted from the current function artifact.
    std::vector<SourceEntityDependency> dependencies;
};

/// One persisted namespace-path override. Project entity snapshots keep their imported namespace spelling, while this
/// sparse map supplies the current user-edited path without rewriting every type, function, and symbol snapshot.
struct NamespacePathMapping final {
    /// Namespace path as it appeared in durable entity snapshots before user edits.
    std::string original_path;
    /// Current namespace path rendered into materialized source.
    std::string current_path;
    /// Stable identity of the namespace represented by these presentation paths.
    NamespaceId namespace_id;
    friend bool operator==(const NamespacePathMapping&, const NamespacePathMapping&) = default;
};

/// In-memory lookup form for the small persisted namespace map. It uses memory proportional only to edited namespace
/// paths, and each descriptor lookup checks the path's own ancestor prefixes instead of scanning every mapping.
struct NamespaceIdentityHash final {
    [[nodiscard]] std::size_t operator()(const NamespaceId& identity) const noexcept {
        return std::hash<std::string_view>{}(identity.value());
    }
};

struct NamespacePathMappingIndex final {
    std::unordered_map<std::string, std::string> current_by_original;
    /// Reverse lookup avoids walking the sparse map for each current qualified type spelling.
    std::unordered_map<std::string, std::string> original_by_current;
    /// Current presentation path by stable namespace identity; reused spellings remain separate identities.
    std::unordered_map<NamespaceId, std::string, NamespaceIdentityHash> current_by_id;
    /// Exact current paths win over ambiguous old spellings in path-only presentation lookups.
    std::unordered_set<std::string> current_paths;
};

/// Builds a bounded lookup index from the persistent namespace-path rows.
[[nodiscard]] inline NamespacePathMappingIndex
index_namespace_path_mappings(std::span<const NamespacePathMapping> mappings) {
    NamespacePathMappingIndex result;
    result.current_by_original.reserve(mappings.size());
    result.original_by_current.reserve(mappings.size());
    result.current_paths.reserve(mappings.size());
    for (const auto& mapping : mappings) {
        result.current_by_original.insert_or_assign(mapping.original_path, mapping.current_path);
        result.original_by_current.insert_or_assign(mapping.current_path, mapping.original_path);
        result.current_paths.emplace(mapping.current_path);
        if (!mapping.namespace_id.empty())
            result.current_by_id.insert_or_assign(mapping.namespace_id, mapping.current_path);
    }
    return result;
}

/// Resolves one entity's current namespace spelling without confusing a reused path with another namespace identity.
[[nodiscard]] inline std::string current_namespace_path(const NamespacePathMappingIndex& mappings,
                                                        const NamespaceId& namespace_id,
                                                        std::string_view fallback_path) {
    if (const auto found = mappings.current_by_id.find(namespace_id); found != mappings.current_by_id.end())
        return found->second;
    return std::string{fallback_path};
}

/// Returns whether a namespace path is one namespace or a descendant of the supplied namespace prefix.
[[nodiscard]] inline bool namespace_path_is_within(std::string_view path, std::string_view prefix) noexcept {
    return path == prefix || (path.size() > prefix.size() && path.starts_with(prefix) &&
                              path.substr(prefix.size(), 2U) == "::");
}

/// Splits a canonical namespace into every ancestor path, including the complete path itself.
/// A dependency on each prefix makes a rename of a parent namespace find uses in nested namespaces too.
/// Malformed paths with empty components produce no keys rather than a misleading partial prefix.
[[nodiscard]] inline std::vector<std::string> namespace_path_prefixes(std::string_view path) {
    std::vector<std::string> result;
    if (path.empty())
        return result;
    std::size_t component_start{};
    for (;;) {
        const auto separator = path.find("::", component_start);
        const auto component_end = separator == std::string_view::npos ? path.size() : separator;
        if (component_end == component_start)
            return {};
        if (separator != std::string_view::npos && separator + 2U == path.size())
            return {};
        result.emplace_back(path.substr(0U, component_end));
        if (separator == std::string_view::npos)
            return result;
        component_start = separator + 2U;
    }
}

/// Sanitizes namespace components with the canonical source-symbol identifier policy while preserving `::` scope
/// separators. Namespaces have no template semantics in generated source, so template punctuation becomes `_`.
[[nodiscard]] inline std::string source_namespace_path(std::string_view path) {
    if (path.empty() || path.starts_with("::") || path.ends_with("::"))
        return {};
    std::string result;
    std::size_t component_start{};
    for (;;) {
        const auto separator = path.find("::", component_start);
        const auto component_end = separator == std::string_view::npos ? path.size() : separator;
        if (component_start == component_end)
            return {};
        if (!result.empty())
            result += "::";
        result += source_symbol_identifier(path.substr(component_start, component_end - component_start));
        if (separator == std::string_view::npos)
            return result;
        component_start = separator + 2U;
    }
}

/// Reports identifiers reserved in the global C++ scope by the host SDK and runtime headers.
/// These identifiers cannot also be used for a generated namespace component or declaration at global scope.
[[nodiscard]] inline bool is_host_global_source_identifier(std::string_view name) {
    static const std::set<std::string, std::less<>> names{
        "GUID", "CLIENT_ID", "va_list", "_CRT_DOUBLE", "_CatchableType", "_CatchableTypeArray", "_exception",
        "_ldiv_t", "_lldiv_t", "ldiv_t", "lldiv_t", "_locale_t", "_Mbstatet", "mbstate_t",
        "_JUMP_BUFFER", "_SETJMP_FLOAT128", "_JBTYPE", "_iobuf", "tm", "FILE", "SETJMP_FLOAT128",
        "__m128i", "__m256i",
        "_CoreCrtNonSecureSearchSortCompareFunction", "_invalid_parameter_handler", "_PMD", "_ThrowInfo",
        "_TypeDescriptor", "__RTTIBaseClassArray", "__RTTIBaseClassDescriptor", "__RTTIClassHierarchyDescriptor",
        "__crt_locale_data_public", "__crt_cached_ptd_host", "__crt_seh_guarded_call_int_",
        "__crt_seh_guarded_call_void_", "__crt_seh_guarded_call_void____cdecl_int_", "__FrameHandler3",
        "_LocaleUpdate", "setmbcp_internal", "__crt_locale_pointers", "_s__CatchableType",
        "_s__CatchableTypeArray", "_s__RTTIBaseClassArray", "_s__RTTIBaseClassDescriptor",
        "_s__RTTIClassHierarchyDescriptor", "_s__RTTICompleteObjectLocator2", "_s__ThrowInfo", "type_info",
        "fflush", "_wsetlocale", "_putwch"};
    return names.contains(name);
}

/// Maps an imported namespace path to the C++ identifier path used by generated source.
/// Namespace aliases for host-global identifiers remain short and deterministic; ordinary components use the shared
/// identifier sanitizer so entity-name allocation can detect collisions before materialization.
[[nodiscard]] inline std::string source_namespace_identifier_path(std::string_view path) {
    std::string result;
    std::string original_parent;
    const auto append_component = [&](std::size_t begin, std::size_t end) {
        const auto component = path.substr(begin, end - begin);
        if (component.empty())
            return;
        if (!result.empty())
            result += "::";
        auto identifier = source_symbol_identifier(component);
        // Demangled namespace components can carry leading backticks or trailing apostrophes. Test the C++
        // identifier that will actually be emitted, otherwise a quoted `__FrameHandler3` bypasses the same host
        // collision rule used for the ordinary spelling and declarations diverge between generated files.
        const bool host_namespace = original_parent.empty() && identifier == "std";
        const bool host_type = original_parent.empty() && is_host_global_source_identifier(identifier);
        if (host_namespace || host_type) {
            auto base = identifier;
            if (!base.empty() && base.front() == '_') {
                const auto first_non_underscore = base.find_first_not_of('_');
                base.erase(0U, first_non_underscore);
                if (base.empty())
                    base = "namespace";
            }
            for (std::uint32_t suffix{1U}; suffix <= 10000U; ++suffix) {
                auto candidate = host_namespace
                                     ? source_symbol_collision_identifier(base, suffix)
                                     : base + "_ns" + (suffix == 1U ? std::string{} : std::to_string(suffix));
                if (candidate != "std" && !is_host_global_source_identifier(candidate)) {
                    identifier = std::move(candidate);
                    break;
                }
            }
        }
        result += identifier;
        if (!original_parent.empty())
            original_parent += "::";
        original_parent.append(component);
    };
    std::size_t begin{};
    std::size_t template_depth{};
    for (std::size_t cursor{}; cursor + 1U < path.size(); ++cursor) {
        if (path[cursor] == '<') {
            ++template_depth;
        } else if (path[cursor] == '>' && template_depth != 0U) {
            --template_depth;
        } else if (template_depth == 0U && path[cursor] == ':' && path[cursor + 1U] == ':') {
            append_component(begin, cursor);
            cursor += 1U;
            begin = cursor + 1U;
        }
    }
    append_component(begin, path.size());
    return result;
}

/// Resolves a qualified source name to the namespace path its renderer will emit.
/// Explicit namespace metadata takes precedence unless the name carries a compatible qualified prefix, matching
/// source rendering for names such as `engine::run` whose namespace field is empty.
[[nodiscard]] inline std::string_view namespace_path_for_qualified_name(std::string_view name,
                                                                        std::string_view explicit_namespace) noexcept {
    const auto separator = name.rfind("::");
    if (separator == std::string_view::npos)
        return explicit_namespace;
    const auto embedded_namespace = name.substr(0U, separator);
    const auto has_prefix = [](std::string_view path, std::string_view prefix) noexcept {
        return path.size() > prefix.size() && path.starts_with(prefix) &&
               path.substr(prefix.size(), 2U) == "::";
    };
    if (explicit_namespace.empty() || embedded_namespace == explicit_namespace ||
        has_prefix(embedded_namespace, explicit_namespace) || has_prefix(explicit_namespace, embedded_namespace))
        return embedded_namespace;
    return explicit_namespace;
}

/// Applies the most specific persisted namespace mapping to one snapshot path.
/// @param mappings Sparse mappings returned by the project's namespace-path index.
/// @param path Namespace path stored on a type, function, or symbol snapshot.
[[nodiscard]] inline std::string current_namespace_path(const NamespacePathMappingIndex& mappings,
                                                        std::string_view path) {
    std::size_t selected_current_length{};
    std::size_t selected_original_length{};
    std::string selected_current_path;
    std::size_t template_depth{};
    for (std::size_t cursor{}; cursor + 1U < path.size(); ++cursor) {
        if (path[cursor] == '<')
            ++template_depth;
        else if (path[cursor] == '>' && template_depth != 0U)
            --template_depth;
        else if (template_depth == 0U && path[cursor] == ':' && path[cursor + 1U] == ':') {
            if (mappings.current_paths.contains(std::string{path.substr(0U, cursor)}))
                selected_current_length = cursor;
            if (const auto selected = mappings.current_by_original.find(std::string{path.substr(0U, cursor)});
                selected != mappings.current_by_original.end()) {
                selected_original_length = cursor;
                selected_current_path = selected->second;
            }
            cursor += 1U;
        }
    }
    if (mappings.current_paths.contains(std::string{path}))
        return std::string{path};
    if (selected_current_length != 0U)
        return std::string{path};
    if (const auto selected = mappings.current_by_original.find(std::string{path});
        selected != mappings.current_by_original.end())
        return selected->second;
    if (selected_original_length != 0U) {
        selected_current_path.append(path.substr(selected_original_length));
        return selected_current_path;
    }
    return std::string{path};
}

/// Resolves a current namespace path to its imported spelling using the most specific current-path prefix.
/// This is used to map a cursor back to the canonical namespace path before a subsequent edit.
[[nodiscard]] inline std::optional<std::string>
original_namespace_path(std::span<const NamespacePathMapping> mappings, std::string_view path) {
    const NamespacePathMapping* selected{};
    for (const auto& mapping : mappings)
        if (namespace_path_is_within(path, mapping.current_path) &&
            (selected == nullptr || mapping.current_path.size() > selected->current_path.size()))
            selected = std::addressof(mapping);
    if (selected == nullptr)
        return std::string{path};
    std::string result{selected->original_path};
    result.append(path.substr(selected->current_path.size()));
    return result;
}

/// Resolves a current namespace path through the bounded indexed form of the rename map.
/// This variant is intended for read paths that already share the revision-keyed namespace index.
[[nodiscard]] inline std::string original_namespace_path(const NamespacePathMappingIndex& mappings,
                                                         std::string_view path) {
    if (!mappings.original_by_current.empty()) {
        std::size_t selected_current_length{};
        std::string selected_original_path;
        std::size_t template_depth{};
        for (std::size_t cursor{}; cursor + 1U < path.size(); ++cursor) {
            if (path[cursor] == '<')
                ++template_depth;
            else if (path[cursor] == '>' && template_depth != 0U)
                --template_depth;
            else if (template_depth == 0U && path[cursor] == ':' && path[cursor + 1U] == ':') {
                if (const auto selected = mappings.original_by_current.find(std::string{path.substr(0U, cursor)});
                    selected != mappings.original_by_current.end()) {
                    selected_current_length = cursor;
                    selected_original_path = selected->second;
                }
                cursor += 1U;
            }
        }
        if (const auto selected = mappings.original_by_current.find(std::string{path});
            selected != mappings.original_by_current.end())
            return selected->second;
        if (selected_current_length != 0U) {
            selected_original_path.append(path.substr(selected_current_length));
            return selected_original_path;
        }
        return std::string{path};
    }

    // Retain compatibility with manually assembled indexes while production indexes use the reverse path map above.
    std::string_view selected_original;
    std::string_view selected_current;
    for (const auto& [original, current] : mappings.current_by_original) {
        if (namespace_path_is_within(path, current) && current.size() > selected_current.size()) {
            selected_original = original;
            selected_current = current;
        }
    }
    if (selected_current.empty())
        return std::string{path};
    std::string result{selected_original};
    result.append(path.substr(selected_current.size()));
    return result;
}

/// Identifies the kind of canonical project entity represented by a materialized-source mapping.
enum class SourceMaterializationEntityKind : std::uint8_t {
    function,
    function_parameter,
    data_type,
    global,
    field,
    enum_value,
    type_parameter,
    local,
    name_space
};

/// Identifies the semantic role of a half-open range in generated source.
enum class SourceMaterializationRangeRole : std::uint8_t {
    declaration,
    definition,
    use,
    field_name,
    field_type,
    enum_value,
    local_name,
    instruction
};

/// Declares how a source-map column is measured before adapting it to an editor protocol.
enum class SourceMaterializationColumnEncoding : std::uint8_t { utf8_byte, utf16_code_unit };

/// Describes why source generation or navigation cannot claim a complete result.
enum class SourceMaterializationReadiness : std::uint8_t {
    current,
    pending,
    partial,
    native_refresh_required,
    failed,
    superseded
};

} // namespace recode::core
