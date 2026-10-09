// Module purpose: This module declares the analyzer execution service boundary. It keeps shared callers independent of
// runtime infrastructure so implementations can be composed or replaced without changing the core interface.
export module recode.core.contracts.analyzer;

import std;
import recode.core.architecture;
import recode.core.binary;
import recode.core.diagnostics;
import recode.core.events.event;
import recode.core.events.hypothesis;
import recode.core.hypothesis;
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
/// Describes whether an analyzer's output covers its declared producer scope.
enum class AnalyzerCompletionStatus : std::uint8_t {
    /// The run completed its bounded work and may replace the producer's prior complete set.
    complete,
    /// The run produced only a partial view and must not replace a complete producer set.
    partial,
    /// A resource budget stopped the run before its scope was fully analyzed.
    budget_incomplete
};

/// Names stable semantic partition classes that may participate in analyzer currentness.
enum class AnalyzerPartitionKind : std::uint8_t {
    /// A bounded slice of the canonical project model, keyed by exact query scope.
    project_model,
    /// Supported or unsupported hypotheses indexed by one stable semantic subject.
    hypothesis_subject,
    /// The complete candidate set for one resource, address space, and function entry or body.
    function_candidate_set,
    /// A complete StructField enumeration under one exact subject, scope, and call context.
    struct_field_enumeration,
    /// A complete StructField query including active supports and SameType proof routes.
    struct_field_query,
    /// SameType relations incident to one stable subject or declared component scope.
    same_type_component,
    /// Candidate call targets for one callsite under one explicit analysis scope.
    call_target_set,
    /// Exact bytes or memory metadata consumed from one stable artifact partition.
    artifact_content,
    /// Decoder language, compiled specification, and semantic configuration identity.
    decoder_configuration
};

/// Records one stable query partition and the content token observed by an analyzer.
struct AnalyzerPartitionRead {
    /// Semantic index family that owns this read dependency.
    AnalyzerPartitionKind kind{AnalyzerPartitionKind::project_model};
    /// Stable resource, scope, subject, and query-context key; it must not contain an epoch-local component ID.
    std::string stable_key;
    /// Canonical content/version token returned by the provider for this exact partition.
    std::string content_fingerprint;
    /// Whether enumeration and token production covered the entire declared partition.
    bool complete{true};
};

/// Carries exact immutable hypothesis references and typed partition dependencies declared by one analyzer result.
struct AnalyzerReadSet {
    /// Exact hypothesis identities read directly; canonical hashing sorts them by stable ID.
    std::vector<HypothesisId> hypotheses;
    /// Partition reads in arbitrary analyzer order; canonical hashing sorts them by kind and stable key.
    std::vector<AnalyzerPartitionRead> partitions;
};

/// Names one stable input partition that an analyzer requires before it can start reusable work.
struct AnalyzerPartitionSpec {
    /// Semantic index family that owns this declared dependency.
    AnalyzerPartitionKind kind{AnalyzerPartitionKind::project_model};
    /// Canonical stable key selecting the exact row, query scope, resource, or decoder configuration.
    std::string stable_key;
};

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
    /// Stable hypothesis producer namespace owned by this analyzer; empty means it emits no completed producer set.
    std::string producer_namespace;
    /// Semantic rule/build/config version used for every completed set emitted by this analyzer.
    std::string producer_version;
    /// Complete stable partitions that define this analyzer's reusable indexed input slice.
    std::vector<AnalyzerPartitionSpec> input_partitions;
    /// Version of the analyzer's deterministic semantics, required for completed read-only work reuse.
    std::string semantic_version;
    /// Stable entity or range identity appended to the coarse scope enum in work keys.
    std::string target_scope_key;
    /// Opts into reuse only when the analyzer is pure/read-only and ignores trigger payloads and undeclared inputs.
    bool reusable_read_only{};
};

