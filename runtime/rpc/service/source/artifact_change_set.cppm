// Module purpose: This module records generated-source artifact additions, updates, and removals as a deterministic
// change set for incremental publication.
export module recode.runtime.rpc.service.source.artifact_change_set;

import recode.runtime.rpc.json;
import std;

export namespace recode::runtime::rpc::service::source {

using recode::runtime::rpc::JsonValue;

/// Describes source paths changed or invalidated by one successful canonical or presentation mutation.
/// `source_version` includes process-local overlays; `revision` is present only when a canonical event revision exists.
struct ArtifactChangeSet final {
    /// Project-relative file paths whose generated content changed.
    std::vector<std::string> changed_files;
    /// Project-relative file paths removed from generated output.
    std::vector<std::string> removed_files;
    /// Project-relative file paths whose cached content must be discarded.
    std::vector<std::string> invalidated_files;
    /// Source version recorded for this artifact change set.
    std::uint64_t source_version{};
    /// Project revision associated with this snapshot.
    std::optional<std::uint64_t> revision;

    /// Serializes the existing JSON-RPC source change fields while preserving input path order.
    /// @return A JSON object containing the three path arrays, source version, and optional canonical revision.
    [[nodiscard]] JsonValue to_json() const {
        JsonValue::Array changed;
        JsonValue::Array removed;
        JsonValue::Array invalidated;
        changed.reserve(changed_files.size());
        removed.reserve(removed_files.size());
        invalidated.reserve(invalidated_files.size());
        for (const auto& path : changed_files)
            changed.emplace_back(path);
        for (const auto& path : removed_files)
            removed.emplace_back(path);
        for (const auto& path : invalidated_files)
            invalidated.emplace_back(path);
        JsonValue::Object result{{"changedFiles", std::move(changed)},
                                 {"removedFiles", std::move(removed)},
                                 {"invalidatedFiles", std::move(invalidated)},
                                 {"sourceVersion", static_cast<std::int64_t>(source_version)}};
        if (revision)
            result.emplace("revision", static_cast<std::int64_t>(*revision));
        return JsonValue{std::move(result)};
    }
};

} // namespace recode::runtime::rpc::service::source
