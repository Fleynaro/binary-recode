// Module purpose: This module defines a complete, replayable analyzer-reference output set. The event owns exact
// producer scope and read provenance so a successful replacement can retire only that producer's prior rows.
module recode.core.events.reference;

import std;
import recode.core.address;
import recode.core.digest;
import recode.core.reference;
import recode.core.events.event;

namespace recode::core::events::analyzer_reference_event_detail {

/// Appends a length-framed value so variable strings cannot collide in stable identities.
/// @param output Canonical identity material being assembled.
/// @param value Exact value appended with an unambiguous byte length.
static void append_component(std::string& output, std::string_view value) {
    output += std::to_string(value.size());
    output.push_back(':');
    output.append(value);
}

/// Returns the stable spelling for a reference kind in durable event payloads.
/// @param kind Typed reference relation being encoded.
/// @return Versioned text-independent kind name.
[[nodiscard]] static std::string_view kind_name(core::ReferenceKind kind) noexcept {
    return core::reference_kind_name(kind);
}

/// Parses the stable spelling for a reference kind without relying on enum declaration order.
/// @param value Event text naming one supported reference kind.
/// @return The typed kind, or no value for an unknown spelling.
[[nodiscard]] static std::optional<core::ReferenceKind> parse_kind(std::string_view value) noexcept {
    static constexpr std::array values{
        std::pair{"fallthrough", core::ReferenceKind::fallthrough},
        std::pair{"conditional_jump", core::ReferenceKind::conditional_jump},
        std::pair{"unconditional_jump", core::ReferenceKind::unconditional_jump},
        std::pair{"conditional_call", core::ReferenceKind::conditional_call},
        std::pair{"unconditional_call", core::ReferenceKind::unconditional_call},
        std::pair{"computed_jump", core::ReferenceKind::computed_jump},
        std::pair{"computed_call", core::ReferenceKind::computed_call},
        std::pair{"data", core::ReferenceKind::data},
        std::pair{"scalar", core::ReferenceKind::scalar},
        std::pair{"stack", core::ReferenceKind::stack},
        std::pair{"external", core::ReferenceKind::external},
        std::pair{"read", core::ReferenceKind::read},
        std::pair{"write", core::ReferenceKind::write},
        std::pair{"read_write", core::ReferenceKind::read_write},
        std::pair{"read_indirect", core::ReferenceKind::read_indirect},
        std::pair{"write_indirect", core::ReferenceKind::write_indirect},
        std::pair{"read_write_indirect", core::ReferenceKind::read_write_indirect},
        std::pair{"parameter", core::ReferenceKind::parameter},
        std::pair{"indirection", core::ReferenceKind::indirection},
        std::pair{"call_override_unconditional", core::ReferenceKind::call_override_unconditional},
        std::pair{"jump_override_unconditional", core::ReferenceKind::jump_override_unconditional},
        std::pair{"callother_override_call", core::ReferenceKind::callother_override_call},
        std::pair{"callother_override_jump", core::ReferenceKind::callother_override_jump},
        std::pair{"thunk", core::ReferenceKind::thunk},
        std::pair{"external_reference", core::ReferenceKind::external_reference},
        std::pair{"conditional_computed_jump", core::ReferenceKind::conditional_computed_jump},
        std::pair{"conditional_computed_call", core::ReferenceKind::conditional_computed_call},
        std::pair{"data_indirect", core::ReferenceKind::data_indirect},
    };
    const auto found = std::ranges::find(values, value, [](const auto& item) { return std::string_view{item.first}; });
    return found == values.end() ? std::nullopt : std::optional{found->second};
}

/// Parses the source-priority classification retained independently from analyzer provenance text.
/// @param value Event token naming the source class.
/// @return A known source class, or no value for an unsupported token.
[[nodiscard]] static std::optional<core::ReferenceOrigin> parse_origin(std::string_view value) noexcept {
    if (value == "default") return core::ReferenceOrigin::default_origin;
    if (value == "analysis") return core::ReferenceOrigin::analysis;
    if (value == "imported") return core::ReferenceOrigin::imported;
    if (value == "user_defined") return core::ReferenceOrigin::user_defined;
    if (value == "ai") return core::ReferenceOrigin::ai;
    return std::nullopt;
}

/// Parses the address-space or specialized target representation retained by the reference.
/// @param value Event token naming a reference location subtype.
/// @return A known target representation, or no value for an unsupported token.
[[nodiscard]] static std::optional<core::ReferenceLocationKind> parse_location_kind(std::string_view value) noexcept {
    if (value == "memory") return core::ReferenceLocationKind::memory;
    if (value == "offset_memory") return core::ReferenceLocationKind::offset_memory;
    if (value == "shifted_memory") return core::ReferenceLocationKind::shifted_memory;
    if (value == "stack") return core::ReferenceLocationKind::stack;
    if (value == "register") return core::ReferenceLocationKind::register_location;
    if (value == "external") return core::ReferenceLocationKind::external;
    return std::nullopt;
}

/// Returns the stable spelling for a reference access direction.
/// @param access Query-visible access direction being encoded.
/// @return Versioned text-independent access name.
[[nodiscard]] static std::string_view access_name(core::ReferenceAccess access) noexcept {
    switch (access) {
        case core::ReferenceAccess::unspecified:
            return "unspecified";
        case core::ReferenceAccess::read:
            return "read";
        case core::ReferenceAccess::write:
            return "write";
        case core::ReferenceAccess::read_write:
            return "read_write";
    }
    return "unknown";
}

/// Parses the stable spelling for a reference access direction.
/// @param value Event text naming one supported access direction.
/// @return The typed access, or no value for an unknown spelling.
[[nodiscard]] static std::optional<core::ReferenceAccess> parse_access(std::string_view value) noexcept {
    if (value == "unspecified")
        return core::ReferenceAccess::unspecified;
    if (value == "read")
        return core::ReferenceAccess::read;
    if (value == "write")
        return core::ReferenceAccess::write;
    if (value == "read_write")
        return core::ReferenceAccess::read_write;
    return std::nullopt;
}

/// Appends an address to canonical identity material without dropping its address space.
/// @param output Canonical identity material being assembled.
/// @param address Address whose space and offset contribute to row identity.
static void append_address(std::string& output, const core::Address& address) {
    append_component(output, address.space.name());
    append_component(output, std::to_string(address.offset));
}

/// Appends stable address, relation, and ownership facts before the richer current location fields.
/// @param output Canonical identity material being assembled.
/// @param reference Reference row whose core query meaning contributes to its current identity.
static void append_reference_base_identity(std::string& output, const core::Reference& reference) {
    append_address(output, reference.source);
    append_component(output, reference.target ? "1" : "0");
    if (reference.target)
        append_address(output, *reference.target);
    append_component(output, reference.target_entity ? reference.target_entity->value() : std::string_view{});
    append_component(output, reference.operand_index ? std::to_string(*reference.operand_index) : std::string_view{});
    append_component(output, kind_name(reference.kind));
    append_component(output, reference.primary ? "1" : "0");
    append_component(output, reference.source_reference ? "1" : "0");
    append_component(output, reference.flow_override ? "1" : "0");
    if (reference.flow_override) {
        append_address(output, reference.flow_override->address);
        append_component(output, reference.flow_override->kind);
        append_component(output, reference.flow_override->target ? "1" : "0");
        if (reference.flow_override->target)
            append_address(output, *reference.flow_override->target);
    }
    append_component(output, reference.stack_offset ? std::to_string(*reference.stack_offset) : std::string_view{});
    append_component(output, reference.external ? "1" : "0");
    append_component(output, reference.entry_point ? "1" : "0");
    append_component(output, access_name(reference.access));
    append_component(output, reference.provenance);
}

/// Appends current location and source metadata after the core query facts.
/// @param output Canonical identity material being assembled.
/// @param reference Reference row whose richer source and target facts contribute to identity.
static void append_reference_identity(std::string& output, const core::Reference& reference) {
    append_reference_base_identity(output, reference);
    append_component(output, core::reference_origin_name(reference.origin));
    append_component(output, core::reference_location_kind_name(reference.location_kind));
    append_component(output, reference.offset ? std::to_string(*reference.offset) : std::string_view{});
    append_component(output, reference.shift ? std::to_string(*reference.shift) : std::string_view{});
    append_component(output, reference.location_name);
}

/// Reads one required event field without accepting absent or empty identities.
/// @param fields Decoded escaped field map from the event payload.
/// @param key Required field name under validation.
/// @return Field value or an event-corruption diagnostic.
[[nodiscard]] static core::Result<std::string> required_text(const std::map<std::string, std::string>& fields,
                                                              std::string_view key) {
    const auto found = fields.find(std::string{key});
    if (found == fields.end() || found->second.empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Analyzer reference-set event is missing " + std::string{key}));
    return found->second;
}

/// Parses one unsigned decimal field using the event format's canonical spelling.
/// @param fields Decoded escaped field map from the event payload.
/// @param key Required field name under validation.
/// @return Parsed value or an event-corruption diagnostic.
[[nodiscard]] static core::Result<std::uint64_t> required_unsigned(
    const std::map<std::string, std::string>& fields, std::string_view key) {
    const auto text = required_text(fields, key);
    if (!text)
        return std::unexpected(text.error());
    std::uint64_t value{};
    const auto [end, error] = std::from_chars(text->data(), text->data() + text->size(), value);
    if (error != std::errc{} || end != text->data() + text->size() || std::to_string(value) != *text)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Analyzer reference-set event contains a noncanonical number"));
    return value;
}

/// Parses one signed decimal field using the event format's canonical spelling.
/// @param fields Decoded escaped field map from the event payload.
/// @param key Required field name under validation.
/// @return Parsed value or an event-corruption diagnostic.
[[nodiscard]] static core::Result<std::int64_t> required_signed(
    const std::map<std::string, std::string>& fields, std::string_view key) {
    const auto text = required_text(fields, key);
    if (!text)
        return std::unexpected(text.error());
    std::int64_t value{};
    const auto [end, error] = std::from_chars(text->data(), text->data() + text->size(), value);
    if (error != std::errc{} || end != text->data() + text->size() || std::to_string(value) != *text)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Analyzer reference-set event contains a noncanonical integer"));
    return value;
}

/// Parses one required event boolean using only its two canonical spellings.
/// @param fields Decoded escaped field map from the event payload.
/// @param key Required field name under validation.
/// @return Boolean value or an event-corruption diagnostic.
[[nodiscard]] static core::Result<bool> required_boolean(const std::map<std::string, std::string>& fields,
                                                          std::string_view key) {
    const auto text = required_text(fields, key);
    if (!text || (*text != "0" && *text != "1"))
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Analyzer reference-set event contains an invalid boolean"));
    return *text == "1";
}

} // namespace recode::core::events::analyzer_reference_event_detail

namespace recode::core::events {

/// Creates the deterministic row identity for one producer-owned reference.
/// @param scope Stable resource identity to which the complete producer set belongs.
/// @param producer_id Stable producer namespace that owns this row.
/// @param reference Query-visible reference facts used to derive the identity.
/// @return A versioned SHA-256 entity ID stable across reruns and replay.
[[nodiscard]] EntityId analyzer_reference_row_id(std::string_view scope, std::string_view producer_id,
                                                         const core::Reference& reference) {
    std::string identity{"analyzer-reference-row.v2"};
    analyzer_reference_event_detail::append_component(identity, scope);
    analyzer_reference_event_detail::append_component(identity, producer_id);
    analyzer_reference_event_detail::append_reference_identity(identity, reference);
    return EntityId{"analyzer-reference.v2:" + core::sha256_digest_hex(identity)};
}

/// Returns the stable projection provenance owned by one analyzer reference producer and resource.
/// @param scope Stable resource identity to which the complete producer set belongs.
/// @param producer_id Stable producer namespace that owns the rows.
/// @return Exact provenance value used by replacement reducers to preserve other producers' rows.
[[nodiscard]] std::string analyzer_reference_provenance(std::string_view scope,
                                                               std::string_view producer_id) {
    std::string result{"analyzer-reference-provenance.v1:"};
    analyzer_reference_event_detail::append_component(result, producer_id);
    analyzer_reference_event_detail::append_component(result, scope);
    return result;
}

/// Creates a run-specific identity so a canceled publication cannot be confused with a later replacement.
/// @param scope Stable resource identity whose output set is being replaced.
/// @param producer_id Stable producer namespace that owns the set.
/// @param producer_version Semantic version of the reference-producing behavior and effective profile.
/// @param read_set_fingerprint Fingerprint of the immutable artifact and decoder inputs consumed by the run.
/// @param correlation Operation identity shared by the run and all of its part events.
/// @return Lowercase SHA-256 publication key shared by every part and the manifest.
[[nodiscard]] std::string analyzer_reference_set_publication_id(
    std::string_view scope, std::string_view producer_id, std::string_view producer_version,
    std::string_view read_set_fingerprint, const CorrelationId& correlation) {
    std::string material{"analyzer-reference-set-publication.v1"};
    analyzer_reference_event_detail::append_component(material, scope);
    analyzer_reference_event_detail::append_component(material, producer_id);
    analyzer_reference_event_detail::append_component(material, producer_version);
    analyzer_reference_event_detail::append_component(material, read_set_fingerprint);
    analyzer_reference_event_detail::append_component(material, correlation.value());
    return "reference-set.v1:" + core::sha256_digest_hex(material);
}

/// Builds canonical fields for a reference-set payload.
/// @param scope Stable resource identity whose output set is being replaced.
/// @param producer_id Stable producer namespace used for scoped replacement and idempotency.
/// @param producer_version Semantic version of the reference-producing behavior and effective profile.
/// @param read_set_fingerprint Fingerprint of the immutable artifact and decoder inputs consumed by the run.
/// @param references Reference rows to encode; fields are ordered by stable row identity.
/// @return Canonical payload fields or a diagnostic for invalid identities or rows.
[[nodiscard]] static core::Result<std::map<std::string, std::string>> analyzer_reference_set_fields(
    std::string_view scope, std::string_view producer_id, std::string_view producer_version,
    std::string_view read_set_fingerprint, std::span<const core::Reference> references) {
    using namespace analyzer_reference_event_detail;
    if (scope.empty() || producer_id.empty() || producer_version.empty() || read_set_fingerprint.empty() ||
        references.size() > maximum_analyzer_reference_set_rows)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "A complete analyzer reference set requires bounded rows and nonempty scope, producer, version, and inputs"));

