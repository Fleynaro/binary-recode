// Module purpose: This module defines typed relationships between addresses, symbols, and code or data. Keeping this
// vocabulary in core lets services and persistence exchange the same meaning without coupling values to project
// lifecycle or native implementations.
export module recode.core.reference;

import std;
import recode.core.address;
import recode.core.flow;
import recode.core.identifiers;

export namespace recode::core {

/// Classifies the semantic relationship represented by a reference.
enum class ReferenceKind : std::uint8_t {
    fallthrough,
    conditional_jump,
    unconditional_jump,
    conditional_call,
    unconditional_call,
    computed_jump,
    computed_call,
    data,
    scalar,
    stack,
    external,
    /// Ghidra parameter-storage relation that ties a propagated argument value to a call site.
    parameter,
};

/// Records the direction of a memory access when an analyzer can establish it.
enum class ReferenceAccess : std::uint8_t {
    /// Access direction was not retained by the producer.
    unspecified,
    /// The source reads from the target location.
    read,
    /// The source writes to the target location.
    write,
    /// The source both reads from and writes to the target location.
    read_write,
};

/// Stores one stable source-target relation and its provenance.
struct Reference {
    /// Stable identity of the project entity.
    EntityId id;
    /// Address from which this reference originates.
    Address source;
    /// Target address or value affected by this operation.
    std::optional<Address> target;
    /// Project entity selected by the mutation.
    std::optional<EntityId> target_entity;
    /// Zero-based position of the operand in the instruction.
    std::optional<std::uint32_t> operand_index;
    /// Kind discriminator for the represented value.
    ReferenceKind kind{ReferenceKind::data};
    /// Whether this is the primary reference for the source instruction.
    bool primary{};
    /// Whether the reference points to its source address.
    bool source_reference{};
    /// Control-flow override applied to the instruction.
    std::optional<FlowOverride> flow_override;
    /// Offset of the value relative to the stack frame.
    std::optional<std::int64_t> stack_offset;
    /// Whether the target lies outside the loaded program image.
    bool external{};
    /// Whether the target is an entry point.
    bool entry_point{};
    /// Source addresses and operations that explain how this value was derived.
    std::string provenance;
    /// Memory access direction retained when this relation represents a data access.
    ReferenceAccess access{ReferenceAccess::unspecified};
};

} // namespace recode::core
