// Module purpose: This implementation keeps the aggregate JSON codec and field-set integrity checks out of the
// exported module interface. The boundary verifies that a partial layout is a deterministic view of exact supported
// field propositions, not an unchecked declaration or mutable component representative.
module;

#include <nlohmann/json.hpp>

module recode.core.type_aggregate;

namespace recode::core {

namespace {

/// Checks the versioned field-enumeration digest shape before it becomes part of an immutable aggregate identity.
/// @param value Candidate token supplied by the typed payload or project query.
/// @return True only for the exact version prefix followed by a lowercase 256-bit hexadecimal digest.
[[nodiscard]] bool is_valid_enumeration_fingerprint(std::string_view value) {
    constexpr std::string_view prefix{"struct-fields-enumeration-sha256-v1-"};
    if (!value.starts_with(prefix) || value.size() != prefix.size() + 64U)
        return false;
    return std::ranges::all_of(value.substr(prefix.size()), [](char digit) {
        return (digit >= '0' && digit <= '9') || (digit >= 'a' && digit <= 'f');
    });
}

/// Encodes one contextual route's traversal order against its canonical sorted premise set.
/// @param sorted_relation_ids Exact unique route premises sorted by stable hypothesis ID.
/// @param ordered_relation_ids Those same premises in root-to-member traversal order.
/// @return Bounded versioned recipe suffix that preserves order despite generic AND-premise canonicalization.
[[nodiscard]] std::string encode_contextual_route_order(std::span<const HypothesisId> sorted_relation_ids,
                                                       std::span<const HypothesisId> ordered_relation_ids) {
    constexpr std::string_view hexadecimal{"0123456789abcdef"};
    std::string encoded{type_aggregate_same_type_route_rule_version};
    encoded += ":ordered-v1:";
    for (const auto& ordered_id : ordered_relation_ids) {
        const auto premise = std::ranges::find(sorted_relation_ids, ordered_id);
        if (premise == sorted_relation_ids.end())
            return {};
        const auto index = static_cast<std::uint32_t>(std::distance(sorted_relation_ids.begin(), premise));
        for (int shift = 28; shift >= 0; shift -= 4)
            encoded.push_back(hexadecimal[(index >> static_cast<unsigned int>(shift)) & 0x0fU]);
    }
    return encoded;
}

/// Decodes a contextual route's canonical ordered-premise indexes from its persisted rule identity.
/// @param recipe_key Durable versioned route key whose suffix contains eight hex digits per ordered premise.
/// @param sorted_relation_ids Exact sorted premise IDs available to the store validator.
/// @return Root-to-member premise sequence, or a corruption diagnostic for malformed or repeated indexes.
[[nodiscard]] Result<std::vector<HypothesisId>> decode_contextual_route_order(
    std::string_view recipe_key, std::span<const HypothesisId> sorted_relation_ids) {
    const auto prefix = std::string{type_aggregate_same_type_route_rule_version} + ":ordered-v1:";
    if (!recipe_key.starts_with(prefix))
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "A contextual SameType route is missing its ordered-path identity"));
    const auto suffix = recipe_key.substr(prefix.size());
    if (suffix.size() != sorted_relation_ids.size() * 8U ||
        sorted_relation_ids.size() > maximum_type_aggregate_same_type_route_edges)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "A contextual SameType route has an invalid ordered-path length"));
    std::set<std::size_t> used_indices;
    std::vector<HypothesisId> ordered;
    ordered.reserve(sorted_relation_ids.size());
    for (std::size_t offset{}; offset < suffix.size(); offset += 8U) {
        std::uint32_t index{};
        for (std::size_t digit_index{}; digit_index < 8U; ++digit_index) {
            const char digit = suffix[offset + digit_index];
            const std::uint32_t value = digit >= '0' && digit <= '9'
                                            ? static_cast<std::uint32_t>(digit - '0')
                                        : digit >= 'a' && digit <= 'f'
                                            ? static_cast<std::uint32_t>(digit - 'a' + 10)
                                            : 16U;
            if (value > 15U)
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                   "A contextual SameType route has a noncanonical path index"));
            index = (index << 4U) | value;
        }
        if (index >= sorted_relation_ids.size() || !used_indices.insert(index).second)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A contextual SameType route repeats or exceeds its premise indexes"));
        ordered.push_back(sorted_relation_ids[index]);
    }
    return ordered;
}