    std::vector<const core::Reference*> ordered;
    ordered.reserve(references.size());
    for (const auto& reference : references) {
        if (reference.id.empty() || reference.source.space.name().empty() ||
            reference.id != analyzer_reference_row_id(scope, producer_id, reference) ||
            reference.provenance != analyzer_reference_provenance(scope, producer_id))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "An analyzer reference row has an invalid stable identity, scope, or producer provenance"));
        ordered.push_back(&reference);
    }
    std::ranges::sort(ordered, {}, [](const auto* reference) { return reference->id.value(); });
    if (std::ranges::adjacent_find(ordered, [](const auto* left, const auto* right) {
            return left->id == right->id;
        }) != ordered.end())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "A complete analyzer reference set contains a duplicate row ID"));

    std::map<std::string, std::string> fields{
        {"payload_schema", "analyzer-reference-set.v2"},
        {"scope", std::string{scope}},
        {"producer_id", std::string{producer_id}},
        {"producer_version", std::string{producer_version}},
        {"read_set_fingerprint", std::string{read_set_fingerprint}},
        {"reference_count", std::to_string(ordered.size())},
    };
    for (std::size_t index = 0; index < ordered.size(); ++index) {
        const auto& reference = *ordered[index];
        const auto prefix = "reference." + std::to_string(index) + ".";
        const auto put = [&](std::string_view name, std::string value) {
            fields.emplace(prefix + std::string{name}, std::move(value));
        };
        put("id", reference.id.value());
        put("source_space", reference.source.space.name());
        put("source_address", std::to_string(reference.source.offset));
        put("target_present", reference.target ? "1" : "0");
        put("target_space", reference.target ? reference.target->space.name() : "");
        put("target_address", reference.target ? std::to_string(reference.target->offset) : "");
        put("target_entity", reference.target_entity ? reference.target_entity->value() : "");
        put("operand_index_present", reference.operand_index ? "1" : "0");
        put("operand_index", reference.operand_index ? std::to_string(*reference.operand_index) : "");
        put("kind", std::string{kind_name(reference.kind)});
        put("origin", std::string{core::reference_origin_name(reference.origin)});
        put("location_kind", std::string{core::reference_location_kind_name(reference.location_kind)});
        put("offset_present", reference.offset ? "1" : "0");
        put("reference_offset", reference.offset ? std::to_string(*reference.offset) : "");
        put("shift_present", reference.shift ? "1" : "0");
        put("reference_shift", reference.shift ? std::to_string(*reference.shift) : "");
        put("location_name", reference.location_name);
        put("primary", reference.primary ? "1" : "0");
        put("source_reference", reference.source_reference ? "1" : "0");
        put("flow_override_present", reference.flow_override ? "1" : "0");
        put("flow_override_space", reference.flow_override ? reference.flow_override->address.space.name() : "");
        put("flow_override_address", reference.flow_override ? std::to_string(reference.flow_override->address.offset)
                                                              : "");
        put("flow_override_kind", reference.flow_override ? reference.flow_override->kind : "");
        put("flow_override_target_present",
            reference.flow_override && reference.flow_override->target ? "1" : "0");
        put("flow_override_target_space",
            reference.flow_override && reference.flow_override->target
                ? reference.flow_override->target->space.name()
                : "");
        put("flow_override_target_address",
            reference.flow_override && reference.flow_override->target
                ? std::to_string(reference.flow_override->target->offset)
                : "");
        put("stack_offset_present", reference.stack_offset ? "1" : "0");
        put("stack_offset", reference.stack_offset ? std::to_string(*reference.stack_offset) : "");
        put("external", reference.external ? "1" : "0");
        put("entry_point", reference.entry_point ? "1" : "0");
        put("access", std::string{access_name(reference.access)});
        put("provenance", reference.provenance);
    }
    return fields;
}

