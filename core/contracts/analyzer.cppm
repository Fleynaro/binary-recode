// Module purpose: This module declares the analyzer execution service boundary. It keeps shared callers independent of
// runtime infrastructure so implementations can be composed or replaced without changing the core interface.
export module recode.core.contracts.analyzer;

import std;
import recode.core.architecture;
import recode.core.binary;
import recode.core.diagnostics;
import recode.core.events.event;
import recode.core.identifiers;
import recode.core.contracts.memory_provider;
import recode.core.contracts.operation;
import recode.core.contracts.pcode_decoder;
import recode.core.contracts.project_query;

export namespace recode::core::contracts {

/// Names event kinds that can dirty an analyzer.
using EventTriggerSet = std::set<std::string>;

/// Limits an analyzer to one entity, range, or complete project scope.
enum class AnalysisScope : std::uint8_t { entity, range, project };
/// Describes whether a run is repeatable or one-time.
enum class RunPolicy : std::uint8_t { incremental, one_time, repeatable };
/// Selects whether mutations are serialized by the project lane.
enum class ExecutionClass : std::uint8_t { serial_mutating, read_only };

/// Describes registration, ordering, and dependency semantics for one analyzer.
struct AnalyzerDescriptor {
    /// Stable identifier used to distinguish this value from other registered values.
    std::string stable_id;
    /// Human-readable name shown for this value.
    std::string display_name;
    /// Ordering value used to schedule this analyzer relative to peers.
    std::int32_t priority{};
    /// Event kinds that cause this analyzer to be scheduled.
    EventTriggerSet triggers;
    /// Analyzer identifiers that must run before this analyzer.
    std::vector<std::string> prerequisites;
    /// Execution mode preferred by this analyzer.
    ExecutionMode preferred_mode{ExecutionMode::queued};
    /// Analysis or project scope covered by this value.
    AnalysisScope scope{AnalysisScope::project};
    /// Policy controlling when or how the operation runs.
    RunPolicy policy{RunPolicy::incremental};
    /// Resource class used to schedule this analyzer.
    ExecutionClass execution_class{ExecutionClass::serial_mutating};
    /// Whether this analyzer descriptor supports removals.
    bool supports_removals{};
    /// Whether this analyzer may change project state.
    bool mutates_project{true};
};

/// Owns the read-only providers captured at one project revision.
struct AnalysisSnapshot {
    /// Project identity that scopes this value or operation.
    ProjectId project;
    /// Project revision associated with this snapshot.
    Revision revision;
    /// Analysis or project scope covered by this value.
    AnalysisScope scope{AnalysisScope::project};
    /// Resource set captured for the project operation.
    ResourceSetIdentity resources;
    /// Processor architecture description used by this analyzer.
    std::shared_ptr<const ArchitectureDescription> architecture;
    /// Read-only project query used to inspect the current model.
    std::shared_ptr<const IProjectQuery> query;
    /// Read-only provider used to access program memory.
    std::shared_ptr<const IMemoryProvider> memory;
    /// P-code decoder used to interpret instruction bytes.
    std::shared_ptr<const IPCodeDecoder> decoder;
};

/// Describes one mutation proposed after read-only analysis.
struct MutationCommand {
    /// Stable event kind associated with the mutation.
    std::string event_type;
    /// Kind of aggregate whose state the event changes.
    std::string aggregate_kind;
    /// Identity of the aggregate whose state the event changes.
    std::string aggregate_id;
    /// Service identity recorded as the producer of the mutation.
    std::string source_service;
    /// Serialized event data needed to rebuild projected state.
    std::string payload;
};

/// Carries commands and diagnostics back to the runtime commit lane.
struct AnalyzerResult {
    /// Project revision captured for consistent read-only work.
    Revision read_revision;
    /// Typed mutation proposals produced by the analysis run.
    std::vector<MutationCommand> commands;
    /// Warnings and errors produced by this operation.
    std::vector<Diagnostic> diagnostics;
    /// Project entities changed by the proposed mutations.
    std::vector<EntityId> affected_entities;
};

/// Implements one analyzer's business behavior without owning scheduler state.
class IAnalyzer {
public:
    /// Releases an analyzer through its contract.
    virtual ~IAnalyzer() = default;

    /// Returns immutable scheduler metadata.
    [[nodiscard]] virtual AnalyzerDescriptor descriptor() const = 0;

    /// Performs read-only work and returns typed mutation proposals.
    /// @param snapshot Immutable project snapshot at the revision being analyzed.
    /// @param event_batch Committed events used to determine which analyzers are triggered.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    [[nodiscard]] virtual Task<Result<AnalyzerResult>>
    analyze(const AnalysisSnapshot& snapshot, events::EventBatch event_batch, OperationContext context) = 0;
};

} // namespace recode::core::contracts
