// Module purpose: This module defines the canonical immutable descriptor graph for primitive, aggregate, enum, pointer,
// array, and function types, preserving stable child identities across edits.
export module recode.core.data_type;

import std;
import recode.core.identifiers;

export namespace recode::core {

// Port reference: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/DataType.java
// and Structure.java. The native model stores immutable snapshots rather than a mutable DataTypeManager.

/// Classifies a serializable data-type descriptor.
enum class DataTypeKind : std::uint8_t {
    void_type,
    boolean,
    signed_integer,
    unsigned_integer,
    floating_point,
    pointer,
    array,
    structure,
    union_type,
    typedef_type,
    enumeration,
    function_definition,
    unknown,
};

/// Describes one field in a structure or union descriptor.
struct DataTypeField {
    /// Stable identity retained across ordinal changes and renames.
    std::string id;
    /// Source-level field identifier.
    std::string name;
    /// Referenced canonical data-type identity.
    std::string type_id;
    /// Byte offset from the containing composite start.
    std::uint32_t offset{};
    /// Allocated byte length, including an explicit flexible/zero-length value.
    std::uint32_t length{};
    /// Least-significant-bit offset within the allocated storage unit.
    std::uint32_t bit_offset{};
    /// Number of bits occupied by a bit-field; zero means a normal field.
    std::uint32_t bit_size{};
    /// Display order within the containing composite.
    std::uint32_t ordinal{};
    /// User or analysis comment associated with the field.
    std::string comment;
};

/// Describes one named enumeration member.
struct DataTypeEnumValue {
    /// Stable identity retained across value ordering and renames.
    std::string id;
    /// C/C++ enumerator identifier.
    std::string name;
    /// Signed value preserved as a full 64-bit integer.
    std::int64_t value{};
    /// Display order independent from the numeric value.
    std::uint32_t ordinal{};
    /// User or analysis comment associated with the enumerator.
    std::string comment;
};

/// Describes one parameter of a function-definition data type.
struct DataTypeParameter {
    /// Stable identity retained across parameter reorder and rename.
    std::string id;
    /// Source-level parameter identifier.
    std::string name;
    /// Referenced canonical data-type identity.
    std::string type_id;
    /// Display order in the signature.
    std::uint32_t ordinal{};
    /// Optional ABI storage spelling.
    std::string storage;
    /// User or analysis comment associated with the parameter.
    std::string comment;
};

/// Describes the signature payload carried by a function-definition type.
struct DataTypeFunctionSignature {
    /// Canonical return data-type identity.
    std::string return_type;
    /// Ordered named parameters.
    std::vector<DataTypeParameter> parameters;
    /// Compiler-spec calling convention spelling.
    std::string calling_convention;
    /// Whether the signature accepts a variable argument tail.
    bool variadic{};
    /// Whether the function is declared not to return.
    bool no_return{};
    /// Whether the function may be inlined by the consumer.
    bool inline_hint{};
    /// Whether the first parameter uses an implicit object/this calling convention.
    bool this_call{};
    /// Optional ABI return-storage spelling.
    std::string return_storage;
};

/// Identifies the generated readonly header that owns one or more types.
struct DataTypeFileBinding {
    /// Stable identity of the generated file record.
    std::string id;
    /// Project-relative path, normally below ghidra/types.
    std::string relative_path;
    /// Ordered type identities rendered in this file.
    std::vector<std::string> type_ids;
    /// Whether the file is backend-owned and must be readonly.
    bool readonly{true};
    /// Monotonic binding revision used for optimistic file-order edits.
    std::uint64_t revision{};
};

/// Stores an immutable, serializable data-type graph node.
struct DataTypeDescriptor {
    /// Stable identity of this data type.
    std::string id;
    /// Filesystem path used by the operation.
    std::string path;
    /// Name used to identify, display, or resolve this value.
    std::string name;
    /// Original provider or user spelling retained for event provenance and exceptional fallback.
    std::string source_name;
    /// Optional C++ namespace path, stored without the final `::` separator or type identifier.
    std::string namespace_name;
    /// Kind discriminator for the represented value.
    DataTypeKind kind{DataTypeKind::unknown};
    /// Size of values of this data type, in bytes.
    std::uint32_t size{};
    /// Required alignment of values of this data type, in bytes.
    std::uint32_t alignment{};
    /// Whether scalar values of this type are signed.
    bool signed_value{};
    /// Data type assigned to each element of the array or collection.
    std::string element_type;
    /// Number of elements in an array data type.
    std::uint32_t element_count{};
    /// Ordered fields in the composite type or response.
    std::vector<DataTypeField> fields;
    /// The enum values associated with this data type descriptor.
    std::vector<DataTypeEnumValue> enum_values;
    /// Canonical return type, calling convention, and ordered parameters.
    std::optional<DataTypeFunctionSignature> function_signature;
    /// Optional archive identity from which this data type was imported.
    std::optional<std::string> source_archive;
    /// Source-language declaration associated with this data type.
    std::string declaration;
    /// Human-authored comment attached to the function or parameter.
    std::string comment;
    /// Stable identifier of the generated or stored file.
    std::string file_id;
    /// Precedence used when resolving competing definitions of this type.
    std::int32_t source_priority{};
    /// Project revision associated with this snapshot.
    std::uint64_t revision{};
    /// Stable owning namespace identity; empty denotes a legacy path-only snapshot or global scope.
    NamespaceId namespace_id;
};

/// Validates type alignment, enum width/range, composite storage, bit ranges, and layout overlap.
/// Returns an English diagnostic when the proposed descriptor is internally inconsistent.
/// @param type Data type descriptor to validate, persist, or render.
[[nodiscard]] inline std::optional<std::string> validate_data_type_layout(const DataTypeDescriptor& type) {
    if (type.alignment != 0 && !std::has_single_bit(type.alignment))
        return "Type alignment must be zero or a power of two";
    if (type.size != 0 && type.alignment != 0 && type.size % type.alignment != 0)
        return "Declared type size must be a multiple of its alignment";
    if (type.kind == DataTypeKind::enumeration) {
        if (type.size != 1 && type.size != 2 && type.size != 4 && type.size != 8)
            return "Enumeration underlying size must be 1, 2, 4, or 8 bytes";
        std::set<std::string> names;
        const auto bits = type.size * 8U;
        for (const auto& value : type.enum_values) {
            if (!names.insert(value.name).second)
                return "Enumeration member name '" + value.name + "' is duplicated";
            if (type.signed_value) {
                const auto minimum =
                    bits == 64U ? std::numeric_limits<std::int64_t>::min() : -(std::int64_t{1} << (bits - 1U));
                const auto maximum =
                    bits == 64U ? std::numeric_limits<std::int64_t>::max() : (std::int64_t{1} << (bits - 1U)) - 1;
                if (value.value < minimum || value.value > maximum)
                    return "Enumeration member '" + value.name + "' exceeds the signed underlying type range";
            } else {
                const auto maximum = bits == 64U ? static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())
                                                 : (std::uint64_t{1} << bits) - 1U;
                if (value.value < 0 || static_cast<std::uint64_t>(value.value) > maximum)
                    return "Enumeration member '" + value.name +
                           "' exceeds the supported unsigned underlying type range";
            }
        }
        return std::nullopt;
    }
    if (type.kind == DataTypeKind::function_definition && type.function_signature) {
        std::set<std::string> names;
        for (const auto& parameter : type.function_signature->parameters) {
            if (!names.insert(parameter.name).second)
                return "Function parameter name '" + parameter.name + "' is duplicated";
        }
        return std::nullopt;
    }
    if (type.kind != DataTypeKind::structure && type.kind != DataTypeKind::union_type)
        return std::nullopt;
    if (type.kind == DataTypeKind::union_type &&
        std::ranges::any_of(type.fields, [](const auto& field) { return field.bit_size != 0; }))
        return "Bit-fields are not supported in unions";
    std::uint64_t maximum_end = 0;
    std::set<std::string> field_names;
    for (const auto& field : type.fields) {
        if (!field_names.insert(field.name).second)
            return "Composite field name '" + field.name + "' is duplicated";
        if (type.kind == DataTypeKind::union_type && field.offset != 0)
            return "Union field '" + field.name + "' must start at byte offset zero";
        if (field.length == 0)
            return "Field '" + field.name + "' must have a positive storage length";
        if (field.bit_size == 0 && field.bit_offset != 0)
            return "Regular field '" + field.name + "' cannot have a bit offset";
        const auto end = static_cast<std::uint64_t>(field.offset) + field.length;
        maximum_end = std::max(maximum_end, end);
        if (field.bit_size != 0 && static_cast<std::uint64_t>(field.bit_offset) + field.bit_size >
                                       static_cast<std::uint64_t>(field.length) * 8U)
            return "Bit-field '" + field.name + "' exceeds its storage length";
        if (type.size != 0 && end > type.size)
            return "Field '" + field.name + "' extends beyond the declared type size";
    }
    if (type.kind == DataTypeKind::structure) {
        for (std::size_t left = 0; left < type.fields.size(); ++left) {
            const auto left_end = static_cast<std::uint64_t>(type.fields[left].offset) + type.fields[left].length;
            for (std::size_t right = left + 1; right < type.fields.size(); ++right) {
                const auto right_end =
                    static_cast<std::uint64_t>(type.fields[right].offset) + type.fields[right].length;
                if (type.fields[left].offset >= right_end || type.fields[right].offset >= left_end)
                    continue;
                const auto& left_field = type.fields[left];
                const auto& right_field = type.fields[right];
                if (left_field.bit_size == 0 || right_field.bit_size == 0 || left_field.offset != right_field.offset ||
                    left_field.length != right_field.length || left_field.type_id != right_field.type_id)
                    return "Structure fields '" + left_field.name + "' and '" + right_field.name + "' overlap";
                const auto left_bit_start = static_cast<std::uint64_t>(left_field.offset) * 8U + left_field.bit_offset;
                const auto right_bit_start =
                    static_cast<std::uint64_t>(right_field.offset) * 8U + right_field.bit_offset;
                const auto left_bit_end = left_bit_start + left_field.bit_size;
                const auto right_bit_end = right_bit_start + right_field.bit_size;
                if (left_bit_start < right_bit_end && right_bit_start < left_bit_end)
                    return "Bit-fields '" + left_field.name + "' and '" + right_field.name + "' overlap";
            }
        }
    }
    if (type.size != 0 && maximum_end > type.size)
        return "Structure layout exceeds the declared type size";
    return std::nullopt;
}

/// Provides a strong type name for assignments and signatures.
using DataTypeId = StrongIdentifier<struct DataTypeIdTag>;

} // namespace recode::core
