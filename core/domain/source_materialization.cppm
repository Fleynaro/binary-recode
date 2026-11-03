// Module purpose: This module defines the stable vocabulary used by source generation and source navigation.
// It keeps materialization identities and source coordinates independent of RPC serialization.
export module recode.core.source_materialization;

import std;

export namespace recode::core {

/// Identifies the kind of canonical project entity represented by a materialized-source mapping.
enum class SourceMaterializationEntityKind : std::uint8_t {
    function,
    function_parameter,
    data_type,
    global,
    field,
    enum_value,
    type_parameter,
    local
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
