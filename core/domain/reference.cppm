// Module purpose: This module defines the durable vocabulary and query result used by address references across the
// project model. It separates relationship kind, origin, and target location so event producers, projections, and UI
// consumers can preserve meaning without depending on a specific analyzer or presentation layer.
export module recode.core.reference;

import std;
import recode.core.address;
import recode.core.flow;
import recode.core.identifiers;

export namespace recode::core {

/// Classifies the semantic relationship represented by one directed reference row.
enum class ReferenceKind : std::uint8_t {
    /// Sequential instruction successor materialized for control-flow navigation.
    fallthrough,
    /// Explicit branch target reached only when the instruction condition is true.
    conditional_jump,
    /// Explicit branch target reached without a condition check.
    unconditional_jump,
    /// Explicit call target reached only when the instruction condition is true.
    conditional_call,
    /// Explicit direct call target.
    unconditional_call,
    /// Resolved destination of a computed or indirect branch.
    computed_jump,
    /// Resolved destination of a computed or indirect call.
    computed_call,
    /// Address or entity relation without a stronger access classification.
    data,
    /// Scalar operand relation whose value is not asserted to be a memory address.
    scalar,
    /// Relation to a stack-frame location.
    stack,
    /// Relation to a symbol or address outside the loaded image.
    external,
    /// A resolved memory read.
    read,
    /// A resolved memory write.
    write,
    /// A resolved memory access that both reads and writes.
    read_write,
    /// An indirect read whose full target expression may not be statically known.
    read_indirect,
    /// An indirect write whose full target expression may not be statically known.
    write_indirect,
    /// An indirect read/write access whose full target expression may not be statically known.
    read_write_indirect,
    /// A relation associated with a parameter-like operand or variable use.
    parameter,
    /// A pointer-storage location used as the intermediate target of a computed transfer.
    indirection,
    /// A reference that overrides a call instruction's interpreted destination.
    call_override_unconditional,
    /// A reference that overrides a branch instruction's interpreted destination.
    jump_override_unconditional,
    /// A processor-specific operation reinterpreted as a call through a reference override.
    callother_override_call,
    /// A processor-specific operation reinterpreted as a branch through a reference override.
    callother_override_jump,
    /// A semantic thunk relation exposed by function metadata.
    thunk,
    /// A reference to an external-program location.
    external_reference,
    /// A resolved destination of a conditional computed branch.
    conditional_computed_jump,
    /// A resolved destination of a conditional computed call.
    conditional_computed_call,
    /// A pointer-data location used indirectly to reach another data location.
    data_indirect,
};

/// Identifies how a reference entered the project model, independently from its semantic kind.
enum class ReferenceOrigin : std::uint8_t {
    /// Default relationship inferred while decoding or materializing canonical model rows.
    default_origin,
    /// Relationship produced by an automated analysis pass.
    analysis,
    /// Relationship imported from external program metadata.
    imported,
    /// Relationship explicitly authored by a user or project command.
    user_defined,
    /// Relationship suggested by an AI-assisted producer.
    ai,
};

/// Describes the address-space interpretation or specialized target representation of a reference.
enum class ReferenceLocationKind : std::uint8_t {
    /// Ordinary addressable program memory or another named address space.
    memory,
    /// Memory address interpreted as a base plus a signed offset.
    offset_memory,
    /// Memory address interpreted with a scaled or shifted operand encoding.
    shifted_memory,
    /// Stack-frame location described by a signed stack offset.
    stack,
    /// Register-space location described by a stable register name.
    register_location,
    /// External symbol or library location, possibly without an in-image address.
    external,
    /// Ghidra parameter-storage relation that ties a propagated argument value to a call site.
    parameter,
};

/// Records the direction of a memory access when a producer can establish it.
enum class ReferenceAccess : std::uint8_t {
    /// The producer did not retain an access direction.
    unspecified,
    /// The source reads from the target location.
    read,
    /// The source writes to the target location.
    write,
    /// The source both reads from and writes to the target location.
    read_write,
};

/// Stores one stable source-target relation and its complete typed provenance.
struct Reference {
    /// Stable identity of this project entity; analyzer identities include the complete semantic row.
    EntityId id;
    /// Address from which this reference originates.
    Address source;
    /// Concrete target address when the relation has a resolved address-space destination.
    std::optional<Address> target;
    /// Stable project entity for targets represented by symbols or non-addressable values.
    std::optional<EntityId> target_entity;
    /// Zero-based operand position, or a negative sentinel encoded by a future explicit association field.
    std::optional<std::uint32_t> operand_index;
    /// Semantic relationship used for flow filtering, XREF labels, and analysis queries.
    ReferenceKind kind{ReferenceKind::data};
    /// Producer class kept separate from provenance text and semantic relationship kind.
    ReferenceOrigin origin{ReferenceOrigin::analysis};
    /// Address-space interpretation of the optional target and its associated metadata.
    ReferenceLocationKind location_kind{ReferenceLocationKind::memory};
    /// Whether this is the preferred reference for its source operand.
    bool primary{};
    /// Whether the relation points back to the source address itself.
    bool source_reference{};
    /// Control-flow override applied to the source instruction, when present.
    std::optional<FlowOverride> flow_override;
    /// Signed offset of the target relative to a stack frame or base-address interpretation.
    std::optional<std::int64_t> offset;
    /// Encoded shift amount associated with a shifted memory reference.
    std::optional<std::uint32_t> shift;
    /// Signed stack-frame offset retained for stack-specific queries.
    std::optional<std::int64_t> stack_offset;
    /// Register or external location name when the target is not represented by an ordinary address alone.
    std::string location_name;
    /// Whether the target lies outside the loaded program image.
    bool external{};
    /// Whether the target denotes a program entry point.
    bool entry_point{};
    /// Source addresses and operations that explain how this value was derived.
    std::string provenance;
    /// Memory access direction retained when this relation represents a data access.
    ReferenceAccess access{ReferenceAccess::unspecified};
};

/// Holds one bounded ordered page from a source or destination reference index.
struct ReferencePage final {
    /// Zero-based position of the first returned row in the complete indexed result.
    std::size_t offset{};
    /// Exact active-reference count, or a lower bound when the bounded preview found more rows than it returns.
    std::size_t total_count{};
    /// References returned in deterministic projection insertion order.
    std::vector<Reference> references;
    /// Whether total_count is exact. Listing previews can leave this false for high-fan-in addresses.
    bool total_count_is_exact{true};
};

/// Stable keyset cursor for scanning references whose source lies in an address range.
struct ReferenceRangeCursor final {
    /// Source address of the last row returned by the preceding page.
    Address source;
    /// Projection event sequence of the last row returned.
    std::uint64_t order_sequence{};
    /// Payload-row order within the projection event.
    std::uint64_t order_index{};
    /// Stable row identity used as the final tie breaker.
    EntityId entity_id;
};

/// One bounded forward page from an address-range reference scan.
struct ReferenceRangePage final {
    /// Returned reference rows in source address and event order.
    std::vector<Reference> references;
    /// Cursor for the next indexed page, absent when this page reaches the end.
    std::optional<ReferenceRangeCursor> next_cursor;
};

/// Resolves legacy data-plus-access rows to their precise Ghidra-compatible data reference kind.
/// @param reference Complete reference carrying both kind and optional access-direction evidence.
/// @return Read, write, or read/write for generic data rows with access evidence; otherwise the stored kind.
[[nodiscard]] constexpr ReferenceKind effective_reference_kind(const Reference& reference) noexcept {
    if (reference.kind != ReferenceKind::data)
        return reference.kind;
    switch (reference.access) {
        case ReferenceAccess::read: return ReferenceKind::read;
        case ReferenceAccess::write: return ReferenceKind::write;
        case ReferenceAccess::read_write: return ReferenceKind::read_write;
        case ReferenceAccess::unspecified: return ReferenceKind::data;
    }
    return ReferenceKind::data;
}

/// Returns the version-independent stable wire and persistence name for a reference kind.
/// @param kind Semantic relation to encode.
/// @return Canonical lower-snake-case token retained by event payloads and derived identities.
[[nodiscard]] constexpr std::string_view reference_kind_name(ReferenceKind kind) noexcept {
    switch (kind) {
        case ReferenceKind::fallthrough: return "fallthrough";
        case ReferenceKind::conditional_jump: return "conditional_jump";
        case ReferenceKind::unconditional_jump: return "unconditional_jump";
        case ReferenceKind::conditional_call: return "conditional_call";
        case ReferenceKind::unconditional_call: return "unconditional_call";
        case ReferenceKind::computed_jump: return "computed_jump";
        case ReferenceKind::computed_call: return "computed_call";
        case ReferenceKind::data: return "data";
        case ReferenceKind::scalar: return "scalar";
        case ReferenceKind::stack: return "stack";
        case ReferenceKind::external: return "external";
        case ReferenceKind::read: return "read";
        case ReferenceKind::write: return "write";
        case ReferenceKind::read_write: return "read_write";
        case ReferenceKind::read_indirect: return "read_indirect";
        case ReferenceKind::write_indirect: return "write_indirect";
        case ReferenceKind::read_write_indirect: return "read_write_indirect";
        case ReferenceKind::parameter: return "parameter";
        case ReferenceKind::indirection: return "indirection";
        case ReferenceKind::call_override_unconditional: return "call_override_unconditional";
        case ReferenceKind::jump_override_unconditional: return "jump_override_unconditional";
        case ReferenceKind::callother_override_call: return "callother_override_call";
        case ReferenceKind::callother_override_jump: return "callother_override_jump";
        case ReferenceKind::thunk: return "thunk";
        case ReferenceKind::external_reference: return "external_reference";
        case ReferenceKind::conditional_computed_jump: return "conditional_computed_jump";
        case ReferenceKind::conditional_computed_call: return "conditional_computed_call";
        case ReferenceKind::data_indirect: return "data_indirect";
    }
    return "unknown";
}

/// Returns the stable text token for a reference origin.
/// @param origin Producer class to encode in an event or persistent projection.
/// @return Canonical lower-snake-case origin token.
[[nodiscard]] constexpr std::string_view reference_origin_name(ReferenceOrigin origin) noexcept {
    switch (origin) {
        case ReferenceOrigin::default_origin: return "default";
        case ReferenceOrigin::analysis: return "analysis";
        case ReferenceOrigin::imported: return "imported";
        case ReferenceOrigin::user_defined: return "user_defined";
        case ReferenceOrigin::ai: return "ai";
    }
    return "unknown";
}

/// Returns the stable text token for a reference location representation.
/// @param location Address-space or specialized target representation to encode.
/// @return Canonical lower-snake-case location token.
[[nodiscard]] constexpr std::string_view reference_location_kind_name(ReferenceLocationKind location) noexcept {
    switch (location) {
        case ReferenceLocationKind::memory: return "memory";
        case ReferenceLocationKind::offset_memory: return "offset_memory";
        case ReferenceLocationKind::shifted_memory: return "shifted_memory";
        case ReferenceLocationKind::stack: return "stack";
        case ReferenceLocationKind::register_location: return "register";
        case ReferenceLocationKind::external: return "external";
    }
    return "unknown";
}

/// Returns the stable text token for a memory access direction.
/// @param access Access property to encode in an event or wire value.
/// @return Canonical lower-snake-case access token.
[[nodiscard]] constexpr std::string_view reference_access_name(ReferenceAccess access) noexcept {
    switch (access) {
        case ReferenceAccess::unspecified: return "unspecified";
        case ReferenceAccess::read: return "read";
        case ReferenceAccess::write: return "write";
        case ReferenceAccess::read_write: return "read_write";
    }
    return "unknown";
}

/// Reports whether a semantic kind describes a control-flow relation.
/// @param kind Typed relation to classify.
/// @return True for jumps, calls, fallthroughs, indirections, and flow overrides.
[[nodiscard]] constexpr bool is_flow_reference(ReferenceKind kind) noexcept {
    switch (kind) {
        case ReferenceKind::fallthrough:
        case ReferenceKind::conditional_jump:
        case ReferenceKind::unconditional_jump:
        case ReferenceKind::conditional_call:
        case ReferenceKind::unconditional_call:
        case ReferenceKind::computed_jump:
        case ReferenceKind::computed_call:
        case ReferenceKind::indirection:
        case ReferenceKind::call_override_unconditional:
        case ReferenceKind::jump_override_unconditional:
        case ReferenceKind::callother_override_call:
        case ReferenceKind::callother_override_jump:
        case ReferenceKind::thunk:
        case ReferenceKind::conditional_computed_jump:
        case ReferenceKind::conditional_computed_call:
            return true;
        case ReferenceKind::data:
        case ReferenceKind::scalar:
        case ReferenceKind::stack:
        case ReferenceKind::external:
        case ReferenceKind::read:
        case ReferenceKind::write:
        case ReferenceKind::read_write:
        case ReferenceKind::read_indirect:
        case ReferenceKind::write_indirect:
        case ReferenceKind::read_write_indirect:
        case ReferenceKind::parameter:
        case ReferenceKind::external_reference:
        case ReferenceKind::data_indirect:
            return false;
    }
    return false;
}

/// Reports whether a semantic kind represents a branch destination suitable for Listing arrows.
/// @param kind Typed relation to classify.
/// @return True for direct, conditional, computed, and overridden jumps.
[[nodiscard]] constexpr bool is_jump_reference(ReferenceKind kind) noexcept {
    switch (kind) {
        case ReferenceKind::conditional_jump:
        case ReferenceKind::unconditional_jump:
        case ReferenceKind::computed_jump:
        case ReferenceKind::jump_override_unconditional:
        case ReferenceKind::callother_override_jump:
        case ReferenceKind::conditional_computed_jump:
            return true;
        case ReferenceKind::fallthrough:
        case ReferenceKind::conditional_call:
        case ReferenceKind::unconditional_call:
        case ReferenceKind::computed_call:
        case ReferenceKind::data:
        case ReferenceKind::scalar:
        case ReferenceKind::stack:
        case ReferenceKind::external:
        case ReferenceKind::read:
        case ReferenceKind::write:
        case ReferenceKind::read_write:
        case ReferenceKind::read_indirect:
        case ReferenceKind::write_indirect:
        case ReferenceKind::read_write_indirect:
        case ReferenceKind::parameter:
        case ReferenceKind::indirection:
        case ReferenceKind::call_override_unconditional:
        case ReferenceKind::callother_override_call:
        case ReferenceKind::thunk:
        case ReferenceKind::external_reference:
        case ReferenceKind::conditional_computed_call:
        case ReferenceKind::data_indirect:
            return false;
    }
    return false;
}

/// Reports whether a semantic kind represents a call destination.
/// @param kind Typed relation to classify.
/// @return True for direct, conditional, computed, and overridden calls.
[[nodiscard]] constexpr bool is_call_reference(ReferenceKind kind) noexcept {
    switch (kind) {
        case ReferenceKind::conditional_call:
        case ReferenceKind::unconditional_call:
        case ReferenceKind::computed_call:
        case ReferenceKind::call_override_unconditional:
        case ReferenceKind::callother_override_call:
        case ReferenceKind::conditional_computed_call:
            return true;
        case ReferenceKind::fallthrough:
        case ReferenceKind::conditional_jump:
        case ReferenceKind::unconditional_jump:
        case ReferenceKind::computed_jump:
        case ReferenceKind::data:
        case ReferenceKind::scalar:
        case ReferenceKind::stack:
        case ReferenceKind::external:
        case ReferenceKind::read:
        case ReferenceKind::write:
        case ReferenceKind::read_write:
        case ReferenceKind::read_indirect:
        case ReferenceKind::write_indirect:
        case ReferenceKind::read_write_indirect:
        case ReferenceKind::parameter:
        case ReferenceKind::indirection:
        case ReferenceKind::jump_override_unconditional:
        case ReferenceKind::thunk:
        case ReferenceKind::external_reference:
        case ReferenceKind::conditional_computed_jump:
        case ReferenceKind::callother_override_jump:
        case ReferenceKind::data_indirect:
            return false;
    }
    return false;
}

/// Reports whether a semantic kind carries a data-oriented relation.
/// @param kind Typed relation to classify.
/// @return True for data, scalar, stack, external, parameter, and memory-access relations.
[[nodiscard]] constexpr bool is_data_reference(ReferenceKind kind) noexcept {
    return !is_flow_reference(kind);
}

} // namespace recode::core