/// Builds the stable support-rule identity for partial or enumeration-bound complete membership.
/// @param payload Typed aggregate whose completeness contract controls rule selection.
/// @param routed True when the conjunction consumes SameType reachability premises.
/// @return Versioned direct/routed rule identity; complete union recipes also include their enumeration token.
[[nodiscard]] std::string aggregate_support_rule(const TypeAggregateHypothesisPayload& payload, bool routed) {
    if (!payload.explicit_union_member_groups.empty() &&
        payload.completeness == TypeAggregateCompleteness::complete_enumeration) {
        const auto base = routed ? type_aggregate_complete_routed_union_group_rule_version
                                 : type_aggregate_complete_union_group_rule_version;
        return std::string{base} + ":" + payload.enumeration_fingerprint.value_or(std::string{});
    }
    if (!payload.explicit_union_member_groups.empty())
        return std::string{routed ? type_aggregate_routed_union_group_rule_version
                                  : type_aggregate_explicit_union_group_rule_version};
    if (payload.completeness == TypeAggregateCompleteness::complete_enumeration) {
        const auto base =
            routed ? type_aggregate_complete_same_type_rule_version : type_aggregate_complete_enumeration_rule_version;
        return std::string{base} + ":" + payload.enumeration_fingerprint.value_or(std::string{});
    }
    return std::string{routed ? type_aggregate_same_type_fields_rule_version
                              : type_aggregate_observed_fields_rule_version};
}

} // namespace

/// Encodes an aggregate with bounded, stable JSON so payload bytes and hypothesis IDs are reproducible.
/// @param payload Aggregate kind, exact member IDs, and completeness evidence to serialize; IDs are sorted locally.
/// @return Canonical JSON bytes, or a diagnostic for invalid membership or an invalid completeness token.
Result<std::string> encode_type_aggregate_hypothesis_payload(TypeAggregateHypothesisPayload payload) {
    if (payload.layout_kind != TypeAggregateLayoutKind::structure)
        return std::unexpected(Error::make(
            DiagnosticCode::invalid_argument, "This aggregate schema currently accepts structure candidates only",
            "Use a structure candidate and wait for explicit union or variant evidence."));
    if (payload.completeness != TypeAggregateCompleteness::partial &&
        payload.completeness != TypeAggregateCompleteness::complete_enumeration)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "An aggregate uses an unknown completeness value"));
    if (payload.completeness == TypeAggregateCompleteness::partial && payload.enumeration_fingerprint)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A partial aggregate cannot carry a complete-enumeration token"));
    if (payload.completeness == TypeAggregateCompleteness::complete_enumeration &&
        (!payload.enumeration_fingerprint || !is_valid_enumeration_fingerprint(*payload.enumeration_fingerprint)))
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
                        "A complete aggregate requires a valid field-enumeration fingerprint from a pinned query"));
    if (payload.applicability_context.value().size() > 4096U ||
        (payload.completeness == TypeAggregateCompleteness::complete_enumeration &&
         !payload.applicability_context.empty()))
        return std::unexpected(Error::make(
            DiagnosticCode::invalid_argument,
            "Only a partial aggregate may retain one bounded SameType query context"));
    if (payload.field_hypothesis_ids.empty() || payload.field_hypothesis_ids.size() > maximum_type_aggregate_fields ||
        std::ranges::any_of(payload.field_hypothesis_ids, &HypothesisId::empty))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "An aggregate needs a bounded, nonempty set of field hypotheses"));

    std::ranges::sort(payload.field_hypothesis_ids, {}, [](const HypothesisId& id) { return id.value(); });
    if (std::adjacent_find(payload.field_hypothesis_ids.begin(), payload.field_hypothesis_ids.end()) !=
        payload.field_hypothesis_ids.end())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "An aggregate cannot list one field hypothesis more than once"));

    // The shared group-member budget keeps identity expansion proportional to the aggregate's bounded field set.
    std::vector<HypothesisId> grouped_field_ids;
    for (auto& group : payload.explicit_union_member_groups) {
        if (group.field_hypothesis_ids.size() < 2U ||
            group.field_hypothesis_ids.size() > maximum_type_aggregate_fields ||
            group.field_hypothesis_ids.size() > maximum_type_aggregate_fields - grouped_field_ids.size() ||
            std::ranges::any_of(group.field_hypothesis_ids, &HypothesisId::empty))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                            "Explicit union groups need at least two members and at most 4,096 total field IDs"));
        std::ranges::sort(group.field_hypothesis_ids, {}, [](const HypothesisId& id) { return id.value(); });
        if (std::adjacent_find(group.field_hypothesis_ids.begin(), group.field_hypothesis_ids.end()) !=
            group.field_hypothesis_ids.end())
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "An explicit union group cannot repeat a field hypothesis"));
        for (const auto& field_id : group.field_hypothesis_ids) {
            if (field_id.value().size() > 256U)
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                                "An explicit union member ID exceeds the 256-byte canonical boundary limit"));
            if (!std::binary_search(
                    payload.field_hypothesis_ids.begin(), payload.field_hypothesis_ids.end(), field_id,
                    [](const HypothesisId& left, const HypothesisId& right) { return left.value() < right.value(); }))
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                                "Every explicit union member must also appear in the aggregate field set"));
            grouped_field_ids.push_back(field_id);
        }
    }
    std::ranges::sort(grouped_field_ids, {}, [](const HypothesisId& id) { return id.value(); });
    if (std::adjacent_find(grouped_field_ids.begin(), grouped_field_ids.end()) != grouped_field_ids.end())
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
                        "A field hypothesis cannot belong to more than one explicit union member group"));
    const auto group_less = [](const TypeAggregateUnionMemberGroup& left, const TypeAggregateUnionMemberGroup& right) {
        return std::lexicographical_compare(left.field_hypothesis_ids.begin(), left.field_hypothesis_ids.end(),
                                            right.field_hypothesis_ids.begin(), right.field_hypothesis_ids.end(),
                                            [](const HypothesisId& left_id, const HypothesisId& right_id) {
                                                return left_id.value() < right_id.value();
                                            });
    };
    std::ranges::sort(payload.explicit_union_member_groups, group_less);
    if (std::adjacent_find(payload.explicit_union_member_groups.begin(), payload.explicit_union_member_groups.end()) !=
        payload.explicit_union_member_groups.end())
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "An explicit union member group cannot be repeated"));

    nlohmann::json field_ids = nlohmann::json::array();
    for (const auto& id : payload.field_hypothesis_ids)
        field_ids.push_back(id.value());
    nlohmann::json encoded{{"version", 1},
                           {"layoutKind", "structure"},
                           {"completeness", payload.completeness == TypeAggregateCompleteness::partial
                                                ? "partial"
                                                : "completeEnumeration"},
                           {"fieldHypothesisIds", std::move(field_ids)}};
    if (payload.enumeration_fingerprint)
        encoded["enumerationFingerprint"] = *payload.enumeration_fingerprint;
    if (!payload.applicability_context.empty())
        encoded["applicabilityContext"] = payload.applicability_context.value();
    if (!payload.explicit_union_member_groups.empty()) {
        auto groups = nlohmann::json::array();
        for (const auto& group : payload.explicit_union_member_groups) {
            auto members = nlohmann::json::array();
            for (const auto& field_id : group.field_hypothesis_ids)
                members.push_back(field_id.value());
            groups.push_back(std::move(members));
        }
        encoded["unionMemberGroups"] = std::move(groups);
    }
    auto bytes = encoded.dump();
    if (bytes.size() > maximum_type_aggregate_payload_bytes)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "An aggregate hypothesis payload exceeds its byte limit"));
    return bytes;
}

