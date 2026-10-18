// Module purpose: This module defines typed data instances attached to image addresses. Keeping this vocabulary in core
// lets services and persistence exchange the same meaning without coupling values to project lifecycle or native
// implementations.
export module recode.core.data_object;

import std;
import recode.core.address_range;
import recode.core.data_type;
import recode.core.fact_state;
import recode.core.identifiers;

export namespace recode::core {

/// Stores a typed data listing object independently from raw image bytes.
struct DataObject {
    /// Stable identity of the project entity.
    EntityId id;
    /// Address range covered by this value.
    AddressRange range;
    /// State distinguishing an unknown or unavailable type from an explicitly empty or present type.
    FactState type_state{FactState::unknown};
    /// Type descriptor associated with the value when `type_state` is present.
    DataTypeId type;
    /// User-facing rendering of the data object value.
    std::string display;
    /// State distinguishing unknown bytes from unavailable bytes and a known empty value.
    FactState value_state{FactState::unknown};
    /// Textual value represented by this data object when `value_state` is present.
    std::string value;
    /// Whether the data object is a retained interpretation or the selected interpretation for its range.
    CandidateSelectionState selection{CandidateSelectionState::candidate};
    /// Whether consumers must treat the resource as immutable.
    bool read_only{};
    /// Whether the data object is aligned to its declared type.
    bool aligned{};
    /// Whether the data object should be displayed as a string.
    bool string_value{};
    /// Source addresses and operations that explain how this value was derived.
    std::string provenance;
};

} // namespace recode::core
