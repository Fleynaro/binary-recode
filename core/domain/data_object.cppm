// Module purpose: This module defines typed data instances attached to image addresses. Keeping this vocabulary in core
// lets services and persistence exchange the same meaning without coupling values to project lifecycle or native
// implementations.
export module recode.core.data_object;

import std;
import recode.core.address_range;
import recode.core.data_type;
import recode.core.identifiers;

export namespace recode::core {

/// Stores a typed data listing object independently from raw image bytes.
struct DataObject {
    /// Stable identity of the project entity.
    EntityId id;
    /// Address range covered by this value.
    AddressRange range;
    /// Type descriptor associated with the value.
    DataTypeId type;
    /// User-facing rendering of the data object value.
    std::string display;
    /// Textual value represented by this data object.
    std::string value;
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
