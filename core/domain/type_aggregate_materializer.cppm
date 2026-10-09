// Module purpose: This module converts one validated aggregate hypothesis into a bounded canonical data-type graph
// only when the selected source consumer can preserve its explicit extent, alignment, overlap choices, and unknown
// member storage. It keeps inference separate from the user's final size/alignment and records unresolved members as
// byte arrays instead of assigning them invented scalar meanings.
export module recode.core.type_aggregate_materializer;

import std;
import recode.core.data_type;
import recode.core.diagnostics;
import recode.core.hypothesis;
import recode.core.identifiers;
import recode.core.struct_field;
import recode.core.type_aggregate;

export namespace recode::core {

/// Caps one materialized descriptor graph so its atomic type and file-binding event batch stays bounded.
inline constexpr std::size_t maximum_type_aggregate_materialization_fields{1024U};

/// Describes layout features that a downstream consumer must honor before aggregate conversion is allowed.
struct TypeAggregateConsumerCapabilities final {
    /// Whether the consumer can declare a structure with byte-positioned members.
    bool structures{};
    /// Whether the consumer can retain only caller-declared same-slot alternatives as a union.
    bool explicit_unions{};
    /// Whether the consumer can represent a member with no selected value type as raw byte storage.
    bool raw_byte_storage{};
    /// Whether the consumer accepts a user-declared complete object extent.
    bool explicit_extent{};
    /// Whether the consumer accepts a user-declared object alignment.
    bool explicit_alignment{};
    /// Whether the consumer can preserve observed byte offsets independent of natural member alignment.
    bool packed_member_offsets{};
};

/// Features implemented by the generated C++23 type-header consumer and safe for explicit user-selected layouts.
inline constexpr TypeAggregateConsumerCapabilities generated_cpp_type_header_capabilities{true, true, true, true,
                                                                                           true, true};

/// Describes the exact canonical type the user selected for one aggregate member.
struct TypeAggregateFieldTypeBinding final {
    /// Field proposition whose output representation is being explicitly bound.
    HypothesisId field_hypothesis_id;
    /// Canonical type selected for that member; its positive size must exactly match the observed storage width.
    DataTypeDescriptor type;
};

/// Supplies one aggregate, its exact members, user layout assertions, and consumer capabilities for conversion.
struct TypeAggregateMaterializationInput final {
    /// Eligible immutable aggregate proposition being converted.
    const HypothesisRecord& aggregate;
    /// Exact field propositions named by the aggregate payload; borrowed only during this synchronous call.
    std::span<const HypothesisRecord> field_records;
    /// Deterministic canonical identity assigned to the resulting root type by the trusted project publisher.
    std::string type_id;
    /// User-selected C++ identifier for the generated structure and its child types.
    std::string type_name;
    /// Explicit total object extent supplied by the user; observed member ends alone never establish this value.
    std::uint32_t size{};
    /// Explicit power-of-two object alignment supplied by the user and representable by the consumer.
    std::uint32_t alignment{};
    /// Per-member canonical type choices; fields without a binding remain byte storage only when opted in below.
    std::span<const TypeAggregateFieldTypeBinding> field_type_bindings;
    /// Whether the user allows members without a selected canonical type to remain explicit byte arrays.
    bool preserve_unbound_fields_as_bytes{};
    /// Source-language/layout features implemented by the consumer that will receive the descriptors.
    TypeAggregateConsumerCapabilities consumer;
};

/// Carries canonical descriptors for one selected layout and counts unresolved member meanings.
struct TypeAggregateMaterialization final {
    /// Root structure and any generated union/byte-array descriptors, in deterministic dependency-safe order.
    std::vector<DataTypeDescriptor> types;
    /// Number of members represented as bytes because no canonical type was explicitly selected.
    std::size_t byte_storage_field_count{};
    /// Number of explicit union-member groups retained as union descriptors.
    std::size_t union_group_count{};
};

/// Builds a bounded canonical descriptor graph from a user-selected aggregate without publishing or guessing facts.
/// @param input Exact aggregate members, user extent/alignment/type choices, and target consumer capabilities.
/// @return Canonical data-type descriptors when the aggregate and consumer contract are compatible.
/// @errors Rejects malformed aggregate membership, unbounded layouts, missing explicit type choices, incompatible
/// type widths, unsupported consumer features, invalid identifiers, and members outside the user-declared extent.
[[nodiscard]] inline Result<TypeAggregateMaterialization>
materialize_type_aggregate(const TypeAggregateMaterializationInput& input) {
    constexpr std::uint32_t maximum_materialized_object_size = 16U * 1024U * 1024U;
    if (!input.consumer.structures || !input.consumer.explicit_extent || !input.consumer.explicit_alignment ||
        !input.consumer.packed_member_offsets)
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "The selected source consumer cannot preserve structure offsets, explicit extent, and alignment"));
    if (input.type_id.empty() || input.type_id.size() > 512U || input.type_name.empty() || input.type_name.size() > 128U ||
        !std::regex_match(input.type_name, std::regex{"[A-Za-z_][A-Za-z0-9_]*"}))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                            "A materialized structure needs a bounded stable ID and a simple C++ type name"));
    if (input.size == 0U || input.size > maximum_materialized_object_size || input.alignment == 0U ||
        !std::has_single_bit(input.alignment) || input.alignment > 4096U || input.size % input.alignment != 0U)
        return std::unexpected(Error::make(
            DiagnosticCode::invalid_argument,
            "The selected object size must be positive and bounded, with a power-of-two alignment that divides it"));
    if (input.aggregate.identity.kind != type_aggregate_hypothesis_kind ||
        input.aggregate.identity.payload_key.empty())
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                            "The requested proposition is not a valid structure aggregate"));
    const auto payload = decode_type_aggregate_hypothesis_payload(input.aggregate.identity.payload_key);
    if (!payload)
        return std::unexpected(payload.error());
    if (const auto valid = validate_type_aggregate_hypothesis_record({input.aggregate, input.field_records}); !valid)
        return std::unexpected(valid.error());
    if (input.field_records.size() > maximum_type_aggregate_materialization_fields)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                            "A selected layout may materialize at most 1,024 field candidates"));
    if (!payload->explicit_union_member_groups.empty() && !input.consumer.explicit_unions)
        return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                            "The selected source consumer cannot preserve explicit union alternatives"));

    std::map<HypothesisId, const HypothesisRecord*> fields_by_id;
    std::map<HypothesisId, const TypeAggregateFieldTypeBinding*> bindings_by_field;
    for (const auto& field : input.field_records)
        fields_by_id.emplace(field.id, &field);
    for (const auto& binding : input.field_type_bindings) {
        if (binding.field_hypothesis_id.empty() || !fields_by_id.contains(binding.field_hypothesis_id) ||
            !bindings_by_field.emplace(binding.field_hypothesis_id, &binding).second)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                "Every selected member type must name one unique field in the aggregate"));
        if (binding.type.id.empty() || binding.type.size == 0U || validate_data_type_layout(binding.type))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                "A selected member type must be a valid canonical type with known size"));
    }

    struct MaterializedMember final {
        /// Stable source field proposition retained as the member's provenance identity.
        HypothesisId source_id;
        /// Member field descriptor placed in the structure or generated union.
        DataTypeField descriptor;
        /// Candidate type observation that was not promoted to a canonical selection, when present.
        std::optional<TypeOccurrenceRef> unresolved_type;
    };
    std::vector<MaterializedMember> members;
    members.reserve(input.field_records.size());
    TypeAggregateMaterialization result;
    std::map<std::uint32_t, std::string> raw_array_type_ids;
    std::optional<std::string> raw_byte_type_id;

    const auto raw_array_type = [&](std::uint32_t width) -> Result<std::string> {
        if (!input.consumer.raw_byte_storage)
            return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                                "The selected source consumer cannot preserve an untyped field as bytes"));
        if (const auto existing = raw_array_type_ids.find(width); existing != raw_array_type_ids.end())
            return existing->second;
        const auto byte_id = input.type_id + ".raw-byte";
        if (!raw_byte_type_id) {
            raw_byte_type_id = byte_id;
            DataTypeDescriptor byte_type;
            byte_type.id = byte_id;
            byte_type.path = "types/hypothesis-layouts.h";
            byte_type.name = input.type_name + "_raw_byte";
            byte_type.kind = DataTypeKind::unknown;
            byte_type.size = 1U;
            byte_type.alignment = 1U;
            byte_type.comment = "One storage byte for a selected layout member whose value type remains unknown.";
            result.types.push_back(std::move(byte_type));
        }
        const auto array_id = input.type_id + ".raw-bytes." + std::to_string(width);
        DataTypeDescriptor array_type;
        array_type.id = array_id;
        array_type.path = "types/hypothesis-layouts.h";
        array_type.name = input.type_name + "_raw_bytes_" + std::to_string(width);
        array_type.kind = DataTypeKind::array;
        array_type.size = width;
        array_type.alignment = 1U;
        array_type.element_type = byte_id;
        array_type.element_count = width;
        array_type.comment = "Byte storage of an explicitly selected field width; it carries no inferred scalar meaning.";
        result.types.push_back(std::move(array_type));
        raw_array_type_ids.emplace(width, array_id);
        return array_id;
    };

    std::map<HypothesisId, std::size_t> group_by_field;
    for (std::size_t group_index = 0; group_index < payload->explicit_union_member_groups.size(); ++group_index)
        for (const auto& field_id : payload->explicit_union_member_groups[group_index].field_hypothesis_ids)
            group_by_field.emplace(field_id, group_index);

    std::vector<const HypothesisRecord*> ordered_fields;
    ordered_fields.reserve(input.field_records.size());
    for (const auto& field : input.field_records)
        ordered_fields.push_back(&field);
    std::ranges::sort(ordered_fields, [](const auto* left, const auto* right) {
        const auto left_payload = decode_struct_field_hypothesis_payload(left->identity.payload_key);
        const auto right_payload = decode_struct_field_hypothesis_payload(right->identity.payload_key);
        return std::tie(left_payload->byte_offset, left->id) < std::tie(right_payload->byte_offset, right->id);
    });

    for (std::size_t index = 0; index < ordered_fields.size(); ++index) {
        const auto& field_record = *ordered_fields[index];
        const auto field_payload = decode_struct_field_hypothesis_payload(field_record.identity.payload_key);
        if (!field_payload)
            return std::unexpected(field_payload.error());
        if (field_payload->byte_offset > std::numeric_limits<std::uint32_t>::max() ||
            field_payload->byte_offset + field_payload->storage_width_bytes > input.size)
            return std::unexpected(Error::make(
                DiagnosticCode::invalid_argument,
                "A selected structure member extends beyond the explicit object size or its 32-bit field offset"));
        const auto binding = bindings_by_field.find(field_record.id);
        std::string field_type_id;
        std::uint32_t field_width = field_payload->storage_width_bytes;
        std::string field_comment;
        if (binding != bindings_by_field.end()) {
            if (binding->second->type.size != field_payload->storage_width_bytes)
                return std::unexpected(Error::make(
                    DiagnosticCode::invalid_argument,
                    "A selected member type must have exactly the observed field storage width"));
            field_type_id = binding->second->type.id;
            field_comment = "Explicit canonical type selected for field hypothesis " + field_record.id.value() + ".";
        } else {
            if (!input.preserve_unbound_fields_as_bytes)
                return std::unexpected(Error::make(
                    DiagnosticCode::unsupported,
                    "Every field needs a selected canonical type or explicit opt-in to preserve it as raw bytes"));
            const auto byte_type = raw_array_type(field_payload->storage_width_bytes);
            if (!byte_type)
                return std::unexpected(byte_type.error());
            field_type_id = *byte_type;
            field_comment = "Raw bytes for field hypothesis " + field_record.id.value() +
                            "; no scalar/member value type was selected.";
            if (field_payload->field_type)
                field_comment += " The candidate type occurrence remains unresolved: " +
                                 field_payload->field_type->subject.value() + ".";
            ++result.byte_storage_field_count;
        }
        const auto offset = static_cast<std::uint32_t>(field_payload->byte_offset);
        const auto field_name = "field_" + std::to_string(offset) + "_" + std::to_string(index);
        members.push_back(MaterializedMember{
            field_record.id,
            DataTypeField{field_record.id.value(), field_name, std::move(field_type_id), offset, field_width, 0U, 0U,
                          static_cast<std::uint32_t>(index), std::move(field_comment)},
            field_payload->field_type});
    }

    DataTypeDescriptor structure;
    structure.id = input.type_id;
    structure.path = "types/hypothesis-layouts.h";
    structure.name = input.type_name;
    structure.kind = DataTypeKind::structure;
    structure.size = input.size;
    structure.alignment = input.alignment;
    structure.comment = "User-selected snapshot of aggregate hypothesis " + input.aggregate.id.value() +
                        ". The explicit extent and alignment are user assertions; member offsets are packed.";

    std::set<std::size_t> emitted_union_groups;
    for (std::size_t member_index = 0; member_index < members.size(); ++member_index) {
        auto& member = members[member_index];
        const auto group = group_by_field.find(member.source_id);
        if (group == group_by_field.end()) {
            structure.fields.push_back(std::move(member.descriptor));
            continue;
        }
        if (!emitted_union_groups.insert(group->second).second)
            continue;
        const auto& payload_group = payload->explicit_union_member_groups[group->second];
        const auto first_id = payload_group.field_hypothesis_ids.front();
        const auto first_member = std::ranges::find(members, first_id, &MaterializedMember::source_id);
        if (first_member == members.end())
            return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                                "The explicit union group references a missing materialized member"));
        std::uint32_t group_offset = first_member->descriptor.offset;
        std::uint32_t group_width{};
        std::vector<MaterializedMember*> alternatives;
        alternatives.reserve(payload_group.field_hypothesis_ids.size());
        for (const auto& field_id : payload_group.field_hypothesis_ids) {
            const auto alternative = std::ranges::find(members, field_id, &MaterializedMember::source_id);
            if (alternative == members.end() || alternative->descriptor.offset != group_offset)
                return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                                    "An explicit union group must retain one shared byte offset"));
            group_width = std::max(group_width, alternative->descriptor.length);
            alternatives.push_back(&*alternative);
        }
        const auto union_id = input.type_id + ".union." + std::to_string(group->second);
        DataTypeDescriptor union_type;
        union_type.id = union_id;
        union_type.path = "types/hypothesis-layouts.h";
        union_type.name = input.type_name + "_union_" + std::to_string(group->second);
        union_type.kind = DataTypeKind::union_type;
        union_type.size = group_width;
        union_type.alignment = 1U;
        union_type.comment = "Caller-declared alternatives from aggregate hypothesis " + input.aggregate.id.value() +
                             "; overlap alone did not create this union.";
        for (std::size_t alternative_index = 0; alternative_index < alternatives.size(); ++alternative_index) {
            auto alternative = alternatives[alternative_index]->descriptor;
            alternative.name += "_alternative_" + std::to_string(alternative_index);
            alternative.offset = 0U;
            alternative.ordinal = static_cast<std::uint32_t>(alternative_index);
            union_type.fields.push_back(std::move(alternative));
        }
        if (const auto issue = validate_data_type_layout(union_type))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument, *issue));
        result.types.push_back(std::move(union_type));
        structure.fields.push_back(DataTypeField{
            input.aggregate.id.value() + ".union-field." + std::to_string(group->second),
            "field_" + std::to_string(group_offset) + "_union_" + std::to_string(group->second), union_id,
            group_offset, group_width, 0U, 0U, static_cast<std::uint32_t>(structure.fields.size()),
            "Explicit union slot selected from the exact member hypotheses retained by the aggregate."});
        ++result.union_group_count;
    }

    if (const auto issue = validate_data_type_layout(structure))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument, *issue));
    result.types.push_back(std::move(structure));
    if (result.types.size() > (2U * maximum_type_aggregate_materialization_fields) + 2U)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                            "The selected layout exceeds the canonical descriptor budget"));
    return result;
}

} // namespace recode::core