/// Encodes a complete producer-owned reference snapshot as one atomic durable event draft.
/// @param project Project whose projection receives this producer output.
/// @param scope Stable resource identity whose output set is being replaced.
/// @param producer_id Stable producer namespace used for scoped replacement and idempotency.
/// @param producer_version Semantic version of the reference-producing behavior and effective profile.
/// @param read_set_fingerprint Fingerprint of the immutable artifact and decoder inputs consumed by the run.
/// @param references Complete current references; an empty span deliberately withdraws all prior rows in scope.
/// @param correlation Request identity shared by this output and the enclosing analysis operation.
/// @return A bounded event draft or a diagnostic for invalid identities, rows, or payload size.
[[nodiscard]] core::Result<EventDraft> analyzer_reference_set_state_changed(
    const ProjectId& project, std::string scope, std::string producer_id, std::string producer_version,
    std::string read_set_fingerprint, std::span<const core::Reference> references,
    const CorrelationId& correlation) {
    using namespace analyzer_reference_event_detail;
    auto fields = analyzer_reference_set_fields(scope, producer_id, producer_version, read_set_fingerprint, references);
    if (!fields)
        return std::unexpected(fields.error());
    auto payload = encode_fields(*fields);
    if (payload.size() > maximum_analyzer_reference_set_payload_bytes)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "The complete analyzer reference set exceeds the 32 MiB durable event budget",
            "Reduce the analyzer scope or publish a bounded complete-set format before retrying."));
    std::string aggregate_material{"analyzer-reference-set-aggregate.v1"};
    append_component(aggregate_material, scope);
    append_component(aggregate_material, producer_id);
    return EventDraft{project,
                      "analyzer_reference_set",
                      "analyzer-reference-set.v1:" + core::sha256_digest_hex(aggregate_material),
                      std::string{analyzer_reference_set_state_changed_event_type},
                      analyzer_reference_event_schema_version,
                      correlation,
                      std::nullopt,
                      "legacy_analysis",
                      "analyzer-reference-set-sha256-v2:" + core::sha256_digest_hex(payload),
                      std::move(payload)};
}

