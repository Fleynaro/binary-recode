// Module purpose: This module defines strongly typed identities that prevent unrelated IDs from being interchanged.
// Keeping this vocabulary in core lets services and persistence exchange the same meaning without coupling values to
// project lifecycle or native implementations.
export module recode.core.identifiers;

import std;

export namespace recode::core {

/// Stores a stable identifier without allowing callers to confuse it with an unrelated string.
/// The project uses canonical textual identifiers in the MVP so event codecs remain portable.
template <class Tag> class StrongIdentifier final {
public:
    /// Constructs an empty identifier for optional/uninitialized values.
    StrongIdentifier() = default;

    /// Constructs an identifier from its canonical textual representation.
    /// @param value Canonical textual representation to store in this identifier.
    explicit StrongIdentifier(std::string value) : value_(std::move(value)) {}

    /// Returns the canonical identifier text.
    [[nodiscard]] const std::string& value() const noexcept {
        return value_;
    }

    /// Reports whether this identifier has a usable value.
    [[nodiscard]] bool empty() const noexcept {
        return value_.empty();
    }

    /// Provides boolean validity checks without implicit string conversion.
    explicit operator bool() const noexcept {
        return !empty();
    }

    /// Compares identifiers by their canonical representation.
    friend auto operator<=>(const StrongIdentifier&, const StrongIdentifier&) = default;

private:
    /// Canonical serialized identifier carried by this strongly typed wrapper.
    std::string value_;
};

/// Tags the identifier of a project session.
struct ProjectIdTag;
/// Tags the identifier of an input artifact.
struct ArtifactIdTag;
/// Tags the identifier of a projected entity.
struct EntityIdTag;
/// Tags the identifier of a command request.
struct CommandIdTag;
/// Tags the identifier of a persisted event.
struct EventIdTag;
/// Tags a request/response correlation.
struct CorrelationIdTag;
/// Tags the event or command that caused a new event.
struct CausationIdTag;
/// Tags one automatic analysis run.
struct AnalysisRunIdTag;
/// Tags one user-visible logical operation independently of its distributed trace.
struct OperationIdTag;
/// Tags the identity of one immutable semantic hypothesis.
struct HypothesisIdTag;
/// Tags the identity of one sufficient derivation recipe for a hypothesis.
struct DerivationIdTag;
/// Tags one immutable activation assertion for a derivation recipe.
struct SupportActivationIdTag;
/// Tags one content-addressed immutable Boolean condition expression.
struct ConditionExpressionIdTag;
/// Tags one stable analysis context used to qualify a path guard.
struct ConditionContextRefTag;
/// Tags a stable subject anchor that names the question answered by hypotheses.
struct SubjectRefTag;
/// Tags the analysis or history scope in which a hypothesis applies.
struct ScopeRefTag;

/// Stable project identifier.
using ProjectId = StrongIdentifier<ProjectIdTag>;
/// Stable artifact identifier.
using ArtifactId = StrongIdentifier<ArtifactIdTag>;
/// Stable projected entity identifier.
using EntityId = StrongIdentifier<EntityIdTag>;
/// Stable command identifier.
using CommandId = StrongIdentifier<CommandIdTag>;
/// Stable event identifier.
using EventId = StrongIdentifier<EventIdTag>;
/// Stable correlation identifier.
using CorrelationId = StrongIdentifier<CorrelationIdTag>;
/// Stable causation identifier.
using CausationId = StrongIdentifier<CausationIdTag>;
/// Stable analysis-run identifier.
using AnalysisRunId = StrongIdentifier<AnalysisRunIdTag>;
/// Stable identifier for one logical user operation across frontend, backend, and queued work.
using OperationId = StrongIdentifier<OperationIdTag>;
/// Stable identity of one immutable semantic proposition.
using HypothesisId = StrongIdentifier<HypothesisIdTag>;
/// Stable identity of one immutable sufficient derivation recipe.
using DerivationId = StrongIdentifier<DerivationIdTag>;
/// Stable identity of one activation assertion for a derivation recipe.
using SupportActivationId = StrongIdentifier<SupportActivationIdTag>;
/// Stable identity of one immutable expression node in a Boolean condition DAG.
using ConditionExpressionId = StrongIdentifier<ConditionExpressionIdTag>;
/// Stable identity of one call or analysis context qualifying a guard summary.
using ConditionContextRef = StrongIdentifier<ConditionContextRefTag>;
/// Stable identity of a durable subject anchor.
using SubjectRef = StrongIdentifier<SubjectRefTag>;
/// Stable identity of an applicability/history scope.
using ScopeRef = StrongIdentifier<ScopeRefTag>;

/// Names one SSA value inside one exact immutable DFG hypothesis.
/// A graph-local value number is never meaningful without its owning graph identity.
struct NodeRef final {
    /// Exact DFG hypothesis whose immutable payload defines the local node number.
    HypothesisId data_flow_id;
    /// Function-local SSA value identity; valid only within `data_flow_id`.
    std::uint32_t value_id{};

    /// Compares both graph ownership and local value identity.
    friend auto operator<=>(const NodeRef&, const NodeRef&) = default;
};

/// Represents a monotonically increasing position in one project's event log.
struct Revision {
    /// Monotonic project revision number represented by this value.
    std::uint64_t value{};

    /// Compares revisions by their log position.
    friend auto operator<=>(const Revision&, const Revision&) = default;
};

/// Creates a deterministic identifier suitable for project-local generated entities.
/// @param prefix Identifier prefix used to generate the strong ID.
/// @param ordinal Stable ordinal used to construct the generated identifier.
[[nodiscard]] inline std::string make_identifier(std::string_view prefix, std::uint64_t ordinal) {
    return std::string(prefix) + "-" + std::to_string(ordinal);
}

} // namespace recode::core

export namespace std {

/// Hashes strong identifiers using their canonical string representation.
template <class Tag> struct hash<recode::core::StrongIdentifier<Tag>> {
    /// Returns a hash value for the supplied strongly typed identifier.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] std::size_t operator()(const recode::core::StrongIdentifier<Tag>& id) const noexcept {
        return std::hash<std::string>{}(id.value());
    }
};

} // namespace std