/// Hashes a complete analyzer read set using stable, length-prefixed hypothesis and partition fields.
/// @param read_set Exact hypothesis identities and typed partitions consumed by the analyzer.
/// @return Versioned SHA-256 fingerprint, or a diagnostic for incomplete, duplicate, malformed, or over-budget input.
[[nodiscard]] inline Result<std::string> analyzer_read_set_fingerprint(const AnalyzerReadSet& read_set) {
    constexpr std::size_t maximum_read_items = 4096U;
    constexpr std::size_t maximum_stable_key_bytes = 4096U;
    constexpr std::size_t maximum_content_fingerprint_bytes = 256U;
    constexpr std::size_t maximum_canonical_bytes = 4U * 1024U * 1024U;

    // Kind names are explicit schema keys so enum ordering never changes persisted producer read-set identities.
    const auto kind_key = [](AnalyzerPartitionKind kind) -> std::string_view {
        switch (kind) {
            case AnalyzerPartitionKind::project_model:
                return "project-model";
            case AnalyzerPartitionKind::hypothesis_subject:
                return "hypothesis-subject";
            case AnalyzerPartitionKind::function_candidate_set:
                return "function-candidate-set";
            case AnalyzerPartitionKind::struct_field_enumeration:
                return "struct-field-enumeration";
            case AnalyzerPartitionKind::struct_field_query:
                return "struct-field-query";
            case AnalyzerPartitionKind::same_type_component:
                return "same-type-component";
            case AnalyzerPartitionKind::call_target_set:
                return "call-target-set";
            case AnalyzerPartitionKind::artifact_content:
                return "artifact-content";
            case AnalyzerPartitionKind::decoder_configuration:
                return "decoder-configuration";
        }
        return {};
    };

    if (read_set.hypotheses.empty() && read_set.partitions.empty())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Analyzer output must declare at least one exact input or partition read"));
    if (read_set.partitions.size() > maximum_read_items || read_set.hypotheses.size() > maximum_read_items ||
        read_set.partitions.size() + read_set.hypotheses.size() > maximum_read_items)
        return std::unexpected(
            Error::make(DiagnosticCode::resource_unavailable, "Analyzer input read set exceeds its item-count limit"));

    auto ordered = read_set.partitions;
    std::ranges::sort(ordered, [&](const auto& left, const auto& right) {
        const auto left_kind = kind_key(left.kind);
        const auto right_kind = kind_key(right.kind);
        return left_kind == right_kind ? left.stable_key < right.stable_key : left_kind < right_kind;
    });

    std::string canonical{"analyzer-input-readset.v1"};
    // Length prefixes keep arbitrary IDs and tokens unambiguous in the durable digest input.
    const auto append_component = [&](std::string_view value) -> bool {
        const auto length = std::to_string(value.size());
        if (canonical.size() > maximum_canonical_bytes || value.size() > maximum_canonical_bytes - canonical.size() ||
            length.size() + 1U > maximum_canonical_bytes - canonical.size() - value.size())
            return false;
        canonical += length;
        canonical.push_back(':');
        canonical.append(value);
        return true;
    };
    auto ordered_hypotheses = read_set.hypotheses;
    std::ranges::sort(ordered_hypotheses, {}, &HypothesisId::value);
    std::string_view previous_hypothesis;
    for (const auto& hypothesis_id : ordered_hypotheses) {
        const auto& id = hypothesis_id.value();
        if (id.empty() || id.size() > maximum_content_fingerprint_bytes)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Analyzer read set contains an invalid exact hypothesis identity"));
        if (id == previous_hypothesis)
            return std::unexpected(Error::make(DiagnosticCode::conflict,
                                               "Analyzer read set contains a duplicate exact hypothesis identity"));
        previous_hypothesis = id;
        if (!append_component("hypothesis-id") || !append_component(id))
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Analyzer input read set exceeds its canonical byte limit"));
    }
    std::string_view previous_kind;
    std::string_view previous_key;
    for (const auto& partition : ordered) {
        const auto kind = kind_key(partition.kind);
        if (kind.empty() || partition.stable_key.empty() || partition.content_fingerprint.empty() ||
            partition.stable_key.size() > maximum_stable_key_bytes ||
            partition.content_fingerprint.size() > maximum_content_fingerprint_bytes)
            return std::unexpected(Error::make(
                DiagnosticCode::invalid_argument,
                "Analyzer input partition has an unknown kind, empty identity/token, or excessive field length"));
        if (!partition.complete)
            return std::unexpected(
                Error::make(DiagnosticCode::resource_unavailable,
                            "Analyzer input read set contains a partition without complete enumeration"));
        if (kind == previous_kind && partition.stable_key == previous_key)
            return std::unexpected(
                Error::make(DiagnosticCode::conflict, "Analyzer input read set contains a duplicate partition key"));
        previous_kind = kind;
        previous_key = partition.stable_key;
        if (!append_component(kind) || !append_component(partition.stable_key) ||
            !append_component(partition.content_fingerprint))
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Analyzer input read set exceeds its canonical byte limit"));
    }
    return "analyzer-readset-sha256-v1-" + hypothesis_digest_hex(canonical);
}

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