/// Validates and decodes canonical fields for a complete analyzer reference set.
/// @param fields Already-decoded canonical event fields.
/// @return Validated producer replacement or an event-corruption diagnostic.
[[nodiscard]] static core::Result<AnalyzerReferenceSet> decode_analyzer_reference_set_fields(
    const std::map<std::string, std::string>& fields) {
    using namespace analyzer_reference_event_detail;
    auto schema = required_text(fields, "payload_schema");
    auto scope = required_text(fields, "scope");
    auto producer = required_text(fields, "producer_id");
    auto version = required_text(fields, "producer_version");
    auto read_set = required_text(fields, "read_set_fingerprint");
    auto count = required_unsigned(fields, "reference_count");
    if (!schema || !scope || !producer || !version || !read_set || !count || *schema != "analyzer-reference-set.v2" ||
        *count > maximum_analyzer_reference_set_rows)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Analyzer reference-set header is invalid or over budget"));
    constexpr std::size_t fields_per_reference{32U};
    if (fields.size() != 6U + static_cast<std::size_t>(*count) * fields_per_reference)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Analyzer reference-set event has incomplete or unknown row fields"));

    AnalyzerReferenceSet result{std::move(*scope), std::move(*producer), std::move(*version), std::move(*read_set), {}};
    result.references.reserve(static_cast<std::size_t>(*count));
    for (std::uint64_t index = 0; index < *count; ++index) {
        const auto prefix = "reference." + std::to_string(index) + ".";
        const auto key = [&](std::string_view name) { return prefix + std::string{name}; };
        const auto text = [&](std::string_view name) { return required_text(fields, key(name)); };
        const auto boolean = [&](std::string_view name) { return required_boolean(fields, key(name)); };
        const auto number = [&](std::string_view name) { return required_unsigned(fields, key(name)); };
        auto id = text("id");
        auto source_space = text("source_space");
        auto source_address = number("source_address");
        auto target_present = boolean("target_present");
        auto target_space = fields.find(key("target_space"));
        auto target_address = fields.find(key("target_address"));
        auto target_entity = fields.find(key("target_entity"));
        auto operand_present = boolean("operand_index_present");
        auto operand_index = fields.find(key("operand_index"));
        auto kind_text = text("kind");
        core::Result<std::string> origin_text{std::string{"analysis"}};
        core::Result<std::string> location_kind_text{std::string{"memory"}};
        core::Result<bool> offset_present{false};
        core::Result<bool> shift_present{false};
        auto offset_value = fields.end();
        auto shift_value = fields.end();
        auto location_name = fields.end();
        // The active event schema requires typed location metadata, so decoding has no legacy fallback.
        origin_text = text("origin");
        location_kind_text = text("location_kind");
        offset_present = boolean("offset_present");
        shift_present = boolean("shift_present");
        offset_value = fields.find(key("reference_offset"));
        shift_value = fields.find(key("reference_shift"));
        location_name = fields.find(key("location_name"));
        auto primary = boolean("primary");
        auto source_reference = boolean("source_reference");
        auto flow_present = boolean("flow_override_present");
        auto flow_space = fields.find(key("flow_override_space"));
        auto flow_address = fields.find(key("flow_override_address"));
        auto flow_kind = fields.find(key("flow_override_kind"));
        auto flow_target_present = boolean("flow_override_target_present");
        auto flow_target_space = fields.find(key("flow_override_target_space"));
        auto flow_target_address = fields.find(key("flow_override_target_address"));
        auto stack_present = boolean("stack_offset_present");
        auto stack_offset = fields.find(key("stack_offset"));
        auto external = boolean("external");
        auto entry_point = boolean("entry_point");
        auto access_text = text("access");
        auto provenance = text("provenance");
        if (!id || !source_space || !source_address || !target_present || target_space == fields.end() ||
            target_address == fields.end() || target_entity == fields.end() || !operand_present ||
            operand_index == fields.end() || !kind_text || !primary || !source_reference || !flow_present ||
            flow_space == fields.end() || flow_address == fields.end() || flow_kind == fields.end() ||
            !flow_target_present || flow_target_space == fields.end() || flow_target_address == fields.end() ||
            !stack_present || stack_offset == fields.end() || !external || !entry_point || !access_text || !provenance)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Analyzer reference-set row is incomplete"));
        const auto kind = parse_kind(*kind_text);
        const auto access = parse_access(*access_text);
        const auto origin = parse_origin(*origin_text);
        const auto location = parse_location_kind(*location_kind_text);
        if (!kind || !access || !origin || !location || source_space->size() > 256U || target_space->second.size() > 256U ||
            provenance->size() > 4096U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Analyzer reference-set row contains an unsupported value"));
        core::Reference reference;
        reference.id = core::EntityId{std::move(*id)};
        reference.source = core::Address{core::AddressSpaceId{std::move(*source_space)}, *source_address};
        if (*target_present) {
            if (target_space->second.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Analyzer reference-set target space is missing"));
            auto parsed_target = required_unsigned(fields, key("target_address"));
            if (!parsed_target)
                return std::unexpected(parsed_target.error());
            reference.target = core::Address{core::AddressSpaceId{target_space->second}, *parsed_target};
        } else if (!target_space->second.empty() || !target_address->second.empty()) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Absent analyzer reference target carries address data"));
        }
        if (!target_entity->second.empty())
            reference.target_entity = core::EntityId{target_entity->second};
        if (*operand_present) {
            auto parsed_operand = required_unsigned(fields, key("operand_index"));
            if (!parsed_operand || *parsed_operand > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Analyzer reference operand index is invalid"));
            reference.operand_index = static_cast<std::uint32_t>(*parsed_operand);
        } else if (!operand_index->second.empty()) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Absent analyzer operand index carries a value"));
        }
        reference.kind = *kind;
        reference.origin = *origin;
        reference.location_kind = *location;
        if (!offset_present || !shift_present || offset_value == fields.end() || shift_value == fields.end() ||
            location_name == fields.end() || location_name->second.size() > 256U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Analyzer reference location metadata is incomplete"));
        if (*offset_present) {
            auto parsed_offset = required_signed(fields, key("reference_offset"));
            if (!parsed_offset)
                return std::unexpected(parsed_offset.error());
            reference.offset = *parsed_offset;
        } else if (!offset_value->second.empty()) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Absent reference offset carries a value"));
        }
        if (*shift_present) {
            auto parsed_shift = required_unsigned(fields, key("reference_shift"));
            if (!parsed_shift || *parsed_shift > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Analyzer reference shift is invalid"));
            reference.shift = static_cast<std::uint32_t>(*parsed_shift);
        } else if (!shift_value->second.empty()) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Absent reference shift carries a value"));
        }
        reference.location_name = std::move(location_name->second);
        reference.primary = *primary;
        reference.source_reference = *source_reference;
        if (*flow_present) {
            if (flow_space->second.empty() || flow_kind->second.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Analyzer flow override is incomplete"));
            auto parsed_flow_address = required_unsigned(fields, key("flow_override_address"));
            if (!parsed_flow_address)
                return std::unexpected(parsed_flow_address.error());
            core::FlowOverride override_value{core::Address{core::AddressSpaceId{flow_space->second},
                                                             *parsed_flow_address},
                                               flow_kind->second,
                                               std::nullopt};
            if (*flow_target_present) {
                if (flow_target_space->second.empty())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Analyzer flow override target space is missing"));
                auto parsed_target = required_unsigned(fields, key("flow_override_target_address"));
                if (!parsed_target)
                    return std::unexpected(parsed_target.error());
                override_value.target = core::Address{core::AddressSpaceId{flow_target_space->second},
                                                      *parsed_target};
            } else if (!flow_target_space->second.empty() || !flow_target_address->second.empty()) {
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Absent flow override target carries address data"));
            }
            reference.flow_override = std::move(override_value);
        } else if (!flow_space->second.empty() || !flow_address->second.empty() || !flow_kind->second.empty() ||
                   *flow_target_present || !flow_target_space->second.empty() || !flow_target_address->second.empty()) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Absent flow override carries metadata"));
        }
        if (*stack_present) {
            auto parsed_offset = required_signed(fields, key("stack_offset"));
            if (!parsed_offset)
                return std::unexpected(parsed_offset.error());
            reference.stack_offset = *parsed_offset;
        } else if (!stack_offset->second.empty()) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Absent stack offset carries a value"));
        }
        reference.external = *external;
        reference.entry_point = *entry_point;
        reference.access = *access;
        reference.provenance = std::move(*provenance);
        const auto expected_id = analyzer_reference_row_id(result.scope, result.producer_id, reference);
        if (reference.id != expected_id ||
            reference.provenance != analyzer_reference_provenance(result.scope, result.producer_id) ||
            (!result.references.empty() && result.references.back().id.value() >= reference.id.value()))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Analyzer reference-set row identity, ownership, or canonical order is invalid"));
        result.references.push_back(std::move(reference));
    }
    return result;
}

