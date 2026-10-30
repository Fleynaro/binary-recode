// Module purpose: This module defines replayable bookmark state and removal events used by migration, analyzer, and
// interactive listing mutations.
export module recode.core.events.bookmark;

import std;
import recode.core.digest;
import recode.core.events.event;
import recode.core.events.schema_registry;
import recode.core.identifiers;
import recode.core.listing_bookmark;

export namespace recode::core::events {

/// Active durable schema for BookmarkStateChanged payloads.
inline constexpr std::uint32_t bookmark_state_event_schema_version{event_schema_versions::bookmark_state_changed};
/// Active durable schema for BookmarkRemoved tombstones.
inline constexpr std::uint32_t bookmark_removed_event_schema_version{event_schema_versions::bookmark_removed};

/// Validates the exact fields required to rebuild a complete bookmark row.
/// @param fields Decoded bookmark event payload fields.
/// @return True when the active schema's exact field set is present.
[[nodiscard]] inline bool has_supported_bookmark_state_fields_v1(const std::map<std::string, std::string>& fields) {
    static constexpr std::array<std::string_view, 10> required_fields{
        "id", "entry_id", "address", "address_space", "color", "comment", "name", "category",
        "last_modified", "source"};
    return fields.size() == required_fields.size() &&
           std::ranges::all_of(required_fields, [&](std::string_view field) {
               return fields.contains(std::string{field});
           });
}

/// Validates the exact fields required by a bookmark deletion tombstone.
/// @param fields Decoded removal event payload fields.
/// @return True when the active schema's exact field set is present.
[[nodiscard]] inline bool has_supported_bookmark_removed_fields_v1(
    const std::map<std::string, std::string>& fields) {
    return fields.size() == 1U && fields.contains("id");
}

/// Creates a complete bookmark upsert event with project-local identity and address metadata.
/// @param project Project identity that scopes this operation.
/// @param bookmark Complete current bookmark state.
/// @param correlation Correlation identity shared by the mutation operation.
/// @param source_service Producer identity recorded in event history.
/// @return Versioned event draft whose replay reconstructs the bookmark row.
[[nodiscard]] inline EventDraft bookmark_state_changed(const ProjectId& project, const ListingBookmark& bookmark,
                                                       const CorrelationId& correlation,
                                                       std::string source_service = "listing") {
    const auto payload = encode_fields({{"id", bookmark.id},
                                        {"entry_id", bookmark.entry_id},
                                        {"address", std::to_string(bookmark.address.offset)},
                                        {"address_space", std::string{bookmark.address.space.name()}},
                                        {"color", bookmark.color},
                                        {"comment", bookmark.comment},
                                        {"name", bookmark.name},
                                        {"category", bookmark.category},
                                        {"last_modified", std::to_string(bookmark.last_modified)},
                                        {"source", bookmark.source}});
    return EventDraft{project,
                      "bookmark",
                      bookmark.id,
                      "BookmarkStateChanged",
                      bookmark_state_event_schema_version,
                      correlation,
                      std::nullopt,
                      source_service,
                      "bookmark-state-" + bookmark.id + "-" + sha256_digest_hex(payload),
                      payload};
}

/// Creates a durable bookmark deletion tombstone.
/// @param project Project identity that scopes this operation.
/// @param bookmark_id Stable identity of the removed bookmark.
/// @param correlation Correlation identity shared by the mutation operation.
/// @param source_service Producer identity recorded in event history.
/// @return Versioned tombstone draft that removes only the selected bookmark.
[[nodiscard]] inline EventDraft bookmark_removed(const ProjectId& project, std::string bookmark_id,
                                                 const CorrelationId& correlation,
                                                 std::string source_service = "listing") {
    const auto payload = encode_fields({{"id", bookmark_id}});
    return EventDraft{project,
                      "bookmark",
                      bookmark_id,
                      "BookmarkRemoved",
                      bookmark_removed_event_schema_version,
                      correlation,
                      std::nullopt,
                      std::move(source_service),
                      "bookmark-remove-" + bookmark_id + "-" + sha256_digest_hex(payload),
                      payload};
}

} // namespace recode::core::events