/// Owns one analyzer's fingerprinted input partition and any bounded project-model rows materialized for it.
struct AnalyzerInputPartition {
    /// Complete partition identity and content token captured before analyzer dispatch.
    AnalyzerPartitionRead read;
    /// Owned pages for a whole project-model collection; empty for non-enumeration partition families.
    std::vector<ProjectModelEnumerationPage> project_model_enumeration_pages;
};

/// Carries one analyzer's pinned providers, dirty events, scope, and exact materialized input dependencies.
struct AnalyzerInput {
    /// Owning copy of the immutable snapshot and the provider handles it pins for this analyzer.
    AnalysisSnapshot snapshot;
    /// Shared owned event batch that explains why this analyzer was scheduled without duplicating full history.
    std::shared_ptr<const events::EventBatch> events;
    /// Descriptor scope assigned to this unit of work.
    AnalysisScope scope{AnalysisScope::project};
    /// Stable entity/range scope key copied from the descriptor, empty for project-wide work.
    std::string target_scope_key;
    /// Complete per-analyzer partition values materialized before the implementation is invoked.
    std::vector<AnalyzerInputPartition> partitions;
    /// Deterministic WorkKey derived from analyzer semantics, exact scope, and declared read partitions.
    std::string work_key;

    /// Finds the row count of a declared project-model collection in its validated owned pages.
    /// @param kind Collection family requested by the analyzer.
    /// @return Exact stable collection total when that input was declared, otherwise no value.
    [[nodiscard]] std::optional<std::size_t>
    project_model_collection_count(ProjectModelEnumerationKind kind) const {
        for (const auto& partition : partitions) {
            if (partition.read.kind != AnalyzerPartitionKind::project_model)
                continue;
            const auto enumeration = decode_project_model_enumeration_key(partition.read.stable_key);
            if (!enumeration || enumeration->kind != kind || partition.project_model_enumeration_pages.empty())
                continue;
            return partition.project_model_enumeration_pages.front().total_count;
        }
        return std::nullopt;
    }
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

/// Carries ordinary commands and immutable hypothesis proposals back to the runtime commit lane.
struct AnalyzerResult {
    /// Project revision captured for consistent read-only work.
    Revision read_revision;
    /// Typed mutation proposals produced by the analysis run.
    std::vector<MutationCommand> commands;
    /// Warnings and errors produced by this operation.
    std::vector<Diagnostic> diagnostics;
    /// Project entities changed by the proposed mutations.
    std::vector<EntityId> affected_entities;
    /// Typed immutable records, derivations, activations, withdrawals, and completed producer output sets.
    std::vector<events::HypothesisEvent> hypothesis_events;
    /// Exact identities and typed partitions consumed by this run; completed producer sets require a partition.
    AnalyzerReadSet input_read_set;
    /// Whether this result covers the declared output scope; only complete output may replace a producer set.
    AnalyzerCompletionStatus completion_status{AnalyzerCompletionStatus::complete};
};

/// Implements one analyzer's business behavior without owning scheduler state.
class IAnalyzer {
public:
    /// Releases an analyzer through its contract.
    virtual ~IAnalyzer() = default;

    /// Returns immutable scheduler metadata.
    [[nodiscard]] virtual AnalyzerDescriptor descriptor() const = 0;

    /// Performs read-only work and returns ordinary and typed hypothesis proposals for commit-lane validation.
    /// @param snapshot Immutable project snapshot at the revision being analyzed.
    /// @param event_batch Committed events used to determine which analyzers are triggered.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    [[nodiscard]] virtual Task<Result<AnalyzerResult>>
    analyze(const AnalysisSnapshot& snapshot, events::EventBatch event_batch, OperationContext context) = 0;

    /// Adapts the owned per-analyzer input contract to implementations that still use the original snapshot API.
    /// @param input Snapshot, dirty events, scope, and declared partition slice materialized for this analyzer.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    /// @return Analyzer task; the adapter preserves the legacy implementation's lifetime and result contract.
    [[nodiscard]] virtual Task<Result<AnalyzerResult>> analyze(const AnalyzerInput& input, OperationContext context) {
        return analyze(input.snapshot, input.events ? *input.events : events::EventBatch{}, std::move(context));
    }
};

} // namespace recode::core::contracts