/// Decodes one complete analyzer reference snapshot from its bounded canonical event payload.
/// @param event_type Event spelling selected by the durable envelope.
/// @param schema_version Event schema version selected by the durable envelope.
/// @param payload Canonical escaped-field bytes retained in the event log.
/// @return Validated producer replacement or an event-corruption/unsupported-schema diagnostic.
[[nodiscard]] core::Result<AnalyzerReferenceSet>
decode_analyzer_reference_set(std::string_view event_type, std::uint32_t schema_version,
                              std::string_view payload) {
    if (event_type != analyzer_reference_set_state_changed_event_type ||
        schema_version != analyzer_reference_event_schema_version)
        return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                 "Analyzer reference-set event schema is not supported",
                                                 "Recreate the project from its primary inputs with the current runtime."));
    if (payload.size() > maximum_analyzer_reference_set_payload_bytes)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Analyzer reference-set payload exceeds its durable byte budget"));
    const auto fields = decode_fields(payload);
    return decode_analyzer_reference_set_fields(fields);
}

/// Encodes one bounded reference slice for hidden staging under a complete producer scope replacement.
/// @param project Project whose projection receives this producer output.
/// @param set_id Unique publication identity shared with the final manifest.
/// @param part_index Zero-based position of this part within `part_count`.
/// @param part_count Complete number of parts expected before the scope can be activated.
/// @param scope Stable resource identity whose output set is being replaced.
/// @param producer_id Stable producer namespace used for scoped replacement and idempotency.
/// @param producer_version Semantic version of the reference-producing behavior and effective profile.
/// @param read_set_fingerprint Fingerprint of the immutable artifact and decoder inputs consumed by the run.
/// @param references Canonically ordered slice; it must contain no more than the configured part row bound.
/// @param correlation Request identity shared by this output and the enclosing analysis operation.
/// @return A bounded part event or a diagnostic for invalid identities, rows, metadata, or payload size.
[[nodiscard]] core::Result<EventDraft> analyzer_reference_set_part(
    const ProjectId& project, std::string set_id, std::size_t part_index, std::size_t part_count,
    std::string scope, std::string producer_id, std::string producer_version, std::string read_set_fingerprint,
    std::span<const core::Reference> references, const CorrelationId& correlation) {
    using namespace analyzer_reference_event_detail;
    if (set_id.empty() || part_count == 0U || part_count > maximum_analyzer_reference_set_parts ||
        part_index >= part_count || references.empty() ||
        references.size() > maximum_analyzer_reference_set_part_rows)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "An analyzer reference part requires a nonempty bounded row slice and valid publication coordinates"));

    auto fields = analyzer_reference_set_fields(scope, producer_id, producer_version, read_set_fingerprint,
                                                references);
    if (!fields)
        return std::unexpected(fields.error());
    (*fields)["payload_schema"] = "analyzer-reference-set-part.v1";
    (*fields)["publication_id"] = set_id;
    (*fields)["part_index"] = std::to_string(part_index);
    (*fields)["part_count"] = std::to_string(part_count);
    auto payload = encode_fields(*fields);
    if (payload.size() > maximum_analyzer_reference_set_part_payload_bytes)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "One analyzer reference-set part exceeds the 4 MiB durable event budget",
            "Retry with a smaller part row bound before publishing the complete scope."));

    std::string aggregate_material{"analyzer-reference-set-aggregate.v1"};
    append_component(aggregate_material, scope);
    append_component(aggregate_material, producer_id);
    return EventDraft{project,
                      "analyzer_reference_set",
                      "analyzer-reference-set.v1:" + core::sha256_digest_hex(aggregate_material),
                      std::string{analyzer_reference_set_part_event_type},
                      analyzer_reference_part_event_schema_version,
                      correlation,
                      std::nullopt,
                      "legacy_analysis",
                      "analyzer-reference-set-part-sha256-v1:" + core::sha256_digest_hex(payload),
                      std::move(payload)};
}

