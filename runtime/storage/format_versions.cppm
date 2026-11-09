// Module purpose: This module records the active physical and derived-storage format versions. Event payload schemas
// live in core; this boundary covers the event-log frame, immutable packs, SQLite projection, and local manifests.
export module recode.runtime.storage.format_versions;

import std;

export namespace recode::runtime::storage::format_versions {

/// Current checksummed logical-commit frame format written to events.log.
inline constexpr std::uint32_t event_log_frame{2U};
/// Current tagged descriptor version for events whose canonical payload is retained out of line.
inline constexpr std::uint32_t retained_payload_reference{2U};
/// Wire prefix paired with the active retained-payload descriptor version.
inline constexpr std::string_view retained_payload_reference_magic{"EVT2"};
/// Magic bytes identifying a current immutable object pack.
inline constexpr std::string_view object_pack_magic{"REOBJPK1"};
/// Major version of the immutable object-pack header.
inline constexpr std::uint16_t object_pack_major{1U};
/// Minor version of the immutable object-pack header.
inline constexpr std::uint16_t object_pack_minor{0U};
/// Codec record revision understood by the current pack reader.
inline constexpr std::uint8_t object_codec_revision{1U};
/// Active disposable SQLite table/index schema written to PRAGMA user_version.
inline constexpr std::uint32_t sqlite_projection_schema{18U};
/// Active reducers whose outputs are represented by current SQLite materializations.
inline constexpr std::uint32_t sqlite_projection_resolver{14U};
/// Active immutable instruction-chunk payload schema; version two uses smaller logical listing scopes.
inline constexpr std::uint32_t instruction_chunk_object_schema{2U};
/// Magic bytes identifying the current canonical instruction-chunk payload.
inline constexpr std::string_view instruction_chunk_magic{"RELIST02"};
/// Major version of the canonical instruction-chunk payload header.
inline constexpr std::uint16_t instruction_chunk_binary_major{2U};
/// Minor version of the canonical instruction-chunk payload header; version one adds declared optional feature bits.
inline constexpr std::uint16_t instruction_chunk_binary_minor{1U};
/// Active primary-input object schema.
inline constexpr std::uint32_t primary_input_object_schema{1U};
/// Active primary-input manifest text schema.
inline constexpr std::uint32_t primary_input_manifest_schema{1U};

} // namespace recode::runtime::storage::format_versions