/// Decodes and re-encodes aggregate payloads so noncanonical or unsupported claims cannot enter durable history.
/// @param bytes Exact UTF-8 JSON bytes retained by the immutable hypothesis identity.
/// @return Typed layout payload, or a corruption/size diagnostic for malformed input.
Result<TypeAggregateHypothesisPayload> decode_type_aggregate_hypothesis_payload(std::string_view bytes) {
    if (bytes.empty() || bytes.size() > maximum_type_aggregate_payload_bytes)
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "An aggregate payload has an invalid byte length"));
    try {
        const auto encoded = nlohmann::json::parse(bytes);
        if (!encoded.is_object() || encoded.size() < 4U || encoded.size() > 7U || !encoded.contains("version") ||
            !encoded.at("version").is_number_integer() || encoded.at("version").get<int>() != 1 ||
            !encoded.contains("layoutKind") || !encoded.at("layoutKind").is_string() ||
            !encoded.contains("completeness") || !encoded.at("completeness").is_string() ||
            !encoded.contains("fieldHypothesisIds") || !encoded.at("fieldHypothesisIds").is_array())
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "An aggregate payload has an unknown schema or missing fields"));

        const auto& kind = encoded.at("layoutKind").get_ref<const std::string&>();
        if (kind != "structure")
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "An aggregate payload asserts an unsupported layout kind"));
        const auto& completeness = encoded.at("completeness").get_ref<const std::string&>();
        if (completeness != "partial" && completeness != "completeEnumeration")
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "An aggregate payload has an unknown completeness value"));

        TypeAggregateHypothesisPayload payload;
        payload.layout_kind = TypeAggregateLayoutKind::structure;
        payload.completeness = completeness == "partial" ? TypeAggregateCompleteness::partial
                                                         : TypeAggregateCompleteness::complete_enumeration;
        const bool has_enumeration_fingerprint = encoded.contains("enumerationFingerprint");
        const bool has_union_member_groups = encoded.contains("unionMemberGroups");
        const bool has_applicability_context = encoded.contains("applicabilityContext");
        const auto expected_members = 4U + static_cast<std::size_t>(has_enumeration_fingerprint) +
                                      static_cast<std::size_t>(has_union_member_groups) +
                                      static_cast<std::size_t>(has_applicability_context);
        if (encoded.size() != expected_members ||
            (payload.completeness == TypeAggregateCompleteness::partial && has_enumeration_fingerprint) ||
            (payload.completeness == TypeAggregateCompleteness::complete_enumeration && !has_enumeration_fingerprint))
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "An aggregate payload has incompatible optional fields"));
        if (payload.completeness == TypeAggregateCompleteness::complete_enumeration) {
            if (!encoded.at("enumerationFingerprint").is_string())
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                   "A complete aggregate payload is missing its enumeration token"));
            payload.enumeration_fingerprint = encoded.at("enumerationFingerprint").get<std::string>();
        }
        if (has_applicability_context) {
            const auto& context = encoded.at("applicabilityContext");
            if (!context.is_string())
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                   "An aggregate applicability context must be a string"));
            payload.applicability_context = ConditionContextRef{context.get<std::string>()};
        }
        if (has_union_member_groups) {
            const auto& groups = encoded.at("unionMemberGroups");
            if (!groups.is_array() || groups.empty())
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                   "Explicit union member groups must be a nonempty array"));
            payload.explicit_union_member_groups.reserve(groups.size());
            for (const auto& encoded_group : groups) {
                if (!encoded_group.is_array() || encoded_group.size() < 2U ||
                    encoded_group.size() > maximum_type_aggregate_fields)
                    return std::unexpected(
                        Error::make(DiagnosticCode::event_corrupt,
                                    "An explicit union member group must contain at least two bounded field IDs"));
                TypeAggregateUnionMemberGroup group;
                group.field_hypothesis_ids.reserve(encoded_group.size());
                for (const auto& encoded_id : encoded_group) {
                    if (!encoded_id.is_string())
                        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                           "Explicit union member hypothesis IDs must be strings"));
                    group.field_hypothesis_ids.emplace_back(encoded_id.get<std::string>());
                }
                payload.explicit_union_member_groups.push_back(std::move(group));
            }
        }
        const auto& field_ids = encoded.at("fieldHypothesisIds");
        if (field_ids.size() > maximum_type_aggregate_fields)
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "An aggregate payload contains too many fields"));
        payload.field_hypothesis_ids.reserve(field_ids.size());
        for (const auto& encoded_id : field_ids) {
            if (!encoded_id.is_string())
                return std::unexpected(
                    Error::make(DiagnosticCode::event_corrupt, "Aggregate field hypothesis IDs must be strings"));
            payload.field_hypothesis_ids.emplace_back(encoded_id.get<std::string>());
        }
        const auto canonical = encode_type_aggregate_hypothesis_payload(payload);
        if (!canonical || *canonical != bytes)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "An aggregate payload is invalid or not in canonical JSON form"));
        return payload;
    } catch (const std::exception& exception) {
        // Keep parser internals and any input fragments out of durable diagnostics; the stable public category is
        // enough.
        static_cast<void>(exception);
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "An aggregate payload contains malformed JSON"));
    }
}

