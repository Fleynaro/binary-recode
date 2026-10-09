// Module purpose: This module rejects duplicate analyzer IDs, validates prerequisites, and orders analyzers by
// dependency and priority so the scheduler receives a coherent run plan.
export module recode.runtime.analysis.registry;

import std;
import recode.core;

export namespace recode::runtime::analysis {

namespace core = recode::core;

/// Couples the registered implementation with the exact descriptor snapshot used to authorize its output.
struct ScheduledAnalyzer {
    /// Analyzer implementation that receives the pinned input at execution time.
    std::shared_ptr<core::contracts::IAnalyzer> implementation;
    /// Descriptor captured during registration; later implementation changes cannot claim another producer identity.
    core::contracts::AnalyzerDescriptor descriptor;
};

/// Owns analyzer registration, descriptor uniqueness, and dependency ordering.
class AnalyzerRegistry final {
public:
    /// Registers one analyzer by stable ID and rejects duplicates.
    /// @param analyzer Analyzer implementation to register with the runtime.
    /// @return Success or a diagnostic for a null analyzer, incomplete producer metadata, or duplicate stable ID.
    [[nodiscard]] core::Result<void> register_analyzer(std::shared_ptr<core::contracts::IAnalyzer> analyzer) {
        if (!analyzer)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Cannot register a null analyzer"));
        const auto descriptor = analyzer->descriptor();
        if (descriptor.stable_id.empty())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Analyzer stable ID must not be empty"));
        // Producer identity is an indivisible versioned contract; accepting only one half would make later output
        // replacement impossible to interpret safely.
        if (descriptor.producer_namespace.empty() != descriptor.producer_version.empty())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Analyzer producer namespace and semantic version must either both be set or both be empty"));
        if (descriptor.target_scope_key.size() > 4096U || descriptor.semantic_version.size() > 4096U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Analyzer semantic version or target scope key exceeds the stable identity limit"));
        // Reuse is opt-in because an incomplete read declaration or event-dependent result could hide a changed input.
        if (descriptor.reusable_read_only &&
            (descriptor.mutates_project || descriptor.execution_class != core::contracts::ExecutionClass::read_only ||
             descriptor.input_partitions.empty() || descriptor.semantic_version.empty() ||
             !descriptor.prerequisites.empty() ||
             (descriptor.scope != core::contracts::AnalysisScope::project && descriptor.target_scope_key.empty())))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Reusable analyzer work requires a versioned, prerequisite-free read-only analyzer with complete "
                "declared inputs and an exact non-project scope key"));
        std::set<std::pair<core::contracts::AnalyzerPartitionKind, std::string>> declared_partitions;
        for (const auto& partition : descriptor.input_partitions) {
            const bool known_kind = [&] {
                switch (partition.kind) {
                    case core::contracts::AnalyzerPartitionKind::project_model:
                    case core::contracts::AnalyzerPartitionKind::hypothesis_subject:
                    case core::contracts::AnalyzerPartitionKind::function_candidate_set:
                    case core::contracts::AnalyzerPartitionKind::struct_field_enumeration:
                    case core::contracts::AnalyzerPartitionKind::struct_field_query:
                    case core::contracts::AnalyzerPartitionKind::same_type_component:
                    case core::contracts::AnalyzerPartitionKind::call_target_set:
                    case core::contracts::AnalyzerPartitionKind::artifact_content:
                    case core::contracts::AnalyzerPartitionKind::decoder_configuration:
                        return true;
                }
                return false;
            }();
            if (!known_kind || partition.stable_key.empty() || partition.stable_key.size() > 4096U ||
                !declared_partitions.emplace(partition.kind, partition.stable_key).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Analyzer input declarations contain an unknown kind, empty/oversized key, or duplicate partition"));
        }
        if (analyzers_.contains(descriptor.stable_id))
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::conflict, "Analyzer stable ID is already registered"));
        analyzers_.emplace(descriptor.stable_id, Entry{std::move(analyzer), descriptor});
        return {};
    }

    /// Resolves prerequisites into deterministic priority/ID execution order.
    [[nodiscard]] core::Result<std::vector<ScheduledAnalyzer>> ordered() const {
        std::map<std::string, std::size_t> indegree;
        std::map<std::string, std::vector<std::string>> outgoing;
        for (const auto& [id, entry] : analyzers_)
            indegree[id] = 0;
        for (const auto& [id, entry] : analyzers_) {
            for (const auto& prerequisite : entry.descriptor.prerequisites) {
                if (!analyzers_.contains(prerequisite))
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "Analyzer prerequisite is not registered: " + prerequisite));
                outgoing[prerequisite].push_back(id);
                ++indegree[id];
            }
        }
        std::set<std::pair<std::int32_t, std::string>> ready;
        for (const auto& [id, degree] : indegree)
            if (degree == 0)
                ready.emplace(analyzers_.at(id).descriptor.priority, id);
        std::vector<ScheduledAnalyzer> result;
        while (!ready.empty()) {
            const auto [unused_priority, id] = *ready.begin();
            ready.erase(ready.begin());
            const auto& entry = analyzers_.at(id);
            result.push_back(ScheduledAnalyzer{entry.analyzer, entry.descriptor});
            for (const auto& dependent : outgoing[id]) {
                if (--indegree[dependent] == 0)
                    ready.emplace(analyzers_.at(dependent).descriptor.priority, dependent);
            }
        }
        if (result.size() != analyzers_.size())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::conflict, "Analyzer prerequisites contain a cycle"));
        return result;
    }

    /// Returns descriptor metadata without transferring analyzer ownership.
    /// @param stable_id Stable analyzer identifier used for registration and lookup.
    [[nodiscard]] std::optional<core::contracts::AnalyzerDescriptor> descriptor(std::string_view stable_id) const {
        const auto iterator = analyzers_.find(std::string(stable_id));
        return iterator == analyzers_.end() ? std::nullopt : std::optional{iterator->second.descriptor};
    }

private:
    /// Stores one analyzer implementation and its immutable scheduler descriptor.
    struct Entry {
        /// Analyzer implementation registered for scheduled work.
        std::shared_ptr<core::contracts::IAnalyzer> analyzer;
        /// Analyzer metadata used to select and schedule the implementation.
        core::contracts::AnalyzerDescriptor descriptor;
    };

    /// Registered analyzers indexed by their stable identifiers.
    std::map<std::string, Entry> analyzers_;
};

} // namespace recode::runtime::analysis
