// Module purpose: Reconciles selected global-header owners against canonical alias identities.
// It makes stable ownership decisions over bounded layouts and leaves durable mutation to runtime.
export module recode.services.source_materialization.global_shard_ownership;

import recode.core;
import std;

export namespace recode::services::source_materialization {

namespace core = recode::core;

/// Chooses stable owners for existing global declarations and removes alias/duplicate memberships.
class GlobalShardOwnershipPlanner final {
public:
    /// Normalizes bounded shard snapshots and reports the layouts that require a runtime commit.
    [[nodiscard]] static core::Result<core::SourceMaterializationGlobalShardOwnership>
    normalize(core::SourceMaterializationGlobalShardOwnershipRequest request) {
        constexpr std::size_t maximum_files = 200000U;
        constexpr std::size_t maximum_members = 1000000U;
        if (!request.canonical_alias_for_identity || request.maximum_files == 0U ||
            request.maximum_files > maximum_files || request.maximum_members == 0U ||
            request.maximum_members > maximum_members || request.files_by_shard.size() > request.maximum_files)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Global shard ownership inputs exceed their configured file or member budgets."));

        struct Owner final {
            std::size_t shard{};
            bool canonical{};
        };
        std::map<std::string, Owner, std::less<>> owners;
        std::size_t total_members{};
        for (const auto& [shard, file] : request.files_by_shard) {
            if (file.members.size() > request.maximum_members - total_members)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Global shard member inventory exceeds its configured bound."));
            total_members += file.members.size();
            for (const auto& member : file.members) {
                if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                    member.role != core::GeneratedSourceEntityRole::declaration)
                    continue;
                const auto alias = request.canonical_alias_for_identity(member.entity_id);
                const auto& canonical_id = alias ? *alias : member.entity_id;
                const bool canonical = member.entity_id == canonical_id;
                auto [owner, inserted] = owners.try_emplace(canonical_id, Owner{shard, canonical});
                if (!inserted && ((canonical && !owner->second.canonical) ||
                                  (canonical == owner->second.canonical && shard < owner->second.shard)))
                    owner->second = Owner{shard, canonical};
            }
        }

        core::SourceMaterializationGlobalShardOwnership result;
        for (const auto& [id, owner] : owners) {
            static_cast<void>(owner);
            result.existing_global_owner_ids.insert(id);
        }

        for (auto& [shard, file] : request.files_by_shard) {
            std::vector<core::GeneratedSourceFileMember> normalized_members;
            normalized_members.reserve(file.members.size());
            std::set<core::GeneratedSourceFileMember> seen_members;
            for (auto member : file.members) {
                if (member.entity_kind == core::GeneratedSourceEntityKind::global &&
                    member.role == core::GeneratedSourceEntityRole::declaration) {
                    if (const auto alias = request.canonical_alias_for_identity(member.entity_id); alias) {
                        if (const auto canonical_owner = owners.find(*alias);
                            canonical_owner != owners.end() && canonical_owner->second.canonical &&
                            canonical_owner->second.shard == shard)
                            continue;
                        member.entity_id = *alias;
                    }
                    if (const auto owner = owners.find(member.entity_id);
                        owner != owners.end() && owner->second.shard != shard)
                        continue;
                }
                if (seen_members.emplace(member).second)
                    normalized_members.push_back(std::move(member));
            }
            if (normalized_members != file.members) {
                file.members = std::move(normalized_members);
                result.changed_shards.emplace(shard);
            }
        }
        result.files_by_shard = std::move(request.files_by_shard);
        return result;
    }
};

} // namespace recode::services::source_materialization
