// Module purpose: This module defines canonical facts produced by binary analysis and later committed to project state,
// giving analyzers a stable proposal vocabulary.
export module recode.core.analysis_fact;

import std;
import recode.core.address;
import recode.core.identifiers;
import recode.core.storage_location;

export namespace recode::core {

/// Carries provenance and confidence shared by derived analysis facts.
struct AnalysisEvidence {
    /// Service identity recorded as the producer of the mutation.
    std::string source_service;
    /// Confidence assigned to this analysis evidence.
    double confidence{};
    /// Project revision associated with this snapshot.
    Revision revision;
    /// Project entities cited as supporting evidence for this analysis result.
    std::vector<EntityId> evidence_entities;
    /// Human-readable explanation supporting this analysis evidence.
    std::string explanation;
};

/// Records a constant propagated from one instruction/storage location.
struct ConstantFact {
    /// Stable identity of the project entity.
    EntityId id;
    /// Address of the instruction that produced or uses this constant.
    Address instruction;
    /// Address or storage location represented by this value.
    StorageLocation location;
    /// Numeric constant value recorded by this analysis fact.
    std::uint64_t value{};
    /// Analysis evidence that supports the associated fact or conclusion.
    AnalysisEvidence evidence;
};

/// Represents one structured Function ID match fact.
struct FunctionIdMatch {
    /// Stable identity of the project entity.
    EntityId id;
    /// Function identity or snapshot to which this value applies.
    EntityId function;
    /// Library identity that provides the associated function metadata.
    std::string library;
    /// Name used to identify, display, or resolve this value.
    std::string name;
    /// Score recorded for this function ID match.
    double score{};
    /// Analysis evidence that supports the associated fact or conclusion.
    AnalysisEvidence evidence;
};

/// Represents a recovered switch/jump-table fact.
struct SwitchFact {
    /// Stable identity of the project entity.
    EntityId id;
    /// Address of the branch instruction that selects a switch target.
    Address branch;
    /// Addresses selected by the recovered switch branch.
    std::vector<Address> targets;
    /// Analysis evidence that supports the associated fact or conclusion.
    AnalysisEvidence evidence;
};

/// Represents a recovered stack variable fact.
struct StackVariable {
    /// Stable identity of the project entity.
    EntityId id;
    /// Function identity or snapshot to which this value applies.
    EntityId function;
    /// Byte offset within the associated address space or buffer.
    std::int64_t offset{};
    /// Size of the represented object in bytes.
    std::uint32_t size{};
    /// Name used to identify, display, or resolve this value.
    std::string name;
    /// Analysis evidence that supports the associated fact or conclusion.
    AnalysisEvidence evidence;
};

} // namespace recode::core
