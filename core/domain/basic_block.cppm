// Module purpose: This module defines basic-block ranges and control-flow membership within analyzed functions. Keeping
// this vocabulary in core lets services and persistence exchange the same meaning without coupling values to project
// lifecycle or native implementations.
export module recode.core.basic_block;

import std;
import recode.core.address_range;
import recode.core.identifiers;

export namespace recode::core {

/// Classifies the role of a basic block in a control-flow graph.
enum class BasicBlockKind : std::uint8_t { normal, entry, exit, thunk, external, unknown };

/// Stores one immutable basic/simple block view.
struct BasicBlock {
    /// Stable identity of the project entity.
    EntityId id;
    /// Address ranges covered by the instructions in this block.
    AddressRangeSet ranges;
    /// Optional transient instruction membership cache; durable ownership comes from `ranges`.
    std::vector<std::uint64_t> instruction_starts;
    /// Block identities reached by outgoing control-flow edges.
    std::vector<EntityId> successors;
    /// Block identities with incoming control-flow edges to this block.
    std::vector<EntityId> predecessors;
    /// Kind discriminator for the represented value.
    BasicBlockKind kind{BasicBlockKind::normal};
};

} // namespace recode::core
