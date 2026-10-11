// Module purpose: This module defines function variable identities and storage/type information used by decompilation.
// Keeping this vocabulary in core lets services and persistence exchange the same meaning without coupling values to
// project lifecycle or native implementations.
export module recode.core.variable;

import std;
import recode.core.data_type;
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
    /// Name used to identify, display, or resolve this value.
    std::string name;
    /// Type descriptor associated with the value.
    DataTypeId type;
    /// Storage location assigned to the represented variable or value.
    VariableStorage storage;
    /// Origin label for this variable description.
    std::string source;
    /// Whether this variable is isolated from other recovered storage.
    bool isolated{};
    /// First native use address for mapped locals; it scopes edits that share register or stack storage.
    std::optional<std::uint64_t> first_use_address;
};

} // namespace recode::core