/// Checks exact aggregate membership and rejects conditional evidence that cannot support the selected claim.
/// @param input Aggregate record and the exact member records decoded from one pinned registry or event batch.
/// @return Success when the record is canonical and every overlap belongs to an explicit same-offset group;
/// otherwise a diagnostic.
Result<void> validate_type_aggregate_hypothesis_record(const TypeAggregateValidationInput& input) {
    const auto& record = input.record;
    const auto field_records = input.field_records;
    if (record.identity.kind != type_aggregate_hypothesis_kind || record.identity.subject.empty())
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "An aggregate hypothesis has an invalid kind or nominated type subject"));
    const auto payload = decode_type_aggregate_hypothesis_payload(record.identity.payload_key);
    if (!payload)
        return std::unexpected(payload.error());
    if (record.identity.required_references != payload->field_hypothesis_ids ||
        field_records.size() != payload->field_hypothesis_ids.size())
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt,
                        "An aggregate must require exactly the field hypotheses named in its canonical payload"));

    const auto canonical = HypothesisRecord::create(record.identity);
    if (canonical.id != record.id || canonical.canonical_key != record.canonical_key)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "An aggregate hypothesis ID does not match its canonical identity"));

    std::vector<const HypothesisRecord*> ordered_fields;
    ordered_fields.reserve(field_records.size());
    for (const auto& field : field_records)
        ordered_fields.push_back(&field);
    std::ranges::sort(ordered_fields, {}, [](const HypothesisRecord* field) { return field->id.value(); });
    std::map<std::string, StructFieldHypothesisPayload> decoded_fields;
    for (std::size_t index = 0; index < ordered_fields.size(); ++index) {
        const auto& field = *ordered_fields[index];
        if (field.id != payload->field_hypothesis_ids[index])
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt,
                            "Aggregate field records do not match the exact canonical membership set"));
        if (const auto valid = validate_struct_field_hypothesis_record(field); !valid)
            return std::unexpected(valid.error());
        const auto field_payload = decode_struct_field_hypothesis_payload(field.identity.payload_key);
        const bool is_unconditional = field_payload && !field_payload->guard_expression &&
                                      field_payload->condition_context.empty();
        const bool is_exact_conditional = field_payload &&
                                          (field_payload->guard_expression ||
                                           !field_payload->condition_context.empty()) &&
                                          field_payload->guard_precision == GuardPrecision::exact &&
                                          (!field_payload->guard_expression ||
                                           !field_payload->condition_context.empty());
        const bool conditional_claim_is_allowed = payload->completeness == TypeAggregateCompleteness::partial &&
                                                  is_exact_conditional;
        if (!field_payload || field.identity.scope != record.identity.scope ||
            field_payload->type_subject != field.identity.subject ||
            (!is_unconditional && !conditional_claim_is_allowed))
            return std::unexpected(Error::make(
                DiagnosticCode::resource_mismatch,
                "A structure member must be unconditional, or an exact guarded/contextual member of a partial "
                "candidate in the same scope"));
        if (field_payload->byte_offset > std::numeric_limits<std::uint64_t>::max() - field_payload->storage_width_bytes)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "A structure field range exceeds the supported byte-offset domain"));
        decoded_fields.emplace(field.id.value(), *field_payload);
    }

    // A union group is explicit hypothesis content; overlap without a same-group declaration remains rejected.
    std::map<std::string, std::size_t> union_group_by_field;
    for (std::size_t group_index = 0U; group_index < payload->explicit_union_member_groups.size(); ++group_index) {
        const auto& group = payload->explicit_union_member_groups[group_index];
        std::optional<std::uint64_t> shared_offset;
        for (const auto& field_id : group.field_hypothesis_ids) {
            const auto member = decoded_fields.find(field_id.value());
            if (member == decoded_fields.end())
                return std::unexpected(
                    Error::make(DiagnosticCode::event_corrupt,
                                "An explicit union group references a field outside the aggregate membership set"));
            if (shared_offset && *shared_offset != member->second.byte_offset)
                return std::unexpected(Error::make(
                    DiagnosticCode::invalid_argument, "Explicit union alternatives must begin at the same byte offset",
                    "Group only overlapping field hypotheses for the same storage slot."));
            shared_offset = member->second.byte_offset;
            if (!union_group_by_field.emplace(field_id.value(), group_index).second)
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument,
                                "A field hypothesis cannot appear in more than one explicit union group"));
        }
    }

    // Sort by start so each field only checks later ranges that could still overlap it.
    std::ranges::sort(ordered_fields, {}, [](const HypothesisRecord* field) {
        const auto payload = decode_struct_field_hypothesis_payload(field->identity.payload_key);
        return std::pair{payload->byte_offset, field->id.value()};
    });
    for (std::size_t left_index = 0U; left_index < ordered_fields.size(); ++left_index) {
        const auto* left_record = ordered_fields[left_index];
        const auto& left = decoded_fields.at(left_record->id.value());
        const auto left_end = left.byte_offset + left.storage_width_bytes;
        for (std::size_t right_index = left_index + 1U; right_index < ordered_fields.size(); ++right_index) {
            const auto* right_record = ordered_fields[right_index];
            const auto& right = decoded_fields.at(right_record->id.value());
            if (right.byte_offset >= left_end)
                break;
            const auto left_group = union_group_by_field.find(left_record->id.value());
            const auto right_group = union_group_by_field.find(right_record->id.value());
            if (left_group == union_group_by_field.end() || right_group == union_group_by_field.end() ||
                left_group->second != right_group->second)
                return std::unexpected(Error::make(
                    DiagnosticCode::invalid_argument,
                    std::format("Overlapping field observations at +0x{:x} (width {}) and +0x{:x} (width {}) "
                                "require one explicit union member group",
                                left.byte_offset, left.storage_width_bytes, right.byte_offset,
                                right.storage_width_bytes),
                    "Keep conflicting observations separate unless the user explicitly groups them as union members."));
        }
    }
    return {};
}