/// Decodes one staged part and validates its row identities and publication coordinates.
/// @param event_type Event spelling selected by the durable envelope.
/// @param schema_version Event schema version selected by the durable envelope.
/// @param payload Canonical escaped-field bytes retained in the event log.
/// @return Validated staged rows or an event-corruption/unsupported-schema diagnostic.
[[nodiscard]] core::Result<AnalyzerReferenceSetPart>
decode_analyzer_reference_set_part(std::string_view event_type, std::uint32_t schema_version,
                                   std::string_view payload) {
    using namespace analyzer_reference_event_detail;
    if (event_type != analyzer_reference_set_part_event_type ||
        schema_version != analyzer_reference_part_event_schema_version)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported, "Analyzer reference-set part schema is not supported",
            "Recreate the project from its primary inputs with the current runtime."));
    if (payload.size() > maximum_analyzer_reference_set_part_payload_bytes)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "Analyzer reference-set part exceeds its durable byte budget"));

    auto fields = decode_fields(payload);
    auto payload_schema = required_text(fields, "payload_schema");
    auto set_id = required_text(fields, "publication_id");
    auto part_index = required_unsigned(fields, "part_index");
    auto part_count = required_unsigned(fields, "part_count");
    if (!payload_schema || !set_id || !part_index || !part_count ||
        *payload_schema != "analyzer-reference-set-part.v1" || set_id->empty() || *part_count == 0U ||
        *part_count > maximum_analyzer_reference_set_parts || *part_index >= *part_count)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt,
            "Analyzer reference-set part publication identity or coordinates are invalid"));

    fields.erase("publication_id");
    fields.erase("part_index");
    fields.erase("part_count");
    fields["payload_schema"] = "analyzer-reference-set.v2";
    auto rows = decode_analyzer_reference_set_fields(fields);
    if (!rows)
        return std::unexpected(rows.error());
    if (rows->references.empty() || rows->references.size() > maximum_analyzer_reference_set_part_rows ||
        fields.size() != 6U + rows->references.size() * 32U)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt,
            "Analyzer reference-set part has an empty, oversized, or malformed row slice"));
    return AnalyzerReferenceSetPart{std::move(*set_id), static_cast<std::size_t>(*part_index),
                                    static_cast<std::size_t>(*part_count), std::move(*rows)};
}

