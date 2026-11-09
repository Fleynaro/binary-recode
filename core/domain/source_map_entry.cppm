// Module purpose: This module stores one stable mapping from generated source bytes back to a project entity.
// Ranges are half-open and versioned so navigation can reject stale editor documents deterministically.
export module recode.core.source_map_entry;

import recode.core.source_materialization;
import recode.core.data_type;
import recode.core.identifiers;
import std;

export namespace recode::core {

/// Supplies one generated-file generation and the limits applied to its typed mapping pass.
struct SourceMaterializationSourceMapContext final {
    /// Stable identity of the generated file record.
    std::string file_id;
    /// Normalized project-relative source path.
    std::string relative_path;
    /// File generation whose bytes are being mapped.
    std::uint64_t file_generation{};
    /// Maximum source bytes scanned for this one mapping request.
    std::size_t maximum_source_bytes{16U * 1024U * 1024U};
    /// Maximum number of ranges admitted in this bounded mapping operation.
    std::size_t maximum_entries{250000U};
    /// Optional source-safe recovered type-name resolver shared with the exact rendered type/function source.
    std::function<std::string(const DataTypeDescriptor&)> source_type_name;
    /// Optional renderer that returns the exact namespace spelling emitted for one current project path.
    std::function<std::string(std::string_view)> source_namespace_name;
    /// Optional resolver from a persisted entity namespace to the current user-edited namespace path.
    std::function<std::string(std::string_view)> current_namespace_path;
    /// Resolves one current namespace path to its stable identity for declaration mappings.
    std::function<std::optional<NamespaceId>(std::string_view)> namespace_id_by_current_path;
};

/// Maps a half-open generated-source range to one entity and optional owning entity.
struct SourceMapEntry final {
    /// Stable generated file identity, independent of its relative path.
    std::string file_id;
    /// Project-relative path used to open the materialized source file.
    std::string relative_path;
    /// Stable identity of the entity under this range.
    std::string entity_id;
    /// Kind of entity named by entity_id.
    SourceMaterializationEntityKind entity_kind{SourceMaterializationEntityKind::function};
    /// Specific semantic role of the selected token or source span.
    SourceMaterializationRangeRole role{SourceMaterializationRangeRole::use};
    /// Optional stable identity of the containing function, type, or aggregate owner.
    std::string owner_id;
    /// Optional child/facet identity for a type-use range nested under an owning aggregate.
    std::string related_entity_id;
    /// Optional stable identity of a referenced type when the range names a field or parameter type.
    std::string referenced_type_id;
    /// Optional source-edit facet such as a symbol name, comment, field type, or bit size.
    std::string edit_target;
    /// Current comment text for comment-edit ranges; empty for other facets.
    std::string comment_value;
    /// User-facing name associated with the mapped entity.
    std::string name;
    /// Current canonical namespace path for namespace declaration mappings.
    std::string namespace_path;
    /// Stable identity of the namespace declaration selected by this range.
    NamespaceId namespace_id;
    /// Optional signed numeric value attached to an editable enum literal or positive bit-field size.
    std::optional<std::int64_t> numeric_value;
    /// Zero-based first source line.
    std::uint32_t start_line{};
    /// Zero-based inclusive start column in column_encoding units.
    std::uint32_t start_column{};
    /// Zero-based exclusive end line.
    std::uint32_t end_line{};
    /// Zero-based exclusive end column in column_encoding units.
    std::uint32_t end_column{};
    /// Coordinate representation used by both columns.
    SourceMaterializationColumnEncoding column_encoding{SourceMaterializationColumnEncoding::utf8_byte};
    /// Per-file generation that produced the mapped bytes.
    std::uint64_t file_generation{};
    /// Optional address space for instruction mappings.
    std::string address_space;
    /// Optional instruction address offset in address_space.
    std::optional<std::uint64_t> address_offset;
};

} // namespace recode::core