/// Creates one deterministic partial structure after validating its exact member set and nominated subject.
/// @param input Stable type subject, borrowed member span, and shared scope for the new immutable proposal.
/// @return Canonical aggregate proposition, or a diagnostic when the member set is unsafe or out of bounds.
Result<HypothesisRecord> create_partial_type_aggregate_hypothesis_record(const TypeAggregateCreationInput& input) {
    const auto& type_subject = input.type_subject;
    const auto field_records = input.field_records;
    const auto& scope = input.scope;
    if (type_subject.empty() || field_records.empty() || field_records.size() > maximum_type_aggregate_fields)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
                        "A partial structure needs a stable subject and a bounded nonempty field set"));
    if (input.completeness != TypeAggregateCompleteness::partial || input.enumeration_fingerprint)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "The partial aggregate factory cannot assert complete enumeration"));
    std::vector<HypothesisId> field_ids;
    field_ids.reserve(field_records.size());
    for (const auto& field : field_records)
        field_ids.push_back(field.id);
    TypeAggregateHypothesisPayload payload{
        TypeAggregateLayoutKind::structure,
        TypeAggregateCompleteness::partial,
        std::move(field_ids),
        std::nullopt,
        {input.explicit_union_member_groups.begin(), input.explicit_union_member_groups.end()},
        input.applicability_context};
    auto encoded = encode_type_aggregate_hypothesis_payload(payload);
    if (!encoded)
        return std::unexpected(encoded.error());

    const auto record =
        HypothesisRecord::create(HypothesisIdentity{std::string{type_aggregate_hypothesis_kind}, type_subject,
                                                    std::move(*encoded), scope, payload.field_hypothesis_ids});
    if (const auto valid = validate_type_aggregate_hypothesis_record({record, field_records}); !valid)
        return std::unexpected(valid.error());
    return record;
}

