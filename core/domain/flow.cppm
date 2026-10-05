// Module purpose: This module defines control-flow classifications and targets extracted from machine instructions.
// Keeping this vocabulary in core lets services and persistence exchange the same meaning without coupling values to
// project lifecycle or native implementations.
export module recode.core.flow;

import std;
import recode.core.address;
import recode.core.storage_location;

export namespace recode::core {

/// Classifies decoded control-flow behavior.
enum class FlowKind : std::uint8_t {
    none,
    branch,
    conditional_branch,
    conditional_call,
    call,
    indirect_branch,
    indirect_call,
    return_op,
};

/// Describes the decoded flow effect of one instruction.
struct FlowInfo {
    /// Kind discriminator for the represented value.
    FlowKind kind{FlowKind::none};
    /// Target address or value affected by this operation.
    std::optional<Address> target;
    /// Address or symbol resolved as the indirect call target.
    std::optional<StorageLocation> indirect_target;
    /// Whether this flow info has fallthrough.
    bool has_fallthrough{true};
    /// Whether the terminal flag is set for this flow info.
    bool terminal{};
};

/// Represents a user or analysis correction separate from decoded flow.
struct FlowOverride {
    /// Program address associated with this value.
    Address address;
    /// Kind discriminator for the represented value.
    std::string kind;
    /// Target address or value affected by this operation.
    std::optional<Address> target;
};

} // namespace recode::core