/// Encodes the final publication marker that activates a complete ordered set of staged reference parts.
/// @param project Project whose projection receives this producer output.
/// @param set_id Unique publication identity shared with the staged parts.
/// @param scope Stable resource identity whose output set is being replaced.
/// @param producer_id Stable producer namespace used for scoped replacement and idempotency.
/// @param producer_version Semantic version of the reference-producing behavior and effective profile.
/// @param read_set_fingerprint Fingerprint of the immutable artifact and decoder inputs consumed by the run.
/// @param reference_count Total number of rows across every part.
/// @param part_payload_sha256 SHA-256 digest for each exact part payload, in part order; empty for an empty set.
/// @param correlation Request identity shared by this output and the enclosing analysis operation.
/// @return A bounded manifest event or a diagnostic for invalid metadata, digests, or payload size.
[[nodiscard]] core::Result<EventDraft> analyzer_reference_set_manifest(
    const ProjectId& project, std::string set_id, std::string scope, std::string producer_id,
    std::string producer_version, std::string read_set_fingerprint, std::uint64_t reference_count,
    std::span<const std::string> part_payload_sha256, const CorrelationId& correlation) {
    using namespace analyzer_reference_event_detail;
    constexpr std::uint64_t maximum_total_rows =
        static_cast<std::uint64_t>(maximum_analyzer_reference_set_part_rows) * maximum_analyzer_reference_set_parts;
    if (set_id.empty() || scope.empty() || producer_id.empty() || producer_version.empty() ||
        read_set_fingerprint.empty() || reference_count > maximum_total_rows ||
        part_payload_sha256.size() > maximum_analyzer_reference_set_parts ||
        ((reference_count == 0U) != part_payload_sha256.empty()) ||
        (!part_payload_sha256.empty() &&
         part_payload_sha256.size() > reference_count))
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "An analyzer reference-set manifest has incomplete metadata or an invalid row/part count"));
    for (const auto& digest : part_payload_sha256)
        if (digest.size() != 64U ||
            !std::ranges::all_of(digest, [](unsigned char value) { return std::isxdigit(value) != 0; }))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "An analyzer reference-set manifest contains a malformed part digest"));

    std::map<std::string, std::string> fields{
        {"payload_schema", "analyzer-reference-set-manifest.v1"},
        {"publication_id", set_id},
        {"scope", scope},
        {"producer_id", producer_id},
        {"producer_version", producer_version},
        {"read_set_fingerprint", read_set_fingerprint},
        {"reference_count", std::to_string(reference_count)},
        {"part_count", std::to_string(part_payload_sha256.size())},
    };
    for (std::size_t index = 0; index < part_payload_sha256.size(); ++index)
        fields.emplace("part." + std::to_string(index) + ".sha256", part_payload_sha256[index]);
    auto payload = encode_fields(fields);
    if (payload.size() > maximum_analyzer_reference_set_part_payload_bytes)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "The analyzer reference-set manifest exceeds the 4 MiB durable event budget",
            "Reduce the number of parts or use a larger bounded part row count."));

    std::string aggregate_material{"analyzer-reference-set-aggregate.v1"};
    append_component(aggregate_material, scope);
    append_component(aggregate_material, producer_id);
    return EventDraft{project,
                      "analyzer_reference_set",
                      "analyzer-reference-set.v1:" + core::sha256_digest_hex(aggregate_material),
                      std::string{analyzer_reference_set_manifest_event_type},
                      analyzer_reference_manifest_event_schema_version,
                      correlation,
                      std::nullopt,
                      "legacy_analysis",
                      "analyzer-reference-set-manifest-sha256-v1:" + core::sha256_digest_hex(payload),
                      std::move(payload)};
}