/// Creates one deterministic complete structure after validating its exact members, groups, and query token.
/// @param input Stable nominated subject, borrowed member span, and common scope for the new immutable proposal.
/// @param enumeration_fingerprint Membership-only fingerprint emitted by the same complete pinned query.
/// @return Canonical complete aggregate, or a diagnostic when the field set, groups, or token do not meet the contract.
Result<HypothesisRecord> create_complete_type_aggregate_hypothesis_record(const TypeAggregateCreationInput& input,
                                                                          const std::string& enumeration_fingerprint) {
    const auto field_records = input.field_records;
    if (input.type_subject.empty() || field_records.empty() || field_records.size() > maximum_type_aggregate_fields ||
        !is_valid_enumeration_fingerprint(enumeration_fingerprint) || !input.applicability_context.empty())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A complete structure needs a stable subject, bounded fields, and a valid "
                                           "enumeration fingerprint"));

    std::vector<HypothesisId> field_ids;
    field_ids.reserve(field_records.size());
    for (const auto& field : field_records)
        field_ids.push_back(field.id);
    TypeAggregateHypothesisPayload payload{
        TypeAggregateLayoutKind::structure,
        TypeAggregateCompleteness::complete_enumeration,
        std::move(field_ids),
        enumeration_fingerprint,
        {input.explicit_union_member_groups.begin(), input.explicit_union_member_groups.end()}};
    auto encoded = encode_type_aggregate_hypothesis_payload(payload);
    if (!encoded)
        return std::unexpected(encoded.error());

    const auto record =
        HypothesisRecord::create(HypothesisIdentity{std::string{type_aggregate_hypothesis_kind}, input.type_subject,
                                                    std::move(*encoded), input.scope, payload.field_hypothesis_ids});
    if (const auto valid = validate_type_aggregate_hypothesis_record({record, field_records}); !valid)
        return std::unexpected(valid.error());
    return record;
}

