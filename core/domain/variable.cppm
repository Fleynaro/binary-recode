// Module purpose: This module defines function variable identities and storage/type information used by decompilation.
// Keeping this vocabulary in core lets services and persistence exchange the same meaning without coupling values to
// project lifecycle or native implementations.
export module recode.core.variable;

import std;
import recode.core.address_range;
import recode.core.data_type;
import recode.core.fact_state;
import recode.core.identifiers;
import recode.core.storage_location;

export namespace recode::core {

/// Groups one or more physical storage pieces for an ABI value.
struct VariableStorage {
    /// Storage pieces assigned to the split value.
    std::vector<StorageLocation> pieces;
};

/// Describes one source/local/parameter variable without mutable manager state.
struct VariableDescription {
    /// Stable identity of the project entity.
    EntityId id;
    /// Knowledge state for the user's or producer's variable name.
    FactState name_state{FactState::unknown};
    /// Name used to identify, display, or resolve this value.
    std::string name;
    /// Knowledge state for the variable's declared data type.
    FactState type_state{FactState::unknown};
    /// Type descriptor associated with the value.
    DataTypeId type;
    /// Knowledge state for the physical storage mapping.
    FactState storage_state{FactState::unknown};
    /// Storage location assigned to the represented variable or value.
    VariableStorage storage;
    /// State distinguishing unknown liveness from unavailable or known-empty ranges.
    FactState live_ranges_state{FactState::unknown};
    /// Address ranges during which this semantic variable is live, when the producer can establish them.
    std::vector<AddressRange> live_ranges;
    /// Origin label for this variable description.
    std::string source;
    /// Whether this variable is isolated from other recovered storage.
    bool isolated{};
    /// Whether a user or authoritative commit selected this variable for durable project state.
    bool committed{};
    /// First native use address for mapped locals; it scopes edits that share register or stack storage.
    std::optional<std::uint64_t> first_use_address;
};

} // namespace recode::core