/// Decodes the manifest that verifies staged parts before changing the active owner/scope head.
/// @param event_type Event spelling selected by the durable envelope.
/// @param schema_version Event schema version selected by the durable envelope.
/// @param payload Canonical escaped-field bytes retained in the event log.
/// @return Validated publication metadata or an event-corruption/unsupported-schema diagnostic.
[[nodiscard]] core::Result<AnalyzerReferenceSetManifest>
decode_analyzer_reference_set_manifest(std::string_view event_type, std::uint32_t schema_version,
                                       std::string_view payload) {
    using namespace analyzer_reference_event_detail;
    if (event_type != analyzer_reference_set_manifest_event_type ||
        schema_version != analyzer_reference_manifest_event_schema_version)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported, "Analyzer reference-set manifest schema is not supported",
            "Recreate the project from its primary inputs with the current runtime."));
    if (payload.size() > maximum_analyzer_reference_set_part_payload_bytes)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "Analyzer reference-set manifest exceeds its durable byte budget"));

    const auto fields = decode_fields(payload);
    auto payload_schema = required_text(fields, "payload_schema");
    auto set_id = required_text(fields, "publication_id");
    auto scope = required_text(fields, "scope");
    auto producer_id = required_text(fields, "producer_id");
    auto producer_version = required_text(fields, "producer_version");
    auto read_set = required_text(fields, "read_set_fingerprint");
    auto reference_count = required_unsigned(fields, "reference_count");
    auto part_count = required_unsigned(fields, "part_count");
    constexpr std::uint64_t maximum_total_rows =
        static_cast<std::uint64_t>(maximum_analyzer_reference_set_part_rows) * maximum_analyzer_reference_set_parts;
    if (!payload_schema || !set_id || !scope || !producer_id || !producer_version || !read_set || !reference_count ||
        !part_count || *payload_schema != "analyzer-reference-set-manifest.v1" || set_id->empty() || scope->empty() ||
        producer_id->empty() || producer_version->empty() || read_set->empty() ||
        *reference_count > maximum_total_rows || *part_count > maximum_analyzer_reference_set_parts ||
        (( *reference_count == 0U) != (*part_count == 0U)) || fields.size() != 8U + *part_count)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt,
            "Analyzer reference-set manifest header or declared digest count is invalid"));

    AnalyzerReferenceSetManifest manifest{std::move(*set_id), std::move(*scope), std::move(*producer_id),
                                          std::move(*producer_version), std::move(*read_set), *reference_count, {}};
    manifest.part_payload_sha256.reserve(static_cast<std::size_t>(*part_count));
    for (std::size_t index = 0; index < static_cast<std::size_t>(*part_count); ++index) {
        const auto field = fields.find("part." + std::to_string(index) + ".sha256");
        if (field == fields.end() || field->second.size() != 64U ||
            !std::ranges::all_of(field->second, [](unsigned char value) { return std::isxdigit(value) != 0; }))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Analyzer reference-set manifest has a missing or malformed part digest"));
        manifest.part_payload_sha256.push_back(field->second);
    }
    return manifest;
}

} // namespace recode::core::events