/// Creates one deterministic conjunction proving the exact fields and their SameType reachability to the root.
/// @param input Canonical aggregate, exact fields, and relation rows from one chosen sufficient proof route.
/// @return Direct-field or SameType-route recipe, or a diagnostic when the exact evidence cannot justify the layout.
Result<DerivationRecord> create_type_aggregate_support_derivation(const TypeAggregateSupportInput& input) {
    const auto& aggregate = input.aggregate;
    const auto payload = decode_type_aggregate_hypothesis_payload(aggregate.identity.payload_key);
    if (aggregate.identity.kind != type_aggregate_hypothesis_kind || !payload ||
        aggregate.identity.required_references != payload->field_hypothesis_ids || aggregate.identity.subject.empty())
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "An aggregate support recipe needs a canonical aggregate record"));
    if (const auto valid = validate_type_aggregate_hypothesis_record({aggregate, input.field_records}); !valid)
        return std::unexpected(valid.error());

    bool has_related_subject{};
    for (const auto& field : input.field_records)
        has_related_subject = has_related_subject || field.identity.subject != aggregate.identity.subject;
    if (input.relation_records.empty()) {
        if (has_related_subject)
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch,
                            "Fields from another type subject require explicit SameType relation premises"));
        return DerivationRecord::create(aggregate.id, aggregate_support_rule(*payload, false),
                                        payload->field_hypothesis_ids, aggregate.identity.scope);
    }
    if (!has_related_subject || input.relation_records.size() > maximum_type_aggregate_route_relations)
        return std::unexpected(Error::make(
            DiagnosticCode::invalid_argument,
            "SameType route premises must be bounded and justify at least one field outside the aggregate root"));

    // Every route edge must be an exact, context-free pointee equality in the aggregate's own scope.
    std::map<SubjectRef, std::vector<SubjectRef>> adjacency;
    std::vector<HypothesisId> relation_ids;
    relation_ids.reserve(input.relation_records.size());
    for (const auto& relation_record : input.relation_records) {
        if (!relation_record.identity.scope.empty() && relation_record.identity.scope != aggregate.identity.scope)
            return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                               "A SameType route crosses the aggregate's resource scope"));
        const auto relation = decode_same_type_hypothesis_record(relation_record, false);
        if (!relation)
            return std::unexpected(relation.error());
        const auto& relation_payload = relation->payload;
        if (relation_payload.left.level != TypeInterpretationLevel::pointee ||
            relation_payload.right.level != TypeInterpretationLevel::pointee || relation_payload.guard_expression ||
            relation_payload.condition_context != payload->applicability_context ||
            relation_payload.guard_precision != GuardPrecision::exact)
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch,
                            "An aggregate route requires exact pointee SameType certificates in its exact query context"));
        relation_ids.push_back(relation_record.id);
        adjacency[relation_payload.left.subject].push_back(relation_payload.right.subject);
        adjacency[relation_payload.right.subject].push_back(relation_payload.left.subject);
    }
    std::ranges::sort(relation_ids, {}, [](const HypothesisId& id) { return id.value(); });
    if (std::adjacent_find(relation_ids.begin(), relation_ids.end()) != relation_ids.end())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A SameType route cannot list one relation hypothesis more than once"));

    // A bounded breadth-first closure proves that the route premises connect every member subject to the fixed root.
    std::set<SubjectRef> reachable{aggregate.identity.subject};
    std::vector<SubjectRef> pending{aggregate.identity.subject};
    for (std::size_t next = 0U; next < pending.size(); ++next) {
        const auto adjacent = adjacency.find(pending[next]);
        if (adjacent == adjacency.end())
            continue;
        for (const auto& neighbor : adjacent->second) {
            if (reachable.insert(neighbor).second)
                pending.push_back(neighbor);
        }
    }
    for (const auto& field : input.field_records) {
        if (!reachable.contains(field.identity.subject))
            return std::unexpected(
                Error::make(DiagnosticCode::resource_mismatch,
                            "A SameType route does not connect every aggregate member subject to the nominated root"));
    }
    for (const auto& [subject, neighbors] : adjacency) {
        static_cast<void>(neighbors);
        if (!reachable.contains(subject))
            return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                               "A SameType recipe contains a disconnected relation component"));
    }

    auto premises = payload->field_hypothesis_ids;
    premises.insert(premises.end(), relation_ids.begin(), relation_ids.end());
    return DerivationRecord::create(aggregate.id, aggregate_support_rule(*payload, true), std::move(premises),
                                    aggregate.identity.scope);
}

/// Validates one path and keeps it as a separate sufficient recipe on the transitive relation proposition.
/// @param input Root-to-member SameType conclusion plus the exact route edges returned by one pinned query.
/// @return A deterministic OR-alternative recipe, or a diagnostic when any edge is guarded, context-incompatible,
/// approximate, out of route order, or disconnected.
Result<DerivationRecord> create_type_aggregate_same_type_route_derivation(
    const TypeAggregateSameTypeRouteInput& input) {
    const auto& conclusion_record = input.route_relation;
    const auto conclusion = decode_same_type_hypothesis_record(conclusion_record, false);
    if (!conclusion || conclusion_record.identity.kind != same_type_hypothesis_kind ||
        conclusion_record.identity.scope.empty() || conclusion->payload.left.level != TypeInterpretationLevel::pointee ||
        conclusion->payload.right.level != TypeInterpretationLevel::pointee || conclusion->payload.guard_expression ||
        conclusion->payload.guard_precision != GuardPrecision::exact ||
        conclusion->payload.left.subject == conclusion->payload.right.subject || input.relation_records.empty())
        return std::unexpected(Error::make(
            DiagnosticCode::resource_mismatch,
            "A transitive aggregate route must conclude one exact scoped unconditional pointee SameType relation"));

    if (input.relation_records.size() > maximum_type_aggregate_same_type_route_edges)
        return std::unexpected(Error::make(
            DiagnosticCode::resource_unavailable,
            "A SameType route exceeds the bounded number of relation premises"));

    std::vector<HypothesisId> relation_ids;
    relation_ids.reserve(input.relation_records.size());
    std::map<std::string, SameTypeHypothesisPayload> route_edges_by_id;
    for (const auto& relation_record : input.relation_records) {
        if (relation_record.id == conclusion_record.id || relation_record.identity.kind != same_type_hypothesis_kind ||
            (!relation_record.identity.scope.empty() && relation_record.identity.scope != conclusion_record.identity.scope))
            return std::unexpected(Error::make(
                DiagnosticCode::resource_mismatch,
                "A transitive SameType route cannot depend on itself or cross resource scopes"));
        const auto relation = decode_same_type_hypothesis_record(relation_record, false);
        if (!relation || relation->payload.left.level != TypeInterpretationLevel::pointee ||
            relation->payload.right.level != TypeInterpretationLevel::pointee || relation->payload.guard_expression ||
            relation->payload.guard_precision != GuardPrecision::exact ||
            (conclusion->payload.condition_context.empty() && !relation->payload.condition_context.empty()))
            return std::unexpected(Error::make(
                DiagnosticCode::resource_mismatch,
                "Every transitive SameType route premise must be exact, pointee-scoped, and cannot add context to a "
                "context-free route"));
        if (!route_edges_by_id.emplace(relation_record.id.value(), relation->payload).second)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "A transitive SameType route repeats one relation premise"));
        relation_ids.push_back(relation_record.id);
    }

    std::vector<HypothesisId> sorted_relation_ids = relation_ids;
    std::ranges::sort(sorted_relation_ids);
    std::vector<HypothesisId> ordered_relation_ids;
    std::string recipe_key{type_aggregate_same_type_route_rule_version};
    if (conclusion->payload.condition_context.empty()) {
        ordered_relation_ids = sorted_relation_ids;
        if (!input.existing_recipe_key.empty() && input.existing_recipe_key != recipe_key)
            return std::unexpected(Error::make(
                DiagnosticCode::event_corrupt,
                "A context-free SameType route must retain its unordered recipe identity"));
    } else {
        if (input.existing_recipe_key.empty()) {
            // New contextual proofs arrive in source-to-target query order; the generic derivation codec treats AND
            // premises as a set, so the route rule key independently preserves this traversal sequence.
            ordered_relation_ids = relation_ids;
        } else {
            const auto decoded_order = decode_contextual_route_order(input.existing_recipe_key, sorted_relation_ids);
            if (!decoded_order)
                return std::unexpected(decoded_order.error());
            ordered_relation_ids = *decoded_order;
        }
        recipe_key = encode_contextual_route_order(sorted_relation_ids, ordered_relation_ids);
        if (recipe_key.empty() ||
            (!input.existing_recipe_key.empty() && input.existing_recipe_key != recipe_key))
            return std::unexpected(Error::make(
                DiagnosticCode::event_corrupt,
                "A contextual SameType route does not have a canonical ordered-path identity"));

        // Context composition is path-sensitive: preserve the query's ordered route and require its first
        // context-specific edge to match the requested caller. Later edges may carry independent callsite contexts.
        const auto ordered_path_connects = [&](const SubjectRef& start, const SubjectRef& target) {
            auto current = start;
            std::set<SubjectRef> visited{current};
            bool start_context_satisfied{};
            for (const auto& ordered_id : ordered_relation_ids) {
                const auto& edge = route_edges_by_id.at(ordered_id.value());
                SubjectRef next;
                if (edge.left.subject == current)
                    next = edge.right.subject;
                else if (edge.right.subject == current)
                    next = edge.left.subject;
                else
                    return false;
                if (!edge.condition_context.empty()) {
                    if (!start_context_satisfied && edge.condition_context != conclusion->payload.condition_context)
                        return false;
                    start_context_satisfied = true;
                }
                if (!visited.insert(next).second)
                    return false;
                current = std::move(next);
            }
            return current == target;
        };
        // SameType endpoints are canonicalized symmetrically, so the query's root can be either stored endpoint.
        if (!ordered_path_connects(conclusion->payload.left.subject, conclusion->payload.right.subject) &&
            !ordered_path_connects(conclusion->payload.right.subject, conclusion->payload.left.subject))
            return std::unexpected(Error::make(
                DiagnosticCode::resource_mismatch,
                "A contextual SameType route must connect its exact endpoints in one ordered direction and match its "
                "starting context"));
    }
    if (conclusion->payload.condition_context.empty()) {
        std::map<SubjectRef, std::vector<SubjectRef>> adjacency;
        for (const auto& [relation_id, edge] : route_edges_by_id) {
            static_cast<void>(relation_id);
            adjacency[edge.left.subject].push_back(edge.right.subject);
            adjacency[edge.right.subject].push_back(edge.left.subject);
        }
        std::set<SubjectRef> reachable{conclusion->payload.left.subject};
        std::vector<SubjectRef> pending{conclusion->payload.left.subject};
        for (std::size_t next = 0U; next < pending.size(); ++next) {
            const auto adjacent = adjacency.find(pending[next]);
            if (adjacent == adjacency.end())
                continue;
            for (const auto& neighbor : adjacent->second)
                if (reachable.insert(neighbor).second)
                    pending.push_back(neighbor);
        }
        if (!reachable.contains(conclusion->payload.right.subject))
            return std::unexpected(Error::make(
                DiagnosticCode::resource_mismatch,
                "SameType route premises do not connect the transitive relation's exact endpoints"));
        for (const auto& [subject, neighbors] : adjacency) {
            static_cast<void>(neighbors);
            if (!reachable.contains(subject))
                return std::unexpected(Error::make(
                    DiagnosticCode::resource_mismatch,
                    "A transitive SameType route contains a disconnected relation component"));
        }
    }

    return DerivationRecord::create(conclusion_record.id, std::move(recipe_key), std::move(relation_ids),
                                    conclusion_record.identity.scope);
}

} // namespace recode::core
